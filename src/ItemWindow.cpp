#define GDIPVER 0x0110 // Enable GDI+ 1.1 declarations.
#include "ItemWindow.h"
#include "CreateItemWindow.h"
#include "FolderOpeningAnimation.h"
#include "ClosedWindows.h"
#include "ShellMenuIcons.h"
#include "ShellItemMenu.h"
#include "FolderIdentity.h"
#include <ctime>
#include "main.h"
#include "GeomUtils.h"
#include "GDIUtils.h"
#include "WinUtils.h"
#include "ShellUtils.h"
#include "Settings.h"
#include "SettingsDialog.h"
#include "FolderOptionsDialog.h"
#include "WindowPlacement.h"
#include "DPI.h"
#include "UIStrings.h"
#include <windowsx.h>
#include <shlobj.h>
#include <dwmapi.h>
#include <vssym32.h>
#include <shellapi.h>
#include <propkey.h>
#include <Propvarutil.h>
#include <VersionHelpers.h>
#include <string>
#include <algorithm>
#include <utility>
#include <memory>
#include <type_traits>
#include <vector>
#include <cstring>
#include <wincodec.h>
#include <shlwapi.h>
#include <bcrypt.h>
#include <olectl.h>
#pragma warning(push)
#pragma warning(disable: 4458) // Shadowed members in Windows SDK GDI+ headers.
#include <gdiplus.h>
#pragma warning(pop)
#include <cmath>

#pragma comment(lib, "Bcrypt.lib")
#pragma comment(lib, "OleAut32.lib")
#pragma comment(lib, "Gdiplus.lib")
#pragma comment(lib, "Windowscodecs.lib")

namespace filespacer {

const wchar_t ITEM_WINDOW_CLASS[] = L"FileSpacer Item Window";
const wchar_t TESTPOS_CLASS[] = L"FileSpacer Test Window";
const wchar_t TOOLBAR_HOST_CLASS[] = L"FileSpacer Toolbar Host";
const wchar_t WINDOW_THEME[] = L"CompositedWindow::Window";

namespace {
const wchar_t ANCESTOR_NOTIFY_CLASS[] = L"FileSpacer Ancestor Notifications";
std::unique_ptr<std::remove_pointer<HWND>::type, decltype(&DestroyWindow)>
    ancestorNotifyWindow(nullptr, DestroyWindow);
ULONG ancestorNotifyID = 0;
// Main STA only. Each published window owns its native-window COM reference.
std::vector<ItemWindow *> ancestorNotifyWindows;
// Title-menu entries of the open windows: above the Shell menu range
// (IDM_SHELL_FIRST..LAST), below the separators (0xE000 + composition index).
const UINT TITLE_WINDOW_COMMAND_FIRST = 0x8000;
}

static HBITMAP captionCommandBitmap(const wchar_t *glyph, int size, COLORREF color);
static HBITMAP applicationMenuBitmap(int size);

ItemWindow *ItemWindow::fromChildWindow(HWND window) {
    const HWND root = GetAncestor(window, GA_ROOT);
    wchar_t name[256] = {};
    if (!root || !GetClassName(root, name, _countof(name))
            || wcscmp(name, ITEM_WINDOW_CLASS) != 0)
        return nullptr;
    // Only our own window class stores a WindowImpl in GWLP_USERDATA.
    return static_cast<ItemWindow *>(reinterpret_cast<WindowImpl *>(
        GetWindowLongPtr(root, GWLP_USERDATA)));
}

static LRESULT CALLBACK toolbarMenuOwnerProc(HWND window, UINT message,
        WPARAM wParam, LPARAM lParam, UINT_PTR, DWORD_PTR owner) {
    switch (message) {
        case WM_INITMENUPOPUP:
        case WM_DRAWITEM:
        case WM_MEASUREITEM:
        case WM_MENUCHAR:
        case WM_MENUSELECT:
        case WM_ENTERIDLE:
        case WM_EXITMENULOOP:
        case WM_USER + 7: // Existing WM_GETISHELLBROWSER_COMPAT query in FolderWindow.
            // Stop Shell ancestor probing before 0x407 reaches the rebar as RB_SETPARENT.
            // Keep Shell rendering, View previews and menu-exit work on the existing host.
            return SendMessage(reinterpret_cast<HWND>(owner), message, wParam, lParam);
        case WM_NCDESTROY:
            RemoveWindowSubclass(window, toolbarMenuOwnerProc, 0);
            break;
    }
    return DefSubclassProc(window, message, wParam, lParam);
}

static LRESULT CALLBACK toolbarHostProc(
        HWND host, UINT message, WPARAM wParam, LPARAM lParam) {
    if (message == WM_NCCREATE) {
        CREATESTRUCT *create = reinterpret_cast<CREATESTRUCT *>(lParam);
        SetWindowLongPtr(host, GWLP_USERDATA, (LONG_PTR)create->lpCreateParams);
    }

    HWND owner = (HWND)GetWindowLongPtr(host, GWLP_USERDATA);
    if (owner) {
        switch (message) {
            case WM_NOTIFY:
            case WM_COMMAND:
            case WM_CTLCOLORSTATIC:
            case WM_USER + 7: // Shell ancestor probing from any descendant: answered here,
                              // before 0x407 reaches the parent rebar as RB_SETPARENT.
                return SendMessage(owner, message, wParam, lParam);
            case WM_LBUTTONDOWN: {
                POINT cursor;
                GetCursorPos(&cursor);
                if (DragDetect(host, cursor))
                    SendMessage(owner, WM_NCLBUTTONDOWN, HTCAPTION, MAKELPARAM(cursor.x, cursor.y));
                return 0;
            }
        }
    }

    return DefWindowProc(host, message, wParam, lParam);
}


// dimensions
static int PARENT_BUTTON_WIDTH = 34; // caption only, matches close button width in windows 10
static int COMP_CAPTION_VMARGIN = 1;
static int TOOLBAR_HEIGHT = 24;
static int TOOLBAR_VERTICAL_PADDING = 3;
static int STATUS_TEXT_MARGIN = 4;

int ItemWindow::CAPTION_HEIGHT = 0; // calculated in init()

static LOGFONT SYMBOL_LOGFONT = {14, 0, 0, 0, FW_DONTCARE, FALSE, FALSE, FALSE,
    ANSI_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
    DEFAULT_PITCH | FF_DONTCARE, L"Segoe MDL2 Assets"};

static HFONT statusFont = nullptr;
static HFONT symbolFont = nullptr;
static ULONG_PTR navigationGraphicsToken = 0;
static Gdiplus::GraphicsPath *navigationIconPaths[2] = {};
static Gdiplus::GraphicsPath *refreshIconHead = nullptr;
static Gdiplus::RectF navigationIconBounds[2];
static const float NAVIGATION_STROKE_WIDTHS[] = {3.0f, 3.0f};
static float navigationIconScale = 0.0f;
static int refreshButtonWidth = 0;

static BOOL compositionEnabled = FALSE;

HACCEL ItemWindow::accelTable;
UINT ItemWindow::settingsChangedMessage = 0;
UINT ItemWindow::closeDescendantsMessage = 0;
UINT ItemWindow::itemValidatedMessage = 0;
static UINT navigationMenuReadyMessage = 0;
static UINT nextNavigationMenuToken = 0; // Main STA only, distinct across windows.
std::atomic<unsigned> NavigationMenuRequest::active[2] = {};

// Shared by the asking window and the pool work item: the window may be gone,
// or on another item, when the worker finishes, and the worker never touches
// the window. Only copies are read on the pool thread.
struct ItemValidation {
    HWND window = nullptr;
    UINT token = 0;
    std::wstring path, expectedProperty;
    bool refresh = false; // UI thread only, coalesces F5 with activation.
    CComHeapPtr<ITEMIDLIST> idList; // The item, for the search of a moved target.
    std::vector<uint8_t> linkState; // Opaque IPersistStream data, never an apartment-bound interface.
    void *target = nullptr; // The ITEMIDLIST found elsewhere, exchanged atomically.
    ItemValidation() = default;
    ItemValidation(const ItemValidation &) = delete;
    ItemValidation &operator=(const ItemValidation &) = delete;
    ~ItemValidation() { CoTaskMemFree(target); }
};

CComPtr<ItemWindow> ItemWindow::activeWindow;

// Lucide arrow-up / rotate-cw (stroke 3, refresh rotated -90 degrees).
// Draw the refresh head separately with square caps and a miter join.
// ISC / MIT (Feather arrow-up): see licenses/Lucide-LICENSE.txt.
static void initNavigationIcons() {
    navigationIconScale = (float)scaleDPI(16) / 24.0f;
    Gdiplus::Pen pen(Gdiplus::Color(255, 0, 0, 0), NAVIGATION_STROKE_WIDTHS[0]);
    pen.SetLineCap(Gdiplus::LineCapRound, Gdiplus::LineCapRound, Gdiplus::DashCapRound);
    pen.SetLineJoin(Gdiplus::LineJoinRound);
    pen.SetMiterLimit(1.0f);
    for (int i = 0; i < 2; ++i) {
        Gdiplus::GraphicsPath *path = navigationIconPaths[i] = new Gdiplus::GraphicsPath;
        if (i == 0) {
            const Gdiplus::PointF head[] = {{5.0f, 12.0f}, {12.0f, 5.0f}, {19.0f, 12.0f}};
            path->AddLines(head, (INT)ARRAYSIZE(head));
            path->StartFigure();
            path->AddLine(12.0f, 19.0f, 12.0f, 5.0f);
        } else {
            // After the -90-degree rotation, the free end starts at 2 o'clock.
            path->AddArc(3.0f, 3.0f, 18.0f, 18.0f, 60.0f, 210.0f);
            path->AddBezier(12.0f, 3.0f, 14.52f, 3.0f, 16.93f, 4.0f, 18.74f, 5.74f);
            path->AddLine(18.74f, 5.74f, 21.0f, 8.0f);
            refreshIconHead = new Gdiplus::GraphicsPath;
            const Gdiplus::PointF head[] = {{21.0f, 3.0f}, {21.0f, 8.0f}, {16.0f, 8.0f}};
            refreshIconHead->AddLines(head, (INT)ARRAYSIZE(head));
            Gdiplus::Matrix rotation(0.0f, -1.0f, 1.0f, 0.0f, 0.0f, 24.0f);
            path->Transform(&rotation);
            refreshIconHead->Transform(&rotation);
            // The stroked arc's bounds also contain the square head.
        }
        pen.SetWidth(NAVIGATION_STROKE_WIDTHS[i]);
        path->GetBounds(&navigationIconBounds[i], nullptr, &pen);
    }
    const int iconWidth = (int)std::ceil(navigationIconBounds[1].Width * navigationIconScale);
    refreshButtonWidth = (std::max)(TOOLBAR_HEIGHT, iconWidth + scaleDPI(8));
}

static void setRefreshButtonWidth(HWND toolbar) {
    if (!navigationGraphicsToken)
        return;
    TBBUTTONINFO button = {sizeof(button), TBIF_SIZE};
    button.cx = (WORD)refreshButtonWidth;
    SendMessage(toolbar, TB_SETBUTTONINFO, IDM_REFRESH, (LPARAM)&button);
}

static void drawNavigationIcon(NMTBCUSTOMDRAW *customDraw) {
    const NMCUSTOMDRAW &draw = customDraw->nmcd;
    const bool disabled = (draw.uItemState & CDIS_DISABLED) != 0;
    const int state = disabled ? TS_DISABLED
        : (draw.uItemState & CDIS_SELECTED) ? TS_PRESSED
        : (draw.uItemState & CDIS_HOT) ? TS_HOT : TS_NORMAL;
    HTHEME theme = OpenThemeData(draw.hdr.hwndFrom, L"Toolbar");
    const COLORREF background = GetSysColor(
        IsWindows10OrGreater() ? COLOR_WINDOW : COLOR_3DFACE);
    const COLORREF color = getNavigationIconColor(disabled, background);
    const int iconIndex = draw.dwItemSpec == IDM_PREV_WINDOW ? 0 : 1;
    const Gdiplus::RectF &bounds = navigationIconBounds[iconIndex];
    // TB_GETRECT is the full button rectangle, independent of its empty text.
    RECT rect = draw.rc;
    SendMessage(draw.hdr.hwndFrom, TB_GETRECT, draw.dwItemSpec, (LPARAM)&rect);
    const float scale = navigationIconScale;
    float x = (float)rect.left + ((float)rectWidth(rect) - bounds.Width * scale) / 2.0f
        - bounds.X * scale;
    float y = (float)rect.top + ((float)rectHeight(rect) - bounds.Height * scale) / 2.0f
        - bounds.Y * scale;
    if (!theme && state == TS_PRESSED) {
        x += 1.0f;
        y += 1.0f;
    }
    Gdiplus::Graphics graphics(draw.hdc);
    graphics.SetSmoothingMode(iconIndex == 1
        ? Gdiplus::SmoothingModeAntiAlias8x8
        : Gdiplus::SmoothingModeAntiAlias);
    Gdiplus::Matrix placement(scale, 0.0f, 0.0f, scale, x, y);
    graphics.SetTransform(&placement);
    Gdiplus::Pen pen(Gdiplus::Color(255, GetRValue(color), GetGValue(color), GetBValue(color)),
        NAVIGATION_STROKE_WIDTHS[iconIndex]);
    pen.SetLineCap(Gdiplus::LineCapRound, Gdiplus::LineCapRound, Gdiplus::DashCapRound);
    pen.SetLineJoin(Gdiplus::LineJoinRound);
    graphics.DrawPath(&pen, navigationIconPaths[iconIndex]);
    if (iconIndex == 1) {
        pen.SetLineCap(Gdiplus::LineCapSquare, Gdiplus::LineCapSquare, Gdiplus::DashCapFlat);
        pen.SetLineJoin(Gdiplus::LineJoinMiter);
        graphics.DrawPath(&pen, refreshIconHead);
    }
    if (theme)
        CloseThemeData(theme);
}

static bool highContrastEnabled() {
    HIGHCONTRAST highContrast = {sizeof(highContrast)};
    checkLE(SystemParametersInfo(SPI_GETHIGHCONTRAST, 0, &highContrast, 0));
    return highContrast.dwFlags & HCF_HIGHCONTRASTON;
}

static int windowResizeMargin() {
    // Use the native frame calculation from the DWM custom-frame sample.
    RECT frame = {};
    checkLE(AdjustWindowRectEx(&frame, WS_OVERLAPPEDWINDOW & ~WS_CAPTION, FALSE, 0));
    return -frame.top;
}

static int captionTopMargin() {
    return compositionEnabled ? COMP_CAPTION_VMARGIN : 0;
}

static int toolbarEdgeHeight() {
    return GetSystemMetrics(SM_CYBORDER);
}

static bool invisibleBorders() {
    return compositionEnabled && IsWindows10OrGreater() && !highContrastEnabled();
}

int ItemWindow::cascadeSize() {
    return CAPTION_HEIGHT + (invisibleBorders() ? 0 : windowResizeMargin());
}

void ItemWindow::init() {
    FolderOpeningAnimation::reloadSettings();
    settingsChangedMessage = checkLE(RegisterWindowMessage(L"FileSpacer.SettingsChanged"));
    closeDescendantsMessage = checkLE(RegisterWindowMessageW(L"FileSpacer.CloseDescendants"));
    itemValidatedMessage = checkLE(RegisterWindowMessageW(L"FileSpacer.ItemValidated"));
    navigationMenuReadyMessage = checkLE(RegisterWindowMessageW(L"FileSpacer.NavigationMenuReady"));
    ProxyIcon::init();
    PathBar::init();

    HINSTANCE hInstance = GetModuleHandle(nullptr);

    checkHR(DwmIsCompositionEnabled(&compositionEnabled)); // Read before the class style depends on it.

    WNDCLASS itemClass = {};
    itemClass.lpfnWndProc = windowProc;
    itemClass.hInstance = hInstance;
    itemClass.lpszClassName = ITEM_WINDOW_CLASS;
    if (!compositionEnabled)
        itemClass.style = CS_HREDRAW; // redraw caption when resizing
    // change toolbar color
    if (IsWindows10OrGreater())
        itemClass.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    RegisterClass(&itemClass);

    WNDCLASSW ancestorClass = {};
    ancestorClass.lpfnWndProc = ancestorNotifyProc;
    ancestorClass.hInstance = hInstance;
    ancestorClass.lpszClassName = ANCESTOR_NOTIFY_CLASS;
    if (checkLE(RegisterClassW(&ancestorClass))) {
        ancestorNotifyWindow.reset(checkLE(CreateWindowExW(0, ANCESTOR_NOTIFY_CLASS, L"",
            0, 0, 0, 0, 0, HWND_MESSAGE, nullptr, hInstance, nullptr)));
    }

    WNDCLASS testPosClass = {};
    testPosClass.lpszClassName = TESTPOS_CLASS;
    testPosClass.lpfnWndProc = DefWindowProc;
    testPosClass.hInstance = hInstance;
    RegisterClass(&testPosClass);

    WNDCLASS toolbarHostClass = {};
    toolbarHostClass.lpszClassName = TOOLBAR_HOST_CLASS;
    toolbarHostClass.lpfnWndProc = toolbarHostProc;
    toolbarHostClass.hInstance = hInstance;
    toolbarHostClass.hbrBackground =
        GetSysColorBrush(IsWindows10OrGreater() ? COLOR_WINDOW : COLOR_3DFACE);
    RegisterClass(&toolbarHostClass);

    if (compositionEnabled) {
        RECT adjustedRect = {};
        AdjustWindowRectEx(&adjustedRect, WS_OVERLAPPEDWINDOW, FALSE, 0);
        CAPTION_HEIGHT = -adjustedRect.top; // = 31
    } else {
        CAPTION_HEIGHT = GetSystemMetrics(SM_CYCAPTION);
    }

    PARENT_BUTTON_WIDTH = scaleDPI(PARENT_BUTTON_WIDTH);
    COMP_CAPTION_VMARGIN = scaleDPI(COMP_CAPTION_VMARGIN);
    TOOLBAR_HEIGHT = scaleDPI(TOOLBAR_HEIGHT);
    TOOLBAR_VERTICAL_PADDING = scaleDPI(TOOLBAR_VERTICAL_PADDING);
    STATUS_TEXT_MARGIN = scaleDPI(STATUS_TEXT_MARGIN);
    SYMBOL_LOGFONT.lfHeight = scaleDPI(SYMBOL_LOGFONT.lfHeight);

    if (HTHEME theme = OpenThemeData(nullptr, WINDOW_THEME)) {
        LOGFONT logFont;
        if (checkHR(GetThemeSysFont(theme, TMT_STATUSFONT, &logFont)))
            statusFont = CreateFontIndirect(&logFont);
        ProxyIcon::initTheme(theme);
        checkHR(CloseThemeData(theme));
    } else {
        NONCLIENTMETRICS metrics = {sizeof(metrics)};
        SystemParametersInfo(SPI_GETNONCLIENTMETRICS, sizeof(metrics), &metrics, 0);
        statusFont = CreateFontIndirect(&metrics.lfStatusFont);
        ProxyIcon::initMetrics(metrics);
    }

    symbolFont = checkLE(CreateFontIndirect(&SYMBOL_LOGFONT));
    Gdiplus::GdiplusStartupInput graphicsInput;
    ULONG_PTR graphicsToken = 0;
    if (checkHR(Gdiplus::GdiplusStartup(&graphicsToken, &graphicsInput, nullptr)
            == Gdiplus::Ok ? S_OK : E_FAIL)) {
        navigationGraphicsToken = graphicsToken;
        initNavigationIcons();
    }


    accelTable = LoadAccelerators(hInstance, MAKEINTRESOURCE(IDR_ITEM_ACCEL));
}

void ItemWindow::uninit() {
    FolderOpeningAnimation::uninit();
    if (ancestorNotifyID) SHChangeNotifyDeregister(ancestorNotifyID);
    ancestorNotifyID = 0;
    ancestorNotifyWindow.reset();
    UnregisterClassW(ANCESTOR_NOTIFY_CLASS, GetModuleHandleW(nullptr));
    ProxyIcon::uninit();
    if (symbolFont)
        DeleteFont(symbolFont);
    if (statusFont)
        DeleteFont(statusFont);
    statusFont = nullptr;
    if (navigationGraphicsToken) {
        for (auto &path : navigationIconPaths) {
            delete path;
            path = nullptr;
        }
        delete refreshIconHead;
        refreshIconHead = nullptr;
        Gdiplus::GdiplusShutdown(navigationGraphicsToken);
        navigationGraphicsToken = 0;
    }
}

void ItemWindow::flashWindow(HWND hwnd) {
    PostMessage(hwnd, MSG_FLASH_WINDOW, 0, 0);
}

void ItemWindow::expireFolderState(HWND hwnd) {
    SendMessage(hwnd, MSG_EXPIRE_FOLDER_STATE, 0, 0);
}

ItemWindow::ItemWindow(IShellItem *const item, const std::wstring &identity)
        : item(item),
          identityProperty(folderWindowProperty(identity)),
          networkRoot(identity.compare(0, 7, L"path:\\\\") == 0 ? driveRootPath(item) : std::wstring{}),
          ntfsIdentity(identity.compare(0, 5, L"ntfs:") == 0),
          proxyIcon(this) {
    taskbarGrouped = settings::getGroupFolderWindows();
    stateKey = folderStateKey(identityProperty);
}

const wchar_t * ItemWindow::className() const {
    return ITEM_WINDOW_CLASS;
}

const wchar_t * ItemWindow::appUserModelID() const {
    return taskbarAppID.empty() ? appID() : taskbarAppID.c_str();
}

bool ItemWindow::isFolder() const {
    return false;
}

DWORD ItemWindow::windowStyle() const {
    return WS_OVERLAPPEDWINDOW;
}

DWORD ItemWindow::windowExStyle() const {
    return 0;
}

bool ItemWindow::useCustomFrame() const {
    return true;
}

bool ItemWindow::centeredProxy() const {
    return compositionEnabled;
}

#if 0 // Deferred until FileSpacer has its own public services.
const wchar_t * ItemWindow::helpURL() const {
    return L"https://github.com/vanjac/chromafiler/wiki";
}
#endif



std::wstring folderTaskbarID(const wchar_t *parsingName) {
    // A stable SHA-256 of the Shell parsing name fits the 128-character limit.
    // Unlike HWNDs, this identity also matches a later launch of a pinned folder.
    BCRYPT_ALG_HANDLE algorithm = nullptr;
    if (!checkHR(HRESULT_FROM_NT(BCryptOpenAlgorithmProvider(
            &algorithm, BCRYPT_SHA256_ALGORITHM, nullptr, 0))))
        return {};
    BCRYPT_HASH_HANDLE hash = nullptr;
    unsigned char digest[32] = {};
    bool success = checkHR(HRESULT_FROM_NT(BCryptCreateHash(
        algorithm, &hash, nullptr, 0, nullptr, 0, 0)));
    if (success) {
        success = checkHR(HRESULT_FROM_NT(BCryptHashData(hash,
            reinterpret_cast<PUCHAR>(const_cast<wchar_t *>(parsingName)),
            static_cast<ULONG>(lstrlenW(parsingName) * sizeof(wchar_t)), 0)))
            && checkHR(HRESULT_FROM_NT(BCryptFinishHash(hash, digest, sizeof(digest), 0)));
        BCryptDestroyHash(hash);
    }
    BCryptCloseAlgorithmProvider(algorithm, 0);
    if (!success)
        return {};
    const wchar_t hex[] = L"0123456789ABCDEF";
    std::wstring id = std::wstring(appID()) + L".Folder";
    for (unsigned char byte : digest) {
        id += hex[byte >> 4];
        id += hex[byte & 15];
    }
    return id;
}

std::wstring folderRelaunchIcon(PCIDLIST_ABSOLUTE pidl, HICON icon) {
    // Ask the folder's native icon handler, including desktop.ini customizations.
    // This runs on the existing COM icon thread, never on the UI thread.
    CComPtr<IShellFolder> folder;
    PCUITEMID_CHILD childID = nullptr;
    CComPtr<IExtractIconW> extractor;
    if (SUCCEEDED(SHBindToParent(pidl, IID_PPV_ARGS(&folder), &childID))
            && SUCCEEDED(folder->GetUIObjectOf(nullptr, 1, &childID,
                __uuidof(IExtractIconW), nullptr, reinterpret_cast<void **>(&extractor)))) {
        std::vector<wchar_t> file(32768);
        int index = 0;
        UINT flags = 0;
        if (extractor->GetIconLocation(GIL_FORSHORTCUT, file.data(), static_cast<UINT>(file.size()),
                &index, &flags) == S_OK) {
            if (!(flags & GIL_NOTFILENAME))
                return std::wstring(file.data()) + L"," + std::to_wstring(index);
            if (flags & GIL_DONTCACHE)
                return {}; // respect a handler that forbids caching its image
        }
    }

    // Some Shell extensions generate their icons instead of naming a resource.
    // OLE saves the already Shell-selected HICON as ICO; no manual icon encoder.
    if (!icon)
        return {};
    CComHeapPtr<wchar_t> parsingName, localAppData;
    if (!checkHR(SHGetNameFromIDList(pidl, SIGDN_DESKTOPABSOLUTEPARSING, &parsingName))
            || !checkHR(SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, nullptr, &localAppData)))
        return {};
    std::wstring id = folderTaskbarID(parsingName);
    if (id.empty())
        return {};
    std::wstring directory = std::wstring(localAppData) + L"\\FileSpacer\\FolderIcons";
    int result = SHCreateDirectoryExW(nullptr, directory.c_str(), nullptr);
    if (result != ERROR_SUCCESS && result != ERROR_ALREADY_EXISTS)
        return {};
    std::wstring file = directory + L"\\" + id + L".ico";
    std::wstring temporary = file + L"." + std::to_wstring(GetCurrentProcessId())
        + L"." + std::to_wstring(GetCurrentThreadId()) + L".tmp";
    PICTDESC description = {};
    description.cbSizeofstruct = sizeof(description);
    description.picType = PICTYPE_ICON;
    description.icon.hicon = icon;
    CComPtr<IPicture> picture;
    CComPtr<IStream> stream;
    if (!checkHR(OleCreatePictureIndirect(&description, __uuidof(IPicture), FALSE,
            reinterpret_cast<void **>(&picture)))
            || !checkHR(SHCreateStreamOnFileEx(temporary.c_str(),
                STGM_CREATE | STGM_WRITE | STGM_SHARE_EXCLUSIVE,
                FILE_ATTRIBUTE_NORMAL, TRUE, nullptr, &stream)))
        return {};
    bool saved = checkHR(picture->SaveAsFile(stream, TRUE, nullptr));
    stream.Release();
    if (saved)
        saved = !!checkLE(MoveFileExW(temporary.c_str(), file.c_str(), MOVEFILE_REPLACE_EXISTING));
    if (!saved) {
        DeleteFileW(temporary.c_str());
        if (GetFileAttributesW(file.c_str()) == INVALID_FILE_ATTRIBUTES)
            return {};
    }
    // Keep this file after closing the window: Windows' pinned shortcut needs it.
    return file + L",0";
}

