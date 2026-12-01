#include <common.h>
#include <windows.h>
#include <shlobj.h>
#include <shellapi.h>
#include <commctrl.h>
#include <atlbase.h>
#include <atomic>
#include <cstdio>
#include <memory>
#include <stdexcept>
#include <vector>

namespace {
HANDLE entered = nullptr, release = nullptr, returned = nullptr;
DWORD ownerThread = 0;
std::atomic<DWORD> extractionThread{0};
std::atomic<unsigned> extractions{0};
unsigned pings = 0;
const UINT ping = WM_APP + 100;

// Hold the actual extraction boundary independently of the workstation's disks
// or installed overlays. Everything else uses the real production helper and SDK.
DWORD_PTR gatedFileInfo(LPCWSTR path, DWORD attributes, SHFILEINFOW *info, UINT size, UINT flags) {
    extractionThread.store(GetCurrentThreadId());
    ++extractions;
    SetEvent(entered);
    if (WaitForSingleObject(release, 15000) != WAIT_OBJECT_0) return 0;
    const DWORD_PTR result = SHGetFileInfoW(path, attributes, info, size, flags);
    SetEvent(returned);
    return result;
}
}
#define SHGetFileInfoW gatedFileInfo
#include "ShellMenuIcons.h"
#undef SHGetFileInfoW

