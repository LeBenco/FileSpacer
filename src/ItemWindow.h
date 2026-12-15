#pragma once
#include <common.h>
#include "FolderStateStore.h"
#include "FolderOpeningAnimation.h"

#include "COMUtils.h"
#include "ProxyIcon.h"
#include "PathBar.h"
#include "WinUtils.h"
#include <cstdint>
#include <atomic>
#include <memory>
#include <type_traits>
#include <string>
#include <vector>
#include <windows.h>
#include <shobjidl.h>
#include <atlbase.h>

namespace filespacer {

enum class FolderOpenResult;
struct ItemValidation;
struct FolderOpenPreparation;
struct FolderOpenOptions;
struct ShellItemMenu;

// Only copied identifiers/text cross the worker boundary, never a window's COM interfaces.
struct NavigationMenuRequest {
    static std::atomic<unsigned> active[2];
    struct Entry {
        std::wstring name, path;
        std::shared_ptr<ITEMIDLIST> item;
        UINT command = 0;
    };
    SRWLOCK lock = SRWLOCK_INIT;
    HWND owner = nullptr;
    UINT token = 0;
    POINT point = {};
    bool quickAccess = false;
    bool admitted = false;
    std::atomic_bool cancelled{false}, ready{false};
    std::shared_ptr<ITEMIDLIST> root;
    std::vector<Entry> entries;
    HRESULT result = S_OK;
    UINT stage = 0;
    ~NavigationMenuRequest() { if (admitted) active[quickAccess ? 1 : 0].fetch_sub(1); }
};

class ItemWindow : public WindowImpl, public UnknownImpl {
    friend FolderOpenResult openFolderWindow(IShellItem *, HMONITOR, int, const ClosedWindow *, HWND, const RECT *, const FolderOpenPreparation *, CComPtr<ItemWindow> *);
    friend ProxyIcon;
protected:
    static HACCEL accelTable;
    static int CAPTION_HEIGHT;
    static int cascadeSize();

public:
    static CComPtr<ItemWindow> activeWindow;

    static void init();
    static void uninit();

    static void flashWindow(HWND hwnd);
    static void expireFolderState(HWND hwnd);
    static UINT settingsChangedMessage;
    static UINT closeDescendantsMessage;
    // Posted by validateItem's worker, possibly after this window is gone, so
    // registered rather than WM_USER-based: a window of another class that
    // reused the HWND ignores it. WPARAM: nonzero if the file-system path
    // still exists, LPARAM: the token of the check that was asked.
    static UINT itemValidatedMessage;
    static ItemWindow *fromChildWindow(HWND window);

    ItemWindow(IShellItem *item, const std::wstring &identity);

    virtual SIZE requestedSize();
    virtual RECT requestedRect(HMONITOR preferMonitor, HWND source = nullptr); // called for root windows

    void close(bool remember = true);
    void setForeground();

    // attempt to relocate item if it has been renamed, moved, or deleted
    // return true if item has not changed
    bool resolveItem();
    bool itemUnreachable(HRESULT validation, ITEMIDLIST *target);

    virtual bool handleTopLevelMessage(MSG *msg);

    CComPtr<IShellItem> item;

protected:
    enum UserMessage {
        // WPARAM: 0, LPARAM: 0
        MSG_UPDATE_ICONS = WM_USER,
        // Shared ancestor receiver; see SHChangeNotification_Lock.
        MSG_SHELL_ANCESTOR_NOTIFY = WM_USER + 1,
        // see SHChangeNotification_Lock
        MSG_SHELL_NOTIFY = WM_USER + 2, // Keep existing message IDs.
        // WPARAM: 0, LPARAM: 0
        MSG_FLASH_WINDOW,
        MSG_EXPIRE_FOLDER_STATE,
        MSG_CLOSE_AUTOMATIC,
        MSG_LAST
    };
    LRESULT handleMessage(UINT message, WPARAM wParam, LPARAM lParam) override;

    virtual SIZE defaultSize() const = 0;
    virtual const wchar_t * appUserModelID() const;
    virtual bool isFolder() const;
    virtual DWORD windowStyle() const;
    virtual DWORD windowExStyle() const;
    bool useCustomFrame() const override;

#if 0 // Deferred until FileSpacer has its own public services.
    virtual const wchar_t * helpURL() const;
#endif