void ItemWindow::updateWindowPropStore(IPropertyStore *const propStore) {
    CComHeapPtr<wchar_t> parsingName;
    std::vector<wchar_t> executable(32768);
    std::wstring id;
    const bool grouped = taskbarGrouped;
    AcquireSRWLockShared(&iconLock);
    std::wstring resource = taskbarIconResource;
    ReleaseSRWLockShared(&iconLock);
    bool relaunch = false;
    DWORD length = checkLE(GetModuleFileNameW(nullptr, executable.data(), static_cast<DWORD>(executable.size())));
    const bool executableFound = length > 0 && length < executable.size();
    if (grouped) {
        id = appID();
        relaunch = executableFound;
        resource = std::wstring(executable.data()) + L",-" + std::to_wstring(IDR_APP_ICON);
    } else if (checkHR(item->GetDisplayName(SIGDN_DESKTOPABSOLUTEPARSING, &parsingName))) {
        id = folderTaskbarID(parsingName);
        relaunch = !id.empty() && executableFound;
        // The folder icon arrives asynchronously. Use the executable's icon
        // until then so pinning policy is valid before this window is shown.
        if (relaunch && resource.empty())
            resource = std::wstring(executable.data()) + L",0";
    }

    // Windows fixes PreventPinning before this HWND's first explicit ID.
    // Grouped windows pin the application; separate windows pin their folder.
    if (!taskbarPinningSet) {
        PROPVARIANT preventPinning = {VT_BOOL};
        preventPinning.boolVal = relaunch ? VARIANT_FALSE : VARIANT_TRUE;
        taskbarPinningSet = checkHR(propStore->SetValue(
            PKEY_AppUserModel_PreventPinning, preventPinning));
        if (!taskbarPinningSet) return;
    }
    PROPVARIANT empty = {VT_EMPTY};
    if (relaunch) {
        std::wstring command = quoteCommandArgument(executable.data());
        if (!grouped)
            command += L" " + quoteCommandArgument(parsingName);
        if (settings::testMode)
            command += L" /test";
        propStoreWriteString(propStore, PKEY_AppUserModel_RelaunchCommand, command.c_str());
        // The group names the application; a separate window names its folder.
        const std::wstring applicationName = L"@" + std::wstring(executable.data())
            + L",-" + std::to_wstring(IDS_APP_NAME);
        propStoreWriteString(propStore, PKEY_AppUserModel_RelaunchDisplayNameResource,
            grouped ? applicationName.c_str() : title);
        propStoreWriteString(propStore, PKEY_AppUserModel_RelaunchIconResource, resource.c_str());
    } else {
        checkHR(propStore->SetValue(PKEY_AppUserModel_RelaunchCommand, empty));
        checkHR(propStore->SetValue(PKEY_AppUserModel_RelaunchDisplayNameResource, empty));
        checkHR(propStore->SetValue(PKEY_AppUserModel_RelaunchIconResource, empty));
        if (grouped)
            id = appID();
        else if (id.empty())
            id = std::wstring(appID()) + L".Window"
                + std::to_wstring(reinterpret_cast<UINT_PTR>(hwnd));
    }
    if (id != taskbarAppID && id != appID())
        scheduleReopenJumpList(id, stateKey);
    taskbarAppID = id;
    // Setting ID last tells the taskbar to refresh all relaunch information.
    propStoreWriteString(propStore, PKEY_AppUserModel_ID, id.c_str());
}

void ItemWindow::propStoreWriteString(IPropertyStore *const propStore,
        const PROPERTYKEY &key, const wchar_t *value) {
    PROPVARIANT propVar;
    if (checkHR(InitPropVariantFromString(value, &propVar))) {
        checkHR(propStore->SetValue(key, propVar));
        checkHR(PropVariantClear(&propVar));
    }
}

namespace {
// One error dialog per outage for the whole process, not one per window: the
// windows share the database, and a success of any of them ends the outage.
bool storageOutageReported = false;
void storageSucceeded() {
    storageOutageReported = false;
}
}

bool ItemWindow::loadFolderState() {
    if (stateLoaded && pendingMoveKey.empty()) return true;
    // Closing may wait for unavailable storage once; the later close callbacks
    // (view destruction, window destruction) must not repeat that wait.
    const bool wait = closing && !closingStoreWaited;
    if (closing) closingStoreWaited = true;
    auto store = folderStateStore(wait);
    if (!store) {
        stateStorageError();
        return false;
    }
    if (!pendingMoveKey.empty()) {
        // A rename during unavailability: move the row before reading or writing the new key.
        if (!store->move(pendingMoveKey, stateKey)) {
            stateStorageError();
            return false;
        }
        pendingMoveKey.clear();
        if (stateLoaded) {
            storageSucceeded();
            return true;
        }
    }
    if (!store->read(stateKey, &savedState)) {
        stateStorageError();
        return false;
    }
    stateLoaded = true;
    storageSucceeded();
    return true;
}

void ItemWindow::stateStorageError() {
    if (storageOutageReported) return; // Another window already said it.
    storageOutageReported = true;
    reportFolderStateError(hwnd);
}

void ItemWindow::recordFolderAccess(HRESULT result) {
    if (closing || deleted) return;
    const bool success = SUCCEEDED(result);
    if (!success && !isFolderAccessFailure(result)) return;
    // A successful access, unlike a delayed save, may recreate an age-expired state.
    if (success && stateKey.empty()) stateKey = folderStateKey(identityProperty);
    if (stateKey.empty() || !loadFolderState()) return;
    const int64_t now = static_cast<int64_t>(std::time(nullptr));
    // Activations are frequent: a success already recorded today, with no
    // failure period to end, is not written again (no transaction at all).
    if (success && !savedState.firstFailedAt && savedState.lastSuccessAt
            && now < savedState.lastSuccessAt + SUCCESS_REFRESH_SECONDS) return;
    bool expired = false;
    auto store = folderStateStore();
    if (!store || !store->recordAccess(stateKey, success, now, &expired)) {
        if (!success && !savedState.firstFailedAt) savedState.firstFailedAt = now;
        stateStorageError();
        return;
    }
    if (success) {
        savedState.lastSuccessAt = now;
        savedState.firstFailedAt = 0;
    } else if (!savedState.firstFailedAt) {
        savedState.firstFailedAt = now;
    }
    if (expired) {
        stateKey.clear();
        updateStateLock();
    }
    storageSucceeded();
}

bool ItemWindow::updateStateLock() {
    bool locked = false;
    const bool wasLocked = stateLocked;
    // Disabled locking and expired identities have no lock state to read.
    if (settings::getWindowStateLockEnabled() && !stateKey.empty()) {
        auto store = folderStateStore();
        if (!store || !store->readLocked(stateKey, &locked)) {
            stateStorageError();
            return false;
        }
    }
    stateLocked = settings::getWindowStateLockEnabled() && locked;
    if (wasLocked && !stateLocked) viewStateDirty(FolderState::All);
    if (wasLocked != stateLocked) {
        proxyIcon.setLocked(stateLocked);
        if (isWindowOperational()) onSize(clientSize(hwnd));
    }
    return true;
}

void ItemWindow::toggleStateLock(bool replaceReference) {
    CComPtr<ItemWindow> keepAlive(this);
    if (!isFolder() || !settings::getWindowStateLockEnabled() || stateKey.empty()
            || !isWindowOperational() || !loadFolderState()) return;
    if (!updateStateLock()) return;
    if (replaceReference && !stateLocked) return;
    const bool locking = replaceReference || !stateLocked;
    const FolderState previous = savedState;
    // A transition must capture the visible view, never fill failed getters from
    // an older snapshot. Require every previously supported view property.
    savedState.view = {};
    savedState.view.iconSpacing = previous.view.iconSpacing;
    // Column proportions are application metadata, not a Shell getter. Keep
    // the known reference until an attached fill supplies newer weights (or
    // capture clears them because the fill is no longer enabled).
    savedState.view.present = previous.view.present & FolderViewSettings::ColumnWeights;
    savedState.view.columnWeights = previous.view.columnWeights;
    const uint32_t requiredView = previous.view.present & ~static_cast<uint32_t>(FolderViewSettings::ColumnWeights);
    const uint32_t protectedParts = FolderState::All & ~FolderState::Icons;
    const uint32_t captured = captureViewState(FolderState::All);
    if (!isWindowOperational()) return;
    auto store = folderStateStore();
    if ((captured & protectedParts) != protectedParts
            || (savedState.view.present & requiredView) != requiredView
            || !store || !store->setLocked(stateKey, savedState, captured, locking)) {
        savedState = previous;
        viewStateDirty(FolderState::All);
        stateStorageError();
        return;
    }
    savedState.present |= captured;
    viewStateClean(captured);
    storageSucceeded();
    updateStateLock();
    onSize(clientSize(hwnd));
}

void ItemWindow::persistViewState() {
    if (stateKey.empty()) return; // No identity, or state expired after qualified access failures.
    if (!loadFolderState()) return; // Do not overwrite unreadable state.
    uint32_t captured = captureViewState(dirtyViewState);
    if (!captured || stateKey.empty()) return; // Native capture can dispatch expiration.
    // A no-op capture needs no SQLite lock-state read. Check the current lock
    // before a real write; unlocking still captures the complete current state.
    const bool wasLocked = stateLocked;
    if (!updateStateLock()) return;
    if (wasLocked && !stateLocked) captured |= captureViewState(dirtyViewState);
    if (stateKey.empty()) return;
    auto store = folderStateStore();
    if (store && store->save(stateKey, savedState, captured)) {
        savedState.present |= captured;
        viewStateClean(captured);
        storageSucceeded();
        if (stateLocked) updateStateLock(); // Quota eviction removes the lock too.
    } else {
        stateStorageError(); // Failed writes remain dirty for the next event or close.
    }
}

uint32_t ItemWindow::captureViewState(uint32_t mask) {
    RECT rect = {};
    if (!normalWindowRect(&rect)) return 0;
    const uint32_t captured = mask & (FolderState::Position | FolderState::Size | FolderState::Maximized);
    if (captured & FolderState::Position) {
        savedState.x = invScaleDPI(rect.left);
        savedState.y = invScaleDPI(rect.top);
    }
    if (captured & FolderState::Size) {
        SIZE size = rectSize(rect);
        savedState.width = invScaleDPI(size.cx);
        savedState.height = invScaleDPI(size.cy);
    }
    if (captured & FolderState::Maximized)
        savedState.maximized = lastMaximized;
    return captured;
}

void ItemWindow::viewStateDirty(uint32_t mask) {
    dirtyViewState |= mask;
}

void ItemWindow::viewStateClean(uint32_t mask) {
    dirtyViewState &= ~mask;
}

bool ItemWindow::create(RECT rect, int showCommand, const RECT *openingOrigin) {
    if (identityProperty.empty() || !checkHR(item->GetDisplayName(SIGDN_NORMALDISPLAY, &title)))
        return false;
    debugPrintf(L"Open %s\n", &*title);
    const bool restoreMaximized = loadFolderState()
        && (savedState.present & FolderState::Maximized) && savedState.maximized;
    // Keep the usual WM_CREATE initialization when no opening effect is requested.
    deferContentCreation = openingOrigin && FolderOpeningAnimation::isEnabled()
        && showCommand != SW_HIDE && showCommand != SW_SHOWMINIMIZED
        && showCommand != SW_MINIMIZE && showCommand != SW_SHOWMINNOACTIVE;
    HWND createHwnd = checkLE(CreateWindowEx(
        windowExStyle(), className(), title, windowStyle(),
        rect.left, rect.top, rectWidth(rect), rectHeight(rect),
        nullptr, nullptr, GetModuleHandle(nullptr), (WindowImpl *)this));
    if (!createHwnd)
        return false;
    // Create the normal rectangle first so Windows keeps it for SC_RESTORE,
    // including when this folder was maximized in a previous session.
    if (restoreMaximized && (showCommand == SW_SHOWNORMAL || showCommand == SW_SHOW
            || showCommand == SW_SHOWDEFAULT || showCommand == SW_RESTORE))
        showCommand = SW_SHOWMAXIMIZED;
    std::unique_ptr<FolderOpeningAnimation> animation;
    if (deferContentCreation) {
        animation.reset(new FolderOpeningAnimation);
        if (!animation->begin(createHwnd, *openingOrigin, showCommand)) animation.reset();
    }
    if (!isWindowOperational() || hwnd != createHwnd) return false;
    const bool animated = animation != nullptr;
    if (animation) openingAnimation = std::move(animation);
    if (deferContentCreation) {
        deferContentCreation = false; // Consume before content initialization can reenter.
        onCreateContent();
        if (!isWindowOperational() || hwnd != createHwnd) return false;
    }
    if (!animated) ShowWindow(createHwnd, showCommand);
    if (FolderOpeningAnimation::isEnabled()) FolderOpeningAnimation::prepare();
    return isWindowOperational();
}

void ItemWindow::close(bool remember) {
    // TODO: remove this method and use Post/Send directly
    if (!checkLE(PostMessage(hwnd, remember ? WM_CLOSE : MSG_CLOSE_AUTOMATIC, 0, 0)))
        cancelPlacementWithdrawal(hwnd);
}


void ItemWindow::setForeground() {
    SetForegroundWindow(hwnd);
}


RECT ItemWindow::windowBody() {
    RECT rect = clientRect(hwnd);
    if (useCustomFrame())
        rect.top += CAPTION_HEIGHT;
    if (toolbarRebar && (GetWindowLongPtr(toolbarRebar, GWL_STYLE) & WS_VISIBLE))
        rect.top += rectHeight(windowRect(toolbarRebar));
    return rect;
}

void ItemWindow::fakeDragMove() {
    // The documented caption press starts the system move loop with the button held.
    POINT cursor;
    GetCursorPos(&cursor);
    SendMessage(hwnd, WM_NCLBUTTONDOWN, HTCAPTION, MAKELPARAM(cursor.x, cursor.y));
}

