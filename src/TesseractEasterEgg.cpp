#include <common.h>
#include "TesseractEasterEgg.h"
#include "resource.h"
#include <atlbase.h>
#include <d3d11.h>
#include <d2d1_1.h>
#include <dcomp.h>
#include <delayimp.h>
#include <windowsx.h>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <memory>
#include <vector>

#pragma comment(lib, "D3d11.lib")
#pragma comment(lib, "D2d1.lib")
#pragma comment(lib, "Dcomp.lib")
#pragma comment(lib, "Delayimp.lib")

namespace filespacer {
namespace {
const wchar_t eggClass[] = L"FileSpacer Tesseract";
constexpr UINT_PTR frameTimer = 1;
// Degrees per second: a quarter turn, after which the image repeats, in 2.4 s.
constexpr double baseSpeed = 37.5;
// Degrees per second added per cube width dragged to the right of the press.
constexpr double dragGain = 1620.0;
// Speed limit in either direction: the image repeats every quarter turn, so
// much faster steps between frames would look like a turn backwards.
constexpr double maxSpeed = 1200.0;
// Seconds for the speed to approach its goal: briskly while pressed, slowly after.
constexpr double holdResponse = 0.12;
constexpr double releaseResponse = 0.8;
// Longest time step between two frames, so that a stall does not leap ahead.
constexpr double maxStep = 0.1;
// Share of the smaller side of the work area taken by the square of the cube.
constexpr double displayShare = 0.6;
// Polygons are rasterized without antialiasing on a finer grid, then reduced:
// adjacent polygons leave no seam. The grid is also bounded in pixels.
constexpr UINT maxSupersample = 4;
constexpr UINT maxSupersampledSide = 4096;
HWND shownWindow = nullptr;

// A delay-loaded import raises a structured exception when its DLL or its
// export is missing; catch (...) does not handle it under /EHsc.
int delayLoadFailure(DWORD code) {
    return (code == VcppException(ERROR_SEVERITY_ERROR, ERROR_MOD_NOT_FOUND)
            || code == VcppException(ERROR_SEVERITY_ERROR, ERROR_PROC_NOT_FOUND))
        ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH;
}

// One function per delay-loaded import: __try is not allowed in a function
// that has objects to unwind. The low word of the code is the Win32 error.
HRESULT createD3DDevice(ID3D11Device **device) {
    __try {
        return D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr,
            D3D11_CREATE_DEVICE_BGRA_SUPPORT, nullptr, 0, D3D11_SDK_VERSION,
            device, nullptr, nullptr);
    } __except (delayLoadFailure(GetExceptionCode())) {
        return HRESULT_FROM_WIN32(GetExceptionCode() & 0xFFFFu);
    }
}

HRESULT createDrawingDevice(IDXGIDevice *dxgi, const D2D1_CREATION_PROPERTIES *properties,
        ID2D1Device **drawing) {
    __try {
        return D2D1CreateDevice(dxgi, properties, drawing);
    } __except (delayLoadFailure(GetExceptionCode())) {
        return HRESULT_FROM_WIN32(GetExceptionCode() & 0xFFFFu);
    }
}

HRESULT createCompositionDevice(IUnknown *rendering, IDCompositionDesktopDevice **composition) {
    __try {
        return DCompositionCreateDevice2(rendering, IID_PPV_ARGS(composition));
    } __except (delayLoadFailure(GetExceptionCode())) {
        return HRESULT_FROM_WIN32(GetExceptionCode() & 0xFFFFu);
    }
}

bool animationsEnabled() {
    BOOL enabled = FALSE;
    return SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &enabled, 0) && enabled;
}

WORD readWord(const BYTE *data) {
    return static_cast<WORD>(static_cast<unsigned>(data[0]) | static_cast<unsigned>(data[1]) << 8u);
}

DWORD readDword(const BYTE *data) {
    return static_cast<DWORD>(readWord(data)) | static_cast<DWORD>(readWord(data + 2)) << 16u;
}

// A frame of the table that animate-tesseract.py --table writes, in the resource.
struct Frame {
    const BYTE *hull = nullptr; // silhouette: every point inside it shows a face
    UINT hullCount = 0;
    const BYTE *polygons = nullptr; // back to front: count, red, green, blue, points
    UINT polygonCount = 0;
};