    virtual void updateWindowPropStore(IPropertyStore *propStore);
    static void propStoreWriteString(IPropertyStore *propStore,
        const PROPERTYKEY &key, const wchar_t *value);

    // A COM reference keeps this object alive, not its native window or view.
    // External COM/Win32 calls may reenter and change this state before returning.
    bool isWindowOperational() const { return hwnd != nullptr && !closing && !closePending; }
    void hideWhileClosing() {
        closePending = true;
        RemovePropW(hwnd, identityProperty.c_str());
        ShowWindow(hwnd, SW_HIDE);
    }
    bool closePending = false;

    bool stateLocked = false;
    bool updateStateLock();
    void toggleStateLock(bool replaceReference = false);
    bool loadFolderState();
    FolderState &getSavedFolderState() { return savedState; }
    const std::string &getFolderStateKey() const { return stateKey; }
    void persistViewState();
    virtual uint32_t captureViewState(uint32_t mask);
    void stateStorageError();
    void recordFolderAccess(HRESULT result);
    void recheckNetworkRoot();
    void viewStateDirty(uint32_t mask);
    void viewStateClean(uint32_t mask);


    // general window commands
    virtual RECT windowBody();

    // message callbacks
    virtual void onCreate();
    virtual void onCreateContent() {}
    virtual bool onCloseRequest(); // return false to block close (probably a bad idea)
    virtual std::vector<uint8_t> captureReopenViewState() { return {}; }
    virtual void onDestroy();
    virtual bool onCommand(WORD command);
    virtual LRESULT onDropdown(int command, POINT pos);
    virtual bool onControlCommand(HWND controlHwnd, WORD notif);
    virtual LRESULT onNotify(NMHDR *nmHdr);
    virtual void onActivate(WORD state, HWND prevWindow);
    virtual void onShellItemMenuClosed(const ShellItemMenu &request);
    virtual void onSize(SIZE size);
    virtual void onSettingsChanged();
    virtual void onPaint(PAINTSTRUCT paint);

    PathBar pathBar;

    static TBBUTTON makeToolbarButton(const wchar_t *text, WORD command, BYTE style,
        BYTE state = TBSTATE_ENABLED);
    virtual void addToolbarButtons(HWND tb);
    HWND getCommandToolbar() const { return cmdToolbar; }
    HWND getQuickAccessToolbar() const { return quickAccessToolbar; }
    int getNavigationToolbarWidth() const;
    virtual int getToolbarTooltip(WORD command);

    virtual void trackContextMenu(POINT pos);

    HWND getToolbarMenuOwner() const;
    HWND getViewMenuOwner() const { return viewMenuOwner; }
	int trackContextMenu(POINT pos, HMENU menu, HWND owner = nullptr);

    void openChild(IShellItem *childItem, bool closeSource, const RECT *openingOrigin = nullptr);
    FolderOpenOptions childOpenOptions(bool closeSource, const RECT *openingOrigin = nullptr) const;
    void openParent(bool closeSource);
    // Whether a part of the view state still waits to be saved.
    bool viewStateIsDirty(uint32_t mask) const { return (dirtyViewState & mask) != 0; }

    virtual IDispatch * getShellViewDispatch();
    void onViewReady();
    virtual void onItemChanged();
    virtual void refresh();

    void deleteProxy();
    CMINVOKECOMMANDINFOEX makeInvokeInfo(int cmd, POINT point);

    CComHeapPtr<wchar_t> title;


    // Set once the frame change that follows WM_CREATE has given the client
    // area its final height: content created before it must compensate.
    bool frameApplied = false;

    // for handling delayed context menu messages while open (eg. for Open With menu)
    CComQIPtr<IContextMenu2> contextMenu2;
    CComQIPtr<IContextMenu3> contextMenu3;

    std::shared_ptr<NavigationMenuRequest> navigationMenu;
    bool showingNavigationMenu = false; // UI-only: distinguishes a popup from a pending result.
    struct UnhookMenuForeground {
        void operator()(std::remove_pointer_t<HWINEVENTHOOK> *hook) const { if (hook) UnhookWinEvent(hook); }
    };
    std::unique_ptr<std::remove_pointer_t<HWINEVENTHOOK>, UnhookMenuForeground> shellMenuForegroundHook;
    bool shellMenuSourceInactive = false; // UI-only: activation messages may follow completion.
    static void CALLBACK shellMenuForegroundChanged(HWINEVENTHOOK hook, DWORD, HWND, LONG, LONG, DWORD, DWORD);
    std::shared_ptr<ShellItemMenu> shellItemMenu;
    void startShellItemMenu();
    void cancelShellItemMenu(bool restoreFocus = true);
    bool prepareNavigationMenu(bool quickAccess, POINT point = {});
    void cancelNavigationMenu();

private:
    bool create(RECT rect, int showCommand, const RECT *openingOrigin);
    std::unique_ptr<FolderOpeningAnimation> openingAnimation;
    bool deferContentCreation = false;
    virtual const wchar_t * className() const;