namespace {
void require(bool value, const char *message) {
    if (!value) throw std::runtime_error(message);
}
LRESULT CALLBACK receive(HWND window, UINT message, WPARAM wp, LPARAM lp) {
    if (message == ping) { ++pings; return 0; }
    return DefWindowProcW(window, message, wp, lp);
}
void pump() {
    MSG message;
    while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
}
template<typename Predicate> void until(Predicate done, const char *failure) {
    const ULONGLONG deadline = GetTickCount64() + 10000;
    while (!done()) {
        require(GetTickCount64() < deadline, failure);
        MsgWaitForMultipleObjectsEx(0, nullptr, 20, QS_ALLINPUT, MWMO_INPUTAVAILABLE);
        pump();
    }
}
std::vector<std::shared_ptr<ITEMIDLIST>> targets() {
    CComHeapPtr<ITEMIDLIST> desktop;
    require(SUCCEEDED(SHGetSpecialFolderLocation(nullptr, CSIDL_DESKTOP, &desktop)), "Desktop PIDL unavailable");
    // A command gap must not shift later icon identifiers.
    return {{}, std::shared_ptr<ITEMIDLIST>(desktop.Detach(), &CoTaskMemFree)};
}
HBITMAP bitmap(HMENU menu, UINT command) {
    MENUITEMINFOW info = {sizeof(info)};
    info.fMask = MIIM_BITMAP;
    require(!!GetMenuItemInfoW(menu, command, FALSE, &info), "Menu item unavailable");
    return info.hbmpItem;
}
void check(bool closeOwner) {
    ResetEvent(entered); ResetEvent(release); ResetEvent(returned);
    extractionThread.store(0); extractions.store(0); pings = 0;
    const HWND owner = CreateWindowExW(0, L"FileSpacer.MenuIconTest", L"", 0,
        0, 0, 0, 0, HWND_MESSAGE, nullptr, GetModuleHandleW(nullptr), nullptr);
    const HWND sibling = CreateWindowExW(0, L"FileSpacer.MenuIconTest", L"", 0,
        0, 0, 0, 0, HWND_MESSAGE, nullptr, GetModuleHandleW(nullptr), nullptr);
    require(owner && sibling && GetWindowThreadProcessId(owner, nullptr) == ownerThread
        && GetWindowThreadProcessId(sibling, nullptr) == ownerThread, "Same-thread receivers unavailable");
    HMENU menu = CreatePopupMenu();
    require(menu && AppendMenuW(menu, MF_STRING, 12, L"Desktop"), "Menu creation failed");
    std::weak_ptr<ITEMIDLIST> workerLifetime;
    try {
        filespacer::ShellMenuIcons icons;
        auto requests = targets();
        workerLifetime = requests.back();
        icons.startItems(owner, menu, 16, std::move(requests), 11);
        until([] { return WaitForSingleObject(entered, 0) == WAIT_OBJECT_0; }, "Worker did not enter extraction");
        require(extractionThread.load() != ownerThread && extractions.load() == 1,
            "Extraction ran on the owner or processed the command gap");
        require(WaitForSingleObject(release, 0) == WAIT_TIMEOUT, "Extraction gate was not held");
        const HBITMAP placeholder = bitmap(menu, 12);
        require(placeholder != nullptr, "Icon column was not reserved before completion");
        require(!!PostMessageW(sibling, ping, 0, 0), "Sibling ping failed");
        until([] { return pings == 1; }, "Sibling messages stalled behind icon extraction");
        require(WaitForSingleObject(returned, 0) == WAIT_TIMEOUT, "Extraction completed before responsiveness check");
        if (closeOwner) {
            require(!!DestroyWindow(owner), "Owner close failed");
            // A late bitmap must never be attached through an expired owner.
            require(!!DestroyMenu(menu), "Menu close failed");
            menu = nullptr;
        }
        SetEvent(release);
        until([] { return WaitForSingleObject(returned, 0) == WAIT_OBJECT_0; }, "Gated native extraction did not return");
        if (!closeOwner) {
            until([&] { return bitmap(menu, 12) != placeholder; }, "Completed icon did not reach its original command");
            require(GetMenuItemCount(menu) == 1, "Icon completion changed menu commands");
        }
        icons.stop();
        if (menu) { require(!!DestroyMenu(menu), "Menu cleanup failed"); menu = nullptr; }
    } catch (...) {
        SetEvent(release);
        if (menu) DestroyMenu(menu);
        if (IsWindow(owner)) DestroyWindow(owner);
        DestroyWindow(sibling);
        throw;
    }
    until([&] { return workerLifetime.expired(); }, "Cancelled worker retained its owned PIDL/resources");
    if (IsWindow(owner)) require(!!DestroyWindow(owner), "Owner cleanup failed");
    require(!!DestroyWindow(sibling), "Sibling cleanup failed");
    pump();
    std::printf("PASS: gated production icon worker, same-STA sibling dispatch, %s\n",
        closeOwner ? "owner and menu closed before completion" : "original command and icon completion preserved");
}
void checkSaturation() {
    ResetEvent(release);
    extractions.store(0);
    std::vector<std::weak_ptr<ITEMIDLIST>> lifetimes;
    for (unsigned index = 0; index < 5; ++index) {
        const HWND owner = CreateWindowExW(0, L"FileSpacer.MenuIconTest", L"", 0,
            0, 0, 0, 0, HWND_MESSAGE, nullptr, GetModuleHandleW(nullptr), nullptr);
        HMENU menu = CreatePopupMenu();
        require(owner && menu && AppendMenuW(menu, MF_STRING, 12, L"Desktop"), "Saturation receiver unavailable");
        {
            filespacer::ShellMenuIcons icons;
            auto requests = targets();
            lifetimes.push_back(requests.back());
            icons.startItems(owner, menu, 16, std::move(requests), 11);
            if (index < 4)
                until([&] { return extractions.load() == index + 1; }, "Admitted icon worker did not reach gate");
            require(bitmap(menu, 12) != nullptr && GetMenuItemCount(menu) == 1,
                "Saturation removed a command or its reserved icon column");
            icons.stop();
            DestroyMenu(menu);
        }
        DestroyWindow(owner);
    }
    require(extractions.load() == 4 && lifetimes.back().expired(),
        "Cancelled extractions allowed unbounded new workers");
    SetEvent(release);
    until([&] {
        for (const auto &lifetime : lifetimes) if (!lifetime.expired()) return false;
        return true;
    }, "Saturated icon workers did not release their slots/resources");
    require(extractions.load() == 4, "Refused optional extraction ran after capacity returned");
    std::puts("PASS: four held icon workers, fifth skipped without command loss, late resource cleanup");
}
}
int wmain() {
    if (FAILED(OleInitialize(nullptr))) return 2;
    INITCOMMONCONTROLSEX controls = {sizeof(controls), ICC_STANDARD_CLASSES};
    InitCommonControlsEx(&controls);
    ownerThread = GetCurrentThreadId();
    entered = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    release = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    returned = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    int result = 0;
    try {
        require(entered && release && returned, "Gate events unavailable");
        WNDCLASSW type = {};
        type.hInstance = GetModuleHandleW(nullptr);
        type.lpfnWndProc = receive;
        type.lpszClassName = L"FileSpacer.MenuIconTest";
        require(!!RegisterClassW(&type), "Receiver class unavailable");
        check(false);
        check(true);
        checkSaturation();
        check(false); // Capacity is reusable after the held calls finish.
        require(!!UnregisterClassW(type.lpszClassName, type.hInstance), "Receiver class cleanup failed");
    } catch (const std::exception &error) {
        std::fprintf(stderr, "FAIL: %s\n", error.what()); result = 1;
    }
    if (release) SetEvent(release);
    if (entered) CloseHandle(entered);
    if (release) CloseHandle(release);
    if (returned) CloseHandle(returned);
    OleUninitialize();
    return result;
}
