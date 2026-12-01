// Experimental build only: hold navigation preparation before its external work.
// Forced into the normal MSVC/NMAKE build; never included by production sources.
#pragma once
#include <common.h>
#include <windows.h>
#include <shlwapi.h>
#include <objbase.h>
#include <cstring>
#include <cwchar>
#include <memory>
#include <string>

namespace navigation_probe {
struct Work {
    LPTHREAD_START_ROUTINE function;
    void *context;
    std::wstring name;
    bool cleanup;
};
inline const wchar_t *&activeGate() { static thread_local const wchar_t *name = nullptr; return name; }
inline bool &cleanupGate() { static thread_local bool cleanup = false; return cleanup; }
inline void waitAtGate() {
    const std::wstring name(activeGate());
    const auto entered = OpenSemaphoreW(SEMAPHORE_MODIFY_STATE, FALSE, (name + L".entered").c_str());
    const auto gate = OpenEventW(SYNCHRONIZE, FALSE, (name + L".release").c_str());
    const auto failed = OpenEventW(EVENT_MODIFY_STATE, FALSE, (name + L".failed").c_str());
    if (entered) ReleaseSemaphore(entered, 1, nullptr);
    const bool released = gate && WaitForSingleObject(gate, 45000) == WAIT_OBJECT_0;
    if ((!entered || !released) && failed) SetEvent(failed);
    if (entered) CloseHandle(entered);
    if (gate) CloseHandle(gate);
    if (failed) CloseHandle(failed);
}
inline DWORD WINAPI hold(void *parameter) {
    const std::unique_ptr<Work> work(static_cast<Work *>(parameter));
    activeGate() = work->name.c_str();
    cleanupGate() = work->cleanup;
    // The real callback owns its parameter and performs its actual Shell work.
    const DWORD result = work->function(work->context);
    activeGate() = nullptr;
    const auto returned = OpenSemaphoreW(SEMAPHORE_MODIFY_STATE, FALSE, (work->name + L".returned").c_str());
    if (returned) ReleaseSemaphore(returned, 1, nullptr);
    if (returned) CloseHandle(returned);
    return result;
}
inline BOOL create(LPTHREAD_START_ROUTINE function, void *context, DWORD flags,
        LPTHREAD_START_ROUTINE callback, const char *name) {
    wchar_t gate[256] = {};
    const wchar_t *variable = std::strcmp(name, "prepareMenuEntries") == 0 ? L"FS_TEST_NAV_GATE"
        : (std::strcmp(name, "prepareFolderOpenJob") == 0 ? L"FS_TEST_OPEN_GATE" : nullptr);
    const DWORD count = variable ? GetEnvironmentVariableW(variable, gate, _countof(gate)) : 0;
    if (!count || count >= _countof(gate))
        return SHCreateThread(function, context, flags, callback);
    wchar_t phase[16] = {};
    GetEnvironmentVariableW(L"FS_TEST_OPEN_GATE_PHASE", phase, _countof(phase));
    auto work = new Work{function, context, gate,
        std::strcmp(name, "prepareFolderOpenJob") == 0 && std::wcscmp(phase, L"cleanup") == 0};
    if (SHCreateThread(hold, work, flags, callback)) {
        const auto scheduled = OpenSemaphoreW(SEMAPHORE_MODIFY_STATE, FALSE, (std::wstring(gate) + L".scheduled").c_str());
        if (scheduled) { ReleaseSemaphore(scheduled, 1, nullptr); CloseHandle(scheduled); }
        return TRUE;
    }
    const DWORD error = GetLastError();
    delete work;
    SetLastError(error);
    return FALSE;
}
inline BOOL post(HWND window, UINT message, WPARAM wp, LPARAM lp) {
    static const UINT ready = RegisterWindowMessageW(L"FileSpacer.FolderOpenReady");
    wchar_t enabled[2] = {};
    if (message == ready && GetEnvironmentVariableW(L"FS_TEST_DROP_OPEN_POST", enabled, _countof(enabled))) {
        SetLastError(ERROR_NOT_ENOUGH_QUOTA);
        return FALSE;
    }
    return PostMessageW(window, message, wp, lp);
}
inline HRESULT initialize(void *reserved, DWORD flags) {
    const HRESULT result = CoInitializeEx(reserved, flags);
    if (SUCCEEDED(result) && activeGate() && !cleanupGate()) waitAtGate();
    return result;
}
inline void uninitialize() {
    if (activeGate() && cleanupGate()) waitAtGate();
    CoUninitialize();
}
}
#define SHCreateThread(function, context, flags, callback) \
    navigation_probe::create(function, context, flags, callback, #function)
#define PostMessageW(window, message, wp, lp) navigation_probe::post(window, message, wp, lp)
#define CoInitializeEx(reserved, flags) navigation_probe::initialize(reserved, flags)
#define CoUninitialize() navigation_probe::uninitialize()
