#pragma once
#include <common.h>
#include <atlbase.h>
#include <shobjidl.h>
#include <cstdint>
#include <array>
#include <functional>
#include <memory>
#include <type_traits>

namespace filespacer {
// Item count from which the accelerated selection, clearing, capture and
// restoration paths apply. Below it the ordinary Shell calls are used alone.
constexpr int SELECTION_BULK_THRESHOLD = 128;

// Nonblocking startup. Public operations are available immediately; a qualified
// private capability may be published once without changing an in-flight call.
void initializeShellSelectionClear(const wchar_t *cacheRoot = nullptr, bool background = true);
// Same thread as the initialization, before the process returns from its entry
// point: stops the background resolution and waits until its thread has exited.
// The resolution observes the request in each of its waits. No effect when none
// was started.
void stopShellSelectionClear();

// Bind once when a new view's initial presentation is ready. An unbound or
// unsupported view uses the public API. A call retains its binding through
// reentrant callbacks; reset detaches before releasing the COM references.
// A qualified classic view also handles native global-selection notifications
// in linear time; ordinary selection and unsupported contexts remain native.
class ShellSelectionClear {
public:
    void bind(IShellView *view, const std::function<bool()> &current);
    void reset();
    // Attempt a native complete-set selection. S_FALSE leaves unsupported
    // views to the caller's per-item restoration; backend choice is internal.
    HRESULT selectAll(IShellView *view, const std::function<bool()> &current) const;
    // Qualification/diagnostic observations only; not operation dispatch.
    bool accelerated() const;
    bool acceleratesSelectAll() const;
    uint64_t acceleratedSelectAllCount() const;
    bool backingBufferReleased(bool &known) const;
    // E_PENDING: called from within a global selection or deselection that
    // this binding is handling. Nothing is cleared and nothing is deferred.
    HRESULT clear(IShellView *view, const std::function<bool()> &current,
        bool *applied = nullptr) const;
private:
    struct Binding;
    std::shared_ptr<Binding> binding;
};

// The UI observes readiness without depending on discovery/cache internals.
UINT shellViewOperationsReadyMessage();
int runShellViewOperationsWorker(const wchar_t *cacheRoot = nullptr);

// Match the standard Shell icon view for this viewport and monitor.
// Pending: the reference view has not finished enumerating or placing its items.
// A given waiter then receives readyMessage (wParam = argument) at its EnumDone,
// at a later view notification if no item was placed yet, or once it cannot be
// used; asking again at that point gives the result or another Pending.
enum class ExplorerIconSpacingResult { Unchanged, AlreadyApplied, Applied, Pending };
struct IconSpacingMetrics {
    POINT standard = {}, cell = {};
    UINT unitDpi = USER_DEFAULT_SCREEN_DPI;
    HWND smallList = nullptr;
    POINT smallStandard = {}, smallApplied = {};
    UINT smallDpi = 0;

    int unitForRatio(int axis, int ratio) const;
};
ExplorerIconSpacingResult useExplorerIconSpacing(IShellView *view, const std::array<int, 2> &ratios,
    IconSpacingMetrics &metrics, const std::function<bool()> &current,
    const std::function<bool(HWND, POINT)> &beforeChange = {}, HWND waiter = nullptr, UINT readyMessage = 0,
    WPARAM argument = 0);
void stopExplorerIconSpacing();

// Native public grid alignment preserves selection, focus and placement flags.
HRESULT alignIconsToGrid(IShellView *view, bool selectedOnly,
    const std::function<bool()> &current);
struct PreparedIconPositions;
// One gesture uses the same native grid for prediction and placement. Prepare
// before entering the Shell drag loop; native grid resources stay in this layer.
class ShellIconGrid {
public:
    HRESULT prepare(IShellView *view, HWND iconControl, const std::function<bool()> &current);
    bool align(POINT &point) const;
    HRESULT apply(PreparedIconPositions &positions, const std::function<bool()> &current) const;
private:
    CComPtr<IFolderView2> folder;
    CComPtr<IUnknown> imageList;
    std::unique_ptr<std::remove_pointer<HFONT>::type, decltype(&DeleteObject)> font{nullptr, DeleteObject};
    std::unique_ptr<std::remove_pointer<HWND>::type, decltype(&DestroyWindow)> control{nullptr, DestroyWindow};
    POINT spacing = {};
    int size = 0;
    bool ready = false;
};
} // namespace filespacer