// Points are two little-endian WORDs, fractions of the square times 65535.
D2D1_POINT_2F tablePoint(const BYTE *data, float scale) {
    return D2D1::Point2F(static_cast<float>(readWord(data)) * scale,
        static_cast<float>(readWord(data + 2)) * scale);
}

// The whole table is checked once, so that drawing reads it without bounds checks.
bool loadFrames(std::vector<Frame> &frames) {
    const HMODULE module = GetModuleHandleW(nullptr);
    const HRSRC info = FindResourceW(module, MAKEINTRESOURCEW(IDR_TESSERACT_FRAMES), RT_RCDATA);
    if (!checkLE(info)) return false;
    const size_t size = SizeofResource(module, info);
    const HGLOBAL handle = LoadResource(module, info);
    const BYTE *data = handle ? static_cast<const BYTE *>(LockResource(handle)) : nullptr;
    if (!data || size < 8 || std::memcmp(data, "FSTF", 4) != 0 || readWord(data + 4) != 1) return false;
    const UINT count = readWord(data + 6);
    if (!count || size < 8 + size_t{4} * count) return false;
    frames.resize(count);
    for (UINT i = 0; i < count; i++) {
        size_t position = readDword(data + 8 + size_t{4} * i);
        const size_t end = i + 1 < count ? readDword(data + 12 + size_t{4} * i) : size;
        if (position >= end || end > size) return false;
        Frame &frame = frames[i];
        frame.hullCount = data[position++];
        if (frame.hullCount < 3 || end - position < size_t{4} * frame.hullCount + 2) return false;
        frame.hull = data + position;
        position += size_t{4} * frame.hullCount;
        frame.polygonCount = readWord(data + position);
        position += 2;
        frame.polygons = data + position;
        for (UINT polygon = 0; polygon < frame.polygonCount; polygon++) {
            if (end - position < 4 || data[position] < 3
                    || end - position - 4 < size_t{4} * data[position]) return false;
            position += 4 + size_t{4} * data[position];
        }
        if (position != end) return false;
    }
    return true;
}

struct Egg {
    HWND window = nullptr;
    bool owned = false; // by the window, which deletes it once destroyed
    std::vector<Frame> frames;
    CComPtr<ID2D1Factory> factory;
    CComPtr<ID2D1DeviceContext> raster;
    CComPtr<ID2D1Bitmap1> grid;
    CComPtr<ID2D1SolidColorBrush> brush;
    CComPtr<IDCompositionDesktopDevice> composition;
    CComPtr<IDCompositionTarget> target;
    CComPtr<IDCompositionVisual2> visual;
    CComPtr<IDCompositionSurface> surface;
    RECT screen = {};   // the window: every monitor
    POINT origin = {};  // the cube's square, in client coordinates
    UINT side = 0;
    UINT supersample = 1;
    UINT shown = 0;
    double angle = 0.0;
    double idleSpeed = 0.0;
    double speed = 0.0;
    LONGLONG clock = 0;
    bool dragging = false;
    bool dismissing = false;
    int pressX = 0;
    int pointerX = 0;
    ULONGLONG shownAt = 0;

