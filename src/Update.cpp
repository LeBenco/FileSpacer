#include "Update.h"
#include "Settings.h"
#include "resource.h"
#include <vector>
#include <wininet.h>
#include <shellapi.h>
#include <Shlwapi.h>
#include <CommCtrl.h>
#include <tchar.h>

namespace filespacer {

const wchar_t UPDATE_URL[] = L"https://github.com/LeBenco/FileSpacer/releases/latest/download/FileSpacer-update.txt";
const int MAX_DOWNLOAD_SIZE = 1024;

static UpdateInfo updateInfo;
static HANDLE updateThread = nullptr;
static std::atomic_bool stoppingUpdates{false};
static std::atomic<HWND> notificationWindow{nullptr};
// Created/reset only when starting a new worker, after its predecessor has
// finished. Resuming the UI must not revoke cancellation of an existing worker.
static std::unique_ptr<void, decltype(&CloseHandle)> updateStopEvent(nullptr, &CloseHandle);

namespace {
struct UpdateRequest {
    std::unique_ptr<void, decltype(&CloseHandle)> completed{nullptr, &CloseHandle}, closed{nullptr, &CloseHandle};
    std::unique_ptr<void, decltype(&InternetCloseHandle)> internet{nullptr, &InternetCloseHandle},
        connection{nullptr, &InternetCloseHandle}, request{nullptr, &InternetCloseHandle};
    DWORD error = ERROR_SUCCESS;
    bool callbackRegistered = false;
    char buffer[256];
    DWORD received = 0;