LRESULT ItemWindow::handleMessage(UINT message, WPARAM wParam, LPARAM lParam) {
    if (message == WM_DESTROY)
        closing = true; // Publish closure before any external callback.
    const bool lifecycle = message == WM_CLOSE || message == MSG_CLOSE_AUTOMATIC || message == WM_DESTROY
        || message == WM_NCDESTROY;
    if (lifecycle) cancelFolderOpens(hwnd);
    if (lifecycle || message == WM_ENTERSIZEMOVE || message == WM_CANCELMODE
            || message == WM_SYSCOMMAND || message == WM_COMMAND || message == WM_CONTEXTMENU || message == WM_NCRBUTTONUP)
        cancelShellItemMenu(!lifecycle);
    if (lifecycle || message == WM_ENTERSIZEMOVE || ((message == WM_CANCELMODE || message == WM_SYSCOMMAND
            || message == WM_NCRBUTTONUP || message == WM_CONTEXTMENU || message == WM_COMMAND)
            && navigationMenu && !showingNavigationMenu)) cancelNavigationMenu();
    CComPtr<ItemWindow> menuKeepAlive;
    if (!lifecycle && (contextMenu2 || contextMenu3))
        menuKeepAlive = this;
    if (message == WM_EXITSIZEMOVE)
        persistViewState();
    if (settingsChangedMessage && message == settingsChangedMessage) {
        LPARAM testNamespace = 0;
        testNamespace = settings::testMode ? 1 : 0;
        if (lParam == testNamespace) {
            FolderOpeningAnimation::reloadSettings();
            if (FolderOpeningAnimation::isEnabled()) FolderOpeningAnimation::prepare();
        }
        onSettingsChanged();
        return 0;
    }
    if (closeDescendantsMessage && message == closeDescendantsMessage) {
        CComPtr<ItemWindow> keepAlive(this);
        const HWND ancestor = reinterpret_cast<HWND>(wParam);
        wchar_t name[64] = {};
        if (ancestor != hwnd && isWindowOperational() && isFolder()
                && GetClassNameW(ancestor, name, ARRAYSIZE(name))
                && lstrcmpW(name, ITEM_WINDOW_CLASS) == 0) {
            if ((GetPropW(ancestor, L"FileSpacer.PlacementTest") != nullptr) != settings::testMode) return 0;
            const auto parents = getParentWindowProperties();
            if (isWindowOperational() && std::any_of(parents.begin(), parents.end(),
                    [ancestor](const std::wstring &property) { return GetPropW(ancestor, property.c_str()) != nullptr; }))
                PostMessageW(hwnd, WM_CLOSE, 0, 0);
        }
        return 0;
    }
    if (message == WM_DRAWITEM && proxyIcon.drawTitle(
            reinterpret_cast<DRAWITEMSTRUCT *>(lParam)))
        return TRUE;
    // Extensions must not consume the host's close/destruction messages.
    if (!lifecycle && isWindowOperational()) {
        CComPtr<IContextMenu3> menu3 = contextMenu3;
        CComPtr<IContextMenu2> menu2 = contextMenu2;
        if (menu3 && isWindowOperational()) {
            LRESULT result = 0;
            if (SUCCEEDED(menu3->HandleMenuMsg2(message, wParam, lParam, &result)))
                return result;
        } else if (menu2 && isWindowOperational()) {
            if (SUCCEEDED(menu2->HandleMenuMsg(message, wParam, lParam)))
                return 0;
        }
    }
    if (menuKeepAlive && !isWindowOperational())
        return 0;

    switch (message) {
        case WM_NCCREATE:
            // Publish identity before Shell/COM initialization can dispatch another open,
            // and the /test marker before it: a lookup by identity reads both.
            initializeWindowPlacement(hwnd);
            if (!SetPropW(hwnd, identityProperty.c_str(), reinterpret_cast<HANDLE>(1))) {
                destroyWindowPlacement(hwnd);
                return FALSE;
            }
            AddRef(); // keep the object alive from the first native window message
            lockProcess();
            windowLifetime = true;
            break;
        case WM_CREATE:
            onCreate();
            if (isWindowOperational() && !deferContentCreation) onCreateContent();
            if (!isWindowOperational()) return -1;
            // ensure WM_NCCALCSIZE gets called; necessary for custom frame
            SetWindowPos(hwnd, nullptr, 0, 0, 0, 0,
                SWP_FRAMECHANGED | SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
            frameApplied = true;
            return 0;
        case MSG_CLOSE_AUTOMATIC:
        case WM_CLOSE: {
            CComPtr<ItemWindow> keepAlive(this);
            if (closing)
                return 0;
            closing = true;
            GUITHREADINFO info = {sizeof(info)};
            const DWORD menuFlags = static_cast<DWORD>(GUI_INMENUMODE)
                | static_cast<DWORD>(GUI_POPUPMENUMODE) | static_cast<DWORD>(GUI_SYSTEMMENUMODE);
            if (GetGUIThreadInfo(GetCurrentThreadId(), &info) && (info.flags & menuFlags)
                    && info.hwndMenuOwner && GetAncestor(info.hwndMenuOwner, GA_ROOT) == hwnd)
                checkLE(EndMenu());
            if (!onCloseRequest()) {
                closing = false;
                cancelPlacementWithdrawal(hwnd);
                return 0; // don't close
            }
            // Withdraw the identity now: another process opening this folder
            // must create its own window rather than activate a closing one.
            RemovePropW(hwnd, identityProperty.c_str());
            if (hwnd && isFolder()) persistViewState(); // Merge while the native view is still available.
            if (message == WM_CLOSE && hwnd && isFolder()) {
                const HWND closingHwnd = hwnd;
                CComPtr<IShellItem> currentItem = item;
                ClosedWindow snapshot;
                snapshot.key = stateKey;
                if (getClosedWindowInfo(currentItem, title, &snapshot) && hwnd == closingHwnd) {
                    snapshot.viewState = captureReopenViewState();
                    if (hwnd == closingHwnd) closingWindow = std::move(snapshot);
                }
            }
            if (!hwnd) return 0;
            message = WM_CLOSE; // Automatic closures use the same native destruction path.
            break; // pass to DefWindowProc
        }
        case WM_DESTROY:
            openingAnimation.reset();
            removeWindowPlacement(hwnd);
            onDestroy();
            return 0;
        case WM_NCDESTROY:
            destroyWindowPlacement(hwnd);
            proxyIcon.destroy();
            // don't need icon lock since icon thread is stopped
            if (iconLarge) {
                checkLE(DestroyIcon(iconLarge));
                FILESPACER_MEMLEAK_FREE;
            }
            if (iconSmall) {
                checkLE(DestroyIcon(iconSmall));
                FILESPACER_MEMLEAK_FREE;
            }
            for (HICON retired : retiredIcons) {
                checkLE(DestroyIcon(retired));
                FILESPACER_MEMLEAK_FREE;
            }
            retiredIcons.clear();
            hwnd = nullptr;
            if (windowLifetime) {
                windowLifetime = false;
                unlockProcess();
                Release(); // allow window to be deleted
            }
            return 0;
        case WM_ACTIVATE: {
            CComPtr<ItemWindow> keepAlive(this);
            const auto menu = shellItemMenu;
            const HWND other = reinterpret_cast<HWND>(lParam);
            if (menu && menu->phase >= ShellItemMenu::Showing) shellMenuSourceInactive = LOWORD(wParam) == WA_INACTIVE;
            const bool ownMenu = menu && ((LOWORD(wParam) != WA_INACTIVE && !other
                    && menu->phase >= ShellItemMenu::Showing && activeWindow == this && GetForegroundWindow() == hwnd)
                || menu->ownsWindow(other)
                || (LOWORD(wParam) == WA_INACTIVE && !other && (menu->ownsWindow(GetForegroundWindow())
                    || (menu->phase == ShellItemMenu::Showing && GetForegroundWindow() == hwnd))));
            if (LOWORD(wParam) == WA_INACTIVE && !ownMenu) {
                cancelNavigationMenu(); cancelShellItemMenu();
            }
            if (useCustomFrame() && compositionEnabled) {
                // Microsoft custom-frame sample extends on activation, not creation.
                const MARGINS margins = {0, 0, CAPTION_HEIGHT, 0};
                checkHR(DwmExtendFrameIntoClientArea(hwnd, &margins));
            }
            if (ownMenu) {
                // A menu is part of this window logically. Avoid saving the view,
                // absorbing a new activation click or focusing the view in place
                // of the control which owned focus before this popup.
                if (LOWORD(wParam) != WA_INACTIVE && menu->phase < ShellItemMenu::Complete) {
                    // Retain the focus snapshot through the following native
                    // WM_SETFOCUS/SC_MOVE; cancellation prevents any late action.
                    menu->restoreKeyboardLayout();
                    if (!isWindowOperational() || shellItemMenu != menu) return 0;
                    menu->cancel();
                    if (!menu->quickAccess) proxyIcon.setPressedState(false);
                }
            } else onActivate(LOWORD(wParam), other);
            if (menu && shellItemMenu == menu && menu->phase == ShellItemMenu::Complete && LOWORD(wParam) != WA_INACTIVE)
                PostMessageW(hwnd, ShellItemMenu::message(), menu->token, 0);
            return 0;
        }
        case WM_SETFOCUS: {
            const auto menu = shellItemMenu;
            if (menu && menu->phase >= ShellItemMenu::Showing && GetForegroundWindow() == hwnd
                    && menu->originalFocus && IsChild(hwnd, menu->originalFocus)
                    && IsWindowVisible(menu->originalFocus) && IsWindowEnabled(menu->originalFocus)) {
                CComPtr<ItemWindow> keepAlive(this);
                SetFocus(menu->originalFocus);
                return 0;
            }
            break;
        }
        case WM_NCACTIVATE: {
            if (!wParam && shellItemMenu && (shellItemMenu->ownsWindow(GetForegroundWindow())
                    || (shellItemMenu->phase == ShellItemMenu::Showing && GetForegroundWindow() == hwnd))) wParam = TRUE;
            proxyIcon.setActive(!!wParam);
            LRESULT res = DefWindowProc(hwnd, message, wParam, lParam);
            if (!compositionEnabled)
                proxyIcon.redrawToolbar();
            return res;
        }
        case WM_NCPAINT: {
            LRESULT res = DefWindowProc(hwnd, message, wParam, lParam);
            if (!compositionEnabled)
                proxyIcon.redrawToolbar();
            return res;
        }
        case WM_NCCALCSIZE:
            if (wParam == TRUE && useCustomFrame()) {
                NCCALCSIZE_PARAMS *params = reinterpret_cast<NCCALCSIZE_PARAMS*>(lParam);
                const RECT proposed = params->rgrc[0];
                // Let Windows calculate the resize borders at the current DPI.
                DefWindowProc(hwnd, message, wParam, lParam);
                const LONG border = params->rgrc[0].left - proposed.left;
                // Keep the extended DWM caption in window-relative coordinates,
                // including the off-screen resize border of a maximized window.
                params->rgrc[0].top = proposed.top + (compositionEnabled ? 0 : border);
                return 0;
            }
            break;
        case WM_NCHITTEST: {
            LRESULT defHitTest = DefWindowProc(hwnd, message, wParam, lParam);
            if (defHitTest != HTCLIENT && defHitTest != HTSYSMENU)
                return defHitTest;
            return hitTestNCA(pointFromLParam(lParam));
        }
        case WM_PAINT: {
            PAINTSTRUCT paint;
            BeginPaint(hwnd, &paint);
            onPaint(paint);
            EndPaint(hwnd, &paint);
            return 0;
        }
        case WM_SYSCOLORCHANGE:
        case WM_SETTINGCHANGE:
            if (message == WM_SETTINGCHANGE) {
                // The preference has its own notification; only the system policy can have changed.
                FolderOpeningAnimation::reloadSystemPolicy();
                if (FolderOpeningAnimation::isEnabled()) FolderOpeningAnimation::prepare();
            }
            invalidateNavigationIconColors();
            if (parentToolbar) {
                if (message == WM_SYSCOLORCHANGE)
                    SendMessage(parentToolbar, message, wParam, lParam);
                InvalidateRect(parentToolbar, nullptr, FALSE);
            }
            if (cmdToolbar) {
                if (message == WM_SYSCOLORCHANGE)
                    SendMessage(cmdToolbar, message, wParam, lParam);
                InvalidateRect(cmdToolbar, nullptr, FALSE);
            }
            break;
        case WM_THEMECHANGED:
            invalidateNavigationIconColors();
            // TODO: duplicate code, must be kept in sync with onCreate()
            // reset fonts
            proxyIcon.onThemeChanged();
            pathBar.setFont(statusFont);
            if (cmdToolbar && symbolFont)
                PostMessage(cmdToolbar, WM_SETFONT, (WPARAM)symbolFont, TRUE);
            if (quickAccessToolbar && symbolFont)
                PostMessage(quickAccessToolbar, WM_SETFONT, (WPARAM)symbolFont, TRUE);
            if (parentToolbar && symbolFont)
                PostMessage(parentToolbar, WM_SETFONT, (WPARAM)symbolFont, TRUE);
            // reset toolbar button sizes
            if (cmdToolbar) {
                SendMessage(cmdToolbar, TB_SETBUTTONSIZE, 0,
                    MAKELPARAM(TOOLBAR_HEIGHT, TOOLBAR_HEIGHT));
                setRefreshButtonWidth(cmdToolbar);
                SIZE ideal = {};
                if (SendMessage(cmdToolbar, TB_GETIDEALSIZE, FALSE, (LPARAM)&ideal))
                    SetWindowPos(cmdToolbar, nullptr, 0, 0, ideal.cx, TOOLBAR_HEIGHT,
                        SWP_NOZORDER | SWP_NOMOVE | SWP_NOACTIVATE);
                InvalidateRect(cmdToolbar, nullptr, FALSE);
            }
            if (quickAccessToolbar)
                PostMessage(quickAccessToolbar, TB_SETBUTTONSIZE, 0,
                    MAKELPARAM(TOOLBAR_HEIGHT, TOOLBAR_HEIGHT));
            if (parentToolbar) {
                SIZE size = rectSize(windowRect(parentToolbar));
                PostMessage(parentToolbar, TB_SETBUTTONSIZE, 0, MAKELPARAM(size.cx, size.cy));
            }
            if (toolbarRebar)
                layoutToolbarRow(clientSize(hwnd).cx);
            break;
        case WM_CTLCOLORSTATIC: { // status text background color
            HDC hdc = (HDC)wParam;
            int colorI = IsWindows10OrGreater() ? COLOR_WINDOW : COLOR_3DFACE;
            SetBkColor(hdc, GetSysColor(colorI));
            return colorI + 1;
        }
        case WM_WINDOWPOSCHANGED: {
            WINDOWPOS *winPos = (WINDOWPOS *)lParam;
            const auto checkFlags = SWP_NOMOVE | SWP_NOSIZE | SWP_FRAMECHANGED;
            if ((winPos->flags & checkFlags) != checkFlags)
                recordGeometry();
            break; // pass to DefWindowProc
        }
        case WM_SIZE: {
            if (wParam == SIZE_MINIMIZED)
                return 0; // Keep the folder view's layout while temporarily minimized.
            CComPtr<ItemWindow> keepAlive(this);
            onSize(sizeFromLParam(lParam));
            return 0;
        }
        case WM_CONTEXTMENU: {
            POINT pos = pointFromLParam(lParam);
            if (pos.x == -1 && pos.y == -1) {
                RECT body = windowBody();
                trackContextMenu(clientToScreen(hwnd, {body.left, body.top}));
                return 0;
            }
            break;
        }
        case WM_NCRBUTTONUP: { // WM_CONTEXTMENU doesn't seem to work in the caption
            POINT cursor = pointFromLParam(lParam);
            POINT clientCursor = screenToClient(hwnd, cursor);
            if (wParam == HTCAPTION) {
                if (PtInRect(tempPtr(windowBody()), clientCursor)) {
                    trackContextMenu(cursor);
                } else {
                    PostMessage(hwnd, WM_SYSCOMMAND, SC_KEYMENU, ' '); // show system menu
                }
                return 0;
            }
            break; // pass to DefWindowProc
        }
        case WM_NOTIFY:
            return onNotify((NMHDR *)lParam);
        case WM_COMMAND:
            if (lParam) {
                if (HIWORD(wParam) == 0 && LOWORD(wParam) != 0) { // special case for buttons, etc
                    if (onCommand(LOWORD(wParam)))
                        return 0;
                }
                if (onControlCommand((HWND)lParam, HIWORD(wParam)))
                    return 0;
            } else {
                if (onCommand(LOWORD(wParam)))
                    return 0;
            }
            break;
        case MSG_EXPIRE_FOLDER_STATE:
            stateKey.clear();
            updateStateLock();
            return 0;
        case MSG_SHELL_NOTIFY: {
            CComPtr<ItemWindow> keepAlive(this);
            LONG event;
            ITEMIDLIST **idls;
            HANDLE lock = SHChangeNotification_Lock((HANDLE)wParam, (DWORD)lParam, &idls, &event);
            if (lock) {
                CComHeapPtr<ITEMIDLIST> oldID, newID;
				if (idls[0])
					oldID.Attach(reinterpret_cast<ITEMIDLIST *>(ILCloneFull(idls[0])));
				if (idls[1])
					newID.Attach(reinterpret_cast<ITEMIDLIST *>(ILCloneFull(idls[1])));
                SHChangeNotification_Unlock(lock);
                handleShellChange(event, oldID, newID, false);
            }
            return 0;
        }
        case MSG_UPDATE_ICONS: {
            // Copy under the lock; WM_SETICON may repaint and dispatch outside it.
            // The icon thread never destroys an icon: the ones it replaced are
            // destroyed here, once the window and the proxy reference the current ones.
            AcquireSRWLockExclusive(&iconLock);
            const HICON bigIcon = iconLarge, smallIcon = iconSmall;
            std::vector<HICON> retired;
            retired.swap(retiredIcons);
            ReleaseSRWLockExclusive(&iconLock);
            SendMessage(hwnd, WM_SETICON, ICON_BIG, (LPARAM)bigIcon);
            SendMessage(hwnd, WM_SETICON, ICON_SMALL, (LPARAM)smallIcon);
            proxyIcon.setIcon(smallIcon);
            updateTaskbar();
            for (HICON icon : retired) {
                checkLE(DestroyIcon(icon));
                FILESPACER_MEMLEAK_FREE;
            }

            autoSizeProxy(clientSize(hwnd).cx);
            return 0;
        }
        case MSG_FLASH_WINDOW: {
            FLASHWINFO flash = {sizeof(flash), hwnd, FLASHW_ALL, 3, 100};
            FlashWindowEx(&flash);
            return 0;
        }
    }

    if (message == ShellItemMenu::message()) {
        CComPtr<ItemWindow> keepAlive(this);
        const auto request = shellItemMenu;
        if (!request || request->token != wParam || !isWindowOperational()) return 0;
        const auto phase = request->phase.load(std::memory_order_acquire);
        if (phase == ShellItemMenu::Ready) {
            if (request->current() && GetForegroundWindow() == hwnd) request->show();
            else cancelShellItemMenu();
        } else if (phase == ShellItemMenu::Complete) {
            // Foreground may temporarily be null between independent input
            // queues. Keep the focus snapshot until the native transition ends.
            const HWND foreground = GetForegroundWindow();
            if (!foreground) {
                if (!shellMenuForegroundHook) shellMenuForegroundHook.reset(SetWinEventHook(
                    EVENT_SYSTEM_FOREGROUND, EVENT_SYSTEM_FOREGROUND, nullptr, shellMenuForegroundChanged,
                    0, 0, WINEVENT_OUTOFCONTEXT));
                if (!shellMenuForegroundHook) {
                    checkHR(E_FAIL);
                    cancelShellItemMenu();
                } else if (GetForegroundWindow()) {
                    PostMessageW(hwnd, ShellItemMenu::message(), request->token, 0);
                }
                return 0;
            }
            // A foreground event can precede this thread's WM_ACTIVATE. Its
            // handler reposts completion after restoring the native focus path.
            if (foreground == hwnd && shellMenuSourceInactive) return 0;
            shellMenuForegroundHook.reset();
            shellMenuSourceInactive = false;
            const bool cancelled = request->cancelled.load();
            request->restoreKeyboardLayout();
            if (!isWindowOperational() || shellItemMenu != request) return 0;
            shellItemMenu.reset();
            request->cancel(); // Acknowledge before calling UI code that may reenter.
            if (!request->quickAccess) proxyIcon.setPressedState(false);
            if (!isWindowOperational()) return 0;
            if (GetForegroundWindow() != hwnd) {
                SendMessageW(hwnd, WM_NCACTIVATE, FALSE, -1);
                if (isWindowOperational()) onActivate(WA_INACTIVE, GetForegroundWindow());
            } else {
                const HWND focus = GetFocus();
                if ((!focus || focus == hwnd) && request->originalFocus && IsChild(hwnd, request->originalFocus)
                        && IsWindowVisible(request->originalFocus) && IsWindowEnabled(request->originalFocus))
                    SetFocus(request->originalFocus);
            }
            pathBar.finishMenu();
            if (!cancelled && isWindowOperational()) onShellItemMenuClosed(*request);
        }
        return 0;
    }
    if (navigationMenuReadyMessage && message == navigationMenuReadyMessage) {
        CComPtr<ItemWindow> keepAlive(this);
        const auto request = navigationMenu;
        if (request && request->token == wParam && request->ready.load(std::memory_order_acquire)
                && isWindowOperational() && !showingNavigationMenu) {
            if (GetForegroundWindow() == hwnd) {
                showingNavigationMenu = true;
                if (request->quickAccess) onDropdown(IDM_QUICK_ACCESS, request->point);
                else openParentMenu();
                showingNavigationMenu = false;
            }
            if (navigationMenu == request) cancelNavigationMenu();
        }
        return 0;
    }
    if (itemValidatedMessage && message == itemValidatedMessage) {
        // Another token is stale: a check this window no longer waits for, or
        // one asked by a destroyed window whose HWND this window reused.
        if (!validationPending || static_cast<UINT>(lParam) != validationToken) return 0;
        validationPending = false;
        const std::shared_ptr<ItemValidation> result = std::move(pendingValidation);
        if (!isWindowOperational()) return 0;
        CComPtr<ItemWindow> keepAlive(this);
        // The worker's result stands: no second check, no search on this thread.
        if (wParam == ERROR_SUCCESS) {
            recordFolderAccess(S_OK);
            if (result && result->refresh && isWindowOperational()) refresh();
            return 0;
        }
        if (result && !result->expectedProperty.empty()) {
            const auto detail = driveErrorMessage(result->path, HRESULT_FROM_WIN32(static_cast<DWORD>(wParam)));
            // Dismissing the dialog reactivates the window. Keep this check
            // pending until then, and discard it if the item changed.
            validationPending = true;
            MessageBoxW(hwnd, detail.c_str(), getString(IDS_ERROR_CAPTION), MB_OK | MB_ICONERROR);
            if (!isWindowOperational() || validationToken != result->token) return 0;
            validationPending = false;
        }
        CComHeapPtr<ITEMIDLIST> target;
        if (result) target.Attach(static_cast<ITEMIDLIST *>(InterlockedExchangePointer(&result->target, nullptr)));
        itemUnreachable(HRESULT_FROM_WIN32(static_cast<DWORD>(wParam)), target);
        return 0;
    }

    return DefWindowProc(hwnd, message, wParam, lParam);
}

bool ItemWindow::handleTopLevelMessage(MSG *msg) {
    // The message loop owns a local reference throughout pretranslation.
    if (!isWindowOperational())
        return false;
    if (msg->message == WM_KEYDOWN && msg->wParam == VK_ESCAPE && (navigationMenu || shellItemMenu)) {
        cancelNavigationMenu(); cancelShellItemMenu();
        return true;
    }
    if (pathBar.handleTopLevelMessage(msg))
        return true;
    if (msg->message == WM_KEYDOWN && msg->wParam == VK_ESCAPE && cancelFolderOpens(hwnd))
        return true;
    if (!isWindowOperational() || pathBar.hasFocus())
        return false; // Leave native edit shortcuts to the edit control.
    return !!TranslateAccelerator(hwnd, accelTable, msg);
}

void ItemWindow::onCreate() {
    iconThread.Attach(new IconThread(item, this));
    iconThread->start();

    // A network root cannot move within its drive. SetIDList can wait for the server.
    CComHeapPtr<ITEMIDLIST> idList;
    if (networkRoot.empty() && checkHR(SHGetIDListFromObject(item, &idList))) {
        if (checkHR(link.CoCreateInstance(__uuidof(ShellLink)))) {
            checkHR(link->SetIDList(idList));
        }
    }
    registerShellNotify();

    updateTaskbar();

    SHAddToRecentDocs(SHARD_APPIDINFO, tempPtr(SHARDAPPIDINFO{item, appUserModelID()}));

    HMODULE instance = GetWindowInstance(hwnd);
    if (useCustomFrame()) {
        proxyIcon.create(hwnd, title,
            captionTopMargin(), CAPTION_HEIGHT - captionTopMargin());
    }

    // Keep controls available so display settings can change while the window is open.
    if (useCustomFrame()) {
        int toolbarBandHeight = TOOLBAR_HEIGHT
            + 2 * (toolbarEdgeHeight() + TOOLBAR_VERTICAL_PADDING);

        toolbarRebar = checkLE(CreateWindowEx(
            WS_EX_CONTROLPARENT, REBARCLASSNAME, nullptr,
            WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN | WS_CLIPSIBLINGS
                | CCS_NODIVIDER | CCS_NOPARENTALIGN | CCS_NORESIZE
                | RBS_VARHEIGHT,
            0, useCustomFrame() ? CAPTION_HEIGHT : 0,
            clientSize(hwnd).cx, toolbarBandHeight,
            hwnd, nullptr, instance, nullptr));

        REBARINFO rebarInfo = {sizeof(rebarInfo)};
        SendMessage(toolbarRebar, RB_SETBARINFO, 0, (LPARAM)&rebarInfo);

        toolbarHost = checkLE(CreateWindow(
            TOOLBAR_HOST_CLASS, nullptr,
            WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN | WS_CLIPSIBLINGS,
            0, 0, clientSize(hwnd).cx, TOOLBAR_HEIGHT,
            toolbarRebar, nullptr, instance, hwnd));

        // A separate native owner identifies the toolbar application popup.
        // Its direct parent exposes "FileSpacer Toolbar Host" to NSS rules.
        toolbarMenuOwner = checkLE(CreateWindowEx(0, L"STATIC", nullptr, WS_CHILD,
            0, 0, 0, 0, toolbarHost, nullptr, instance, nullptr));
        // Keep the toolbar theme scope, with a stable title for View-only rules.
        HWND viewMenuHost = checkLE(CreateWindowExW(0, TOOLBAR_HOST_CLASS,
            L"FileSpacer View Menu", WS_CHILD, 0, 0, 0, 0,
            toolbarHost, nullptr, instance, hwnd));
        if (viewMenuHost)
            viewMenuOwner = checkLE(CreateWindowExW(0, L"STATIC", nullptr, WS_CHILD,
                0, 0, 0, 0, viewMenuHost, nullptr, instance, nullptr));
        for (HWND *owner : {&toolbarMenuOwner, &viewMenuOwner}) {
            if (*owner && !checkLE(SetWindowSubclass(*owner,
                    toolbarMenuOwnerProc, 0, reinterpret_cast<DWORD_PTR>(hwnd)))) {
                DestroyWindow(*owner);
                *owner = nullptr;
            }
        }
        if (viewMenuHost && !viewMenuOwner) DestroyWindow(viewMenuHost);

        REBARBANDINFO band = {sizeof(band)};
        band.fMask = RBBIM_STYLE | RBBIM_CHILD | RBBIM_CHILDSIZE | RBBIM_SIZE;
        band.fStyle = RBBS_NOGRIPPER;
        band.hwndChild = toolbarHost;
        band.cxMinChild = 0;
        band.cyMinChild = toolbarBandHeight;
        band.cyChild = toolbarBandHeight;
        band.cyMaxChild = toolbarBandHeight;
        band.cx = clientSize(hwnd).cx;
        SendMessage(toolbarRebar, RB_INSERTBAND, (WPARAM)-1, (LPARAM)&band);

        cmdToolbar = checkLE(CreateWindowEx(
            0, TOOLBARCLASSNAME, nullptr,
            TBSTYLE_FLAT | TBSTYLE_TOOLTIPS | CCS_NOPARENTALIGN | CCS_NORESIZE | CCS_NODIVIDER
                | WS_VISIBLE | WS_CHILD | WS_CLIPCHILDREN,
            0, 0, 0, TOOLBAR_HEIGHT,
            toolbarHost, nullptr, instance, nullptr));
        SendMessage(cmdToolbar, TB_BUTTONSTRUCTSIZE, (WPARAM)sizeof(TBBUTTON), 0);
        // Use the standard layout and native centering for text-only symbol buttons.
        SendMessage(cmdToolbar, TB_SETDRAWTEXTFLAGS,
            DT_CENTER | DT_RIGHT | DT_VCENTER | DT_BOTTOM | DT_SINGLELINE,
            DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        SendMessage(cmdToolbar, TB_SETBUTTONWIDTH, 0, MAKELPARAM(TOOLBAR_HEIGHT, TOOLBAR_HEIGHT));
        SendMessage(cmdToolbar, TB_SETBITMAPSIZE, 0, 0);
        if (symbolFont)
            SendMessage(cmdToolbar, WM_SETFONT, (WPARAM)symbolFont, FALSE);
        addToolbarButtons(cmdToolbar);
        SendMessage(cmdToolbar, TB_SETBUTTONSIZE, 0, MAKELPARAM(TOOLBAR_HEIGHT, TOOLBAR_HEIGHT));
        setRefreshButtonWidth(cmdToolbar);
        SIZE ideal;
        SendMessage(cmdToolbar, TB_GETIDEALSIZE, FALSE, (LPARAM)&ideal);
        SetWindowPos(cmdToolbar, nullptr, 0, 0, ideal.cx, TOOLBAR_HEIGHT,
            SWP_NOZORDER | SWP_NOMOVE | SWP_NOACTIVATE);
    }

    if (useCustomFrame() && (centeredProxy() || cmdToolbar)) {
        CComPtr<IShellItem> parentItem;
        bool canOpenParent = SUCCEEDED(item->GetParent(&parentItem));
        // Folder navigation belongs beside the address bar, even with a centered title.
        bool parentInCaption = centeredProxy() && !isFolder();
        int top = parentInCaption ? captionTopMargin() : 0;
        int width = parentInCaption ? PARENT_BUTTON_WIDTH : TOOLBAR_HEIGHT;
        int height = parentInCaption ? (CAPTION_HEIGHT - captionTopMargin()) : TOOLBAR_HEIGHT;
        HWND parentHwnd = parentInCaption ? hwnd : toolbarHost;
        if (isFolder()) {
            // Keep the Shell image list separate from the parent's text-only glyph.
            quickAccessToolbar = checkLE(CreateWindowEx(0, TOOLBARCLASSNAME, nullptr,
                TBSTYLE_FLAT | TBSTYLE_LIST | TBSTYLE_TOOLTIPS | CCS_NOPARENTALIGN
                    | CCS_NORESIZE | CCS_NODIVIDER | WS_VISIBLE | WS_CHILD,
                0, 0, width, height, parentHwnd, nullptr, instance, nullptr));
            SendMessage(quickAccessToolbar, TB_BUTTONSTRUCTSIZE, (WPARAM)sizeof(TBBUTTON), 0);
            SendMessage(quickAccessToolbar, TB_SETEXTENDEDSTYLE, 0, TBSTYLE_EX_MIXEDBUTTONS);
            SendMessage(quickAccessToolbar, TB_SETBUTTONWIDTH, 0, MAKELPARAM(width, width));
            SendMessage(quickAccessToolbar, TB_SETBITMAPSIZE, 0, 0);
            if (symbolFont)
                SendMessage(quickAccessToolbar, WM_SETFONT, (WPARAM)symbolFont, FALSE);
            TBBUTTON quickAccess = makeToolbarButton(ICON_QUICK_ACCESS,
                IDM_QUICK_ACCESS, BTNS_DROPDOWN | BTNS_SHOWTEXT);
            SendMessage(quickAccessToolbar, TB_ADDBUTTONS, 1, (LPARAM)&quickAccess);
            SendMessage(quickAccessToolbar, TB_SETBUTTONSIZE, 0, MAKELPARAM(width, height));
        }
        parentToolbar = CreateWindowEx(0, TOOLBARCLASSNAME, nullptr,
            TBSTYLE_FLAT | TBSTYLE_TOOLTIPS | CCS_NOPARENTALIGN | CCS_NORESIZE | CCS_NODIVIDER
                | WS_VISIBLE | WS_CHILD,
            quickAccessToolbar ? width : 0, top, width, height, parentHwnd,
                nullptr, instance, nullptr);
        SendMessage(parentToolbar, TB_BUTTONSTRUCTSIZE, (WPARAM)sizeof(TBBUTTON), 0);
        SendMessage(parentToolbar, TB_SETBUTTONWIDTH, 0, MAKELPARAM(width, width));
        SendMessage(parentToolbar, TB_SETBITMAPSIZE, 0, 0);
        if (symbolFont)
            SendMessage(parentToolbar, WM_SETFONT, (WPARAM)symbolFont, FALSE);
        TBBUTTON parentButton = {I_IMAGENONE, IDM_PREV_WINDOW,
            (BYTE)(canOpenParent ? TBSTATE_ENABLED : 0),
            BTNS_SHOWTEXT, {}, 0, (INT_PTR)(navigationGraphicsToken ? L"" : ICON_UP_DIR)};
        SendMessage(parentToolbar, TB_ADDBUTTONS, 1, (LPARAM)&parentButton);
        SendMessage(parentToolbar, TB_SETBUTTONSIZE, 0, MAKELPARAM(width, height));
    }

    if (toolbarHost && isFolder())
        pathBar.create(toolbarHost, hwnd, item, statusFont, symbolFont);

    // The derived window's controls have not been created yet.
    ItemWindow::onSettingsChanged();

    if (!getShellViewDispatch())
        onViewReady();
}

TBBUTTON ItemWindow::makeToolbarButton(const wchar_t *text, WORD command, BYTE style, BYTE state) {
    if (command == IDM_REFRESH && navigationGraphicsToken)
        text = L""; // The glyph is painted after the native button background.
    return {I_IMAGENONE, command, state, style, {}, 0, (INT_PTR)text};
}

void ItemWindow::addToolbarButtons(HWND tb) {
    TBBUTTON buttons[] = {
        makeToolbarButton(MDL2_MORE, IDM_CONTEXT_MENU, BTNS_DROPDOWN),
    };
    SendMessage(tb, TB_ADDBUTTONS, _countof(buttons), (LPARAM)buttons);
}

int ItemWindow::getToolbarTooltip(WORD command) {
    switch (command) {
        case IDM_PROXY_BUTTON:
            return stateLocked ? IDS_WINDOW_STATE_LOCKED : 0;
        case IDM_PREV_WINDOW:
            return IDS_OPEN_PARENT_COMMAND;
        case IDM_CONTEXT_MENU:
            return IDS_MENU_COMMAND;
    }
    return 0;
}

HWND ItemWindow::getToolbarMenuOwner() const {
    return toolbarMenuOwner;
}

void ItemWindow::trackContextMenu(POINT pos) {
    CComPtr<ItemWindow> keepAlive(this);
    if (!isWindowOperational())
        return;
    auto destroyMenu = [](HMENU handle) { checkLE(DestroyMenu(handle)); };
    std::unique_ptr<std::remove_pointer_t<HMENU>, decltype(destroyMenu)>
        menu(CreatePopupMenu(), destroyMenu);
    if (menu)
        trackContextMenu(pos, menu.get(), getToolbarMenuOwner());
}

int ItemWindow::trackContextMenu(POINT pos, HMENU menu, HWND menuOwner) {
    // Both callers own this object and the supplied menu until we return.
    if (!isWindowOperational())
        return 0;
    auto destroyMenu = [](HMENU handle) { checkLE(DestroyMenu(handle)); };
    std::unique_ptr<std::remove_pointer_t<HMENU>, decltype(destroyMenu)> common(
        LoadMenu(GetModuleHandle(nullptr), MAKEINTRESOURCE(IDR_ITEM_MENU)), destroyMenu);

    Shell_MergeMenus(
        menu,
        common.get(),
        (UINT)-1,
        0,
        0xFFFF,
        MM_ADDSEPARATOR);
    if (!isWindowOperational())
        return 0;
    // The caller still owns the menu when this local bitmap is released.
    auto releaseSettingsIcon = [menu](HBITMAP bitmap) {
        MENUITEMINFO image = {sizeof(image)};
        image.fMask = MIIM_BITMAP;
        checkLE(SetMenuItemInfo(menu, IDM_SETTINGS, FALSE, &image));
        checkLE(DeleteObject(bitmap));
    };
    std::unique_ptr<std::remove_pointer_t<HBITMAP>, decltype(releaseSettingsIcon)> settingsIcon(
        applicationMenuBitmap(GetSystemMetrics(SM_CXSMICON)), releaseSettingsIcon);
    if (settingsIcon) {
        MENUITEMINFO image = {sizeof(image)};
        image.fMask = MIIM_BITMAP;
        image.hbmpItem = settingsIcon.get();
        checkLE(SetMenuItemInfo(menu, IDM_SETTINGS, FALSE, &image));
    }
    HWND ownerHwnd = menuOwner ? menuOwner : hwnd;
    int cmd = TrackPopupMenuEx(
        menu,
        TPM_RIGHTBUTTON | TPM_RETURNCMD,
        pos.x,
        pos.y,
        ownerHwnd,
        nullptr);
    if (isWindowOperational())
        onCommand((WORD)cmd);
    common.reset();
    return isWindowOperational() ? cmd : 0;
}

bool ItemWindow::onCloseRequest() {
    return true;
}

void ItemWindow::onDestroy() {
    debugPrintf(L"Close %s\n", &*title);
    persistViewState();

    if (activeWindow == this)
        activeWindow = nullptr;

    pathBar.destroy();
    unregisterShellNotify();
    unregisterShellWindow();
    RemovePropW(hwnd, identityProperty.c_str());
    if (!closingWindow.key.empty()) {
        auto store = folderStateStore();
        if (!store || !store->rememberClosedWindow(closingWindow))
            stateStorageError();
        closingWindow = {};
    }
    refreshReopenJumpLists();

    // Release the per-window Shell properties before destroying their HWND.
    CComPtr<IPropertyStore> propStore;
    if (checkHR(SHGetPropertyStoreForWindow(hwnd, IID_PPV_ARGS(&propStore)))) {
        PROPVARIANT empty = {VT_EMPTY};
        checkHR(propStore->SetValue(PKEY_AppUserModel_ID, empty));
        checkHR(propStore->SetValue(PKEY_AppUserModel_PreventPinning, empty));
        checkHR(propStore->SetValue(PKEY_AppUserModel_RelaunchCommand, empty));
        checkHR(propStore->SetValue(PKEY_AppUserModel_RelaunchDisplayNameResource, empty));
        checkHR(propStore->SetValue(PKEY_AppUserModel_RelaunchIconResource, empty));
    }

    if (iconThread)
        iconThread->stop();
}

bool ItemWindow::onCommand(WORD command) {
    switch (command) {
        case IDM_PREV_WINDOW:
            openParent(settings::getKeepSourceWindowOpen()
                == (GetKeyState(VK_CONTROL) < 0));
            return true;
        case IDM_CLOSE_WINDOW:
            close();
            return true;
        case IDM_REOPEN_WINDOW:
            reopenLastWindow(hwnd);
            return true;
        case IDM_REFRESH:
            if (!networkRoot.empty()) validateItem(true);
            else if (resolveItem())
                refresh();
            return true;
        case IDM_PROXY_MENU: {
            CComPtr<ItemWindow> keepAlive(this);
            if (!isWindowOperational())
                return true;
            openProxyContextMenu();
            return true;
        }
        case IDM_TOGGLE_STATE_LOCK:
            toggleStateLock();
            return true;
        case IDM_CAPTION_COPY_PATH:
        case IDM_CAPTION_PROPERTIES:
        case IDM_CAPTION_CLOSE_PARENTS:
            executeCaptionCommand(command);
            return true;
        case IDM_CLOSE_DESCENDANTS:
        case IDM_CLOSE_OTHERS: {
            CComPtr<ItemWindow> keepAlive(this);
            struct Close { HWND source; UINT message; } close{hwnd,
                command == IDM_CLOSE_DESCENDANTS ? closeDescendantsMessage : WM_CLOSE};
            if (command == IDM_CLOSE_DESCENDANTS && !isFolder()) return true;
            EnumWindows([](HWND target, LPARAM data) -> BOOL {
                const auto &request = *reinterpret_cast<Close *>(data);
                wchar_t name[64] = {};
                if (target == request.source || !IsWindowVisible(target)
                        || !GetClassNameW(target, name, ARRAYSIZE(name))
                        || lstrcmpW(name, ITEM_WINDOW_CLASS) != 0) return TRUE;
                if ((GetPropW(target, L"FileSpacer.PlacementTest") != nullptr) != settings::testMode) return TRUE;
                PostMessageW(target, request.message, reinterpret_cast<WPARAM>(request.source), 0);
                return TRUE;
            }, reinterpret_cast<LPARAM>(&close));
            return true;
        }
        case IDM_FOLDER_GROUPS: {
            CComPtr<ItemWindow> keepAlive(this);
            openFolderGroupsDialog(hwnd);
            return true;
        }
        case IDM_RENAME_PROXY:
            proxyIcon.beginRename();
            return true;
        case IDM_DELETE_PROXY:
            deleteProxy();
            return true;
        case IDM_PARENT_MENU: {
            openParentMenu();
            return true;
        }
        case IDM_HELP: {
            CComPtr<ItemWindow> keepAlive(this);
            openDocumentation(hwnd);
            return true;
        }
        case IDM_FOLDER_OPTIONS:
            openFolderOptionsDialog(hwnd);
            return true;
        case IDM_SETTINGS: {
            // Maintenance can close this window during the modal dialog.
            CComPtr<ItemWindow> keepAlive(this);
            openSettingsDialog(hwnd);
            return true;
        }
        case IDM_DEBUG_NAMES:
            debugDisplayNames(hwnd, item);
            return true;
    }
    return false;
}

LRESULT ItemWindow::onDropdown(int command, POINT pos) {
    switch (command) {
        case IDM_PROXY_BUTTON:
            openCaptionMenu(pos);
            return TBDDRET_DEFAULT;
        case IDM_CONTEXT_MENU:
            trackContextMenu(pos);
            return TBDDRET_DEFAULT;
    }
    return TBDDRET_NODEFAULT;
}

bool ItemWindow::onControlCommand(HWND controlHwnd, WORD notif) {
    return proxyIcon.onControlCommand(controlHwnd, notif);
}

LRESULT ItemWindow::onNotify(NMHDR *nmHdr) {
    if (pathBar.isWindow(nmHdr->hwndFrom) && nmHdr->code == PathBar::OPEN_ITEM) {
        auto notification = reinterpret_cast<PathBar::OpenItemNotification *>(nmHdr);
        const RECT origin = notification->openingOrigin;
        openChild(notification->item,
            settings::getKeepSourceWindowOpen() == notification->control,
            IsRectEmpty(&origin) ? nullptr : &origin);
        return 0;
    }
    if (toolbarRebar && nmHdr->hwndFrom == toolbarRebar
            && nmHdr->code == RBN_CHILDSIZE) {
        NMREBARCHILDSIZE *rebarChildSize = (NMREBARCHILDSIZE *)nmHdr;
        int margin = toolbarEdgeHeight() + TOOLBAR_VERTICAL_PADDING;
        rebarChildSize->rcChild.top += margin;
        rebarChildSize->rcChild.bottom -= margin;
        return 0;
    } else if (toolbarRebar && nmHdr->hwndFrom == toolbarRebar
            && nmHdr->code == NM_CUSTOMDRAW) {
        NMCUSTOMDRAW *customDraw = (NMCUSTOMDRAW *)nmHdr;

        if (customDraw->dwDrawStage == CDDS_PREPAINT)
            return CDRF_NOTIFYPOSTPAINT;

        if (customDraw->dwDrawStage == CDDS_POSTPAINT) {
            RECT rect = clientRect(toolbarRebar);
            int edgeHeight = toolbarEdgeHeight();

            COLORREF borderColor = GetSysColor(COLOR_3DLIGHT);
            if (HTHEME theme = GetWindowTheme(toolbarRebar))
                GetThemeColor(theme, RP_BAND, 0, TMT_BORDERCOLORHINT, &borderColor);

            HBRUSH borderBrush = CreateSolidBrush(borderColor);

            RECT topEdge = rect;
            topEdge.bottom = topEdge.top + edgeHeight;
            FillRect(customDraw->hdc, &topEdge, borderBrush);

            RECT bottomEdge = rect;
            bottomEdge.top = bottomEdge.bottom - edgeHeight;
            FillRect(customDraw->hdc, &bottomEdge, borderBrush);

            DeleteBrush(borderBrush);
            return CDRF_DODEFAULT;
        }
    } else if (nmHdr->code == TTN_GETDISPINFO) {
        NMTTDISPINFO *dispInfo = (NMTTDISPINFO *)nmHdr;
        if (!(dispInfo->uFlags & TTF_IDISHWND)) {
            int res = getToolbarTooltip((WORD)dispInfo->hdr.idFrom);
            if (res) {
                dispInfo->hinst = GetModuleHandle(nullptr);
                dispInfo->lpszText = MAKEINTRESOURCE(res);
                if (dispInfo->hdr.idFrom != IDM_PROXY_BUTTON)
                    dispInfo->uFlags |= TTF_DI_SETITEM;
            }
        }
    } else if (nmHdr->code == TBN_DROPDOWN) {
        cancelShellItemMenu();
        NMTOOLBAR *nmToolbar = (NMTOOLBAR *)nmHdr;
        RECT buttonRect = {};
        if (!SendMessage(nmHdr->hwndFrom, TB_GETRECT, nmToolbar->iItem, (LPARAM)&buttonRect))
            return TBDDRET_NODEFAULT;
        POINT menuPos = {buttonRect.left, buttonRect.bottom};
        return onDropdown(nmToolbar->iItem, clientToScreen(nmHdr->hwndFrom, menuPos));
    } else if ((proxyIcon.isToolbarWindow(nmHdr->hwndFrom)
            || nmHdr->hwndFrom == parentToolbar || nmHdr->hwndFrom == cmdToolbar)
            && nmHdr->code == NM_CUSTOMDRAW) {
        NMTBCUSTOMDRAW *customDraw = (NMTBCUSTOMDRAW *)nmHdr;
        const bool navigationToolbar = nmHdr->hwndFrom == parentToolbar
            || nmHdr->hwndFrom == cmdToolbar;
        const bool navigationIcon = navigationGraphicsToken
            && ((nmHdr->hwndFrom == parentToolbar && customDraw->nmcd.dwItemSpec == IDM_PREV_WINDOW)
                || (nmHdr->hwndFrom == cmdToolbar && customDraw->nmcd.dwItemSpec == IDM_REFRESH));
        const bool menuButton = proxyIcon.isToolbarWindow(nmHdr->hwndFrom);
        if (customDraw->nmcd.dwDrawStage == CDDS_PREPAINT) {
            LRESULT result = (navigationToolbar || menuButton) ? CDRF_NOTIFYITEMDRAW : 0;
            if (nmHdr->hwndFrom != cmdToolbar)
                result |= CDRF_NOTIFYPOSTPAINT;
            return result;
        } else if (customDraw->nmcd.dwDrawStage == CDDS_ITEMPREPAINT && menuButton
                && proxyIcon.drawMenuButton(customDraw->nmcd)) {
            return CDRF_SKIPDEFAULT;
        } else if (customDraw->nmcd.dwDrawStage == CDDS_ITEMPREPAINT
                && navigationIcon) {
            return CDRF_NOTIFYPOSTPAINT;
        } else if (customDraw->nmcd.dwDrawStage == CDDS_ITEMPOSTPAINT && navigationIcon) {
            drawNavigationIcon(customDraw);
        } else if (customDraw->nmcd.dwDrawStage == CDDS_POSTPAINT) {
            // fix title bar rendering (when not layered)
            makeBitmapOpaque(customDraw->nmcd.hdc, clientRect(nmHdr->hwndFrom));
        }
        return CDRF_DODEFAULT;
    } else if (nmHdr->hwndFrom == parentToolbar && nmHdr->code == NM_LDOWN) {
        RECT buttonRect = {};
        const POINT screenPos = pointFromLParam(GetMessagePos());
        const POINT toolbarPos = screenToClient(parentToolbar, screenPos);
        if (!SendMessage(parentToolbar, TB_GETRECT, IDM_PREV_WINDOW, (LPARAM)&buttonRect)
                || !PtInRect(&buttonRect, toolbarPos))
            return FALSE;
        if (!SendMessage(parentToolbar, TB_ISBUTTONENABLED, IDM_PREV_WINDOW, 0))
            return TRUE;
        const bool closeSource = settings::getKeepSourceWindowOpen()
            == (GetKeyState(VK_CONTROL) < 0);
        if (DragDetect(hwnd, screenPos)) {
            fakeDragMove();
        } else {
            openParent(closeSource);
        }
        return TRUE;
    } else if (nmHdr->hwndFrom == parentToolbar && nmHdr->code == NM_RCLICK) {
        if (((NMMOUSE *)nmHdr)->dwItemSpec != IDM_PREV_WINDOW)
            return FALSE;
        openParentMenu();
        return TRUE;
    }
    return 0;
}

void ItemWindow::onActivate(WORD state, HWND prevWindow) {
    CComPtr<ItemWindow> keepAlive(this);
    if (state != WA_INACTIVE && activeWindow && activeWindow != this && activeWindow->shellItemMenu) {
        const CComPtr<ItemWindow> previous = activeWindow;
        previous->cancelShellItemMenu();
        if (previous->isWindowOperational()) {
            SendMessageW(previous->hwnd, WM_NCACTIVATE, FALSE, -1);
            if (previous->isWindowOperational()) previous->onActivate(WA_INACTIVE, hwnd);
        }
        if (activeWindow != previous && activeWindow != this) return;
    }
    if (!isWindowOperational()) return;
    if (state == WA_INACTIVE)
        persistViewState();
    if (state != WA_INACTIVE) {
        activeWindow = this;
        if (firstActivate)
            validateItem();
        firstActivate = true;
        // Quick access pins change in other processes: an activation coming from
        // another FileSpacer window cannot have changed the Jump Lists.
        DWORD previousProcess = 0;
        if (prevWindow) GetWindowThreadProcessId(prevWindow, &previousProcess);
        if (isWindowOperational() && previousProcess != GetCurrentProcessId()) refreshReopenJumpLists();
    }
}

void ItemWindow::onSize(SIZE size) {
    if (useCustomFrame() && compositionEnabled && !IsIconic(hwnd)) {
        // Maximize/restore can resize an already active window without WM_ACTIVATE.
        const MARGINS margins = {0, 0, CAPTION_HEIGHT, 0};
        checkHR(DwmExtendFrameIntoClientArea(hwnd, &margins));
    }
    autoSizeProxy(size.cx);
    layoutToolbarRow(size.cx);
}

void ItemWindow::updateTaskbar() {
    CComPtr<IPropertyStore> propStore;
    if (checkHR(SHGetPropertyStoreForWindow(hwnd, IID_PPV_ARGS(&propStore))))
        updateWindowPropStore(propStore);
}

void ItemWindow::onSettingsChanged() {
    taskbarGrouped = settings::getGroupFolderWindows();
    updateStateLock();
    updateTaskbar();
    bool toolbarEnabled = settings::getToolbarEnabled();
    auto showControl = [](HWND control, bool visible) {
        if (control)
            checkLE(SetWindowPos(control, nullptr, 0, 0, 0, 0,
                SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE
                    | (visible ? SWP_SHOWWINDOW : SWP_HIDEWINDOW)));
    };
    pathBar.show(toolbarEnabled && settings::getPathBarEnabled());
    showControl(quickAccessToolbar, toolbarEnabled && settings::getQuickAccessEnabled());
    if (parentToolbar && GetParent(parentToolbar) == toolbarHost)
        showControl(parentToolbar, toolbarEnabled && settings::getUpButtonEnabled());
    showControl(cmdToolbar, toolbarEnabled);
    if (isFolder() && cmdToolbar) {
        SendMessage(cmdToolbar, TB_HIDEBUTTON, IDM_REFRESH,
            MAKELPARAM(!settings::getRefreshButtonEnabled(), 0));
        SendMessage(cmdToolbar, TB_HIDEBUTTON, IDM_VIEW_MENU,
            MAKELPARAM(!settings::getViewButtonEnabled(), 0));
        SIZE ideal = {};
        if (SendMessage(cmdToolbar, TB_GETIDEALSIZE, FALSE, (LPARAM)&ideal))
            SetWindowPos(cmdToolbar, nullptr, 0, 0, ideal.cx, clientSize(cmdToolbar).cy,
                SWP_NOZORDER | SWP_NOMOVE | SWP_NOACTIVATE);
    }
    showControl(toolbarRebar, toolbarEnabled);
    onSize(clientSize(hwnd));
    checkLE(RedrawWindow(hwnd, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN));
}

int ItemWindow::getNavigationToolbarWidth() const {
    int width = 0;
    const HWND controls[] = {quickAccessToolbar, parentToolbar};
    for (HWND control : controls) {
        if (control && GetParent(control) == toolbarHost
                && (GetWindowLongPtr(control, GWL_STYLE) & WS_VISIBLE))
            width += clientSize(control).cx;
    }
    return width;
}

void ItemWindow::layoutToolbarRow(int width) {
    if (!toolbarRebar)
        return;

    RECT rebarRect = windowRect(toolbarRebar);
    SetWindowPos(toolbarRebar, nullptr,
        0, useCustomFrame() ? CAPTION_HEIGHT : 0,
        width, rectHeight(rebarRect),
        SWP_NOZORDER | SWP_NOACTIVATE);

    // The single band must fill the row, including after maximize/restore.
    SendMessage(toolbarRebar, RB_MAXIMIZEBAND, 0, FALSE);

    int rebarHeight = (int)SendMessage(toolbarRebar, RB_GETBARHEIGHT, 0, 0);
    SetWindowPos(toolbarRebar, nullptr,
        0, useCustomFrame() ? CAPTION_HEIGHT : 0,
        width, rebarHeight,
        SWP_NOZORDER | SWP_NOACTIVATE);

    int toolbarLeft = clientSize(toolbarHost).cx;
    if (cmdToolbar && (GetWindowLongPtr(cmdToolbar, GWL_STYLE) & WS_VISIBLE)) {
        toolbarLeft -= clientSize(cmdToolbar).cx;
        SetWindowPos(cmdToolbar, nullptr, toolbarLeft, 0, 0, 0,
            SWP_NOZORDER | SWP_NOSIZE | SWP_NOACTIVATE);
    }

    const int navigationWidth = getNavigationToolbarWidth();
    if (parentToolbar && GetParent(parentToolbar) == toolbarHost
            && (GetWindowLongPtr(parentToolbar, GWL_STYLE) & WS_VISIBLE))
        SetWindowPos(parentToolbar, nullptr, navigationWidth - clientSize(parentToolbar).cx,
            0, 0, 0, SWP_NOZORDER | SWP_NOSIZE | SWP_NOACTIVATE);
    const int pathLeft = STATUS_TEXT_MARGIN + navigationWidth;
    pathBar.place(pathLeft, toolbarLeft - STATUS_TEXT_MARGIN, TOOLBAR_HEIGHT);
}

void ItemWindow::autoSizeProxy(LONG width) {
    TITLEBARINFOEX titleBar = {sizeof(titleBar)};
    SendMessage(hwnd, WM_GETTITLEBARINFOEX, 0, (LPARAM)&titleBar);
    int captionButtonsWidth = 0;
    for (int i = 2; i <= 5; ++i) {
        if (!(titleBar.rgstate[i] & (STATE_SYSTEM_INVISIBLE | STATE_SYSTEM_OFFSCREEN)))
            captionButtonsWidth += rectWidth(titleBar.rgrect[i]);
    }

    int left = centeredProxy() && !isFolder() ? PARENT_BUTTON_WIDTH : 0;
    proxyIcon.autoSize(width, left, captionButtonsWidth);
}

bool ItemWindow::normalWindowRect(RECT *rect) const {
    if (!IsIconic(hwnd) && !IsZoomed(hwnd))
        return checkLE(GetWindowRect(hwnd, rect)) != FALSE;
    WINDOWPLACEMENT placement = {};
    placement.length = sizeof(placement);
    if (!checkLE(GetWindowPlacement(hwnd, &placement)))
        return false;
    *rect = placement.rcNormalPosition;
    // WINDOWPLACEMENT uses workspace coordinates for non-tool windows.
    if (!(GetWindowLongPtr(hwnd, GWL_EXSTYLE) & WS_EX_TOOLWINDOW)) {
        MONITORINFO monitor = {};
        monitor.cbSize = sizeof(monitor);
        if (!checkLE(GetMonitorInfo(MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST), &monitor)))
            return false;
        OffsetRect(rect, monitor.rcWork.left - monitor.rcMonitor.left,
            monitor.rcWork.top - monitor.rcMonitor.top);
    }
    return true;
}

void ItemWindow::recordGeometry() {
    if (IsIconic(hwnd)) return; // A temporary reduction must not replace saved state.
    RECT rect = {};
    if (!normalWindowRect(&rect))
        return;
    if (geometryKnown) {
        if (rect.left != lastNormalRect.left || rect.top != lastNormalRect.top)
            viewStateDirty(FolderState::Position);
        if (rectWidth(rect) != rectWidth(lastNormalRect) || rectHeight(rect) != rectHeight(lastNormalRect))
            viewStateDirty(FolderState::Size);
    }
    const bool maximized = IsZoomed(hwnd) != FALSE;
    if (maximized != lastMaximized)
        viewStateDirty(FolderState::Maximized);
    lastMaximized = maximized;
    lastNormalRect = rect;
    geometryKnown = true;
}

LRESULT ItemWindow::hitTestNCA(POINT cursor) {
    // from https://docs.microsoft.com/en-us/windows/win32/dwm/customframe?redirectedfrom=MSDN#appendix-c-hittestnca-function
    // the default window proc handles the left, right, and bottom edges
    // so only need to check top edge and caption
    RECT screenRect = clientRect(hwnd);
    MapWindowRect(hwnd, nullptr, &screenRect);

    int resizeMargin = windowResizeMargin();
    int captionTop = compositionEnabled ? (screenRect.top + resizeMargin) : screenRect.top;
    if (cursor.y < captionTop && useCustomFrame() && !IsZoomed(hwnd)) {
        // TODO window corners are a bit more complex than this
        if (cursor.x < screenRect.left + resizeMargin)
            return HTTOPLEFT;
        else if (cursor.x >= screenRect.right - resizeMargin)
            return HTTOPRIGHT;
        else
            return HTTOP;
    } else if (useCustomFrame() && !IsThemeActive()
            && cursor.x >= screenRect.right - GetSystemMetrics(SM_CXSIZE)
            && cursor.y < captionTop + CAPTION_HEIGHT) {
        return HTCLOSE;
    } else {
        return HTCAPTION; // can drag anywhere else in window to move!
    }
}

void ItemWindow::onPaint(PAINTSTRUCT paint) {
    if (useCustomFrame() && compositionEnabled) {
        // clear alpha channel
        BITMAPINFO bitmapInfo = {{sizeof(BITMAPINFOHEADER), 1, 1, 1, 32, BI_RGB}};
        RGBQUAD bitmapBits = { 0x00, 0x00, 0x00, 0x00 };
        StretchDIBits(paint.hdc, 0, 0, clientSize(hwnd).cx, CAPTION_HEIGHT,
                    0, 0, 1, 1, &bitmapBits, &bitmapInfo,
                    DIB_RGB_COLORS, SRCCOPY);
    }
}

FolderOpenOptions ItemWindow::childOpenOptions(bool closeSource, const RECT *openingOrigin) const {
    FolderOpenOptions options;
    options.owner = hwnd;
    options.monitor = MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST);
    options.closeSource = closeSource;
    options.navigation = true;
    if (openingOrigin) options.origin = *openingOrigin;
    return options;
}

