// SPDX-License-Identifier: GPL-3.0-only; Copyright (C) 2026 Benco
#include <common.h>
#include "MenuProbeControl.h"
#include <shlobj.h>
#include <shellapi.h>
#include <shlwapi.h>
#include <atlbase.h>
#include <atomic>
#include <cstdio>
#include <stdexcept>
#include <thread>
#include <vector>

namespace {
using namespace menuProbe;
void require(bool value, const char *message) { if (!value) throw std::runtime_error(message); }
void hr(HRESULT value, const char *message) {
    if (FAILED(value)) std::fprintf(stderr, "HRESULT=%08lX: %s\n", static_cast<unsigned long>(value), message);
    require(SUCCEEDED(value), message);
}
struct UnsupportedProxy {};
std::atomic<bool> cleanupFailed{false};
struct Apartment {
    HRESULT result = OleInitialize(nullptr);
    ~Apartment() { if (SUCCEEDED(result)) OleUninitialize(); }
};
struct Registration {
    std::vector<std::wstring> roots;
    Registration() { roots.reserve(3); }
    ~Registration() {
        for (auto it = roots.rbegin(); it != roots.rend(); ++it) {
            const LSTATUS status = RegDeleteTreeW(HKEY_CURRENT_USER, it->c_str());
            if (status != ERROR_SUCCESS && status != ERROR_FILE_NOT_FOUND) cleanupFailed = true;
        }
        SHChangeNotify(SHCNE_ASSOCCHANGED, SHCNF_IDLIST, nullptr, nullptr);
    }
    void root(const std::wstring &name) {
        CRegKey existing;
        require(existing.Open(HKEY_CLASSES_ROOT, name.c_str(), KEY_READ) == ERROR_FILE_NOT_FOUND,
            "Refusing an existing association or class");
        auto path = L"Software\\Classes\\" + name;
        CRegKey created;
        DWORD disposition = 0;
        require(created.Create(HKEY_CURRENT_USER, path.c_str(), nullptr, REG_OPTION_NON_VOLATILE,
            KEY_ALL_ACCESS, nullptr, &disposition) == ERROR_SUCCESS && disposition == REG_CREATED_NEW_KEY,
            "Private registry root creation failed");
        roots.push_back(std::move(path));
    }
    void value(const std::wstring &rootName, const wchar_t *child, const wchar_t *name, const wchar_t *value) {
        CRegKey key;
        const auto path = L"Software\\Classes\\" + rootName + (child[0] ? L"\\" + std::wstring(child) : L"");
        require(key.Create(HKEY_CURRENT_USER, path.c_str()) == ERROR_SUCCESS
            && key.SetStringValue(name, value) == ERROR_SUCCESS, "Private association write failed");
    }
};
struct Session;
Session *current = nullptr; // UI-only window routing in this disposable process.
struct Session {
    HWND origin = nullptr, sibling = nullptr;
    DWORD uiThread = GetCurrentThreadId();
    int arm = 0, phase = 0;
    int popupMode = 0; // 1: independent owner; 2: owner linked to the UI origin.
    std::atomic<HWND> popupOwner{nullptr};
    std::atomic<HMENU> popupRoot{nullptr}, popupSubmenu{nullptr};
    ITEMIDLIST *pidl = nullptr; // Owned by wmain through worker completion.
    IStream *stream = nullptr; // Marshalled packet; consumed only by the worker.
    Stats *stats = nullptr;
    Handle entered, release, closed, nativeDone, controllerDone;
    std::atomic<bool> ownerClosed{false}, failure{false};
    std::atomic<int> commands{0}, rejected{0};
    std::atomic<int> physicalCommands{0};
    bool responsive = false, closedDuringGate = false;
    int commandDuringGate = 0;
    ~Session() {
        if (origin && !ownerClosed) DestroyWindow(origin);
        if (sibling) DestroyWindow(sibling);
        current = nullptr;
    }
    void fail(const char *message) {
        failure = true;
        std::fprintf(stderr, "FAIL: %s\n", message);
    }
};
void clickPoint(POINT point) {
    require(SetCursorPos(point.x, point.y) != FALSE, "Probe cursor placement failed");
    INPUT input[2] = {};
    input[0].type = input[1].type = INPUT_MOUSE;
    input[0].mi.dwFlags = MOUSEEVENTF_LEFTDOWN; input[1].mi.dwFlags = MOUSEEVENTF_LEFTUP;
    require(SendInput(_countof(input), input, sizeof(INPUT)) == _countof(input), "Probe physical click failed");
}
void clickButton(HWND parent, int id) {
    const HWND button = GetDlgItem(parent, id);
    RECT rect = {};
    require(button && GetWindowRect(button, &rect), "Probe button geometry unavailable");
    const POINT point{(rect.left + rect.right) / 2, (rect.top + rect.bottom) / 2};
    require(WindowFromPoint(point) == button, "Probe button is covered");
    clickPoint(point);
}
struct PopupState { Session &session; IContextMenu3 *handler; };
LRESULT CALLBACK popupProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam) {
    if (message == WM_NCCREATE) {
        const auto create = reinterpret_cast<CREATESTRUCTW *>(lParam);
        SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(create->lpCreateParams));
    }
    auto state = reinterpret_cast<PopupState *>(GetWindowLongPtrW(window, GWLP_USERDATA));
    if (message == WM_NCDESTROY) SetWindowLongPtrW(window, GWLP_USERDATA, 0);
    if (message == WM_CANCELMODE) { EndMenu(); return 0; }
    if (state && (message == WM_INITMENUPOPUP || message == WM_DRAWITEM
            || message == WM_MEASUREITEM || message == WM_MENUCHAR)) {
        LRESULT result = 0;
        if (SUCCEEDED(state->handler->HandleMenuMsg2(message, wParam, lParam, &result))) return result;
    }
    return DefWindowProcW(window, message, wParam, lParam);
}
HWND popupWindow(HMENU menu, DWORD thread) {
    struct Search { HMENU menu; DWORD thread; HWND found = nullptr; } search{menu, thread};
    EnumWindows([](HWND window, LPARAM parameter) -> BOOL {
        auto &target = *reinterpret_cast<Search *>(parameter);
        if (GetWindowThreadProcessId(window, nullptr) != target.thread || !IsWindowVisible(window)) return TRUE;
        wchar_t name[32] = {};
        GetClassNameW(window, name, _countof(name));
        if (lstrcmpW(name, L"#32768") != 0) return TRUE;
        MENUBARINFO info = {sizeof(info)};
        if (GetMenuBarInfo(window, OBJID_CLIENT, 0, &info) && info.hMenu == target.menu) {
            target.found = window;
            return FALSE;
        }
        return TRUE;
    }, reinterpret_cast<LPARAM>(&search));
    return search.found;
}
void clickPopup(Session &session, bool child) {
    const ULONGLONG deadline = GetTickCount64() + 10000;
    HWND popup = nullptr, owner = nullptr;
    HMENU menu = nullptr;
    while (GetTickCount64() < deadline) {
        owner = session.popupOwner.load();
        menu = child ? session.popupSubmenu.load() : session.popupRoot.load();
        if (owner && menu) popup = popupWindow(menu, GetWindowThreadProcessId(owner, nullptr));
        if (popup) break;
        Sleep(10); // Observe the actual native popup; never retry the input action.
    }
    require(popup != nullptr, "Actual native popup did not become visible");
    int index = 0;
    if (!child) {
        index = -1;
        for (int position = 0; position < GetMenuItemCount(menu); ++position)
            if (GetSubMenu(menu, position) == session.popupSubmenu.load()) { index = position; break; }
        require(index >= 0, "Controlled submenu not visible in native popup");
    }
    RECT bounds = {};
    require(GetMenuItemRect(owner, menu, static_cast<UINT>(index), &bounds) != FALSE,
        "Native menu item geometry unavailable");
    POINT point{(bounds.left + bounds.right) / 2, (bounds.top + bounds.bottom) / 2};
    DWORD process = 0;
    const HWND hit = WindowFromPoint(point);
    require(GetWindowThreadProcessId(hit, &process) == GetWindowThreadProcessId(owner, nullptr)
        && process == GetCurrentProcessId(), "Native popup input is covered or outside its worker thread");
    require(GetForegroundWindow() == owner, "Native popup owner is not foreground");
    require(SetCursorPos(point.x, point.y) != FALSE, "Native popup cursor placement failed");
    INPUT input[2] = {};
    input[0].type = input[1].type = INPUT_MOUSE;
    input[0].mi.dwFlags = MOUSEEVENTF_LEFTDOWN; input[1].mi.dwFlags = MOUSEEVENTF_LEFTUP;
    require(SendInput(_countof(input), input, sizeof(INPUT)) == _countof(input), "Native popup click failed");
}
CComPtr<IContextMenu> nativeMenu(PCIDLIST_ABSOLUTE pidl) {
    CComPtr<IShellItem> item;
    hr(SHCreateItemFromIDList(pidl, IID_PPV_ARGS(&item)), "Native item reconstruction failed");
    CComPtr<IContextMenu> menu;
    hr(item->BindToHandler(nullptr, BHID_SFUIObject, IID_PPV_ARGS(&menu)), "Native item menu binding failed");
    return menu;
}
HMENU controlledSubmenu(HMENU menu) {
    const int count = GetMenuItemCount(menu);
    for (int index = 0; index < count; ++index) {
        wchar_t text[128] = {};
        GetMenuStringW(menu, static_cast<UINT>(index), text, _countof(text), MF_BYPOSITION);
        if (lstrcmpW(text, L"FileSpacer controlled submenu") == 0) return GetSubMenu(menu, index);
    }
    return nullptr;
}
void runMenu(Session &session) {
    try {
        Apartment apartment;
        hr(apartment.result, "Menu STA initialization failed");
        CComPtr<IContextMenu> menu;
        if (session.arm == 1) {
            IStream *packet = session.stream;
            session.stream = nullptr;
            hr(CoGetInterfaceAndReleaseStream(packet, IID_PPV_ARGS(&menu)), "Menu proxy unmarshalling failed");
        } else menu = nativeMenu(session.pidl);
        const auto destroy = [](HMENU value) { if (value) DestroyMenu(value); };
        const std::unique_ptr<std::remove_pointer<HMENU>::type, decltype(destroy)> popup(CreatePopupMenu(), destroy);
        require(!!popup, "Native menu allocation failed");
        const HRESULT query = menu->QueryContextMenu(popup.get(), 0, 1, 0x7fff, CMF_NORMAL | CMF_ITEMMENU);
        hr(query, "Native menu construction failed");
        HMENU submenu = controlledSubmenu(popup.get());
        require(submenu != nullptr, "Registered extension was not merged by the native Shell");
        UINT selected = 0;
        CComQIPtr<IContextMenu3> popupHandler;
        HWND owner = nullptr;
        PopupState popupState{session, nullptr};
        const auto destroyWindow = [&popupState](HWND value) {
            if (GetWindowThreadProcessId(value, nullptr) == GetCurrentThreadId()
                    && GetWindowLongPtrW(value, GWLP_USERDATA) == reinterpret_cast<LONG_PTR>(&popupState))
                DestroyWindow(value);
        };
        std::unique_ptr<std::remove_pointer<HWND>::type, decltype(destroyWindow)> ownedWindow(nullptr, destroyWindow);
        if (session.popupMode) {
            popupHandler = menu;
            require(!!popupHandler, "Native popup message interface unavailable");
            popupState.handler = popupHandler;
            WNDCLASSW type = {};
            type.hInstance = GetModuleHandleW(nullptr); type.lpfnWndProc = popupProc;
            type.lpszClassName = L"FileSpacer Independent Menu Probe";
            require(RegisterClassW(&type) != 0, "Native popup owner class unavailable");
            owner = CreateWindowExW(WS_EX_TOOLWINDOW, type.lpszClassName, L"FileSpacer menu probe", WS_POPUP,
                200, 300, 0, 0, session.popupMode == 2 ? session.origin : nullptr,
                nullptr, type.hInstance, &popupState);
            require(owner != nullptr, "Native popup owner allocation failed");
            ownedWindow.reset(owner);
            session.popupRoot = popup.get(); session.popupSubmenu = submenu; session.popupOwner = owner;
            require(SetForegroundWindow(owner) != FALSE, "Native popup foreground request failed");
            selected = TrackPopupMenuEx(popup.get(), TPM_RETURNCMD | TPM_RIGHTBUTTON, 200, 300, owner, nullptr);
            PostMessageW(owner, WM_NULL, 0, 0);
        }
        if (session.phase == 2 && !session.popupMode) {
            CComQIPtr<IContextMenu3> messages(menu);
            require(!!messages, "Native menu does not expose IContextMenu3");
            LRESULT result = 0;
            // Host forwarding at the documented boundary, not a physical popup.
            hr(messages->HandleMenuMsg2(WM_INITMENUPOPUP, reinterpret_cast<WPARAM>(submenu), 0, &result),
                "Native submenu initialization failed");
        } else if (session.phase == 3) {
            const UINT id = GetMenuItemID(submenu, 0);
            require(id != static_cast<UINT>(-1) && id > 0, "Controlled command identifier missing");
            if (session.popupMode) require(selected == id, "Actual native popup selected another command");
            wchar_t verb[128] = {};
            const LONG before = session.stats->commandStringCalls;
            const HRESULT verbResult = menu->GetCommandString(id - 1, GCS_VERBW, nullptr,
                reinterpret_cast<char *>(verb), _countof(verb));
            std::printf("CANONICAL arm=%d result=%08lX matches=%d handlerCalls=%ld\n", session.arm,
                static_cast<unsigned long>(verbResult), lstrcmpW(verb, L"filespacercontrolled") == 0,
                session.stats->commandStringCalls - before);
            // The deliberately UI-owned proxy is an unsuitable control. Record
            // its verb limitation separately; numeric invocation still probes
            // where the actual handler executes. Both native-owning arms must
            // retain the exact canonical verb.
            if (session.arm != 1) {
                hr(verbResult, "Controlled canonical verb missing");
                require(lstrcmpW(verb, L"filespacercontrolled") == 0, "Native command offset changed");
            }
            CMINVOKECOMMANDINFOEX info = {sizeof(info)};
            info.fMask = CMIC_MASK_UNICODE; // Synchronous fixture; no ASYNCOK claim.
            info.lpVerb = MAKEINTRESOURCEA(id - 1);
            info.lpVerbW = MAKEINTRESOURCEW(id - 1);
            info.nShow = SW_SHOWNORMAL;
            hr(menu->InvokeCommand(reinterpret_cast<CMINVOKECOMMANDINFO *>(&info)), "Native command invocation failed");
        }
        // All native interfaces and HMENUs are released on this apartment.
    } catch (const std::exception &error) { session.fail(error.what()); }
    if (!PostMessageW(session.sibling, resultMessage, 0, 0)) session.fail("UI result delivery failed");
    SetEvent(session.nativeDone.get());
}
LRESULT CALLBACK windowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam) {
    if (!current) return DefWindowProcW(window, message, wParam, lParam);
    if (message == WM_ACTIVATE && window == current->origin && current->popupMode)
        std::printf("ORIGIN_ACTIVATE state=%u next=%p worker=%p foreground=%p\n", LOWORD(wParam),
            reinterpret_cast<HWND>(lParam), current->popupOwner.load(), GetForegroundWindow());
    if (message == WM_CREATE) {
        CreateWindowW(L"BUTTON", L"Respond", WS_VISIBLE | WS_CHILD, 20, 35, 120, 30,
            window, reinterpret_cast<HMENU>(100), GetModuleHandleW(nullptr), nullptr);
        return 0;
    }
    if (message == WM_COMMAND && LOWORD(wParam) == 100) {
        ++current->physicalCommands;
        SetWindowTextW(window, L"Physical button processed");
        return 0;
    }
    if (message == runMessage) { runMenu(*current); return 0; }
    if (message == pingMessage) return 17;
    if (message == commandMessage) {
        SetWindowTextW(window, L"Command processed while the menu handler is held");
        current->commands = 23;
        return 0;
    }
    if (message == resultMessage) {
        if (current->ownerClosed) ++current->rejected;
        else current->fail("Result published before the queued origin closure");
        return 0;
    }
    if (message == WM_CLOSE) { DestroyWindow(window); return 0; }
    if (message == WM_NCDESTROY && window == current->origin) {
        current->ownerClosed = true;
        if (current->popupOwner) PostMessageW(current->popupOwner, WM_CANCELMODE, 0, 0);
        SetEvent(current->closed.get());
    }
    return DefWindowProcW(window, message, wParam, lParam);
}
void control(Session &session) {
    try {
        if (session.popupMode) {
            clickPopup(session, false);
            if (session.phase == 3) clickPopup(session, true);
        }
        require(WaitForSingleObject(session.entered.get(), 20000) == WAIT_OBJECT_0,
            "The real registered handler did not enter the requested gate");
        require(session.stats->executingThread != 0, "Handler thread was not recorded");
        const bool independent = session.arm == 2;
        require((static_cast<DWORD>(session.stats->executingThread) != session.uiThread) == independent,
            "Handler executed on an unexpected apartment");
        if (session.popupMode) {
            clickButton(session.sibling, 100);
            const ULONGLONG deadline = GetTickCount64() + 700;
            while (!session.physicalCommands && GetTickCount64() < deadline) Sleep(10);
            std::printf("PHYSICAL mode=%d phase=%d command=%d foreground=%p capture=%p\n", session.popupMode,
                session.phase, session.physicalCommands.load(), GetForegroundWindow(), GetCapture());
            if (session.popupMode == 1) require(session.physicalCommands == 1,
                "Independent popup did not preserve real sibling button input");
        }
        DWORD_PTR reply = 0;
        session.responsive = SendMessageTimeoutW(session.sibling, pingMessage, 0, 0,
            SMTO_ABORTIFHUNG | SMTO_BLOCK, 500, &reply) != 0 && reply == 17;
        require(PostMessageW(session.sibling, commandMessage, 0, 0) != FALSE, "Sibling command post failed");
        require(PostMessageW(session.origin, WM_CLOSE, 0, 0) != FALSE, "Origin close post failed");
        session.closedDuringGate = WaitForSingleObject(session.closed.get(), 700) == WAIT_OBJECT_0;
        session.commandDuringGate = session.commands.load();
        const bool observedBefore = session.responsive;
        session.responsive = SendMessageTimeoutW(session.sibling, pingMessage, 0, 0,
            SMTO_ABORTIFHUNG | SMTO_BLOCK, 500, &reply) != 0 && reply == 17 && observedBefore;
        std::printf("POPUP mode=%d reply=%d closed=%d command=%d\n", session.popupMode,
            session.responsive, session.closedDuringGate, session.commandDuringGate);
        if (session.popupMode != 2) require(session.responsive == independent && session.closedDuringGate == independent
            && (session.commandDuringGate == 23) == independent,
            "Blocked-handler UI behavior differs from the observed ownership model");
    } catch (const std::exception &error) { session.fail(error.what()); }
    // Always release the controlled dependency, including assertion failures.
    SetEvent(session.release.get());
    if (session.popupMode && session.popupOwner) PostMessageW(session.popupOwner, WM_CANCELMODE, 0, 0);
    if (WaitForSingleObject(session.nativeDone.get(), 20000) != WAIT_OBJECT_0)
        session.fail("Native menu did not finish after release");
    SetEvent(session.controllerDone.get());
}
void pumpUntil(Session &session) {
    while (WaitForSingleObject(session.controllerDone.get(), 0) != WAIT_OBJECT_0) {
        HANDLE event = session.controllerDone.get();
        const DWORD wait = MsgWaitForMultipleObjectsEx(1, &event, 30000, QS_ALLINPUT, MWMO_INPUTAVAILABLE);
        if (wait == WAIT_FAILED || wait == WAIT_TIMEOUT) {
            session.fail("UI observation watchdog expired");
            SetEvent(session.release.get());
        }
        MSG message = {};
        while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) {
            TranslateMessage(&message);
            DispatchMessageW(&message);
        }
    }
}
}
int wmain(int argc, wchar_t **argv) {
    if (argc != 6 && argc != 7) return 2;
    int code = 0;
    try {
        Apartment apartment;
        hr(apartment.result, "UI STA initialization failed");
        const std::wstring token = argv[5];
        require(!token.empty() && token.find_first_not_of(L"0123456789abcdef-") == std::wstring::npos,
            "Invalid private association token");
        const std::wstring extension = L".fspmenuprobe-" + token;
        const std::wstring progid = L"FileSpacer.MenuStallProbe." + token;
        const std::wstring clsid = std::wstring(L"CLSID\\") + clsidText;
        Registration registration;
        registration.root(clsid);
        registration.root(progid);
        registration.root(extension);
        registration.value(clsid, L"InprocServer32", nullptr, argv[1]);
        registration.value(clsid, L"InprocServer32", L"ThreadingModel", L"Apartment");
        registration.value(progid, L"shellex\\ContextMenuHandlers\\ControlledStall", nullptr, clsidText);
        registration.value(extension, L"", nullptr, progid.c_str());
        SHChangeNotify(SHCNE_ASSOCCHANGED, SHCNF_IDLIST, nullptr, nullptr);
        const std::wstring fixture = std::wstring(argv[2]) + L"\\fixture" + extension;
        const HANDLE created = CreateFileW(fixture.c_str(), GENERIC_WRITE, FILE_SHARE_READ, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
        require(created != INVALID_HANDLE_VALUE, "Fixture creation failed");
        Handle file(created);
        file.reset();
        const std::wstring prefix = L"Local\\FileSpacer.MenuProbe." + token;
        require(SetEnvironmentVariableW(L"FILESPACER_MENU_PROBE_FIXTURE", fixture.c_str())
            && SetEnvironmentVariableW(L"FILESPACER_MENU_PROBE_PREFIX", prefix.c_str()), "Probe environment setup failed");
        Handle mapping(CreateFileMappingW(INVALID_HANDLE_VALUE, nullptr, PAGE_READWRITE, 0, sizeof(Stats), (prefix + L".stats").c_str()));
        require(!!mapping, "Probe mapping creation failed");
        auto stats = static_cast<Stats *>(MapViewOfFile(mapping.get(), FILE_MAP_ALL_ACCESS, 0, 0, sizeof(Stats)));
        require(stats != nullptr, "Probe mapping view failed");
        const auto unmap = [](Stats *value) { UnmapViewOfFile(value); };
        const std::unique_ptr<Stats, decltype(unmap)> statsView(stats, unmap);
        *stats = {};
        Session session;
        session.arm = _wtoi(argv[3]); session.phase = _wtoi(argv[4]); session.stats = stats;
        if (argc == 7) session.popupMode = _wtoi(argv[6]);
        require(session.arm >= 0 && session.arm <= 2 && session.phase >= 1 && session.phase <= 3, "Invalid probe arm or phase");
        stats->phase = session.phase;
        session.entered.reset(CreateEventW(nullptr, TRUE, FALSE, (prefix + L".entered").c_str()));
        session.release.reset(CreateEventW(nullptr, TRUE, FALSE, (prefix + L".release").c_str()));
        session.closed.reset(CreateEventW(nullptr, TRUE, FALSE, nullptr));
        session.nativeDone.reset(CreateEventW(nullptr, TRUE, FALSE, nullptr));
        session.controllerDone.reset(CreateEventW(nullptr, TRUE, FALSE, nullptr));
        require(session.entered && session.release && session.closed && session.nativeDone && session.controllerDone,
            "Probe events unavailable");
        CComHeapPtr<ITEMIDLIST> pidl;
        hr(SHParseDisplayName(fixture.c_str(), nullptr, &pidl, 0, nullptr), "Fixture PIDL parsing failed");
        session.pidl = pidl;
        current = &session;
        WNDCLASSW type = {};
        type.hInstance = GetModuleHandleW(nullptr); type.lpfnWndProc = windowProc; type.lpszClassName = L"FileSpacerMenuApartmentProbe";
        require(RegisterClassW(&type) != 0, "Probe window class registration failed");
        session.origin = CreateWindowW(type.lpszClassName, L"Origin", WS_OVERLAPPEDWINDOW | WS_VISIBLE,
            80, 80, 330, 160, nullptr, nullptr, type.hInstance, nullptr);
        session.sibling = CreateWindowW(type.lpszClassName, L"Sibling", WS_OVERLAPPEDWINDOW | WS_VISIBLE,
            440, 80, 330, 160, nullptr, nullptr, type.hInstance, nullptr);
        require(session.origin && session.sibling, "Probe UI windows unavailable");
        if (session.popupMode) {
            require(SetWindowPos(session.origin, HWND_TOP, 0, 0, 0, 0,
                SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE) != FALSE, "Origin exposure failed");
            clickButton(session.origin, 100);
            const ULONGLONG deadline = GetTickCount64() + 5000;
            while ((GetForegroundWindow() != session.origin || session.physicalCommands != 1)
                    && GetTickCount64() < deadline) {
                MSG message = {};
                while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) DispatchMessageW(&message);
                Sleep(10);
            }
            require(GetForegroundWindow() == session.origin, "Physical origin activation failed");
            require(session.physicalCommands == 1, "Physical origin setup command did not finish");
            session.physicalCommands = 0;
        }
        DWORD originPid = 0, siblingPid = 0;
        require(GetWindowThreadProcessId(session.origin, &originPid) == session.uiThread
            && GetWindowThreadProcessId(session.sibling, &siblingPid) == session.uiThread
            && originPid == GetCurrentProcessId() && siblingPid == originPid, "UI windows are not on the same STA and PID");
        CComPtr<IContextMenu> borrowed;
        if (session.arm == 1) {
            borrowed = nativeMenu(pidl);
            const HRESULT marshalled = CoMarshalInterThreadInterfaceInStream(IID_IContextMenu, borrowed, &session.stream);
            std::printf("MARSHAL arm=1 phase=%d result=%08lX\n", session.phase, static_cast<unsigned long>(marshalled));
            if (marshalled == E_NOINTERFACE || marshalled == REGDB_E_IIDNOTREG) {
                borrowed.Release();
                if (session.stream) { session.stream->Release(); session.stream = nullptr; }
                require(DeleteFileW(fixture.c_str()) != FALSE, "Unsupported-control fixture cleanup failed");
                std::printf("UNAVAILABLE arm=1 phase=%d: native menu proxy cannot be marshalled; no phase qualified\n", session.phase);
                throw UnsupportedProxy{};
            }
            hr(marshalled, "Native menu marshalling failed");
        }
        std::thread worker;
        if (session.arm) worker = std::thread([&session] { runMenu(session); });
        else require(PostMessageW(session.origin, runMessage, 0, 0) != FALSE, "UI control launch failed");
        std::thread controller([&session] { control(session); });
        pumpUntil(session);
        controller.join();
        if (worker.joinable()) worker.join();
        MSG message = {};
        while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) DispatchMessageW(&message);
        borrowed.Release();
        if (session.stream) { session.stream->Release(); session.stream = nullptr; }
        require(!session.failure && !stats->timedOut && stats->queryCalls != 0 && stats->liveHandlers == 0,
            "Native phase, completion or apartment cleanup failed");
        require(session.ownerClosed && session.commands == 23 && session.rejected == 1, "Queued close or stale-result rejection lost");
        std::printf("PASS arm=%d phase=%d pid=%lu ui=%lu initialized=%ld handler=%ld responsive=%d closedWhileHeld=%d commandWhileHeld=%d query=%ld submenu=%ld invoke=%ld live=%ld rejected=%d\n",
            session.arm, session.phase, GetCurrentProcessId(), session.uiThread, stats->initializedThread,
            stats->executingThread, session.responsive, session.closedDuringGate, session.commandDuringGate,
            stats->queryCalls, stats->submenuCalls, stats->invokeCalls, stats->liveHandlers, session.rejected.load());
        require(DeleteFileW(fixture.c_str()) != FALSE, "Fixture cleanup failed");
    } catch (const UnsupportedProxy &) { code = 77; }
    catch (const std::exception &error) { std::fprintf(stderr, "FAIL: %s\n", error.what()); code = 1; }
    if (cleanupFailed) { std::fprintf(stderr, "FAIL: Private registry cleanup failed\n"); code = 1; }
    return code;
}
