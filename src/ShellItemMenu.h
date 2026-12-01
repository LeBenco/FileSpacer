// SPDX-License-Identifier: GPL-3.0-only; Copyright (C) 2026 Benco
#pragma once
#include <common.h>
#include <windows.h>
#include <shtypes.h>
#include <atomic>
#include <memory>
#include <string>
#include <vector>

namespace filespacer {

// Copied menu input and result only; no window object or UI-apartment interface.
struct ShellItemMenu : std::enable_shared_from_this<ShellItemMenu> {
    struct Entry {
        std::wstring name, path;
        std::shared_ptr<ITEMIDLIST> item;
    };
    enum Phase { Preparing, Ready, Showing, Invoking, Complete };
    enum Outcome { Dismissed, Rename, OpenDestination, NativeCommand };
    const HWND source;
    const UINT token;
    const bool quickAccess;
    const POINT point;
    RECT sourceBounds = {};
    std::atomic<HKL> keyboard{nullptr}; // UI snapshot, refreshed immediately before showing.
    UINT flags = 0;
    int iconSize = 0;
    HWND originalFocus = nullptr; // Borrowed; examined/restored on the UI only.
    std::wstring emptyLabel, applicationID, languages;
    std::vector<Entry> entries;

    std::atomic<Phase> phase{Preparing};
    std::atomic_bool cancelled{false};
    // Read on the UI only after acquiring Complete.
    HRESULT error = S_OK;
    Outcome outcome = Dismissed;
    size_t destination = 0;
    bool controlDown = false;

    ShellItemMenu(HWND source, bool quickAccess, POINT point);
    ~ShellItemMenu() = default;
    bool start();
    void show();
    void cancel(); // UI only; never waits for a provider or the menu thread.
    void restoreKeyboardLayout() const; // UI only; preserve a change made inside the native menu.
    bool ownsWindow(HWND window) const;
    static UINT message();
    static const wchar_t *windowClass();
    static const wchar_t *sourceProperty();
    static const wchar_t *tokenProperty();
    bool current() const;

private:
    mutable SRWLOCK lock = SRWLOCK_INIT;
    HWND worker = nullptr;
    static DWORD WINAPI run(void *parameter);
    static void runRequest(const std::shared_ptr<ShellItemMenu> &request, void *lane);
};

} // namespace filespacer