void ItemWindow::openChild(IShellItem *const childItem, bool closeSource, const RECT *openingOrigin) {
    CComPtr<ItemWindow> keepAlive(this);
    if (!isWindowOperational()) return;
    requestFolderOpen(childItem, nullptr, childOpenOptions(closeSource, openingOrigin));
}


void ItemWindow::openParent(bool closeSource) {
    CComPtr<ItemWindow> keepAlive(this);
    if (!isWindowOperational())
        return;
    RECT origin = {};
    if (FolderOpeningAnimation::isEnabled() && parentToolbar && IsWindowVisible(parentToolbar))
        origin = windowRect(parentToolbar);
    auto options = childOpenOptions(closeSource, IsRectEmpty(&origin) ? nullptr : &origin);
    options.parent = true;
    requestFolderOpen(item, nullptr, options);
}


SIZE ItemWindow::requestedSize() {
    if (loadFolderState() && (savedState.present & FolderState::Size))
        return scaleDPI(SIZE{savedState.width, savedState.height});
    return defaultSize();
}

RECT ItemWindow::requestedRect(HMONITOR preferMonitor, HWND source) {
    SIZE size = requestedSize();

    // First try the position stored for this item.
    // A stored spatial position takes precedence over the preferred monitor.
    if (loadFolderState() && (savedState.present & FolderState::Position)) {
        POINT pos = scaleDPI(POINT{savedState.x, savedState.y});

        // Validate the stored position against the monitor on which
        // the position actually lies, not against the monitor from
        // which the item is being opened.
        HMONITOR savedMonitor =
            MonitorFromPoint(pos, MONITOR_DEFAULTTONULL);

        if (savedMonitor) {
            MONITORINFO savedMonitorInfo = {sizeof(savedMonitorInfo)};

            if (GetMonitorInfo(savedMonitor, &savedMonitorInfo)) {
                int cascade = cascadeSize();

                if (PtInRect(&savedMonitorInfo.rcWork, pos)
                        && PtInRect(
                            &savedMonitorInfo.rcWork,
                            {pos.x + cascade, pos.y + cascade})) {

                    return RECT{
                        pos.x,
                        pos.y,
                        pos.x + size.cx,
                        pos.y + size.cy
                    };
                }
            }
        }
    }

    // No valid stored position: choose an initial position.
    RECT rect;

    if (settings::getSmartWindowPlacement()) {
        const HMONITOR monitor = preferMonitor ? preferMonitor
            : MonitorFromWindow(GetForegroundWindow(), MONITOR_DEFAULTTOPRIMARY);
        if (findWindowPlacement(monitor, size, source, rect)) {
            if (stateLoaded) viewStateDirty(FolderState::Position);
            return rect;
        }
    }

    if (!preferMonitor) {
        rect = RECT{
            CW_USEDEFAULT,
            CW_USEDEFAULT,
            CW_USEDEFAULT + size.cx,
            CW_USEDEFAULT + size.cy
        };
    } else {
        MONITORINFO monitorInfo = {sizeof(monitorInfo)};
        GetMonitorInfo(preferMonitor, &monitorInfo);

        // Find a good initial position on the preferred monitor.
        HINSTANCE inst = GetModuleHandle(nullptr);

        HWND owner = checkLE(CreateWindow(
            TESTPOS_CLASS,
            nullptr,
            WS_OVERLAPPED,
            monitorInfo.rcWork.left,
            monitorInfo.rcWork.top,
            1,
            1,
            nullptr,
            nullptr,
            inst,
            0));

        HWND defWnd = checkLE(CreateWindow(
            TESTPOS_CLASS,
            nullptr,
            WS_OVERLAPPED,
            CW_USEDEFAULT,
            CW_USEDEFAULT,
            size.cx,
            size.cy,
            owner,
            nullptr,
            inst,
            0));

        rect = windowRect(defWnd);

        checkLE(DestroyWindow(defWnd));
        checkLE(DestroyWindow(owner));
    }

    if (stateLoaded) viewStateDirty(FolderState::Position);
    return rect;
}