    bool centeredProxy() const; // requires useCustomFrame() == true

    void fakeDragMove();
    bool normalWindowRect(RECT *rect) const;
    void recordGeometry();
    void autoSizeProxy(LONG width);
    void layoutToolbarRow(int width);
    LRESULT hitTestNCA(POINT cursor);


    // Activation revalidates the item; a file-system path is checked off the UI
    // thread (and a moved target searched for there), one check in flight per
    // window, and the result reaches handleMessage with a process-wide token
    // (an HWND can be reused). A change of item drops the check in flight.
    void validateItem(bool refreshAfter = false);
    static VOID CALLBACK validateItemPath(PTP_CALLBACK_INSTANCE instance, void *context);
    bool validationPending = false;
    UINT validationToken = 0;
    std::shared_ptr<ItemValidation> pendingValidation; // Shared with the worker, which never touches the window.

    void updateTaskbar(); // Properties belong to the visible folder window.

    // folder windows are registered with the Shell
    void registerShellWindow();
    void unregisterShellWindow();

    void registerShellNotify();
    void unregisterShellNotify();
    static LRESULT CALLBACK ancestorNotifyProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam);
    void handleShellChange(LONG event, PCIDLIST_ABSOLUTE oldID,
        PCIDLIST_ABSOLUTE newID, bool ancestorNotification);

    void itemMoved(IShellItem *newItem);

    void openParentMenu();

    std::vector<std::wstring> getParentWindowProperties();
    void openCaptionMenu(POINT pos);
    void executeCaptionCommand(WORD command);
    void openProxyProperties();
    void openProxyContextMenu();
    void proxyRename(const wchar_t *name);

    CComPtr<IShellLink> link;
    std::string stateKey;
    std::string pendingMoveKey; // Previous key whose row could not be moved yet.
    FolderState savedState;
    ClosedWindow closingWindow;
    bool stateLoaded = false;
    bool closingStoreWaited = false;
    bool deleted = false; // The item is gone: never recreate its state nor revalidate it.
    uint32_t dirtyViewState = 0; // FolderState::Part flags

    std::wstring identityProperty;
    std::wstring networkRoot;
    bool ntfsIdentity = false;
    RECT lastNormalRect = {};
    bool geometryKnown = false;
    bool lastMaximized = false;
    bool windowLifetime = false;

    ProxyIcon proxyIcon;
    HWND toolbarRebar = nullptr, toolbarHost = nullptr;
    HWND toolbarMenuOwner = nullptr;
    HWND viewMenuOwner = nullptr;
    HWND parentToolbar = nullptr, cmdToolbar = nullptr;
    HWND quickAccessToolbar = nullptr;
    long shellWindowCookie = 0;
    ULONG shellNotifyID = 0;
    uint64_t shellNotifyGeneration = 0;
    CComHeapPtr<ITEMIDLIST> notifyItemID;

    bool firstActivate = false, closing = false;
    bool taskbarGrouped = false; // Refreshed when settings are applied.
    bool taskbarPinningSet = false;

    SRWLOCK iconLock = SRWLOCK_INIT;
    HICON iconLarge = nullptr, iconSmall = nullptr;
    // Replaced by the icon thread while the window thread may still be setting
    // them: destroyed by the window thread once it has set their replacements.
    std::vector<HICON> retiredIcons;
    std::wstring taskbarAppID; // UI thread; also used by SHAddToRecentDocs
    std::wstring taskbarIconResource; // protected by iconLock, like the icons

    class IconThread : public StoppableThread {
    public:
        IconThread(IShellItem *item, ItemWindow *callbackWindow);
    protected:
        void run() override;
    private:
        CComHeapPtr<ITEMIDLIST> itemIDList;
        ItemWindow *callbackWindow;
    };
    CComPtr<IconThread> iconThread;

};

} // namespace