    static void CALLBACK status(HINTERNET, DWORD_PTR context, DWORD notification, void *information, DWORD) {
        auto self = reinterpret_cast<UpdateRequest *>(context);
        if (notification == INTERNET_STATUS_REQUEST_COMPLETE) {
            self->error = static_cast<INTERNET_ASYNC_RESULT *>(information)->dwError;
            SetEvent(self->completed.get());
        } else if (notification == INTERNET_STATUS_HANDLE_CLOSING) {
            SetEvent(self->closed.get()); // Last callback: context/buffers may be released after this signal.
        }
    }
    ~UpdateRequest() {
        if (request) {
            // Only this worker calls the request APIs, and each call has returned
            // before cleanup. Closing cancels pending asynchronous I/O. Keep the
            // context and read buffer alive through the final native callback.
            request.reset();
            if (callbackRegistered) WaitForSingleObject(closed.get(), INFINITE);
        }
    }
    DWORD open() {
        completed.reset(CreateEventW(nullptr, TRUE, FALSE, nullptr));
        if (!completed) return GetLastError();
        closed.reset(CreateEventW(nullptr, TRUE, FALSE, nullptr));
        if (!closed) return GetLastError();
        internet.reset(InternetOpenW(L"FileSpacer/" _T(FILESPACER_VERSION_STRING),
            INTERNET_OPEN_TYPE_PRECONFIG, nullptr, nullptr, INTERNET_FLAG_ASYNC));
        if (!internet) return GetLastError();
        DWORD timeout = 15000;
        InternetSetOptionW(internet.get(), INTERNET_OPTION_CONNECT_TIMEOUT, &timeout, sizeof(timeout));
        InternetSetOptionW(internet.get(), INTERNET_OPTION_SEND_TIMEOUT, &timeout, sizeof(timeout));
        InternetSetOptionW(internet.get(), INTERNET_OPTION_RECEIVE_TIMEOUT, &timeout, sizeof(timeout));
        URL_COMPONENTS url = {sizeof(url)};
        url.dwHostNameLength = url.dwUrlPathLength = static_cast<DWORD>(-1);
        if (!InternetCrackUrlW(UPDATE_URL, 0, 0, &url)) return GetLastError();
        const std::wstring host(url.lpszHostName, url.dwHostNameLength), path(url.lpszUrlPath, url.dwUrlPathLength);
        // HTTP InternetConnect creates a session without connecting. The actual
        // network work starts in the asynchronous HttpSendRequest below.
        connection.reset(InternetConnectW(internet.get(), host.c_str(), url.nPort,
            nullptr, nullptr, INTERNET_SERVICE_HTTP, 0, 0));
        if (!connection) return GetLastError();
        request.reset(HttpOpenRequestW(connection.get(), nullptr, path.c_str(), nullptr, nullptr, nullptr,
            INTERNET_FLAG_SECURE | INTERNET_FLAG_NO_CACHE_WRITE | INTERNET_FLAG_NO_COOKIES | INTERNET_FLAG_RELOAD,
            reinterpret_cast<DWORD_PTR>(this)));
        if (!request) return GetLastError();
        if (InternetSetStatusCallbackW(request.get(), status) == INTERNET_INVALID_STATUS_CALLBACK)
            return GetLastError();
        callbackRegistered = true;
        return ERROR_SUCCESS;
    }
    DWORD await(BOOL success, HANDLE cancelEvent) {
        if (success) return ERROR_SUCCESS;
        const DWORD failure = GetLastError();
        if (failure != ERROR_IO_PENDING) return failure;
        const HANDLE events[] = {completed.get(), cancelEvent};
        const DWORD waited = WaitForMultipleObjects(cancelEvent ? 2 : 1, events, FALSE, INFINITE);
        if (waited == WAIT_OBJECT_0) return error;
        if (waited == WAIT_OBJECT_0 + 1) return ERROR_CANCELLED;
        return GetLastError();
    }
};
}

DWORD WINAPI updateCheckProc(void *);

void autoUpdateCheck() {
    if (!stoppingUpdates.load() && settings::getUpdateCheckEnabled()) {
        LONGLONG lastCheck = settings::getLastUpdateCheck();
        LONGLONG interval = settings::getUpdateCheckRate();
        FILETIME fileTime;
        GetSystemTimeAsFileTime(&fileTime); // https://stackoverflow.com/a/1695332/11525734
        LONGLONG curTime = (LONGLONG)fileTime.dwLowDateTime
            + ((LONGLONG)(fileTime.dwHighDateTime) << 32LL);
        if (curTime - lastCheck > interval) {
            if (updateThread) {
                if (WaitForSingleObject(updateThread, 0) == WAIT_OBJECT_0) {
                    checkLE(CloseHandle(updateThread));
                    updateThread = nullptr;
                } else {
                    return; // still running!
                }
            }
            if (!updateStopEvent) updateStopEvent.reset(CreateEventW(nullptr, TRUE, FALSE, nullptr));
            if (!checkLE(updateStopEvent != nullptr)) return;
            ResetEvent(updateStopEvent.get());
            if (checkLE(SHCreateThreadWithHandle(updateCheckProc, nullptr, CTF_COINIT_STA,
                    nullptr, &updateThread)))
                settings::setLastUpdateCheck(curTime);
        }
    }
}

void stopUpdateChecks() {
    stoppingUpdates.store(true);
    if (updateStopEvent) SetEvent(updateStopEvent.get());
    HWND window = notificationWindow.load();
    if (window) PostMessageW(window, WM_CLOSE, 0, 0);
}

void resumeUpdateChecks() { stoppingUpdates.store(false); }

void waitForUpdateThread() {
    if (updateThread) {
        WaitForSingleObject(updateThread, INFINITE);
        checkLE(CloseHandle(updateThread));
        updateThread = nullptr;
    }
}

LRESULT CALLBACK notifyWindowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    if (message == WM_CLOSE) {
        PostQuitMessage(0);
        return 0;
    }
    if (message == WM_USER) {
        if (LOWORD(lParam) == NIN_BALLOONUSERCLICK) {
            openUpdate(updateInfo);
            PostQuitMessage(0);
        } else if (LOWORD(lParam) == NIN_BALLOONTIMEOUT || LOWORD(lParam) == NIN_BALLOONHIDE) {
            PostQuitMessage(0);
        }
        return 0;
    }
    return DefWindowProc(hwnd, message, wParam, lParam);
}