IDispatch * ItemWindow::getShellViewDispatch() {
    return nullptr;
}

void ItemWindow::onViewReady() {
    if (shellWindowCookie) {
        // onItemChanged was called
        CComQIPtr<IPersistIDList> persistIDList(item);
        CComPtr<IShellWindows> shellWindows;
        if (persistIDList && checkHR(shellWindows.CoCreateInstance(CLSID_ShellWindows))) {
            CComVariant pidlVar(persistIDList);
            checkHR(shellWindows->OnNavigate(shellWindowCookie, &pidlVar));
        }
    } else {
        registerShellWindow();
    }
}

void ItemWindow::registerShellWindow() {
    // https://www.vbforums.com/showthread.php?894889-VB6-Using-IShellWindows-to-register-for-SHOpenFolderAndSelectItems
    // https://github.com/derceg/explorerplusplus/blob/55208360ccbad78f561f22bdb3572ed7b0780fa0/Explorer%2B%2B/Explorer%2B%2B/ShellBrowser/BrowsingHandler.cpp#L238
    if (shellWindowCookie)
        return;
    CComQIPtr<IPersistIDList> persistIDList(item);
    CComPtr<IShellWindows> shellWindows;
    if (persistIDList && checkHR(shellWindows.CoCreateInstance(CLSID_ShellWindows))) {
        CComVariant empty, pidlVar(persistIDList);
        checkHR(shellWindows->RegisterPending(GetCurrentThreadId(), &pidlVar, &empty,
            SWC_BROWSER, &shellWindowCookie));
        checkHR(shellWindows->Register(getShellViewDispatch(), HandleToLong(hwnd),
            SWC_BROWSER, &shellWindowCookie));
    }
}

