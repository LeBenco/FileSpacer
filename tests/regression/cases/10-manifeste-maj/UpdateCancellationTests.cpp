#include <common.h>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <wininet.h>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <future>
#include <memory>
#include <stdexcept>
#include <string>
#include <thread>

namespace {
using Handle = std::unique_ptr<void, decltype(&CloseHandle)>;
INTERNET_PORT serverPort = 0;
std::atomic<HANDLE> readEntered{nullptr};
void require(bool value, const char *message) {
    if (!value) throw std::runtime_error(message);
}
// Only redirect the destination and disable the workstation's proxy. Every
// connect, response and cancellation below still uses the real WinINet API.
HINTERNET WINAPI localInternetOpen(LPCWSTR agent, DWORD, LPCWSTR, LPCWSTR, DWORD flags) {
    return InternetOpenW(agent, INTERNET_OPEN_TYPE_DIRECT, nullptr, nullptr, flags);
}
HINTERNET WINAPI localConnect(HINTERNET internet, LPCWSTR, INTERNET_PORT,
        LPCWSTR user, LPCWSTR password, DWORD service, DWORD flags, DWORD_PTR context) {
    return InternetConnectW(internet, L"127.0.0.1", serverPort, user, password, service, flags, context);
}
HINTERNET WINAPI localOpenRequest(HINTERNET connection, LPCWSTR verb, LPCWSTR path,
        LPCWSTR version, LPCWSTR referer, LPCWSTR *types, DWORD flags, DWORD_PTR context) {
    return HttpOpenRequestW(connection, verb, path, version, referer, types,
        flags & ~INTERNET_FLAG_SECURE, context);
}
BOOL WINAPI observedRead(HINTERNET request, LPVOID buffer, DWORD size, LPDWORD received) {
    if (const HANDLE event = readEntered.load()) SetEvent(event);
    return InternetReadFile(request, buffer, size, received);
}
}

#define InternetOpenW localInternetOpen
#define InternetConnectW localConnect
#define HttpOpenRequestW localOpenRequest
#define InternetReadFile observedRead
#include "Update.cpp"
#undef InternetReadFile
#undef HttpOpenRequestW
#undef InternetConnectW
#undef InternetOpenW

// The automatic worker uses deterministic scheduling settings, without opening
// or modifying the user's registry. The networking and worker are production code.
namespace filespacer { namespace settings {
bool getUpdateCheckEnabled() { return true; }
LONGLONG getLastUpdateCheck() { return 0; }
LONGLONG getUpdateCheckRate() { return 0; }
void setLastUpdateCheck(LONGLONG) {}
} }