    bool prepare(HWND owner) {
        if (!loadFrames(frames)) return false;
        MONITORINFO monitor = {sizeof(monitor)};
        if (!checkLE(GetMonitorInfoW(MonitorFromWindow(owner, MONITOR_DEFAULTTONEAREST), &monitor))) return false;
        const RECT &work = monitor.rcWork;
        side = static_cast<UINT>(std::lround(
            (std::min)(work.right - work.left, work.bottom - work.top) * displayShare));
        if (side < 16) return false;
        screen.left = GetSystemMetrics(SM_XVIRTUALSCREEN);
        screen.top = GetSystemMetrics(SM_YVIRTUALSCREEN);
        screen.right = screen.left + GetSystemMetrics(SM_CXVIRTUALSCREEN);
        screen.bottom = screen.top + GetSystemMetrics(SM_CYVIRTUALSCREEN);
        const LONG extent = static_cast<LONG>(side);
        origin = {(work.left + work.right - extent) / 2 - screen.left,
            (work.top + work.bottom - extent) / 2 - screen.top};
        idleSpeed = speed = animationsEnabled() ? baseSpeed : 0.0;

        CComPtr<ID3D11Device> d3d;
        if (!checkHR(createD3DDevice(&d3d))) return false;
        CComQIPtr<IDXGIDevice> dxgi(d3d);
        CComPtr<ID2D1Device> drawing;
        const D2D1_CREATION_PROPERTIES properties = {
            D2D1_THREADING_MODE_SINGLE_THREADED, D2D1_DEBUG_LEVEL_NONE,
            D2D1_DEVICE_CONTEXT_OPTIONS_NONE};
        if (!dxgi || !checkHR(createDrawingDevice(dxgi, &properties, &drawing))
                || !checkHR(createCompositionDevice(drawing, &composition))
                || !checkHR(drawing->CreateDeviceContext(D2D1_DEVICE_CONTEXT_OPTIONS_NONE, &raster)))
            return false;
        drawing->GetFactory(&factory);
        supersample = (std::max)(1u, (std::min)({maxSupersample, maxSupersampledSide / side,
            raster->GetMaximumBitmapSize() / side}));
        const D2D1_BITMAP_PROPERTIES1 format = D2D1::BitmapProperties1(D2D1_BITMAP_OPTIONS_TARGET,
            D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED));
        if (!factory
                || !checkHR(raster->CreateBitmap(D2D1::SizeU(side * supersample, side * supersample),
                    nullptr, 0, format, &grid))
                || !checkHR(raster->CreateSolidColorBrush(D2D1::ColorF(0.0f, 0.0f, 0.0f), &brush)))
            return false;
        // Without a finer grid, edges are smoothed at the cost of faint seams.
        raster->SetAntialiasMode(supersample > 1 ? D2D1_ANTIALIAS_MODE_ALIASED : D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
        return true;
    }

    // Composition of the created window, with its first frame: the rest pose.
    bool present() {
        return checkHR(composition->CreateTargetForHwnd(window, TRUE, &target))
            && checkHR(composition->CreateVisual(&visual))
            && checkHR(composition->CreateSurface(side, side, DXGI_FORMAT_B8G8R8A8_UNORM,
                DXGI_ALPHA_MODE_PREMULTIPLIED, &surface))
            && checkHR(visual->SetContent(surface))
            && checkHR(visual->SetOffsetX(static_cast<float>(origin.x)))
            && checkHR(visual->SetOffsetY(static_cast<float>(origin.y)))
            && checkHR(target->SetRoot(visual))
            && drawFrame(0);
    }

    bool fillPolygons(const Frame &frame, float scale) {
        const BYTE *polygon = frame.polygons;
        for (UINT i = 0; i < frame.polygonCount; i++) {
            const UINT count = polygon[0];
            const BYTE *points = polygon + 4;
            CComPtr<ID2D1PathGeometry> geometry;
            CComPtr<ID2D1GeometrySink> sink;
            if (!checkHR(factory->CreatePathGeometry(&geometry)) || !checkHR(geometry->Open(&sink)))
                return false;
            sink->BeginFigure(tablePoint(points, scale), D2D1_FIGURE_BEGIN_FILLED);
            for (UINT point = 1; point < count; point++)
                sink->AddLine(tablePoint(points + size_t{4} * point, scale));
            sink->EndFigure(D2D1_FIGURE_END_CLOSED);
            if (!checkHR(sink->Close())) return false;
            brush->SetColor(D2D1::ColorF(static_cast<float>(polygon[1]) / 255.0f,
                static_cast<float>(polygon[2]) / 255.0f, static_cast<float>(polygon[3]) / 255.0f));
            raster->FillGeometry(geometry, brush);
            polygon = points + size_t{4} * count;
        }
        return true;
    }