void ItemWindow::unregisterShellWindow() {
    if (shellWindowCookie) {
        CComPtr<IShellWindows> shellWindows;
        if (checkHR(shellWindows.CoCreateInstance(CLSID_ShellWindows)))
            checkHR(shellWindows->Revoke(shellWindowCookie));
        shellWindowCookie = 0;
    }
}

void ItemWindow::registerShellNotify() {
    CComPtr<ItemWindow> keepAlive(this);
    notifyItemID.Free();
    if (!checkHR(SHGetIDListFromObject(item, &notifyItemID))) return;
    CComPtr<IShellItem> parentItem;
    CComHeapPtr<ITEMIDLIST> idList;
    if (SUCCEEDED(item->GetParent(&parentItem))
            && checkHR(SHGetIDListFromObject(parentItem, &idList))) {
        SHChangeNotifyEntry notifEntry = {idList, FALSE};
        shellNotifyID = SHChangeNotifyRegister(hwnd,
            SHCNRF_ShellLevel | SHCNRF_InterruptLevel | SHCNRF_NewDelivery,
            SHCNE_DELETE | SHCNE_RENAMEITEM | (isFolder() ? (SHCNE_RMDIR | SHCNE_RENAMEFOLDER) : 0)
                | (networkRoot.empty() ? 0 : SHCNE_DRIVEREMOVED | SHCNE_DRIVEADD | SHCNE_NETUNSHARE),
            MSG_SHELL_NOTIFY, 1, &notifEntry);
    }
    // One Shell-only registration per process; filesystem interrupts stay local.
    if (!isWindowOperational() || !notifyItemID || ILIsEmpty(notifyItemID)) return;
    if (!ancestorNotifyID && ancestorNotifyWindow) {
        CComHeapPtr<ITEMIDLIST> desktopID;
        desktopID.Attach(reinterpret_cast<ITEMIDLIST *>(ILCloneFull(notifyItemID)));
        if (!desktopID) {
            checkHR(E_OUTOFMEMORY);
            return;
        }
        while (ILRemoveLastID(desktopID)) {}
        SHChangeNotifyEntry ancestorEntry = {desktopID, TRUE};
        ancestorNotifyID = SHChangeNotifyRegister(ancestorNotifyWindow.get(),
            SHCNRF_ShellLevel | SHCNRF_NewDelivery, SHCNE_RMDIR,
            MSG_SHELL_ANCESTOR_NOTIFY, 1, &ancestorEntry);
        checkHR(ancestorNotifyID ? S_OK : E_FAIL);
    }
    if (isWindowOperational() && notifyItemID
            && std::find(ancestorNotifyWindows.begin(), ancestorNotifyWindows.end(), this)
                == ancestorNotifyWindows.end())
        ancestorNotifyWindows.push_back(this);
}

void ItemWindow::unregisterShellNotify() {
    ++shellNotifyGeneration;
    ancestorNotifyWindows.erase(std::remove(ancestorNotifyWindows.begin(),
        ancestorNotifyWindows.end(), this), ancestorNotifyWindows.end());
    if (shellNotifyID) {
        SHChangeNotifyDeregister(shellNotifyID);
        shellNotifyID = 0;
    }
    notifyItemID.Free();
}

LRESULT CALLBACK ItemWindow::ancestorNotifyProc(HWND window, UINT message,
        WPARAM wParam, LPARAM lParam) {
    if (message != MSG_SHELL_ANCESTOR_NOTIFY)
        return DefWindowProcW(window, message, wParam, lParam);
    LONG event;
    ITEMIDLIST **idls;
    HANDLE lock = SHChangeNotification_Lock((HANDLE)wParam, (DWORD)lParam, &idls, &event);
    if (!lock) return 0;
    CComHeapPtr<ITEMIDLIST> removedID;
    if ((event & SHCNE_RMDIR) && idls[0] && !ancestorNotifyWindows.empty())
        removedID.Attach(reinterpret_cast<ITEMIDLIST *>(ILCloneFull(idls[0])));
    SHChangeNotification_Unlock(lock);
    if (!removedID) return 0;

    // Acquire references before any callback can close or move other windows.
    std::vector<CComPtr<ItemWindow>> targets;
    for (auto *target : ancestorNotifyWindows) {
        if (target->isWindowOperational() && target->notifyItemID
                && ILIsParent(removedID, target->notifyItemID, FALSE))
            targets.emplace_back(target);
    }
    for (const auto &target : targets)
        target->handleShellChange(event, removedID, nullptr, true);
    return 0;
}

void ItemWindow::handleShellChange(LONG event, PCIDLIST_ABSOLUTE oldID,
        PCIDLIST_ABSOLUTE newID, bool ancestorNotification) {
    if (!isWindowOperational() || deleted) return;
    if (ancestorNotification && (!(event & SHCNE_RMDIR) || !oldID || !notifyItemID
            || !ILIsParent(oldID, notifyItemID, FALSE))) return;
    // Compare retained PIDLs: constructing an IShellItem for a
    // deleted path can fail before its deletion is handled.
    const uint64_t generation = shellNotifyGeneration;
    bool sameItem = oldID && notifyItemID && ILIsEqual(oldID, notifyItemID);
    if (!sameItem && oldID && notifyItemID) {
        // Keep the input alive if comparison reenters and replaces the registration.
        CComHeapPtr<ITEMIDLIST> comparedID;
        comparedID.Attach(reinterpret_cast<ITEMIDLIST *>(ILCloneFull(notifyItemID)));
        if (!comparedID) {
            checkHR(E_OUTOFMEMORY);
            return;
        }
        CComPtr<IShellFolder> desktop;
        if (SUCCEEDED(SHGetDesktopFolder(&desktop))) {
            const HRESULT compared = desktop->CompareIDs(SHCIDS_CANONICALONLY,
                oldID, comparedID);
            sameItem = SUCCEEDED(compared) && (short)HRESULT_CODE(compared) == 0;
        }
    }
    // Shell/COM calls may have closed the window or replaced its registration.
    if (!isWindowOperational() || generation != shellNotifyGeneration) return;
    // The local channel owns the item itself; the shared Shell channel owns
    // strict ancestors. Their accepted events never overlap.
    const bool matches = ancestorNotification ? !sameItem : sameItem;
    if (matches) {
        // A drive label change is not a folder move. A disconnected root
        // must not transfer its identity or lose its stored window state.
        if (!networkRoot.empty()) {
            validateItem();
            return;
        }
        if (event & (SHCNE_DELETE | SHCNE_RMDIR)) {
            if (ntfsIdentity) {
                CComPtr<IShellItem> currentItem = item;
                const auto currentIdentity = getFolderIdentity(currentItem);
                if (!isWindowOperational() || generation != shellNotifyGeneration) return;
                // Delayed path notifications can describe a former directory.
                // A positively identified live item still owns this window.
                if (!currentIdentity.empty() && folderWindowProperty(currentIdentity) == identityProperty)
                    return;
            }
            // Prevent close-time saves from recreating the deleted row. The
            // notification is dispatched from any nested message loop (navigation,
            // refresh, preview), so the window closes through the posted path
            // that the folder window can defer, never by a direct destruction.
            deleted = true;
            const std::string deletedKey = std::move(stateKey);
            stateKey.clear();
            auto store = folderStateStore();
            if (!store || !store->remove(deletedKey)) stateStorageError();
            close(false);
        } else if ((event & (SHCNE_RENAMEITEM | SHCNE_RENAMEFOLDER)) && newID) {
            CComPtr<IShellItem> moved;
            if (checkHR(SHCreateItemFromIDList(newID, IID_PPV_ARGS(&moved)))) {
                if (ntfsIdentity) {
                    CComPtr<IShellItem> currentItem = item;
                    const auto currentIdentity = getFolderIdentity(currentItem);
                    if (!isWindowOperational() || generation != shellNotifyGeneration) return;
                    if (!currentIdentity.empty() && folderWindowProperty(currentIdentity) == identityProperty) {
                        const auto movedIdentity = getFolderIdentity(moved);
                        if (!isWindowOperational() || generation != shellNotifyGeneration) return;
                        if (!movedIdentity.empty() && folderWindowProperty(movedIdentity) != identityProperty)
                            return; // A former item at our path was renamed, not this NTFS object.
                    }
                }
                itemMoved(moved);
            }
        } else {
            resolveItem();
        }
    }
}

namespace {
UINT nextValidationToken = 0; // UI thread only; distinct across windows.

// Shell links document IPersistStream persistence. Keep the original link's
// tracking data: SetIDList on a new link after a move cannot recreate it.
HRESULT saveValidationLink(IShellLink *link, std::vector<uint8_t> &bytes) {
    CComQIPtr<IPersistStream> persistence(link);
    if (!persistence) return E_NOINTERFACE;
    CComPtr<IStream> stream;
    stream.Attach(SHCreateMemStream(nullptr, 0));
    if (!stream) return E_OUTOFMEMORY;
    HRESULT result = persistence->Save(stream, FALSE);
    if (FAILED(result)) return result;
    ULARGE_INTEGER size = {};
    result = IStream_Size(stream, &size);
    if (FAILED(result)) return result;
    if (size.QuadPart > INT32_MAX) return E_OUTOFMEMORY;
    LARGE_INTEGER beginning = {};
    result = stream->Seek(beginning, STREAM_SEEK_SET, nullptr);
    if (FAILED(result)) return result;
    std::vector<uint8_t> saved(static_cast<size_t>(size.QuadPart));
    result = IStream_Read(stream, saved.data(), static_cast<ULONG>(saved.size()));
    if (SUCCEEDED(result)) bytes = std::move(saved);
    return result;
}

// After a failed validation, the Shell's search for a moved target
// (IShellLink::Resolve without UI, bounded by its documented 3 s default):
// the target's PIDL, only when it differs from the current one.
bool linkTargetMoved(IShellLink *link, const ITEMIDLIST *current, ITEMIDLIST **target) {
    checkHR(link->Resolve(nullptr, SLR_NO_UI));
    CComHeapPtr<ITEMIDLIST> found;
    CComPtr<IShellFolder> desktopFolder;
    if (!checkHR(link->GetIDList(&found)) || !checkHR(SHGetDesktopFolder(&desktopFolder))) return false;
    HRESULT compared;
    if (!checkHR(compared = desktopFolder->CompareIDs(SHCIDS_CANONICALONLY, current, found))
            || (short)HRESULT_CODE(compared) == 0)
        return false;
    *target = found.Detach();
    return true;
}
} // namespace

void ItemWindow::recheckNetworkRoot() {
    if (!networkRoot.empty() && isWindowOperational()) validateItem();
}

void ItemWindow::validateItem(bool refreshAfter) {
    if (closing || deleted) return;
    if (validationPending) {
        if (refreshAfter && pendingValidation) pendingValidation->refresh = true;
        return;
    }
    CComPtr<ItemWindow> keepAlive(this);
    const UINT generation = validationToken; // Preparation can dispatch a change of item.
    CComPtr<IShellItem> checkedItem = item;
    CComPtr<IShellLink> checkedLink = link;
    CComHeapPtr<wchar_t> path;
    const HRESULT named = networkRoot.empty() ? checkedItem->GetDisplayName(SIGDN_FILESYSPATH, &path) : S_OK;
    if (!isWindowOperational() || generation != validationToken) return;
    if (FAILED(named)) {
        resolveItem(); // Virtual items keep the synchronous Shell validation.
        return;
    }
    auto pending = std::make_shared<ItemValidation>();
    pending->window = hwnd;
    pending->token = ++nextValidationToken;
    pending->refresh = refreshAfter;
    if (networkRoot.empty()) pending->path = path.m_pData;
    else {
        pending->path = networkRoot;
        pending->expectedProperty = identityProperty;
    }
    if (checkedLink && networkRoot.empty()) {
        if (!checkHR(SHGetIDListFromObject(checkedItem, &pending->idList))
                || !checkHR(saveValidationLink(checkedLink, pending->linkState))) {
            // Only the search for a moved target is given up, not the validation.
            pending->idList.Free();
            pending->linkState.clear();
        }
    }
    if (!isWindowOperational() || generation != validationToken) return;
    auto *const work = new std::shared_ptr<ItemValidation>(pending); // The callback frees its reference.
    if (!checkLE(TrySubmitThreadpoolCallback(validateItemPath, work, nullptr))) {
        delete work; // Not submitted: still owned here.
        if (networkRoot.empty()) resolveItem();
        return;
    }
    validationToken = pending->token;
    pendingValidation = std::move(pending);
    validationPending = true;
}

VOID CALLBACK ItemWindow::validateItemPath(PTP_CALLBACK_INSTANCE, void *const context) {
    // Pool thread: only the copied path and PIDL are touched, and the posted
    // result is discarded by its receiver when the asking window or item has changed.
    const std::unique_ptr<std::shared_ptr<ItemValidation>> owner(
        static_cast<std::shared_ptr<ItemValidation> *>(context));
    ItemValidation &pending = **owner;
    DWORD error = ERROR_SUCCESS; // Else the Windows error the receiver records as an access failure.
    if (!pending.expectedProperty.empty()) {
        try {
            error = validateNetworkRoot(pending.path.c_str(), pending.expectedProperty);
        } catch (const std::bad_alloc &) { error = ERROR_OUTOFMEMORY; }
    } else if (GetFileAttributesW(pending.path.c_str()) == INVALID_FILE_ATTRIBUTES) {
        error = GetLastError();
        if (error == ERROR_SUCCESS) error = ERROR_FILE_NOT_FOUND;
    }
    if (error != ERROR_SUCCESS && pending.idList && !pending.linkState.empty()) {
        // The search for a moved target runs here, not on the window thread,
        // on this thread's own apartment and its own link object.
        if (SUCCEEDED(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE))) {
            {
                CComPtr<IShellLink> link;
                CComPtr<IStream> stream;
                stream.Attach(SHCreateMemStream(pending.linkState.data(), static_cast<UINT>(pending.linkState.size())));
                if (stream && SUCCEEDED(link.CoCreateInstance(__uuidof(ShellLink)))) {
                    CComQIPtr<IPersistStream> persistence(link);
                    ITEMIDLIST *target = nullptr;
                    if (persistence && SUCCEEDED(persistence->Load(stream))
                            && linkTargetMoved(link, pending.idList, &target))
                        InterlockedExchangePointer(&pending.target, target);
                }
            }
            CoUninitialize();
        }
    }
    PostMessageW(pending.window, itemValidatedMessage, error, static_cast<LPARAM>(pending.token));
}

bool ItemWindow::resolveItem() {
    if (closing || deleted) // can happen when closing save prompt (window is activated)
        return true;
    if (!networkRoot.empty()) {
        validateItem();
        return false;
    }
    SFGAOF attr = 0;
    // A failed validation establishes an access failure, not a deletion.
    HRESULT validation = item->GetAttributes(SFGAO_VALIDATE, &attr);
    if (SUCCEEDED(validation)) {
        recordFolderAccess(validation);
        return true;
    }
    // Explicit refreshes and virtual items keep this synchronous search.
    CComHeapPtr<ITEMIDLIST> currentIDList, target;
    if (link && checkHR(SHGetIDListFromObject(item, &currentIDList)))
        linkTargetMoved(link, currentIDList, &target);
    return itemUnreachable(validation, target);
}

// The item failed validation with this result: the window follows the target
// found elsewhere, if any; otherwise the failure is recorded and it closes.
bool ItemWindow::itemUnreachable(HRESULT validation, ITEMIDLIST *const target) {
    if (closing || deleted) return true;
    if (target) {
        debugPrintf(L"Item has moved!\n");
        CComPtr<IShellItem> newItem;
        if (checkHR(SHCreateItemFromIDList(target, IID_PPV_ARGS(&newItem)))) {
            itemMoved(newItem); // Rebuilds the link on the new location.
            return false;
        }
    }

    debugPrintf(L"Item could not be accessed!\n");
    recordFolderAccess(validation);
    close(false);
    return false;
}