namespace {
class Server {
    SOCKET listener = INVALID_SOCKET;
    std::future<void> job;
    Handle entered{CreateEventW(nullptr, TRUE, FALSE, nullptr), &CloseHandle};
    Handle release{CreateEventW(nullptr, TRUE, FALSE, nullptr), &CloseHandle};
public:
    enum class Hold { None, Headers, Body };
    Server(Hold hold, std::string body, int status = 200, bool redirect = false) {
        try {
        require(entered && release, "Server events failed");
        listener = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        require(listener != INVALID_SOCKET, "socket failed");
        sockaddr_in address{};
        address.sin_family = AF_INET;
        address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        require(bind(listener, reinterpret_cast<sockaddr *>(&address), sizeof(address)) == 0, "bind failed");
        int size = sizeof(address);
        require(getsockname(listener, reinterpret_cast<sockaddr *>(&address), &size) == 0, "getsockname failed");
        serverPort = ntohs(address.sin_port);
        require(listen(listener, 1) == 0, "listen failed");
        job = std::async(std::launch::async, [this, hold, body, status, redirect]() {
          for (int attempt = 0; attempt < (redirect ? 2 : 1); ++attempt) {
            const SOCKET client = accept(listener, nullptr, nullptr);
            require(client != INVALID_SOCKET, "accept failed");
            struct CloseSocket { SOCKET value; ~CloseSocket() { closesocket(value); } } close{client};
            DWORD timeout = 10000;
            setsockopt(client, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char *>(&timeout), sizeof(timeout));
            std::string request;
            char buffer[1024];
            while (request.find("\r\n\r\n") == std::string::npos) {
                const int count = recv(client, buffer, sizeof(buffer), 0);
                require(count > 0, "HTTP request not received");
                request.append(buffer, count);
                require(request.size() < 16384, "Unexpected HTTP request size");
            }
            auto sendAll = [client](const std::string &text) {
                size_t offset = 0;
                while (offset < text.size()) {
                    const int sent = send(client, text.data() + offset, static_cast<int>(text.size() - offset), 0);
                    if (sent <= 0) return; // A cancelled client is expected to disconnect.
                    offset += sent;
                }
            };
            if (redirect && !attempt) {
                sendAll("HTTP/1.1 302 Found\r\nLocation: http://127.0.0.1:"
                    + std::to_string(serverPort) + "/redirected\r\nContent-Length: 0\r\nConnection: close\r\n\r\n");
                continue;
            }
            if (hold == Hold::Headers) {
                SetEvent(entered.get());
                require(WaitForSingleObject(release.get(), 10000) == WAIT_OBJECT_0, "Header release watchdog");
            }
            sendAll("HTTP/1.1 " + std::to_string(status) + " Fixture\r\nContent-Length: "
                + std::to_string(body.size()) + "\r\nConnection: close\r\n\r\n");
            if (hold == Hold::Body) {
                SetEvent(entered.get());
                require(WaitForSingleObject(release.get(), 10000) == WAIT_OBJECT_0, "Body release watchdog");
                sendAll(body);
            } else sendAll(body);
          }
        });
        } catch (...) { closesocket(listener); throw; }
    }
    ~Server() {
        SetEvent(release.get());
        closesocket(listener);
        if (job.valid()) job.wait();
    }
    void waitEntered() { require(WaitForSingleObject(entered.get(), 5000) == WAIT_OBJECT_0, "Blocked HTTP stage not reached"); }
    void unblock() { SetEvent(release.get()); }
    void finish() { SetEvent(release.get()); job.get(); }
};
const std::string manifest = "FSUP\n01000500\nhttps://github.com/LeBenco/FileSpacer/releases/tag/v1.0.5\n";

void cancelCheck(Server::Hold hold) {
    Server server(hold, manifest);
    Handle reading(CreateEventW(nullptr, TRUE, FALSE, nullptr), &CloseHandle);
    require(reading != nullptr, "Read observation event failed");
    struct Cleanup {
        Server &server;
        ~Cleanup() {
            filespacer::stopUpdateChecks();
            server.unblock();
            filespacer::waitForUpdateThread();
            readEntered.store(nullptr);
        }
    } cleanup{server};
    readEntered.store(hold == Server::Hold::Body ? reading.get() : nullptr);
    filespacer::resumeUpdateChecks();
    filespacer::autoUpdateCheck();
    server.waitEntered();
    if (hold == Server::Hold::Body)
        require(WaitForSingleObject(reading.get(), 5000) == WAIT_OBJECT_0, "Native body read not entered");
    // The dependency gate, rather than a timeout, establishes the held stage.
    const auto start = std::chrono::steady_clock::now();
    filespacer::stopUpdateChecks();
    // A cancelled restart/shutdown may resume the UI before the worker exits.
    // That must not withdraw cancellation already delivered to this request.
    filespacer::resumeUpdateChecks();
    auto joined = std::async(std::launch::async, [] { filespacer::waitForUpdateThread(); });
    const bool cancelled = joined.wait_for(std::chrono::milliseconds(2000)) == std::future_status::ready;
    const double elapsed = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
    // Always release and join, including a failed assertion; never strand I/O.
    server.finish();
    joined.get();
    readEntered.store(nullptr);
    std::printf("%s: joined while server held=%s, stop-to-join %.3f ms\n",
        hold == Server::Hold::Headers ? "headers" : "body", cancelled ? "true" : "false", elapsed);
    require(cancelled, "Automatic update cancellation waited for the held server");
}
void response(const std::string &body, DWORD expected, int status = 200, bool redirect = false) {
    Server server(Server::Hold::None, body, status, redirect);
    filespacer::UpdateInfo info;
    info.url = "unchanged";
    const DWORD result = filespacer::checkUpdate(&info);
    server.finish();
    require(result == expected, "Unexpected update response/error result");
    if (!result) require(info.version == 0x01000500 && !info.isNewer, "Parsed update differs");
    else require(info.url == "unchanged", "Failed request published partial update state");
}
}
int main() {
    WSADATA winsock{};
    if (WSAStartup(MAKEWORD(2, 2), &winsock)) return 1;
    int result = 0;
    try {
        cancelCheck(Server::Hold::Headers);
        cancelCheck(Server::Hold::Body);
        response(manifest, ERROR_SUCCESS);
        response(manifest, ERROR_SUCCESS, 200, true);
        response("not a manifest", ERROR_INVALID_DATA);
        response(std::string(1025, 'x'), ERROR_INVALID_DATA);
        response("missing", ERROR_FILE_NOT_FOUND, 404);
        // A fresh worker after cancellation must still reach a usable server.
        Server server(Server::Hold::None, manifest);
        filespacer::resumeUpdateChecks();
        filespacer::autoUpdateCheck();
        filespacer::waitForUpdateThread();
        server.finish();
        std::puts("PASS: held HTTP cancellation, error preservation and subsequent automatic check.");
    } catch (const std::exception &error) {
        filespacer::stopUpdateChecks();
        filespacer::waitForUpdateThread();
        std::fprintf(stderr, "FAIL: %s\n", error.what()); result = 1;
    }
    WSACleanup();
    return result;
}
