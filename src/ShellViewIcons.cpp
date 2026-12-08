#include "ShellViewIcons.h"
#include "DPI.h"
#include <atlbase.h>
#include <shlobj.h>
#include <shlwapi.h>
#include <string>
#include <unordered_set>
#include <map>
#include <set>
#include <memory>
#include <algorithm>
#include <commctrl.h>

#pragma comment(lib, "Comctl32.lib")

namespace filespacer {
namespace {
using IconPosition = PreparedIconPosition;

HRESULT decodePositions(const std::vector<uint8_t> &bytes, std::vector<IconPosition> &positions) {
    if (bytes.empty()) return S_OK;
    if (bytes.size() > INT32_MAX) return HRESULT_FROM_WIN32(ERROR_INVALID_DATA);
    CComPtr<IStream> stream;
    stream.Attach(SHCreateMemStream(bytes.data(), static_cast<UINT>(bytes.size())));
    if (!stream) return E_OUTOFMEMORY;
    LARGE_INTEGER zero = {};
    ULARGE_INTEGER offset = {};
    for (;;) {
        HRESULT result = stream->Seek(zero, STREAM_SEEK_CUR, &offset);
        if (FAILED(result)) return result;
        if (offset.QuadPart == bytes.size()) return S_OK;
        positions.emplace_back();
        auto &position = positions.back();
        result = IStream_ReadPidl(stream, &position.id);
        if (FAILED(result)) return result;
        if (!position.id) return HRESULT_FROM_WIN32(ERROR_INVALID_DATA);
        result = IStream_Read(stream, &position.point, sizeof(position.point));
        if (FAILED(result)) return result;
    }
}

// The Shell reports LONG_MAX for the coordinates of an item it has not laid
// out yet, as it does beyond the visible area of a large folder once automatic
// arrangement is turned off. That is no distance: it is stored as is, never
// scaled, and such an item is left where the view puts it. Scaled, the value
// overflowed above 100% and came back as (-1, -1).
bool unplaced(const POINT &point) { return point.x == LONG_MAX || point.y == LONG_MAX; }
// Earlier versions scaled the sentinel before saving, without recording the DPI.
// Recognize their exact values over Windows' 100%-500% custom scaling range,
// independently of the current DPI. Nearby large coordinates remain positions.
bool savedUnplaced(const POINT &stored) {
    const auto legacy = [](LONG value) {
        constexpr LONGLONG numerator = static_cast<LONGLONG>(LONG_MAX) * USER_DEFAULT_SCREEN_DPI;
        constexpr int maximumDPI = USER_DEFAULT_SCREEN_DPI * SCALE_500_PERCENT / SCALE_100_PERCENT;
        if (value < (numerator + maximumDPI / 2) / maximumDPI) return false;
        const int dpi = static_cast<int>((numerator + value / 2) / value);
        return dpi >= USER_DEFAULT_SCREEN_DPI && dpi <= maximumDPI
            && MulDiv(LONG_MAX, USER_DEFAULT_SCREEN_DPI, dpi) == value;
    };
    return unplaced(stored) || legacy(stored.x) || legacy(stored.y);
}

// The ListView postpones layout work while redraw is disabled:
// https://devblogs.microsoft.com/oldnewthing/20110124-00/?p=11683
// Some Shell implementations resume it inside SelectAndPositionItems. Retain
// those resumes only for this batch, on an unambiguous native child. Discovery
// is an optional implementation dependency: unsupported views stay native.
//
// Documented second exception to the public-interfaces rule
// (docs/en/native-shell-view.md): 5,000 saved positions were restored in
// about 3.7 s with this guard against about 162 s under
// IFolderView2::SetRedraw alone. Invariant: during the batch the control has
// no WS_VISIBLE, the documented effect of the WM_SETREDRAW(FALSE) that
// SetRedraw(FALSE) passes to DefWindowProc. The guard never changes that
// state itself: it only withholds the Shell's internal WM_SETREDRAW(TRUE)
// resumes, then lets IFolderView2::SetRedraw(TRUE) restore the style. That
// message only re-adds WS_VISIBLE, so the repaint withheld with the resumes
// is requested afterwards on the public view window (RedrawWindow with
// RDW_ALLCHILDREN, the repaint the WM_SETREDRAW contract prescribes). If
// SetRedraw(TRUE) fails, the subclass is removed and nothing is sent to the
// control.
class IconRedrawGuard {
    struct State {
        HWND window = nullptr;
        HWND view = nullptr;
        bool holding = true;
        bool detachedOwner = false;
    };
    struct Search { HWND window = nullptr; unsigned count = 0; };
    static BOOL CALLBACK findList(HWND window, LPARAM data) {
        wchar_t name[32] = {};
        DWORD process = 0;
        if (GetClassNameW(window, name, _countof(name)) && wcscmp(name, WC_LISTVIEWW) == 0
                && GetWindowThreadProcessId(window, &process) == GetCurrentThreadId()
                && process == GetCurrentProcessId()) {
            auto &search = *reinterpret_cast<Search *>(data);
            search.window = window;
            ++search.count;
        }
        return TRUE;
    }
    static LRESULT CALLBACK subclass(HWND window, UINT message, WPARAM wParam,
            LPARAM lParam, UINT_PTR id, DWORD_PTR data) {
        auto state = reinterpret_cast<State *>(data);
        if (message == WM_SETREDRAW && wParam && state->holding) return 0;
        if (message == WM_NCDESTROY) {
            state->window = nullptr;
            RemoveWindowSubclass(window, subclass, id);
            if (state->detachedOwner) delete state;
        }
        return DefSubclassProc(window, message, wParam, lParam);
    }
    CComPtr<IFolderView2> redraw;
    std::unique_ptr<State> state;
public:
    IconRedrawGuard(IFolderView *view, const std::function<bool()> &current) {
        CComQIPtr<IFolderView2> candidate(view);
        if (!current() || !candidate) return;
        CComQIPtr<IShellView> source(view);
        if (!current() || !source) return;
        HWND parent = nullptr;
        const HRESULT result = source->GetWindow(&parent);
        if (!current() || FAILED(result) || !parent || !IsWindowVisible(parent)) return;
        DWORD process = 0;
        if (GetWindowThreadProcessId(parent, &process) != GetCurrentThreadId()
                || process != GetCurrentProcessId()) return;
        Search search;
        EnumChildWindows(parent, findList, reinterpret_cast<LPARAM>(&search));
        DWORD_PTR existing = 0;
        if (search.count != 1 || !IsWindowVisible(search.window)
                || GetWindowSubclass(search.window, subclass, 1, &existing)) return;
        state.reset(new State);
        state->window = search.window;
        state->view = parent;
        if (!SetWindowSubclass(search.window, subclass, 1, reinterpret_cast<DWORD_PTR>(state.get()))) {
            state.reset();
            return;
        }
        redraw = candidate;
        const HRESULT suspended = redraw->SetRedraw(FALSE);
        if (FAILED(suspended) || !current()) finish();
    }
    ~IconRedrawGuard() { finish(); }
    IconRedrawGuard(const IconRedrawGuard &) = delete;
    IconRedrawGuard &operator=(const IconRedrawGuard &) = delete;
    HRESULT finish() {
        if (!state) return S_OK;
        state->holding = false;
        HRESULT result = S_OK;
        // WM_NCDESTROY clears window before a handle can be reused. Resume our
        // original control even when the caller's active generation changed.
        // Only the Shell resumes its control; a failure leaves it untouched.
        if (state->window) {
            result = redraw->SetRedraw(TRUE);
            if (state->window) {
                if (RemoveWindowSubclass(state->window, subclass, 1)) state->window = nullptr;
                if (SUCCEEDED(result))
                    RedrawWindow(state->view, nullptr, nullptr,
                        RDW_ERASE | RDW_FRAME | RDW_INVALIDATE | RDW_ALLCHILDREN);
            }
        }
        if (state->window) {
            // If removal fails, keep a disarmed heap object until NCDESTROY.
            // It must never point into a completed restoration's stack frame.
            state->detachedOwner = true;
            (void)state.release();
        } else state.reset();
        redraw.Release();
        return result;
    }
};

struct IdentityFailure { HRESULT result; };
struct PositionOrder {
    CComPtr<IShellFolder> folder;
    std::function<bool()> current;
    bool operator()(PCUIDLIST_RELATIVE a, PCUIDLIST_RELATIVE b) const {
        if (current && !current()) throw IdentityFailure{E_ABORT};
        const HRESULT result = folder->CompareIDs(SHCIDS_CANONICALONLY, a, b);
        if (current && !current()) throw IdentityFailure{E_ABORT};
        if (FAILED(result)) throw IdentityFailure{result};
        return static_cast<short>(HRESULT_CODE(result)) < 0;
    }
};

HRESULT encodePositions(const std::vector<IconPosition> &positions, std::vector<uint8_t> &bytes) {
    CComPtr<IStream> stream;
    stream.Attach(SHCreateMemStream(nullptr, 0));
    if (!stream) return E_OUTOFMEMORY;
    for (const auto &position : positions) {
        HRESULT result = IStream_WritePidl(stream, position.id);
        if (SUCCEEDED(result)) result = IStream_Write(stream, &position.point, sizeof(position.point));
        if (FAILED(result)) return result;
    }
    STATSTG size = {};
    HRESULT result = stream->Stat(&size, STATFLAG_NONAME);
    if (FAILED(result)) return result;
    if (size.cbSize.QuadPart > INT32_MAX) return E_OUTOFMEMORY;
    LARGE_INTEGER beginning = {};
    result = stream->Seek(beginning, STREAM_SEEK_SET, nullptr);
    if (FAILED(result)) return result;
    std::vector<uint8_t> encoded(static_cast<size_t>(size.cbSize.QuadPart));
    if (!encoded.empty()) result = IStream_Read(stream, encoded.data(), static_cast<ULONG>(encoded.size()));
    if (SUCCEEDED(result)) bytes.swap(encoded);
    return result;
}
}

HRESULT extendIconBaseline(const std::vector<uint8_t> &baseline,
        const std::vector<uint8_t> &observed, std::vector<uint8_t> &bytes,
        IShellFolder *identityFolder, const std::function<bool()> &current) {
    if (!identityFolder) return E_POINTER;
    if (current && !current()) return E_ABORT;
    std::vector<IconPosition> positions, additions;
    HRESULT result = decodePositions(baseline, positions);
    if (SUCCEEDED(result)) result = decodePositions(observed, additions);
    if (FAILED(result)) return result;
    PositionOrder order{identityFolder, current};
    try {
        std::set<PCUIDLIST_RELATIVE, PositionOrder> known(order);
        for (const auto &position : positions) known.insert(position.id);
        for (auto &position : additions)
            if (known.insert(position.id).second) positions.push_back(std::move(position));
    } catch (const IdentityFailure &failure) { return failure.result; }
    return encodePositions(positions, bytes);
}

HRESULT mergeIconChanges(const std::vector<uint8_t> &reference,
        const std::vector<uint8_t> &baseline, const std::vector<uint8_t> &current,
        bool complete, std::vector<uint8_t> &bytes, IShellFolder *identityFolder,
        const std::function<bool()> &valid) {
    if (!identityFolder) return E_POINTER;
    if (valid && !valid()) return E_ABORT;
    std::vector<IconPosition> saved, before, now;
    HRESULT result = decodePositions(reference, saved);
    if (SUCCEEDED(result)) result = decodePositions(baseline, before);
    if (SUCCEEDED(result)) result = decodePositions(current, now);
    if (FAILED(result)) return result;
    std::vector<IconPosition> merged;
    PositionOrder order{identityFolder, valid};
    try {
        std::map<PCUIDLIST_RELATIVE, POINT, PositionOrder> initial(order);
        struct VisiblePosition { const IconPosition *position; bool retained; };
        std::map<PCUIDLIST_RELATIVE, VisiblePosition, PositionOrder> visible(order);
        for (const auto &position : before) initial.emplace(position.id, position.point);
        for (const auto &position : now) visible.emplace(position.id, VisiblePosition{&position, false});
        // Legacy partial captures may contain binary-distinct PIDLs for the
        // same Shell item. The visible observation was encoded first.
        std::vector<bool> keep(saved.size(), false);
        {
            std::map<PCUIDLIST_RELATIVE, size_t, PositionOrder> first(order);
            for (size_t i = 0; i < saved.size(); ++i) first.emplace(saved[i].id, i);
            for (const auto &entry : first) keep[entry.second] = true;
        }
        for (size_t i = 0; i < saved.size(); ++i) {
            if (!keep[i]) continue;
            auto &position = saved[i];
            const auto present = visible.find(position.id);
            const auto first = initial.find(position.id);
            if (complete && present == visible.end()) continue;
            if (present != visible.end()) {
                const auto &observed = *present->second.position;
                if (first != initial.end() && (observed.point.x != first->second.x || observed.point.y != first->second.y))
                    position.point = observed.point;
                // Persist the current opaque PIDL, retaining the chosen saved
                // coordinate when only its metadata changed.
                auto refreshed = reinterpret_cast<ITEMID_CHILD *>(ILClone(observed.id));
                if (!refreshed) return E_OUTOFMEMORY;
                position.id.Free(); position.id.Attach(refreshed);
                // This canonical lookup already identifies the visible item.
                // Saved duplicates were removed above; no second identity set
                // is needed to keep it out of the additions below.
                present->second.retained = true;
            }
            merged.push_back(std::move(position));
        }
        for (auto &position : now) {
            const auto &observed = visible.find(position.id)->second;
            if (observed.position == &position && !observed.retained)
                merged.push_back(std::move(position));
        }
    } catch (const IdentityFailure &failure) { return failure.result; }
    return encodePositions(merged, bytes);
}

HRESULT captureIconPositions(IFolderView *view, const std::function<bool()> &current,
        bool enumerationComplete, const std::vector<uint8_t> &previous, std::vector<uint8_t> &bytes,
        bool filtered) {
    bytes.clear();
    if (filtered) return S_FALSE;
    if (!view) return E_POINTER;
    if (!current()) return E_ABORT;
    CComPtr<IStream> stream;
    stream.Attach(SHCreateMemStream(nullptr, 0));
    if (!stream) return E_OUTOFMEMORY;
    int count = 0;
    HRESULT result = view->ItemCount(SVGIO_ALLVIEW, &count);
    if (!current()) return E_ABORT;
    if (FAILED(result)) return result;
    if (count < 0) return E_UNEXPECTED;
    std::unordered_set<std::string> visible;
    const bool retainPrevious = !enumerationComplete && !previous.empty();
    if (count) {
        CComPtr<IEnumIDList> enumeration;
        result = view->Items(SVGIO_ALLVIEW, IID_PPV_ARGS(&enumeration));
        if (!current()) return E_ABORT;
        if (FAILED(result)) return result;
        if (!enumeration) return E_UNEXPECTED;
        for (;;) {
            CComHeapPtr<ITEMID_CHILD> id;
            result = enumeration->Next(1, &id, nullptr);
            if (!current()) return E_ABORT;
            if (result == S_FALSE) break;
            if (result != S_OK) return FAILED(result) ? result : E_UNEXPECTED;
            if (!id) return E_UNEXPECTED;
            POINT position = {};
            result = view->GetItemPosition(id, &position);
            if (!current()) return E_ABORT;
            if (FAILED(result)) return result;
            position = unplaced(position) ? POINT{LONG_MAX, LONG_MAX} : invScaleDPI(position);
            result = IStream_WritePidl(stream, id);
            if (SUCCEEDED(result)) result = IStream_Write(stream, &position, sizeof(position));
            if (FAILED(result)) return result;
            if (retainPrevious)
                visible.emplace(reinterpret_cast<const char *>(id.m_pData), ILGetSize(id));
        }
    }
    if (retainPrevious) {
        std::vector<IconPosition> positions;
        result = decodePositions(previous, positions);
        if (FAILED(result)) return result;
        for (const auto &position : positions) {
            const std::string key(reinterpret_cast<const char *>(position.id.m_pData), ILGetSize(position.id));
            if (visible.insert(key).second) {
                result = IStream_WritePidl(stream, position.id);
                if (SUCCEEDED(result)) result = IStream_Write(stream, &position.point, sizeof(position.point));
                if (FAILED(result)) return result;
            }
        }
    }
    STATSTG size = {};
    result = stream->Stat(&size, STATFLAG_NONAME);
    if (FAILED(result)) return result;
    if (size.cbSize.QuadPart > INT32_MAX) return E_OUTOFMEMORY;
    LARGE_INTEGER beginning = {};
    result = stream->Seek(beginning, STREAM_SEEK_SET, nullptr);
    if (FAILED(result)) return result;
    std::vector<uint8_t> captured(static_cast<size_t>(size.cbSize.QuadPart));
    if (!captured.empty()) result = IStream_Read(stream, captured.data(), static_cast<ULONG>(captured.size()));
    if (!current()) return E_ABORT;
    if (SUCCEEDED(result)) bytes.swap(captured);
    return result;
}

HRESULT prepareIconPositions(IFolderView *view, const std::vector<uint8_t> &bytes,
        const std::function<bool()> &current, PreparedIconPositions &prepared) {
    if (!view) return E_POINTER;
    if (!current()) return E_ABORT;
    PreparedIconPositions candidate;
    candidate.view = view;
    HRESULT result = decodePositions(bytes, candidate.positions);
    if (FAILED(result)) return result;
    if (!current()) return E_ABORT;
    candidate.items.reserve(candidate.positions.size());
    candidate.points.reserve(candidate.positions.size());
    for (const auto &position : candidate.positions) {
        if (savedUnplaced(position.point)) continue;
        const POINT point = scaleDPI(position.point);
        POINT actual = {};
        result = view->GetItemPosition(position.id, &actual);
        if (!current()) return E_ABORT;
        if (SUCCEEDED(result) && actual.x == point.x && actual.y == point.y) continue;
        candidate.items.push_back(position.id);
        candidate.points.push_back(point);
    }
    candidate.ready = true;
    prepared = std::move(candidate);
    return S_OK;
}

HRESULT applyIconPositions(IFolderView *view, PreparedIconPositions &prepared,
        const std::function<bool()> &current) {
    if (!view) return E_POINTER;
    if (!prepared.ready || prepared.view != view) return E_INVALIDARG;
    prepared.ready = false; // Consume before native calls can dispatch messages.
    if (!current()) return E_ABORT;
    if (prepared.items.empty()) return S_OK;
    // SelectAndPositionItems can deselect moved items even with NOSTATECHANGE
    // (observed in the native SmallIcon view). Preserve each selected bit in
    // the positioning flags, rather than repairing selection after the move.
    struct Batch {
        std::vector<PCUITEMID_CHILD> items;
        std::vector<POINT> points;
    } selected, unselected;
    int selectedCount = 0;
    HRESULT result = view->ItemCount(SVGIO_SELECTION, &selectedCount);
    if (!current()) return E_ABORT;
    if (FAILED(result)) return result;
    if (selectedCount > 0) {
        CComQIPtr<IFolderView2> folder(view);
        if (!current()) return E_ABORT;
        if (!folder) return E_NOINTERFACE;
        for (size_t i = 0; i < prepared.items.size(); ++i) {
            // A saved position can name an item absent from the view: it has no
            // selection to preserve, and the per-item recovery below reports it.
            DWORD state = 0;
            const HRESULT read = folder->GetSelectionState(prepared.items[i], &state);
            if (!current()) return E_ABORT;
            auto &batch = SUCCEEDED(read) && (state & SVSI_SELECT) ? selected : unselected;
            batch.items.push_back(prepared.items[i]);
            batch.points.push_back(prepared.points[i]);
        }
    }
    IconRedrawGuard redraw(view, current);
    if (!current()) return E_ABORT;
    auto position = [&](std::vector<PCUITEMID_CHILD> &items,
            std::vector<POINT> &points, DWORD selection) -> HRESULT {
        if (items.empty()) return S_OK;
        const DWORD flags = SVSI_POSITIONITEM | SVSI_NOSTATECHANGE | SVSI_NOTAKEFOCUS | selection;
        HRESULT placed = view->SelectAndPositionItems(static_cast<UINT>(items.size()),
            items.data(), points.data(), flags);
        if (!current()) return E_ABORT;
        if (FAILED(placed)) {
            // Retain per-item recovery for providers rejecting a batch.
            HRESULT recovered = S_OK;
            for (size_t i = 0; i < items.size(); ++i) {
                placed = view->SelectAndPositionItems(1, &items[i], &points[i], flags);
                if (!current()) return E_ABORT;
                if (FAILED(placed) && SUCCEEDED(recovered)) recovered = placed;
            }
            placed = recovered;
        }
        return placed;
    };
    if (selectedCount > 0) {
        result = position(unselected.items, unselected.points, SVSI_DESELECT);
        if (!current()) return E_ABORT;
        const HRESULT selectedResult = position(selected.items, selected.points, SVSI_SELECT);
        if (FAILED(selectedResult) && SUCCEEDED(result)) result = selectedResult;
    } else result = position(prepared.items, prepared.points, SVSI_DESELECT);
    if (!current()) return E_ABORT;
    const HRESULT resumed = redraw.finish();
    return FAILED(result) ? result : resumed;
}

namespace {
HRESULT applySavedIconPositions(IFolderView *view, PreparedIconPositions &prepared,
        const std::function<bool()> &current) {
    if (prepared.items.empty()) return S_OK;
    CComQIPtr<IFolderView2> folder(view);
    if (!current()) return E_ABORT;
    DWORD flags = 0;
    if (!folder || FAILED(folder->GetCurrentFolderFlags(&flags)) || !(flags & FWF_SNAPTOGRID))
        return applyIconPositions(view, prepared, current);
    if (!current()) return E_ABORT;
    // Applying remembered positions one by one with Snap enabled lets
    // transient collisions move a later item into another cell.
    HRESULT result = folder->SetCurrentFolderFlags(FWF_SNAPTOGRID, 0);
    if (SUCCEEDED(result) && current()) result = applyIconPositions(view, prepared, current);
    const HRESULT restored = folder->SetCurrentFolderFlags(FWF_SNAPTOGRID, FWF_SNAPTOGRID);
    if (!current()) return E_ABORT;
    return FAILED(restored) ? restored : result;
}
}

HRESULT restoreIconGridPositions(IFolderView *view, const std::vector<uint8_t> &bytes,
        const POINT &previousSpacing, const std::function<bool()> &current) {
    if (!view) return E_POINTER;
    if (!current()) return E_ABORT;
    if (previousSpacing.x <= 0 || previousSpacing.y <= 0) return E_INVALIDARG;
    PreparedIconPositions prepared;
    prepared.view = view;
    HRESULT result = decodePositions(bytes, prepared.positions);
    if (FAILED(result) || prepared.positions.empty()) return result;
    // A saved grid holding an unplaced item is incomplete: keeping the cells of
    // the others would collide with those the view lays out itself. The
    // resized native layout stands.
    if (std::any_of(prepared.positions.begin(), prepared.positions.end(),
            [](const IconPosition &position) { return savedUnplaced(position.point); })) return S_OK;
    POINT spacing = {}, origin = {};
    result = view->GetSpacing(&spacing);
    if (!current()) return E_ABORT;
    if (FAILED(result) || spacing.x <= 0 || spacing.y <= 0) return FAILED(result) ? result : E_FAIL;
    int count = 0;
    result = view->ItemCount(SVGIO_ALLVIEW, &count);
    if (!current()) return E_ABORT;
    if (FAILED(result) || !count) return result;
    // The first current item supplies the resized native phase. A surviving
    // saved item may still have its intermediate pre-remap coordinates.
    CComHeapPtr<ITEMID_CHILD> anchor;
    result = view->Item(0, &anchor);
    if (!current()) return E_ABORT;
    if (FAILED(result)) return result;
    result = view->GetItemPosition(anchor, &origin);
    if (!current()) return E_ABORT;
    if (FAILED(result)) return result;
    const POINT before = scaleDPI(prepared.positions.front().point);
    const auto phase = [](LONG value, LONG pitch) {
        const LONG remainder = value % pitch;
        return remainder < 0 ? remainder + pitch : remainder;
    };
    const POINT oldOrigin = {phase(before.x, previousSpacing.x), phase(before.y, previousSpacing.y)};
    origin = {phase(origin.x, spacing.x), phase(origin.y, spacing.y)};
    // Stored coordinates are integer 96-DPI units: scaled back above 100%, a
    // point can return one pixel away from its cell. Take the nearest cell.
    prepared.items.reserve(prepared.positions.size());
    prepared.points.reserve(prepared.positions.size());
    for (const auto &position : prepared.positions) {
        POINT point = scaleDPI(position.point);
        const LONGLONG x = nearestGridStep(static_cast<LONGLONG>(point.x) - oldOrigin.x, previousSpacing.x)
            / previousSpacing.x * spacing.x + origin.x;
        const LONGLONG y = nearestGridStep(static_cast<LONGLONG>(point.y) - oldOrigin.y, previousSpacing.y)
            / previousSpacing.y * spacing.y + origin.y;
        if (x < LONG_MIN || x > LONG_MAX || y < LONG_MIN || y > LONG_MAX) return E_INVALIDARG;
        POINT actual = {};
        result = view->GetItemPosition(position.id, &actual);
        if (!current()) return E_ABORT;
        if (FAILED(result)) continue; // No longer displayed; do not move another item in its place.
        if (actual.x == x && actual.y == y) continue;
        prepared.items.push_back(position.id);
        prepared.points.push_back({static_cast<LONG>(x), static_cast<LONG>(y)});
    }
    prepared.ready = true;
    return applySavedIconPositions(view, prepared, current);
}

HRESULT restoreIconPositions(IFolderView *view, const std::vector<uint8_t> &bytes,
        const std::function<bool()> &current) {
    PreparedIconPositions prepared;
    const HRESULT result = prepareIconPositions(view, bytes, current, prepared);
    return FAILED(result) ? result : applySavedIconPositions(view, prepared, current);
}
} // namespace filespacer
