// SPDX-License-Identifier: GPL-3.0-only; Copyright (C) 2026 Benco
#include <common.h>
#include "SettingsDialog.h"
#include "UIStrings.h"
#include <shellapi.h>
#include <string>
#include <vector>
#include <memory>
#include <cstdio>
#include <cstdlib>

namespace {
std::wstring fixtureExecutable, preferredLanguage, opened;
int errors = 0;
bool failLaunch = false, failLanguage = false;
void require(bool value, const char *description) {
    if (!value) { std::fprintf(stderr, "FAIL: %s\n", description); std::exit(1); }
}
DWORD testModule(HMODULE, wchar_t *buffer, DWORD size) {
    require(fixtureExecutable.size() + 1 < size, "module buffer");
    wcscpy_s(buffer, size, fixtureExecutable.c_str());
    return static_cast<DWORD>(fixtureExecutable.size());
}
BOOL testLanguages(DWORD flags, ULONG *count, wchar_t *buffer, ULONG *size) {
    require(flags == MUI_LANGUAGE_NAME, "Windows display language names");
    if (failLanguage) return FALSE;
    *count = 1;
    const ULONG needed = static_cast<ULONG>(preferredLanguage.size() + 2);
    if (buffer) {
        require(*size >= needed, "language buffer");
        wcscpy_s(buffer, *size, preferredLanguage.c_str());
        buffer[preferredLanguage.size() + 1] = L'\0';
    }
    *size = needed;
    return TRUE;
}
BOOL testExecute(SHELLEXECUTEINFOW *info) {
    require((info->fMask & SEE_MASK_NOASYNC) != 0, "Shell invocation completes before returning");
    require(wcscmp(info->lpVerb, L"open") == 0, "native open verb");
    opened = info->lpFile;
    if (failLaunch) { SetLastError(ERROR_NO_ASSOCIATION); return FALSE; }
    return TRUE;
}
int testMessage(HWND, const wchar_t *message, const wchar_t *, UINT) {
    require(message && *message, "localized error message");
    ++errors;
    return IDOK;
}
void writePage(const std::wstring &file) {
    std::unique_ptr<void, decltype(&CloseHandle)> handle(
        CreateFileW(file.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr), CloseHandle);
    require(handle.get() != INVALID_HANDLE_VALUE, "create HTML fixture");
}
}

namespace filespacer {
#define GetModuleFileNameW testModule
#define GetUserPreferredUILanguages testLanguages
#define ShellExecuteExW testExecute
#define MessageBoxW testMessage
#include "DocumentationProduction.inc"
#undef GetModuleFileNameW
#undef GetUserPreferredUILanguages
#undef ShellExecuteExW
#undef MessageBoxW
}

int wmain(int argc, wchar_t **argv) {
    require(argc == 2, "isolated run directory");
    const std::wstring directory = std::wstring(argv[1]) + L"\\Documentation é # &";
    require(CreateDirectoryW(directory.c_str(), nullptr) != FALSE, "isolated application directory");
    fixtureExecutable = directory + L"\\FileSpacer.exe";
    const std::wstring help = directory + L"\\help\\";
    require(CreateDirectoryW((directory + L"\\help").c_str(), nullptr) != FALSE, "help directory");
    writePage(help + L"index.html");
    require(CreateDirectoryW((help + L"fr").c_str(), nullptr) != FALSE, "translated help directory");
    writePage(help + L"fr\\index.html");
    preferredLanguage = L"fr-CA";
    filespacer::openDocumentation(nullptr);
    require(opened == help + L"fr\\index.html", "regional language selects installed translation");
    preferredLanguage = L"ja-JP";
    filespacer::openDocumentation(nullptr);
    require(opened == help + L"index.html", "unsupported language falls back to English");
    require(DeleteFileW((help + L"fr\\index.html").c_str()) != FALSE, "remove translated fixture");
    preferredLanguage = L"fr-CA";
    filespacer::openDocumentation(nullptr);
    require(opened == help + L"index.html", "missing translation falls back to installed English");
    failLanguage = true;
    filespacer::openDocumentation(nullptr);
    require(opened == help + L"index.html", "language API failure falls back to English");
    failLaunch = true;
    filespacer::openDocumentation(nullptr);
    require(errors == 1, "launch failure is reported without a web fallback");
    std::puts("PASS: localized local help, English fallback, Unicode paths and launch errors. Shell launch and Windows language APIs are simulated.");
}
