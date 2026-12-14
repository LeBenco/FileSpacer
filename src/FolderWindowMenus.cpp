// SPDX-License-Identifier: GPL-3.0-only; Copyright (C) 2026 Benco
// Based on ChromaFiler, Copyright (C) 2023 J. van't Hoog.
#include <common.h>
#include "FolderWindow.h"
#include "main.h"
#include "CreateItemWindow.h"
#include "FolderIdentity.h"
#include "ClosedWindows.h"
#include "ShellItemMenu.h"
#include "GDIUtils.h"
#include "WinUtils.h"
#include "Settings.h"
#include "UIStrings.h"
#include <shlobj.h>
#include <shellapi.h>
#include <shlwapi.h>
#include <memory>
#include <type_traits>
#include <utility>
#include <vector>

namespace filespacer {

FolderWindow::QuickAccessIconThread::QuickAccessIconThread(HWND ownerWindow, int imageSize)
        : owner(ownerWindow), iconSize(imageSize) {}

FolderWindow::QuickAccessIconThread::~QuickAccessIconThread() {
    if (bitmap)
        DeleteObject(bitmap);
}

HBITMAP FolderWindow::QuickAccessIconThread::takeBitmap() {
    AcquireSRWLockExclusive(&stopLock);
    HBITMAP result = bitmap;
    bitmap = nullptr;
    ReleaseSRWLockExclusive(&stopLock);
    return result;
}

void FolderWindow::QuickAccessIconThread::run() {
    // Extract the namespace's own icon, independently of the UI thread's COM objects.
    // Quick Access resolves to Home on Shells exposing that namespace. Use
    // the Shell's legacy Favorites image for this pinned-folders-only menu.
    // These namespace identities are empirical, not SDK known-folder IDs;
    // extraction still uses public APIs and no DLL resource position.
    const wchar_t *iconNamespace = L"shell:::{679f85cb-0220-4080-b29b-5540cc05aab6}";
    CComPtr<IShellItem> home;
    SFGAOF attributes = 0;
    if (SUCCEEDED(SHCreateItemFromParsingName(
            L"shell:::{F874310E-B6B7-47DC-BC84-B9E6B38F5903}", nullptr,
            IID_PPV_ARGS(&home))) && SUCCEEDED(home->GetAttributes(SFGAO_FOLDER, &attributes))
            && (attributes & SFGAO_FOLDER))
        iconNamespace = L"shell:::{323CA680-C24D-4099-B94D-446DD2D7249E}";
    CComPtr<IShellItem> quickAccess;
    HBITMAP image = nullptr;
    if (FAILED(SHCreateItemFromParsingName(
            iconNamespace, nullptr, IID_PPV_ARGS(&quickAccess)))
            || FAILED(quickAccess->GetAttributes(SFGAO_FOLDER, &attributes))
            || !(attributes & SFGAO_FOLDER))
        return;
    CComHeapPtr<ITEMIDLIST> idList;
    SHFILEINFO fileInfo = {};
    if (SUCCEEDED(SHGetIDListFromObject(quickAccess, &idList))) {
        SHGetFileInfoW(reinterpret_cast<LPCWSTR>(static_cast<ITEMIDLIST *>(idList)),
            0, &fileInfo, sizeof(fileInfo), SHGFI_PIDL | SHGFI_ICON | SHGFI_SMALLICON);
        if (fileInfo.hIcon) {
            image = iconToPARGB32Bitmap(fileInfo.hIcon, iconSize, iconSize);
            DestroyIcon(fileInfo.hIcon);
        }
    }
    if (!image) {
        CComQIPtr<IShellItemImageFactory> factory(quickAccess);
        if (factory && FAILED(factory->GetImage({iconSize, iconSize}, SIIGBF_ICONONLY, &image))) {
            if (image) DeleteObject(image);
            return;
        }
    }
    if (!image)
        return;
    GdiFlush(); // Complete GDI writes before the UI thread reads the bitmap pixels.
    AcquireSRWLockExclusive(&stopLock);
    if (!isStopped()) {
        bitmap = image;
        image = nullptr;
        PostMessage(owner, MSG_QUICK_ACCESS_ICON, 0, 0);
    }
    ReleaseSRWLockExclusive(&stopLock);
    if (image)
        DeleteObject(image);
}

CComPtr<IContextMenu> FolderWindow::queryBackgroundMenu(HMENU *popupMenu) {
    // newItem/openViewMenu pin the window through this helper and its cleanup.
    *popupMenu = nullptr;
    if (!isWindowOperational() || !shellView)
        return nullptr;
    CComPtr<IShellView> view = shellView;
    CComPtr<IContextMenu> contextMenu;
    if (!isWindowOperational()
            || !checkHR(view->GetItemObject(SVGIO_BACKGROUND, IID_PPV_ARGS(&contextMenu)))
            || !isWindowOperational())
        return nullptr;
    auto destroyMenu = [](HMENU handle) { checkLE(DestroyMenu(handle)); };
    std::unique_ptr<std::remove_pointer_t<HMENU>, decltype(destroyMenu)>
        menu(CreatePopupMenu(), destroyMenu);
    if (!menu || !checkHR(contextMenu->QueryContextMenu(menu.get(), 0, IDM_SHELL_FIRST,
            IDM_SHELL_LAST, CMF_OPTIMIZEFORINVOKE)) || !isWindowOperational())
        return nullptr;
    *popupMenu = menu.release(); // The caller owns the complete menu tree.
    return contextMenu;
}

void FolderWindow::newItem(const char *verb) {
    CComPtr<ItemWindow> keepAlive(this);
    if (!isWindowOperational())
        return;
    HMENU popupMenu = nullptr;
    CComPtr<IContextMenu> contextMenu = queryBackgroundMenu(&popupMenu);
    auto destroyMenu = [](HMENU handle) { checkLE(DestroyMenu(handle)); };
    std::unique_ptr<std::remove_pointer_t<HMENU>, decltype(destroyMenu)>
        menu(popupMenu, destroyMenu);
    if (!contextMenu || !isWindowOperational() || !viewHost)
        return;
    CComPtr<IFolderView2> folderView;
    auto detachSite = [](IContextMenu *handler) { checkHR(IUnknown_SetSite(handler, nullptr)); };
    std::unique_ptr<IContextMenu, decltype(detachSite)> site(nullptr, detachSite);
    // Own the installed site, not an additional reference to the menu handler.
    if (isWindowOperational() && checkHR(viewHost.currentView(IID_PPV_ARGS(&folderView)))
            && isWindowOperational()) {
        // Preserve the Shell site's selection/rename support for the new item.
        if (checkHR(IUnknown_SetSite(contextMenu, folderView)))
            site.reset(contextMenu);
    }
    if (!isWindowOperational())
        return;
    CMINVOKECOMMANDINFO info = {sizeof(info)};
    info.hwnd = hwnd;
    info.lpVerb = verb;
    checkHR(invokeViewCommand(contextMenu, &info));
}

void FolderWindow::trackContextMenu(POINT pos) {
    CComPtr<ItemWindow> keepAlive(this);
    if (!isWindowOperational() || !shellView)
        return;
    CComPtr<IShellView> view = shellView;
    if (!isWindowOperational())
        return;
    UINT contextFlags = CMF_CANRENAME | CMF_NODEFAULT;
    if (GetKeyState(VK_SHIFT) < 0)
        contextFlags |= CMF_EXTENDEDVERBS;
    CComPtr<IContextMenu> contextMenu;
    // The application menu belongs to the folder background, regardless of selection.
    if (!checkHR(view->GetItemObject(SVGIO_BACKGROUND, IID_PPV_ARGS(&contextMenu))))
        return;
    if (!isWindowOperational())
        return;
    auto destroyMenu = [](HMENU handle) { checkLE(DestroyMenu(handle)); };
    std::unique_ptr<std::remove_pointer_t<HMENU>, decltype(destroyMenu)>
        menu(CreatePopupMenu(), destroyMenu);
    if (menu && checkHR(contextMenu->QueryContextMenu(menu.get(), 0, IDM_SHELL_FIRST,
            IDM_SHELL_LAST, contextFlags)) && isWindowOperational()) {
        contextMenu2 = contextMenu;
        if (isWindowOperational())
            contextMenu3 = contextMenu;
        HWND menuOwner = getToolbarMenuOwner();
        if (!menuOwner) {
            menuOwner = hwnd;
            HWND shellViewHwnd = nullptr;
            if (isWindowOperational() && SUCCEEDED(view->GetWindow(&shellViewHwnd)) && shellViewHwnd)
                menuOwner = shellViewHwnd;
        }
        int cmd = 0;
        if (isWindowOperational()) {
            cmd = ItemWindow::trackContextMenu(pos, menu.get(), menuOwner);
        }
        contextMenu2 = nullptr;
        contextMenu3 = nullptr;
        if (isWindowOperational() && cmd >= IDM_SHELL_FIRST && cmd <= IDM_SHELL_LAST) {
            // The site and all COM temporaries finish before the final save check.
            auto invoke = [&]() {
                auto info = makeInvokeInfo(cmd - IDM_SHELL_FIRST, pos);
                CComHeapPtr<wchar_t> path;
                checkHR(item->GetDisplayName(SIGDN_DESKTOPABSOLUTEPARSING, &path));
                if (!isWindowOperational() || !viewHost)
                    return;
                info.lpDirectoryW = path;
                int pathASize = WideCharToMultiByte(CP_ACP, 0, path, -1, nullptr, 0, nullptr, nullptr);
                std::unique_ptr<char[]> pathA;
                if (checkLE(pathASize)) {
                    pathA.reset(new char[pathASize]);
                    checkLE(WideCharToMultiByte(CP_ACP, 0, path, -1,
                        pathA.get(), pathASize, nullptr, nullptr));
                    info.lpDirectory = pathA.get();
                }
                CComPtr<IFolderView2> folderView;
                auto detachSite = [](IContextMenu *handler) {
                    checkHR(IUnknown_SetSite(handler, nullptr));
                };
                std::unique_ptr<IContextMenu, decltype(detachSite)> site(nullptr, detachSite);
                if (isWindowOperational()
                        && checkHR(viewHost.currentView(IID_PPV_ARGS(&folderView)))
                        && isWindowOperational()) {
                    if (checkHR(IUnknown_SetSite(contextMenu, folderView)))
                        site.reset(contextMenu);
                }
                if (isWindowOperational()) {
                    info.hwnd = hwnd;
                    checkHR(invokeViewCommand(contextMenu, (CMINVOKECOMMANDINFO *)&info));
                }
            };
            invoke();
        }
    }
    menu.reset();
    contextMenu.Release();
    view.Release();
    if (isWindowOperational())
        scheduleStateSave();
}

void FolderWindow::openQuickAccessMenu(POINT point) {
    CComPtr<ItemWindow> keepAlive(this);
    if (!isWindowOperational() || prepareNavigationMenu(true, point)) return;
    const auto prepared = navigationMenu;
    if (!prepared || !prepared->ready.load(std::memory_order_acquire)) return;
    if (FAILED(prepared->result)) {
        MessageBox(hwnd, formatString(IDS_QUICK_ACCESS_UNAVAILABLE,
            getString(prepared->stage), static_cast<DWORD>(prepared->result)).get(),
            getString(IDS_QUICK_ACCESS), MB_OK | MB_ICONWARNING);
        return;
    }
    cancelShellItemMenu();
    const auto request = std::make_shared<ShellItemMenu>(hwnd, true, point);
    shellItemMenu = request;
    request->iconSize = GetSystemMetrics(SM_CXSMICON);
    request->emptyLabel = getString(IDS_QUICK_ACCESS_EMPTY);
    request->applicationID = appUserModelID();
    for (const auto &entry : prepared->entries)
        request->entries.push_back({entry.name, entry.path, entry.item});
    startShellItemMenu();
}

void FolderWindow::onShellItemMenuClosed(const ShellItemMenu &request) {
    if (!request.quickAccess) { ItemWindow::onShellItemMenuClosed(request); return; }
    auto unavailable = [this](UINT stage, HRESULT error) {
        if (isWindowOperational()) MessageBox(hwnd, formatString(IDS_QUICK_ACCESS_UNAVAILABLE,
            getString(stage), static_cast<DWORD>(error)).get(), getString(IDS_QUICK_ACCESS), MB_OK | MB_ICONWARNING);
    };
    if (FAILED(request.error)) {
        if (request.outcome == ShellItemMenu::NativeCommand) checkHR(request.error);
        else if (request.error != HRESULT_FROM_WIN32(ERROR_CANCELLED)) unavailable(IDS_QUICK_ACCESS_MENU, request.error);
        return;
    }
    if (request.outcome != ShellItemMenu::OpenDestination || request.destination >= request.entries.size()) return;
    CComPtr<ItemWindow> keepAlive(this);
    RECT origin = {};
    if (FolderOpeningAnimation::isEnabled()) {
        const HWND toolbar = getQuickAccessToolbar();
        if (toolbar && IsWindowVisible(toolbar)) origin = windowRect(toolbar);
    }
    const bool closeSource = settings::getKeepSourceWindowOpen() == request.controlDown;
    auto options = childOpenOptions(closeSource, IsRectEmpty(&origin) ? nullptr : &origin);
    const auto &entry = request.entries[request.destination];
    // Parsing a mapped drive again can wait for the server before showing
    // even an existing window. The menu already owns its absolute PIDL.
    if (isDriveRoot(entry.path.c_str()))
        options.item = entry.item;
    requestFolderOpen(nullptr, entry.path.c_str(), options,
        [this, keepAlive, unavailable](FolderOpenResult opened, HRESULT error, const std::wstring &detail) {
            if (opened != FolderOpenResult::Failed || error == HRESULT_FROM_WIN32(ERROR_CANCELLED)) return;
            if (detail.empty()) unavailable(IDS_QUICK_ACCESS_TARGET, error);
            else if (isWindowOperational())
                MessageBoxW(hwnd, detail.c_str(), getString(IDS_QUICK_ACCESS), MB_OK | MB_ICONERROR);
        });
}
} // namespace filespacer