void ItemWindow::itemMoved(IShellItem *const newItem) {
    persistViewState();
    item = newItem;
    link = nullptr;
    CComHeapPtr<ITEMIDLIST> idList;
    if (networkRoot.empty() && checkHR(SHGetIDListFromObject(item, &idList))) {
        if (checkHR(link.CoCreateInstance(__uuidof(ShellLink)))) {
            checkHR(link->SetIDList(idList));
        }
    }
    onItemChanged();
}

void ItemWindow::onItemChanged() {
    ++shellNotifyGeneration; // Invalidate comparisons before the calls below can reenter.
    cancelFolderOpens(hwnd);
    cancelNavigationMenu();
    cancelShellItemMenu();
    // Invalidate preparations too: saving the link can dispatch a change of item.
    validationToken = ++nextValidationToken;
    // A check of the former item in flight no longer concerns this window.
    validationPending = false;
    pendingValidation.reset();
    // A view provider change also gets here. Keep the network root bound
    // to the original share and leave mapping queries to validation.
    std::wstring identity, property;
    if (networkRoot.empty()) {
        identity = getFolderIdentity(item);
        property = folderWindowProperty(identity);
    } else recheckNetworkRoot();
    if (!property.empty() && property != identityProperty
            && SetPropW(hwnd, property.c_str(), reinterpret_cast<HANDLE>(1))) {
        const std::string newKey = folderStateKey(property);
        auto store = folderStateStore();
        if (!store || !store->move(stateKey, newKey)) {
            // The stored row keeps the oldest unmoved key until storage returns.
            if (pendingMoveKey.empty()) pendingMoveKey = stateKey;
            stateStorageError();
        }
        stateKey = newKey;
        RemovePropW(hwnd, identityProperty.c_str());
        identityProperty = std::move(property);
        ntfsIdentity = identity.compare(0, 5, L"ntfs:") == 0;
    }
    CComHeapPtr<wchar_t> newTitle;
    if (checkHR(item->GetDisplayName(SIGDN_NORMALDISPLAY, &newTitle))) {
        title = newTitle;
        SetWindowText(hwnd, title);
        proxyIcon.setTitle(title);
        autoSizeProxy(clientSize(hwnd).cx);
    }
    pathBar.setItem(item);
    if (parentToolbar) {
        CComPtr<IShellItem> parentItem;
        SendMessage(parentToolbar, TB_ENABLEBUTTON, IDM_PREV_WINDOW,
            SUCCEEDED(item->GetParent(&parentItem)));
    }
    // NTFS retains its database key; path-based identities transfer their row.
    viewStateDirty(FolderState::All);
    persistViewState();

    unregisterShellNotify();
    registerShellNotify();
    if (!getShellViewDispatch())
        onViewReady();
}

void ItemWindow::refresh() {
    if (iconThread)
        iconThread->stop();
    iconThread.Attach(new IconThread(item, this));
    iconThread->start();
}

namespace {
DWORD WINAPI prepareMenuEntries(void *parameter) {
    const std::unique_ptr<std::shared_ptr<NavigationMenuRequest>> owner(
        static_cast<std::shared_ptr<NavigationMenuRequest> *>(parameter));
    const auto request = *owner;
    if (request->cancelled.load()) return 0;
    try {
        StaApartment apartment;
        request->result = apartment.status();
        request->stage = IDS_QUICK_ACCESS_OPEN;
        std::vector<CComPtr<IShellItem>> folders;
        if (SUCCEEDED(request->result) && request->quickAccess) {
            request->result = enumerateQuickAccessFolders(&folders, &request->stage, true);
        } else if (SUCCEEDED(request->result)) {
            CComPtr<IShellItem> current;
            request->result = SHCreateItemFromIDList(request->root.get(), IID_PPV_ARGS(&current));
            while (SUCCEEDED(request->result) && !request->cancelled.load()) {
                CComPtr<IShellItem> parent;
                if (FAILED(current->GetParent(&parent))) break;
                folders.push_back(parent);
                current = parent;
            }
        }
        UINT command = 0;
        for (const auto &folder : folders) {
            if (FAILED(request->result) || request->cancelled.load()) break;
            ++command;
            CComHeapPtr<wchar_t> name, path;
            CComHeapPtr<ITEMIDLIST> id;
            request->stage = IDS_QUICK_ACCESS_TARGET;
            HRESULT result = folder->GetDisplayName(SIGDN_NORMALDISPLAY, &name);
            if (SUCCEEDED(result) && request->quickAccess)
                result = folder->GetDisplayName(SIGDN_DESKTOPABSOLUTEPARSING, &path);
            if (SUCCEEDED(result)) result = SHGetIDListFromObject(folder, &id);
            if (FAILED(result)) {
                if (request->quickAccess) request->result = result;
                continue; // An unreadable ancestor keeps its command gap.
            }
            request->entries.push_back({std::wstring(name), path ? std::wstring(path) : std::wstring(),
                std::shared_ptr<ITEMIDLIST>(id.Detach(), &CoTaskMemFree), command});
        }
    } catch (const std::bad_alloc &) { request->result = E_OUTOFMEMORY; }
    catch (...) { request->result = E_FAIL; }
    // Both posting and invalidating the HWND use the same lock. The message carries
    // only a token: an old request cannot address a recycled window or menu object.
    AcquireSRWLockExclusive(&request->lock);
    if (!request->cancelled.load() && request->owner) {
        request->ready.store(true, std::memory_order_release);
        PostMessageW(request->owner, navigationMenuReadyMessage, request->token, 0);
    }
    ReleaseSRWLockExclusive(&request->lock);
    return 0;
}
}

void ItemWindow::cancelNavigationMenu() {
    if (!navigationMenu) return;
    AcquireSRWLockExclusive(&navigationMenu->lock);
    navigationMenu->cancelled.store(true);
    navigationMenu->owner = nullptr;
    ReleaseSRWLockExclusive(&navigationMenu->lock);
    navigationMenu.reset();
}

bool ItemWindow::prepareNavigationMenu(bool quickAccess, POINT point) {
    cancelShellItemMenu();
    if (showingNavigationMenu && navigationMenu && navigationMenu->quickAccess == quickAccess
            && navigationMenu->ready.load(std::memory_order_acquire)) return false;
    cancelNavigationMenu();
    auto request = std::make_shared<NavigationMenuRequest>();
    request->owner = hwnd;
    request->token = ++nextNavigationMenuToken;
    request->point = point;
    request->quickAccess = quickAccess;
    // Independent parent/Quick Access admission, never an unbounded thread per
    // repeated click. Cancelled workers keep their slot until their call returns.
    const unsigned prior = NavigationMenuRequest::active[quickAccess ? 1 : 0].fetch_add(1);
    if (prior >= 2) {
        NavigationMenuRequest::active[quickAccess ? 1 : 0].fetch_sub(1);
        request->result = HRESULT_FROM_WIN32(ERROR_BUSY);
        request->stage = IDS_QUICK_ACCESS_ENUM;
        request->ready.store(true, std::memory_order_release);
        navigationMenu = request;
        PostMessageW(hwnd, navigationMenuReadyMessage, request->token, 0);
        return true;
    }
    request->admitted = true;
    navigationMenu = request;
    if (!quickAccess) {
        CComHeapPtr<ITEMIDLIST> id;
        if (!checkHR(SHGetIDListFromObject(item, &id)) || !isWindowOperational()) {
            if (navigationMenu == request) cancelNavigationMenu();
            return true;
        }
        if (navigationMenu != request) return true;
        request->root = std::shared_ptr<ITEMIDLIST>(id.Detach(), &CoTaskMemFree);
    }
    auto parameter = new std::shared_ptr<NavigationMenuRequest>(request);
    if (!checkLE(SHCreateThread(prepareMenuEntries, parameter, 0, nullptr))) {
        delete parameter;
        cancelNavigationMenu();
    }
    return true; // Return to the ordinary UI loop while preparation is pending.
}

void ItemWindow::openParentMenu() {
    CComPtr<ItemWindow> keepAlive(this);
    if (!isWindowOperational())
        return;
    if (prepareNavigationMenu(false)) return;
    const auto prepared = navigationMenu;
    if (FAILED(prepared->result)) {
        const DWORD error = HRESULT_FACILITY(prepared->result) == FACILITY_WIN32
            ? HRESULT_CODE(prepared->result) : static_cast<DWORD>(prepared->result);
        MessageBoxW(hwnd, getErrorMessage(error).get(), getString(IDS_ERROR_CAPTION), MB_OK | MB_ICONERROR);
        return;
    }
    int iconSize = GetSystemMetrics(SM_CXSMICON);
    ShellMenuIcons icons; // Outlives the menu; a blocked worker retains only its own state.
    auto destroyMenu = [](HMENU handle) {
        checkLE(DestroyMenu(handle));
    };
    std::unique_ptr<std::remove_pointer_t<HMENU>, decltype(destroyMenu)>
        ownedMenu(CreatePopupMenu(), destroyMenu);
    HMENU menu = ownedMenu.get();
    if (!menu)
        return;

    std::vector<std::shared_ptr<ITEMIDLIST>> iconItems;
    for (const auto &entry : prepared->entries) {
        AppendMenuW(menu, MF_STRING, entry.command, entry.name.c_str());
        iconItems.resize(entry.command);
        iconItems.back() = entry.item;
    }

    if (!isWindowOperational() || prepared->entries.empty())
        return;

    POINT point;
    LONG_PTR buttonState = 0;

    if (parentToolbar) {
        RECT buttonRect;
        SendMessage(
            parentToolbar,
            TB_GETRECT,
            IDM_PREV_WINDOW,
            (LPARAM)&buttonRect);

        if (!isWindowOperational())
            return;
        point = clientToScreen(
            parentToolbar,
            {buttonRect.left, buttonRect.bottom});

        buttonState =
            SendMessage(parentToolbar, TB_GETSTATE, IDM_PREV_WINDOW, 0);

        if (!isWindowOperational())
            return;
        SendMessage(
            parentToolbar,
            TB_SETSTATE,
            IDM_PREV_WINDOW,
            buttonState | TBSTATE_PRESSED);
    } else {
        point = clientToScreen(hwnd, {0, 0});
    }

    if (!isWindowOperational())
        return;
    icons.startItems(hwnd, menu, iconSize, std::move(iconItems));
    int cmd = TrackPopupMenuEx(
        menu,
        TPM_RETURNCMD | TPM_RIGHTBUTTON,
        point.x,
        point.y,
        hwnd,
        nullptr);
    icons.stop();
    ownedMenu.reset();

    const bool closeSource = settings::getKeepSourceWindowOpen()
        == (GetKeyState(VK_CONTROL) < 0);

    if (isWindowOperational() && parentToolbar) {
        SendMessage(
            parentToolbar,
            TB_SETSTATE,
            IDM_PREV_WINDOW,
            buttonState);
    }

    // Spatial mode: locate the selected ancestor directly instead of
    // following window links.
    if (isWindowOperational() && navigationMenu == prepared && cmd > 0) {
        const auto entry = std::find_if(prepared->entries.begin(), prepared->entries.end(),
            [cmd](const NavigationMenuRequest::Entry &value) { return value.command == static_cast<UINT>(cmd); });
        if (entry != prepared->entries.end() && isWindowOperational()) {
            RECT origin = {};
            if (FolderOpeningAnimation::isEnabled() && parentToolbar && IsWindowVisible(parentToolbar))
                origin = windowRect(parentToolbar);
            auto options = childOpenOptions(closeSource, IsRectEmpty(&origin) ? nullptr : &origin);
            options.item = entry->item;
            requestFolderOpen(nullptr, nullptr, options);
        }
    }


}

// Existing windows use their icons; the reopen target's icon is loaded asynchronously.
// Keep the snapshot and its bitmaps local to a single popup.
static HBITMAP captionCommandBitmap(const wchar_t *glyph, int size, COLORREF color) {
    if (!navigationGraphicsToken)
        return nullptr;
    Gdiplus::Bitmap image(size, size, PixelFormat32bppPARGB);
    {
        Gdiplus::Graphics graphics(&image);
        graphics.Clear(Gdiplus::Color(0, 0, 0, 0));
        graphics.SetTextRenderingHint(Gdiplus::TextRenderingHintAntiAliasGridFit);
        Gdiplus::Font font(L"Segoe MDL2 Assets", (Gdiplus::REAL)(size - 2),
            Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);
        Gdiplus::SolidBrush brush(Gdiplus::Color(255,
            GetRValue(color), GetGValue(color), GetBValue(color)));
        Gdiplus::StringFormat format;
        format.SetAlignment(Gdiplus::StringAlignmentCenter);
        format.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        const Gdiplus::RectF rect(0, 0, (Gdiplus::REAL)size, (Gdiplus::REAL)size);
        if (graphics.DrawString(glyph, -1, &font, rect, &format, &brush) != Gdiplus::Ok)
            return nullptr;
    }
    BITMAPINFO info = {{sizeof(BITMAPINFOHEADER), size, -size, 1, 32, BI_RGB}};
    void *pixels = nullptr;
    HBITMAP bitmap = CreateDIBSection(nullptr, &info, DIB_RGB_COLORS, &pixels, nullptr, 0);
    if (!bitmap)
        return nullptr;
    Gdiplus::BitmapData data = {};
    const Gdiplus::Rect rect(0, 0, size, size);
    if (image.LockBits(&rect, Gdiplus::ImageLockModeRead, PixelFormat32bppPARGB,
            &data) != Gdiplus::Ok) {
        DeleteObject(bitmap);
        return nullptr;
    }
    const size_t stride = (size_t)size * sizeof(DWORD);
    for (int row = 0; row < size; ++row)
        std::memcpy(static_cast<BYTE *>(pixels) + row * stride,
            static_cast<BYTE *>(data.Scan0) + row * data.Stride, stride);
    image.UnlockBits(&data);
    return bitmap;
}

// FileSpacer's own Settings command shows the application icon.
static HBITMAP applicationMenuBitmap(int size) {
    HICON icon = nullptr;
    if (!checkHR(LoadIconWithScaleDown(GetModuleHandle(nullptr), MAKEINTRESOURCE(IDR_APP_ICON),
            size, size, &icon)))
        return nullptr;
    HBITMAP bitmap = iconToPARGB32Bitmap(icon, size, size);
    checkLE(DestroyIcon(icon));
    return bitmap;
}

static HBITMAP captionWindowBitmap(IWICImagingFactory *factory, HWND window, int size,
        std::vector<DWORD> &timedOutThreads) {
    DWORD_PTR value = 0;
    // Several windows may share a busy UI thread. Wait only once for it per popup.
    const DWORD thread = GetWindowThreadProcessId(window, nullptr);
    if (thread && std::find(timedOutThreads.begin(), timedOutThreads.end(), thread) == timedOutThreads.end()) {
        SetLastError(ERROR_SUCCESS);
        if (!SendMessageTimeout(window, WM_GETICON, ICON_SMALL2, systemDPI,
                SMTO_ABORTIFHUNG | SMTO_BLOCK | SMTO_ERRORONEXIT, 100, &value)
                && GetLastError() == ERROR_TIMEOUT)
            timedOutThreads.push_back(thread);
    }
    HICON icon = value ? CopyIcon(reinterpret_cast<HICON>(value)) : nullptr;
    if (!icon) {
        SHSTOCKICONINFO stock = {sizeof(stock)};
        if (SUCCEEDED(SHGetStockIconInfo(SIID_FOLDER, SHGSI_ICON | SHGSI_SMALLICON, &stock)))
            icon = stock.hIcon;
    }
    if (!icon)
        return nullptr;
    CComPtr<IWICBitmap> source;
    HRESULT result = factory->CreateBitmapFromHICON(icon, &source);
    DestroyIcon(icon);
    CComPtr<IWICBitmapScaler> scaled;
    if (SUCCEEDED(result))
        result = factory->CreateBitmapScaler(&scaled);
    if (SUCCEEDED(result))
        result = scaled->Initialize(source, (UINT)size, (UINT)size, WICBitmapInterpolationModeFant);
    CComPtr<IWICBitmapSource> converted;
    if (SUCCEEDED(result))
        result = WICConvertBitmapSource(GUID_WICPixelFormat32bppPBGRA, scaled, &converted);
    if (FAILED(result))
        return nullptr;
    BITMAPINFO info = {{sizeof(BITMAPINFOHEADER), size, -size, 1, 32, BI_RGB}};
    void *pixels = nullptr;
    HBITMAP bitmap = CreateDIBSection(nullptr, &info, DIB_RGB_COLORS, &pixels, nullptr, 0);
    if (!bitmap)
        return nullptr;
    const UINT stride = (UINT)((size_t)size * sizeof(DWORD));
    if (FAILED(converted->CopyPixels(nullptr, stride, stride * (UINT)size,
            static_cast<BYTE *>(pixels)))) {
        DeleteObject(bitmap);
        return nullptr;
    }
    return bitmap;
}

std::vector<std::wstring> ItemWindow::getParentWindowProperties() {
    std::vector<std::wstring> properties;
    CComPtr<IShellItem> current = item;
    while (isWindowOperational()) {
        CComPtr<IShellItem> parent;
        if (FAILED(current->GetParent(&parent)) || !isWindowOperational())
            break;
        std::wstring property = folderWindowProperty(getFolderIdentity(parent));
        if (!isWindowOperational())
            return {};
        if (!property.empty())
            properties.push_back(std::move(property));
        current = parent;
    }
    return properties;
}