    bool drawFrame(UINT index) {
        raster->SetTarget(grid);
        raster->BeginDraw();
        raster->Clear(D2D1::ColorF(0.0f, 0.0f, 0.0f, 0.0f));
        const bool filled = fillPolygons(frames[index], static_cast<float>(side * supersample) / 65535.0f);
        const HRESULT rasterized = raster->EndDraw();
        // The grid is then read by the surface's own context.
        raster->SetTarget(nullptr);
        if (!filled || !checkHR(rasterized)) return false;
        CComPtr<ID2D1DeviceContext> context;
        POINT offset = {};
        if (!checkHR(surface->BeginDraw(nullptr, IID_PPV_ARGS(&context), &offset))) return false;
        context->SetTransform(D2D1::Matrix3x2F::Translation(static_cast<float>(offset.x), static_cast<float>(offset.y)));
        context->Clear(D2D1::ColorF(0.0f, 0.0f, 0.0f, 0.0f));
        const D2D1_RECT_F square = D2D1::RectF(0.0f, 0.0f, static_cast<float>(side), static_cast<float>(side));
        context->DrawBitmap(grid, &square, 1.0f, D2D1_INTERPOLATION_MODE_HIGH_QUALITY_CUBIC, nullptr, nullptr);
        if (!checkHR(surface->EndDraw()) || !checkHR(composition->Commit())) return false;
        shown = index;
        return true;
    }

    // Moves to the angle of the moment the next composed frame reaches the screen.
    void advance() {
        LONGLONG now = 0, frequency = 0;
        DCOMPOSITION_FRAME_STATISTICS statistics = {};
        if (SUCCEEDED(composition->GetFrameStatistics(&statistics)) && statistics.timeFrequency.QuadPart > 0) {
            // While composition idles, its estimate lags behind the present time.
            now = (std::max)(statistics.nextEstimatedFrameTime.QuadPart, statistics.currentTime.QuadPart);
            frequency = statistics.timeFrequency.QuadPart;
        } else {
            LARGE_INTEGER counter = {}, rate = {};
            if (!QueryPerformanceCounter(&counter) || !QueryPerformanceFrequency(&rate) || rate.QuadPart <= 0) return;
            now = counter.QuadPart;
            frequency = rate.QuadPart;
        }
        if (now <= clock) return; // this composed frame is already drawn
        const double step = clock
            ? (std::min)(maxStep, static_cast<double>(now - clock) / static_cast<double>(frequency)) : 0.0;
        clock = now;
        const double goal = dragging
            ? (std::max)(-maxSpeed, (std::min)(maxSpeed, idleSpeed + dragGain * (pointerX - pressX) / side))
            : idleSpeed;
        speed += (goal - speed) * (1.0 - std::exp(-step / (dragging ? holdResponse : releaseResponse)));
        angle = std::fmod(angle + speed * step, 90.0);
        if (angle < 0.0) angle += 90.0;
        const UINT count = static_cast<UINT>(frames.size());
        const UINT index = static_cast<UINT>(std::lround(angle / 90.0 * count)) % count;
        if (index != shown && !drawFrame(index)) DestroyWindow(window);
    }

    // Whether a client point shows the cube in the current frame.
    bool contains(POINT point) const {
        const Frame &frame = frames[shown];
        const double x = (point.x - origin.x) * 65535.0 / side, y = (point.y - origin.y) * 65535.0 / side;
        bool left = false, right = false;
        for (UINT i = 0; i < frame.hullCount; i++) {
            const BYTE *a = frame.hull + size_t{4} * i;
            const BYTE *b = frame.hull + size_t{4} * ((i + 1) % frame.hullCount);
            const double ax = readWord(a), ay = readWord(a + 2);
            const double turn = (readWord(b) - ax) * (y - ay) - (readWord(b + 2) - ay) * (x - ax);
            if (turn > 0) left = true;
            if (turn < 0) right = true;
        }
        return !(left && right);
    }