DWORD WINAPI updateCheckProc(void *) {
    debugPrintf(L"Checking for updates...\n");
    if (checkUpdate(&updateInfo, &stoppingUpdates, updateStopEvent.get()) || !updateInfo.isNewer
            || stoppingUpdates.load())
        return 0;
    debugPrintf(L"Update available!\n");

    HINSTANCE instance = GetModuleHandle(nullptr);
    WNDCLASS notifyClass = {};
    notifyClass.lpfnWndProc = notifyWindowProc;
    notifyClass.hInstance = instance;
    notifyClass.lpszClassName = L"FileSpacer Update Notify";
    if (!checkLE(RegisterClass(&notifyClass)))
        return 0;
    HWND messageWindow = checkLE(CreateWindow(notifyClass.lpszClassName, L"FileSpacer", 0,
        0, 0, 0, 0, HWND_MESSAGE, nullptr, instance, nullptr));
    if (!messageWindow) {
        checkLE(UnregisterClass(notifyClass.lpszClassName, instance));
        return 0;
    }

    notificationWindow.store(messageWindow);
    if (stoppingUpdates.load()) PostMessageW(messageWindow, WM_CLOSE, 0, 0);

    // https://learn.microsoft.com/en-us/windows/win32/shell/notification-area
    NOTIFYICONDATA notify = {sizeof(notify)};
    notify.uFlags = NIF_INFO | NIF_ICON | NIF_MESSAGE;
    notify.uCallbackMessage = WM_USER;
    notify.hWnd = messageWindow;
    notify.dwInfoFlags = NIIF_RESPECT_QUIET_TIME;
    notify.uVersion = NOTIFYICON_VERSION_4;
    LoadString(instance, IDS_UPDATE_NOTIF_INFO, notify.szInfo, _countof(notify.szInfo));
    LoadString(instance, IDS_UPDATE_NOTIF_TITLE, notify.szInfoTitle, _countof(notify.szInfoTitle));
    checkHR(LoadIconMetric(instance, MAKEINTRESOURCE(IDR_APP_ICON), LIM_SMALL, &notify.hIcon));
    if (checkLE(Shell_NotifyIcon(NIM_ADD, &notify))) {
        checkLE(Shell_NotifyIcon(NIM_SETVERSION, &notify));

        // keep thread running to keep message window open
        MSG msg;
        while (GetMessage(&msg, nullptr, 0, 0) > 0) {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
        checkLE(Shell_NotifyIcon(NIM_DELETE, &notify));
    }
    if (notify.hIcon)
        checkLE(DestroyIcon(notify.hIcon));
    notificationWindow.store(nullptr);
    checkLE(DestroyWindow(messageWindow));
    checkLE(UnregisterClass(notifyClass.lpszClassName, instance));
    return 0;
}

DWORD checkUpdate(UpdateInfo *info, const std::atomic_bool *cancel, HANDLE cancelEvent) {
    if (!info) return ERROR_INVALID_PARAMETER;
    auto cancelled = [cancel, cancelEvent]() {
        return (cancel && cancel->load())
            || (cancelEvent && WaitForSingleObject(cancelEvent, 0) == WAIT_OBJECT_0);
    };
    if (cancelled()) return ERROR_CANCELLED;
    UpdateRequest request;
    DWORD error = request.open();
    if (error) return error;
    if (cancelled()) return ERROR_CANCELLED;
    error = request.await(HttpSendRequestW(request.request.get(), nullptr, 0, nullptr, 0), cancelEvent);
    std::string data;
    if (!error) {
        DWORD status = 0, size = sizeof(status);
        if (!HttpQueryInfoW(request.request.get(), HTTP_QUERY_STATUS_CODE | HTTP_QUERY_FLAG_NUMBER,
                &status, &size, nullptr)) error = GetLastError();
        else if (status != HTTP_STATUS_OK) error = status == HTTP_STATUS_NOT_FOUND
            ? ERROR_FILE_NOT_FOUND : ERROR_HTTP_INVALID_SERVER_RESPONSE;
        while (!error) {
            if (cancelled()) { error = ERROR_CANCELLED; break; }
            ResetEvent(request.completed.get());
            error = request.await(InternetReadFile(request.request.get(), request.buffer,
                sizeof(request.buffer), &request.received), cancelEvent);
            if (error || !request.received) break;
            if (data.size() + request.received > MAX_DOWNLOAD_SIZE) {
                error = ERROR_INVALID_DATA; break;
            }
            data.append(request.buffer, request.received);
        }
    }
    if (cancelled()) return ERROR_CANCELLED;
    if (error) return error;
    ReleaseManifest manifest;
    if (!parseUpdateManifest(data, &manifest)) return ERROR_INVALID_DATA;
    static_cast<ReleaseManifest &>(*info) = std::move(manifest);
    info->isNewer = info->version > makeVersion(FILESPACER_VERSION);
    return ERROR_SUCCESS;
}

void openUpdate(const UpdateInfo &info) {
    // The manifest parser only accepts the ASCII GitHub release URL.
    const std::wstring url(info.url.begin(), info.url.end());
    ShellExecuteW(nullptr, L"open", url.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
}

} // namespace
