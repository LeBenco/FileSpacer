#pragma once
#include <common.h>

#include "ItemWindow.h"
#include <ExDisp.h>
#include <functional>

namespace filespacer {

enum class FolderOpenResult { Failed, Created, Activated, ActivatedSource, Pending, OpenedExternally };
struct FolderOpenPreparation {
    std::shared_ptr<ITEMIDLIST> item;
    std::wstring identity;
    std::wstring failurePath;
    std::wstring driveRoot;
    HRESULT accessResult = S_OK;
    SFGAOF attributes = 0;
    bool controlPanel = false;
};
// Recreate the input in the worker's own apartment before calling this helper.
HRESULT prepareFolderOpen(IShellItem *item, FolderOpenPreparation *prepared,
    const std::atomic_bool *cancel = nullptr);
struct FolderOpenOptions {
    HWND owner = nullptr;
    HMONITOR monitor = nullptr;
    int showCmd = SW_SHOWNORMAL;
    bool closeSource = false, retryPath = false, restore = false, foldersOnly = false;
    bool navigation = false, parent = false;
    // Hover requests own only windows they actually created on the UI thread.
    std::function<void(ItemWindow *)> onTemporaryWindow;
    std::shared_ptr<ITEMIDLIST> item;
    std::shared_ptr<ITEMIDLIST> relativeTo;
    bool relativePath = false;
    std::shared_ptr<std::atomic_bool> cancelled;
    RECT origin = {};
    ClosedWindow reopening;
};
std::wstring driveErrorMessage(const std::wstring &root, HRESULT result);
// The last argument contains a localized drive failure, or is empty for other results.
using FolderOpenCompletion = std::function<void(FolderOpenResult, HRESULT, const std::wstring &)>;
// Main STA only. The completion and its captures always run/release on that STA.
FolderOpenResult requestFolderOpen(IShellItem *item, const wchar_t *path,
    const FolderOpenOptions &options = {}, FolderOpenCompletion completion = {});
bool cancelFolderOpens(HWND owner);
void cancelAllFolderOpens();
void uninitFolderOpens();
HANDLE folderOpenCompletionEvent(); // Borrowed by the main message loop.
bool takeFolderOpenCompletion(MSG &message);
// Shared folder open path; Control Panel roots are delegated to Windows.
// Other items must have SFGAO_FOLDER and use the spatial window creation path.
FolderOpenResult openFolderWindow(IShellItem *item, HMONITOR monitor, int showCmd,
    const ClosedWindow *reopening = nullptr, HWND replacingWindow = nullptr,
    const RECT *openingOrigin = nullptr, const FolderOpenPreparation *prepared = nullptr,
    CComPtr<ItemWindow> *createdWindow = nullptr);
// Only offer the latest history entry when its folder has no live window.
bool canReopenClosedWindow(const ClosedWindow &window);
CComPtr<IShellItem> resolveLink(IShellItem *linkItem);
// A failed access has a usable result; navigation callbacks alone do not.
bool isFolderAccessFailure(HRESULT result);
void recordFolderPathFailure(const wchar_t *path, HRESULT result);
void recordFolderItemFailure(IShellItem *item, HRESULT result);
// displays error message if item can't be found
CComPtr<IShellItem> itemFromPath(wchar_t *path);

void debugDisplayNames(HWND hwnd, IShellItem *item);

} // namespace