    static LRESULT CALLBACK windowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
        auto self = reinterpret_cast<Egg *>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
        if (message == WM_NCCREATE) {
            self = static_cast<Egg *>(reinterpret_cast<CREATESTRUCTW *>(lParam)->lpCreateParams);
            self->window = hwnd;
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
        }
        if (!self) return DefWindowProcW(hwnd, message, wParam, lParam);
        switch (message) {
            case WM_TIMER:
                if (wParam != frameTimer) break;
                self->advance();
                return 0;
            case WM_SETCURSOR:
                if (LOWORD(lParam) != HTCLIENT) break;
                {
                    POINT point = {};
                    if (!GetCursorPos(&point) || !ScreenToClient(hwnd, &point)) break;
                    SetCursor(LoadCursorW(nullptr, self->contains(point) ? IDC_HAND : IDC_ARROW));
                }
                return TRUE;
            case WM_LBUTTONDOWN: case WM_RBUTTONDOWN: case WM_MBUTTONDOWN: case WM_XBUTTONDOWN: {
                const POINT point = {GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
                if (self->contains(point)) {
                    if (message == WM_LBUTTONDOWN) {
                        self->dragging = true;
                        self->pressX = self->pointerX = point.x;
                        SetCapture(hwnd);
                    }
                } else if (GetTickCount64() - self->shownAt >= GetDoubleClickTime()) {
                    // Closed on release, so that neither press nor release reaches
                    // the window beneath. A press just after the double-click on
                    // the logo that opened it is ignored.
                    self->dismissing = true;
                    SetCapture(hwnd);
                }
                return message == WM_XBUTTONDOWN ? TRUE : 0;
            }
            case WM_MOUSEMOVE:
                if (self->dragging) self->pointerX = GET_X_LPARAM(lParam);
                return 0;
            case WM_LBUTTONUP: case WM_RBUTTONUP: case WM_MBUTTONUP: case WM_XBUTTONUP:
                if (self->dismissing) {
                    DestroyWindow(hwnd);
                    return 0;
                }
                if (message == WM_LBUTTONUP && self->dragging) {
                    self->dragging = false;
                    ReleaseCapture();
                }
                return message == WM_XBUTTONUP ? TRUE : 0;
            case WM_CAPTURECHANGED:
                self->dragging = false;
                self->dismissing = false;
                return 0;
            case WM_KEYDOWN:
                if (wParam != VK_ESCAPE) break;
                DestroyWindow(hwnd);
                return 0;
            case WM_ACTIVATE:
                // Another window or the Start menu took the foreground.
                if (LOWORD(wParam) == WA_INACTIVE) PostMessageW(hwnd, WM_CLOSE, 0, 0);
                break;
            case WM_DISPLAYCHANGE:
                PostMessageW(hwnd, WM_CLOSE, 0, 0);
                return 0;
            case WM_DESTROY:
                KillTimer(hwnd, frameTimer);
                if (shownWindow == hwnd) shownWindow = nullptr;
                return 0;
            case WM_NCDESTROY:
                SetWindowLongPtrW(hwnd, GWLP_USERDATA, 0);
                if (self->owned) delete self;
                return DefWindowProcW(hwnd, message, wParam, lParam);
            default:
                break;
        }
        return DefWindowProcW(hwnd, message, wParam, lParam);
    }
};
} // namespace

void showTesseractEasterEgg(HWND owner) {
    if (shownWindow) return;
    std::unique_ptr<Egg> egg(new Egg);
    if (!egg->prepare(owner)) return;
    WNDCLASSW cls = {};
    cls.hInstance = GetModuleHandleW(nullptr);
    cls.lpfnWndProc = Egg::windowProc;
    cls.lpszClassName = eggClass;
    if (!RegisterClassW(&cls) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) return;
    // Topmost over every monitor: a click anywhere outside the cube reaches it.
    const RECT &screen = egg->screen;
    const HWND window = checkLE(CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_TOPMOST | WS_EX_NOREDIRECTIONBITMAP,
        eggClass, L"", WS_POPUP, screen.left, screen.top, screen.right - screen.left,
        screen.bottom - screen.top, owner, nullptr, cls.hInstance, egg.get()));
    if (!window) return;
    Egg *shown = egg.release();
    shown->owned = true;
    if (!shown->present()) {
        DestroyWindow(window);
        return;
    }
    shownWindow = window;
    shown->shownAt = GetTickCount64();
    ShowWindow(window, SW_SHOW);
    SetForegroundWindow(window);
    checkLE(SetTimer(window, frameTimer, USER_TIMER_MINIMUM, nullptr));
}

} // namespace filespacer
