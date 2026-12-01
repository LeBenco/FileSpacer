// SPDX-License-Identifier: GPL-3.0-only; Copyright (C) 2026 Benco
#pragma once
#include <windows.h>
#include <memory>
#include <string>

namespace menuProbe {
const wchar_t clsidText[] = L"{D10631CB-A856-49DA-B4B3-0C6BD51E577E}";
struct __declspec(uuid("D10631CB-A856-49DA-B4B3-0C6BD51E577E")) HandlerClass;
const UINT commandMessage = WM_APP + 31;
const UINT resultMessage = WM_APP + 32;
const UINT runMessage = WM_APP + 33;
const UINT pingMessage = WM_APP + 34;
struct Stats {
    LONG phase;
    LONG initializedThread;
    LONG executingThread;
    LONG queryCalls;
    LONG submenuCalls;
    LONG invokeCalls;
    LONG commandStringCalls;
    LONG timedOut;
    LONG liveHandlers;
    LONG referenceResult;
    LONG referenceReleased;
};
struct HandleCloser {
    void operator()(void *handle) const noexcept { if (handle) ::CloseHandle(handle); }
};
using Handle = std::unique_ptr<void, HandleCloser>;
inline std::wstring environment(const wchar_t *name) {
    const DWORD size = GetEnvironmentVariableW(name, nullptr, 0);
    if (!size) return {};
    std::wstring value(size, L'\0');
    const DWORD copied = GetEnvironmentVariableW(name, &value[0], size);
    if (!copied || copied >= size) return {};
    value.resize(copied);
    return value;
}
}