void ItemWindow::openCaptionMenu(POINT pos) {
    CComPtr<ItemWindow> keepAlive(this);
    if (!isWindowOperational())
        return;
    struct Entry {
        HWND window;
        std::wstring title;
    };
    std::vector<Entry> entries;
    EnumWindows([](HWND window, LPARAM data) -> BOOL {
        if (!IsWindowVisible(window))
            return TRUE;
        wchar_t windowClass[64] = {};
        if (!GetClassName(window, windowClass, (int)ARRAYSIZE(windowClass))
                || lstrcmp(windowClass, ITEM_WINDOW_CLASS) != 0)
            return TRUE;
        if ((GetPropW(window, L"FileSpacer.PlacementTest") != nullptr) != settings::testMode) return TRUE;
        const int length = GetWindowTextLength(window);
        if (!length)
            return TRUE;
        std::wstring name((size_t)length + 1, L'\0');
        const int copied = GetWindowText(window, &name[0], length + 1);
        if (!copied)
            return TRUE;
        name.resize((size_t)copied);
        reinterpret_cast<std::vector<Entry> *>(data)->push_back({window, std::move(name)});
        return TRUE;
    }, reinterpret_cast<LPARAM>(&entries));

    if (!isWindowOperational())
        return;
    entries.erase(std::remove_if(entries.begin(), entries.end(),
        [this](const Entry &entry) { return entry.window == hwnd; }), entries.end());
    std::vector<HBITMAP> bitmaps;
    auto destroyMenu = [&bitmaps](HMENU handle) {
        DestroyMenu(handle);
        for (HBITMAP bitmap : bitmaps)
            DeleteObject(bitmap);
    };
    std::unique_ptr<std::remove_pointer_t<HMENU>, decltype(destroyMenu)>
        ownedMenu(CreatePopupMenu(), destroyMenu);
    HMENU menu = ownedMenu.get();
    if (!menu)
        return;
    ShellMenuIcons reopenIcons;
    MENUINFO menuInfo = {sizeof(menuInfo)};
    menuInfo.fMask = MIM_STYLE;
    menuInfo.dwStyle = MNS_CHECKORBMP;
    SetMenuInfo(menu, &menuInfo);
    const int iconSize = GetSystemMetrics(SM_CXSMICON);
    COLORREF iconColor = GetSysColor(COLOR_MENUTEXT);
    if (HTHEME theme = OpenThemeData(hwnd, L"Menu")) {
        GetThemeColor(theme, MENU_POPUPITEM, MPI_NORMAL, TMT_TEXTCOLOR, &iconColor);
        CloseThemeData(theme);
    }
    const auto composition = settings::getTitleMenu();
    std::vector<int> menuOrder;
    auto compositionIndex = [&](int entry) {
        const auto requested = std::find(composition.begin(), composition.end(), entry);
        return requested == composition.end() ? -1 : static_cast<int>(requested - composition.begin());
    };
    auto entryOf = [](UINT command) {
        if (command >= TITLE_WINDOW_COMMAND_FIRST) return static_cast<int>(TITLE_OPEN_WINDOWS);
        for (int candidate = 0; candidate < TITLE_SEPARATOR; ++candidate)
            if (titleMenuCommand(candidate) == command) return candidate;
        return -1;
    };
    // Glyph bitmaps are rendered only for entries present in the composition.
    auto append = [&](UINT command, const wchar_t *name, const wchar_t *glyph, bool enabled,
            HBITMAP ready = nullptr) {
        const int order = compositionIndex(entryOf(command));
        if (order < 0) { if (ready) DeleteObject(ready); return false; }
        HBITMAP bitmap = ready ? ready : glyph ? captionCommandBitmap(glyph, iconSize, iconColor) : nullptr;
        MENUITEMINFO info = {sizeof(info)};
        info.fMask = MIIM_ID | MIIM_STRING | MIIM_BITMAP | MIIM_STATE;
        info.wID = command;
        info.dwTypeData = const_cast<wchar_t *>(name);
        info.hbmpItem = bitmap;
        info.fState = enabled ? MFS_ENABLED : MFS_DISABLED;
        const auto position = std::upper_bound(menuOrder.begin(), menuOrder.end(), order);
        if (!InsertMenuItemW(menu, static_cast<UINT>(position - menuOrder.begin()), TRUE, &info)) {
            if (bitmap) DeleteObject(bitmap);
            return false;
        }
        menuOrder.insert(position, order);
        if (bitmap)
            bitmaps.push_back(bitmap);
        return true;
    };
    CComHeapPtr<wchar_t> path;
    if (FAILED(item->GetDisplayName(SIGDN_FILESYSPATH, &path)) && isWindowOperational())
        item->GetDisplayName(SIGDN_DESKTOPABSOLUTEEDITING, &path);
    if (!isWindowOperational())
        return;
    SFGAOF attributes = 0;
    item->GetAttributes(SFGAO_CANRENAME, &attributes);
    if (!isWindowOperational())
        return;
    append(IDM_CAPTION_COPY_PATH, getString(IDS_CAPTION_COPY_PATH), MDL2_COPY_PATH, path != nullptr);
    append(IDM_RENAME_PROXY, getString(IDS_CAPTION_RENAME), MDL2_RENAME, (attributes & SFGAO_CANRENAME) != 0);
    if (isFolder() && settings::getWindowStateLockEnabled()) {
        updateStateLock();
        append(IDM_TOGGLE_STATE_LOCK,
            getString(stateLocked ? IDS_UNLOCK_WINDOW_STATE : IDS_LOCK_WINDOW_STATE), nullptr, true);
    }
    append(IDM_CAPTION_PROPERTIES, getString(IDS_CAPTION_PROPERTIES), MDL2_PROPERTIES, true);
    if (isFolder() && compositionIndex(TITLE_CLOSE_PARENTS) >= 0) {
        // Without another window the command is disabled regardless of the Shell ancestry.
        const auto parentProperties = entries.empty()
            ? std::vector<std::wstring>{} : getParentWindowProperties();
        if (!isWindowOperational())
            return;
        bool canCloseParents = false;
        for (const auto &entry : entries) {
            if (entry.window != hwnd && std::any_of(parentProperties.begin(), parentProperties.end(),
                    [&](const std::wstring &property) {
                        return GetPropW(entry.window, property.c_str()) != nullptr;
                    })) {
                canCloseParents = true;
                break;
            }
        }
        append(IDM_CAPTION_CLOSE_PARENTS, getString(IDS_CAPTION_CLOSE_PARENTS), MDL2_CLOSE_PARENTS, canCloseParents);
    }
    ClosedWindow lastClosed;
    auto store = folderStateStore();
    if (!store || !store->lastClosedWindow(&lastClosed))
        stateStorageError();
    if (!isWindowOperational()) return;
    std::wstring reopenLabel = getString(IDS_REOPEN_MENU);
    if (lastClosed.sequence) {
        std::wstring name;
        for (wchar_t character : closedWindowName(lastClosed)) {
            name += character;
            if (character == L'&') name += L'&';
        }
        reopenLabel = formatString(IDS_CAPTION_REOPEN_NAMED, name.c_str()).get();
    }
    const bool canReopen = canReopenClosedWindow(lastClosed);
    if (canReopen && append(IDM_REOPEN_WINDOW, reopenLabel.c_str(), MDL2_FOLDER, true))
        reopenIcons.start(hwnd, menu, iconSize, {closedWindowPath(lastClosed)}, IDM_REOPEN_WINDOW);
    append(IDM_SETTINGS, getString(IDS_SETTINGS_CAPTION), nullptr, true);
    if (isFolder()) {
        append(IDM_RESTORE_LAYOUT, getString(IDS_TITLE_MENU_RESTORE), nullptr, stateLocked);
        append(IDM_REPLACE_LAYOUT, getString(IDS_TITLE_MENU_REPLACE), nullptr, stateLocked);
        append(IDM_CLOSE_DESCENDANTS, getString(IDS_TITLE_MENU_CLOSE_DESCENDANTS), nullptr, true);
        append(IDM_FIT_CONTENT, getString(IDS_TITLE_MENU_FIT), nullptr, true);
    }
    append(IDM_CLOSE_OTHERS, getString(IDS_TITLE_MENU_CLOSE_OTHERS), nullptr, !entries.empty());
    append(IDM_FOLDER_GROUPS, getString(IDS_TITLE_MENU_GROUPS), nullptr, true);
    if (compositionIndex(TITLE_OPEN_WINDOWS) >= 0 && !entries.empty()) {
        CComPtr<IWICImagingFactory> factory;
        factory.CoCreateInstance(CLSID_WICImagingFactory);
        if (!isWindowOperational())
            return;
        std::vector<DWORD> timedOutThreads;
        for (size_t index = 0; index < entries.size() && isWindowOperational(); ++index) {
            std::wstring label;
            for (wchar_t character : entries[index].title) {
                label += character;
                if (character == L'&')
                    label += L'&';
            }
            const HBITMAP bitmap = factory
                ? captionWindowBitmap(factory, entries[index].window, iconSize, timedOutThreads) : nullptr;
            append((UINT)index + TITLE_WINDOW_COMMAND_FIRST, label.c_str(), MDL2_FOLDER, true, bitmap);
        }
    }
    if (!isWindowOperational())
        return;
    std::vector<int> separators; // Composition indices already inserted as separators.
    for (size_t index = 0; index < composition.size(); ++index) {
        if (composition[index] != TITLE_SEPARATOR) continue;
        const auto position = std::upper_bound(menuOrder.begin(), menuOrder.end(), static_cast<int>(index));
        // Do not leave separators at either edge when conditional actions or
        // the dynamic open-window block have no entries in this context.
        if (position == menuOrder.begin() || position == menuOrder.end()) continue;
        // Nor two consecutive separators when the entries between them are absent.
        auto isSeparator = [&](int order) {
            return std::find(separators.begin(), separators.end(), order) != separators.end();
        };
        if (isSeparator(*(position - 1)) || isSeparator(*position)) continue;
        MENUITEMINFOW separator = {sizeof(separator)};
        separator.fMask = MIIM_FTYPE | MIIM_ID; separator.fType = MFT_SEPARATOR;
        separator.wID = static_cast<UINT>(0xe000 + index);
        if (InsertMenuItemW(menu, static_cast<UINT>(position - menuOrder.begin()), TRUE, &separator)) {
            menuOrder.insert(position, static_cast<int>(index));
            separators.push_back(static_cast<int>(index));
        }
    }
    if (!GetMenuItemCount(menu)) return;
    CComPtr<IClassFactory> titleExtension;
    activateTitleMenuExtension(&titleExtension);
    const UINT command = TrackPopupMenuEx(menu, TPM_RETURNCMD | TPM_NONOTIFY | TPM_RIGHTBUTTON,
        pos.x, pos.y, proxyIcon.getMenuOwner(), nullptr);
    reopenIcons.stop();
    ownedMenu.reset();
    if (!isWindowOperational())
        return;

    if (command >= TITLE_WINDOW_COMMAND_FIRST && (size_t)(command - TITLE_WINDOW_COMMAND_FIRST) < entries.size()) {
        const HWND target = entries[command - TITLE_WINDOW_COMMAND_FIRST].window;
        wchar_t windowClass[64] = {};
        // The selected window may have closed while the popup was open.
        if (GetClassName(target, windowClass, (int)ARRAYSIZE(windowClass))
                && lstrcmp(windowClass, ITEM_WINDOW_CLASS) == 0) {
            if (IsIconic(target))
                ShowWindowAsync(target, SW_RESTORE);
            SetForegroundWindow(target);
        }
        // Selecting an existing window never navigates or closes the source.
    } else if (command) {
        onCommand(static_cast<WORD>(command));
    }
}

void ItemWindow::executeCaptionCommand(WORD command) {
    CComPtr<ItemWindow> keepAlive(this);
    if (!isWindowOperational()) return;
    CComHeapPtr<wchar_t> path;
    if (command == IDM_CAPTION_COPY_PATH) {
        if (FAILED(item->GetDisplayName(SIGDN_FILESYSPATH, &path)) && isWindowOperational())
            item->GetDisplayName(SIGDN_DESKTOPABSOLUTEEDITING, &path);
        if (!isWindowOperational()) return;
    }
    if (command == IDM_CAPTION_COPY_PATH && path) {
        const size_t bytes = ((size_t)lstrlen(path) + 1) * sizeof(wchar_t);
        HGLOBAL memory = GlobalAlloc(GMEM_MOVEABLE, bytes);
        if (!memory)
            return;
        void *text = GlobalLock(memory);
        if (!text) {
            GlobalFree(memory);
            return;
        }
        std::memcpy(text, path, bytes);
        GlobalUnlock(memory);
        if (OpenClipboard(hwnd)) {
            if (isWindowOperational() && EmptyClipboard() && isWindowOperational()
                    && SetClipboardData(CF_UNICODETEXT, memory))
                memory = nullptr; // The clipboard now owns the allocation.
            CloseClipboard();
        }
        if (memory)
            GlobalFree(memory);
    } else if (command == IDM_RENAME_PROXY) {
        proxyIcon.beginRename();
    } else if (command == IDM_CAPTION_PROPERTIES) {
        openProxyProperties();
    } else if (command == IDM_CAPTION_CLOSE_PARENTS && isFolder()) {
        // Resolve the current ancestors again after the popup's nested message loop.
        const auto parentProperties = getParentWindowProperties();
        if (!isWindowOperational())
            return;
        struct Search {
            HWND currentWindow;
            const std::vector<std::wstring> &properties;
        } search{hwnd, parentProperties};
        EnumWindows([](HWND window, LPARAM data) -> BOOL {
            const auto &parents = *reinterpret_cast<const Search *>(data);
            wchar_t windowClass[64] = {};
            if (window != parents.currentWindow
                    && GetClassNameW(window, windowClass, ARRAYSIZE(windowClass))
                    && lstrcmpW(windowClass, ITEM_WINDOW_CLASS) == 0
                    && (GetPropW(window, L"FileSpacer.PlacementTest") != nullptr) == settings::testMode
                    && std::any_of(parents.properties.begin(), parents.properties.end(),
                        [&](const std::wstring &property) {
                            return GetPropW(window, property.c_str()) != nullptr;
                        })) {
                // Use normal close processing, including persistence, across processes.
                checkLE(PostMessageW(window, WM_CLOSE, 0, 0));
            }
            return TRUE;
        }, reinterpret_cast<LPARAM>(&search));
    } else if (command == IDM_TOGGLE_STATE_LOCK) {
        toggleStateLock();
    } else if (command == IDM_REOPEN_WINDOW) {
        reopenLastWindow(hwnd);
    }
}

void ItemWindow::openProxyProperties() {
    // openCaptionMenu owns this object through resolution and invocation.
    if (!isWindowOperational())
        return;
    CComHeapPtr<ITEMIDLIST> idList;
    if (checkHR(SHGetIDListFromObject(item, &idList)) && isWindowOperational()) {
        SHELLEXECUTEINFO info = {sizeof(info)};
        info.fMask = SEE_MASK_INVOKEIDLIST | SEE_MASK_NOASYNC;
        info.lpVerb = L"properties";
        info.lpIDList = idList;
        info.hwnd = hwnd;
        checkLE(ShellExecuteEx(&info));
    }
}

void ItemWindow::deleteProxy() {
    CComHeapPtr<ITEMIDLIST> idList;
    if (checkHR(SHGetIDListFromObject(item, &idList))) {
        SHELLEXECUTEINFO info = {sizeof(info)};
        info.fMask = SEE_MASK_INVOKEIDLIST | SEE_MASK_NOASYNC;
        info.lpVerb = L"delete";
        info.lpIDList = idList;
        info.hwnd = hwnd;
        checkLE(ShellExecuteEx(&info));
    }
}

void CALLBACK ItemWindow::shellMenuForegroundChanged(HWINEVENTHOOK hook, DWORD, HWND, LONG, LONG, DWORD, DWORD) {
    // Out-of-context WinEvents run on the registering UI thread. Only post;
    // completing inside this callback would introduce another activation edge.
    const auto window = activeWindow;
    if (window && window->shellMenuForegroundHook.get() == hook && window->shellItemMenu)
        PostMessageW(window->hwnd, ShellItemMenu::message(), window->shellItemMenu->token, 0);
}
void ItemWindow::cancelShellItemMenu(bool restoreFocus) {
    shellMenuForegroundHook.reset();
    shellMenuSourceInactive = false;
    if (!shellItemMenu) return;
    CComPtr<ItemWindow> keepAlive(this);
    const auto request = std::move(shellItemMenu);
    if (restoreFocus && isWindowOperational()) request->restoreKeyboardLayout();
    if (restoreFocus && isWindowOperational() && request->phase >= ShellItemMenu::Showing && GetForegroundWindow() == hwnd) {
        const HWND focus = GetFocus();
        if ((!focus || focus == hwnd) && request->originalFocus && IsChild(hwnd, request->originalFocus)
                && IsWindowVisible(request->originalFocus) && IsWindowEnabled(request->originalFocus))
            SetFocus(request->originalFocus);
    }
    request->cancel();
    if (shellItemMenu) return; // A focus callback installed a newer session.
    pathBar.finishMenu();
    if (!request->quickAccess && isWindowOperational()) proxyIcon.setPressedState(false);
}

void ItemWindow::startShellItemMenu() {
    CComPtr<ItemWindow> keepAlive(this);
    const auto request = shellItemMenu;
    if (!request || !isWindowOperational()) return;
    if (!request->quickAccess) proxyIcon.setPressedState(true);
    if (!request->start()) {
        cancelShellItemMenu();
        if (isWindowOperational()) onShellItemMenuClosed(*request);
    }
}

void ItemWindow::onShellItemMenuClosed(const ShellItemMenu &request) {
    checkHR(request.error);
    if (request.outcome == ShellItemMenu::Rename && isWindowOperational()) proxyIcon.beginRename();
}

void ItemWindow::openProxyContextMenu() {
    CComPtr<ItemWindow> keepAlive(this);
    if (!isWindowOperational()) return;
    cancelNavigationMenu();
    cancelShellItemMenu();
    const POINT point = proxyIcon.getMenuPoint(hwnd);
    if (!isWindowOperational()) return;
    const auto request = std::make_shared<ShellItemMenu>(hwnd, false, point);
    shellItemMenu = request;
    CComHeapPtr<ITEMIDLIST> id;
    const HRESULT result = SHGetIDListFromObject(item, &id);
    if (shellItemMenu != request || !isWindowOperational()) return;
    if (!checkHR(result)) { cancelShellItemMenu(); return; }
    request->flags = CMF_ITEMMENU | (useCustomFrame() ? CMF_CANRENAME : 0);
    if (GetKeyState(VK_SHIFT) < 0) request->flags |= CMF_EXTENDEDVERBS;
    request->applicationID = appUserModelID();
    request->entries.push_back({{}, {}, std::shared_ptr<ITEMIDLIST>(id.Detach(), &CoTaskMemFree)});
    startShellItemMenu();
}
CMINVOKECOMMANDINFOEX ItemWindow::makeInvokeInfo(int cmd, POINT point) {
    CMINVOKECOMMANDINFOEX info = {sizeof(info)};
    // invokeShellCommand publishes the thread reference during invocation.
    // https://learn.microsoft.com/en-us/windows/win32/api/shobjidl_core/nf-shobjidl_core-icontextmenu-invokecommand
    info.fMask = CMIC_MASK_UNICODE | CMIC_MASK_PTINVOKE
        | CMIC_MASK_ASYNCOK | CMIC_MASK_FLAG_LOG_USAGE;
    if (GetKeyState(VK_CONTROL) < 0)
        info.fMask |= CMIC_MASK_CONTROL_DOWN;
    if (GetKeyState(VK_SHIFT) < 0)
        info.fMask |= CMIC_MASK_SHIFT_DOWN;
    info.hwnd = hwnd;
    info.lpVerb = MAKEINTRESOURCEA(cmd);
    info.lpVerbW = MAKEINTRESOURCEW(cmd);
    info.nShow = SW_SHOWNORMAL;
    info.ptInvoke = point;
    return info;
}

void ItemWindow::proxyRename(const wchar_t *name) {
    CComPtr<IFileOperation> operation;
    if (!checkHR(operation.CoCreateInstance(__uuidof(FileOperation))))
        return;
    checkHR(operation->SetOperationFlags(
        IsWindows8OrGreater() ? FOFX_ADDUNDORECORD : FOF_ALLOWUNDO));
    NewItemSink eventSink;
    if (!checkHR(operation->RenameItem(item, name, &eventSink)))
        return;
    unregisterShellNotify();
    checkHR(operation->PerformOperations());
    if (eventSink.newItem) {
        itemMoved(eventSink.newItem); // will call registerShellNotify()
    } else {
        registerShellNotify();
    }
}

ItemWindow::IconThread::IconThread(IShellItem *const item, ItemWindow *const callbackWindow)
        : callbackWindow(callbackWindow) {
    checkHR(SHGetIDListFromObject(item, &itemIDList));
}

void ItemWindow::IconThread::run() {
    SHFILEINFO fileInfo = {};
    checkLE(SHGetFileInfo((wchar_t *)(ITEMIDLIST *)itemIDList, 0, &fileInfo, sizeof(fileInfo),
        SHGFI_PIDL | SHGFI_ICON | SHGFI_ADDOVERLAYS | SHGFI_SMALLICON));
    if (fileInfo.hIcon == nullptr) {
        // bug (possibly windows 7 only?) where the first call sometimes fails
        checkLE(SHGetFileInfo((wchar_t *)(ITEMIDLIST *)itemIDList, 0, &fileInfo, sizeof(fileInfo),
            SHGFI_PIDL | SHGFI_ICON | SHGFI_ADDOVERLAYS | SHGFI_SMALLICON));
    }
    HICON hIconSmall = fileInfo.hIcon;
    fileInfo.hIcon = nullptr;
    checkLE(SHGetFileInfo((wchar_t *)(ITEMIDLIST *)itemIDList, 0, &fileInfo, sizeof(fileInfo),
        SHGFI_PIDL | SHGFI_ICON | SHGFI_ADDOVERLAYS | SHGFI_LARGEICON));

    std::wstring relaunchIcon = folderRelaunchIcon(itemIDList, fileInfo.hIcon);

    AcquireSRWLockExclusive(&stopLock);
    if (!isStopped()) {
        AcquireSRWLockExclusive(&callbackWindow->iconLock);
        callbackWindow->taskbarIconResource = std::move(relaunchIcon);
        // The window thread may be setting the previous icons from a copy taken
        // under the lock: it destroys them with MSG_UPDATE_ICONS, not this thread.
        if (callbackWindow->iconLarge) callbackWindow->retiredIcons.push_back(callbackWindow->iconLarge);
        callbackWindow->iconLarge = fileInfo.hIcon;
        if (fileInfo.hIcon) {
            FILESPACER_MEMLEAK_ALLOC;
        }
    
        if (callbackWindow->iconSmall) callbackWindow->retiredIcons.push_back(callbackWindow->iconSmall);
        callbackWindow->iconSmall = hIconSmall;
        if (hIconSmall) {
            FILESPACER_MEMLEAK_ALLOC;
        }
        ReleaseSRWLockExclusive(&callbackWindow->iconLock);

        PostMessage(callbackWindow->hwnd, MSG_UPDATE_ICONS, 0, 0);
    } else {
        if (fileInfo.hIcon)
            checkLE(DestroyIcon(fileInfo.hIcon));
        if (hIconSmall)
            checkLE(DestroyIcon(hIconSmall));
    }
    ReleaseSRWLockExclusive(&stopLock);
}

} // namespace
