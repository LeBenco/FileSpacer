// SPDX-License-Identifier: GPL-3.0-only; Copyright (C) 2026 Benco
#include <common.h>
#include "MenuProbeControl.h"
#include <shlobj.h>
#include <shellapi.h>
#include <strsafe.h>
#include <atomic>
#include <new>
#pragma comment(linker, "/EXPORT:DllGetClassObject,PRIVATE")
#pragma comment(linker, "/EXPORT:DllCanUnloadNow,PRIVATE")

namespace {
using namespace menuProbe;
std::atomic<long> objects{0};

class Handler final : public IShellExtInit, public IContextMenu3 {
    LONG references = 1;
    Handle mapping, entered, release;
    Stats *stats = nullptr;
    HMENU submenu = nullptr; // Borrowed from the host's root menu after insertion.
    ~Handler() {
        if (stats) {
            InterlockedDecrement(&stats->liveHandlers);
            UnmapViewOfFile(stats);
        }
        --objects;
    }
    HRESULT gate(LONG phase) noexcept {
        if (!stats) return E_UNEXPECTED;
        if (stats->phase != phase) return S_OK;
        stats->executingThread = static_cast<LONG>(GetCurrentThreadId());
        if (!SetEvent(entered.get())) return HRESULT_FROM_WIN32(GetLastError());
        if (WaitForSingleObject(release.get(), 20000) != WAIT_OBJECT_0) {
            InterlockedExchange(&stats->timedOut, 1);
            return HRESULT_FROM_WIN32(ERROR_TIMEOUT);
        }
        return S_OK;
    }
public:
    Handler() noexcept { ++objects; }
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID iid, void **out) override {
        if (!out) return E_POINTER;
        *out = nullptr;
        if (iid == IID_IUnknown || iid == IID_IShellExtInit) *out = static_cast<IShellExtInit *>(this);
        else if (iid == IID_IContextMenu || iid == IID_IContextMenu2 || iid == IID_IContextMenu3)
            *out = static_cast<IContextMenu3 *>(this);
        else return E_NOINTERFACE;
        AddRef();
        return S_OK;
    }
    ULONG STDMETHODCALLTYPE AddRef() override { return InterlockedIncrement(&references); }
    ULONG STDMETHODCALLTYPE Release() override {
        const ULONG count = InterlockedDecrement(&references);
        if (!count) delete this;
        return count;
    }
    HRESULT STDMETHODCALLTYPE Initialize(PCIDLIST_ABSOLUTE, IDataObject *data, HKEY) override {
        if (!data || stats) return E_INVALIDARG;
        try {
            const auto fixture = environment(L"FILESPACER_MENU_PROBE_FIXTURE");
            const auto prefix = environment(L"FILESPACER_MENU_PROBE_PREFIX");
            if (fixture.empty() || prefix.empty()) return E_FAIL;
            FORMATETC format = {CF_HDROP, nullptr, DVASPECT_CONTENT, -1, TYMED_HGLOBAL};
            STGMEDIUM medium = {};
            HRESULT result = data->GetData(&format, &medium);
            if (FAILED(result)) return result;
            const auto drop = static_cast<HDROP>(medium.hGlobal);
            wchar_t path[32768] = {};
            const bool matches = DragQueryFileW(drop, 0xffffffff, nullptr, 0) == 1
                && DragQueryFileW(drop, 0, path, _countof(path)) != 0
                && fixture == path;
            ReleaseStgMedium(&medium);
            if (!matches) return E_FAIL;
            mapping.reset(OpenFileMappingW(FILE_MAP_ALL_ACCESS, FALSE, (prefix + L".stats").c_str()));
            if (!mapping) return HRESULT_FROM_WIN32(GetLastError());
            entered.reset(OpenEventW(EVENT_MODIFY_STATE, FALSE, (prefix + L".entered").c_str()));
            if (!entered) return HRESULT_FROM_WIN32(GetLastError());
            release.reset(OpenEventW(SYNCHRONIZE, FALSE, (prefix + L".release").c_str()));
            if (!release) return HRESULT_FROM_WIN32(GetLastError());
            auto view = static_cast<Stats *>(MapViewOfFile(mapping.get(), FILE_MAP_ALL_ACCESS, 0, 0, sizeof(Stats)));
            if (!view) return HRESULT_FROM_WIN32(GetLastError());
            stats = view;
            InterlockedIncrement(&stats->liveHandlers);
            stats->initializedThread = static_cast<LONG>(GetCurrentThreadId());
            return S_OK;
        } catch (const std::bad_alloc &) { return E_OUTOFMEMORY; }
    }
    HRESULT STDMETHODCALLTYPE QueryContextMenu(HMENU menu, UINT position, UINT first, UINT last, UINT flags) override {
        if (!stats) return E_UNEXPECTED;
        if ((flags & CMF_DEFAULTONLY) || first > last) return MAKE_HRESULT(SEVERITY_SUCCESS, 0, 0);
        InterlockedIncrement(&stats->queryCalls);
        HRESULT result = gate(1);
        if (FAILED(result)) return result;
        HMENU created = CreatePopupMenu();
        if (!created) return HRESULT_FROM_WIN32(GetLastError());
        if (!AppendMenuW(created, MF_STRING, first, L"Controlled command")
                || !InsertMenuW(menu, position, MF_BYPOSITION | MF_POPUP,
                    reinterpret_cast<UINT_PTR>(created), L"FileSpacer controlled submenu")) {
            const DWORD error = GetLastError();
            DestroyMenu(created);
            return HRESULT_FROM_WIN32(error);
        }
        submenu = created;
        return MAKE_HRESULT(SEVERITY_SUCCESS, 0, 1);
    }
    HRESULT STDMETHODCALLTYPE GetCommandString(UINT_PTR id, UINT flags, UINT *, LPSTR text, UINT count) override {
        if (stats) InterlockedIncrement(&stats->commandStringCalls);
        if (id) return E_INVALIDARG;
        if (flags == GCS_VERBW) return StringCchCopyW(reinterpret_cast<LPWSTR>(text), count, L"filespacercontrolled");
        if (flags == GCS_VERBA) return StringCchCopyA(text, count, "filespacercontrolled");
        return E_NOTIMPL;
    }
    HRESULT STDMETHODCALLTYPE InvokeCommand(LPCMINVOKECOMMANDINFO info) override {
        if (!stats || !info || !IS_INTRESOURCE(info->lpVerb) || LOWORD(info->lpVerb)) return E_INVALIDARG;
        InterlockedIncrement(&stats->invokeCalls);
        return gate(3);
    }
    HRESULT STDMETHODCALLTYPE HandleMenuMsg(UINT message, WPARAM wParam, LPARAM lParam) override {
        return HandleMenuMsg2(message, wParam, lParam, nullptr);
    }
    HRESULT STDMETHODCALLTYPE HandleMenuMsg2(UINT message, WPARAM wParam, LPARAM, LRESULT *result) override {
        if (result) *result = 0;
        if (message == WM_INITMENUPOPUP && reinterpret_cast<HMENU>(wParam) == submenu) {
            InterlockedIncrement(&stats->submenuCalls);
            return gate(2);
        }
        return E_NOTIMPL;
    }
};

class Factory final : public IClassFactory {
    LONG references = 1;
    ~Factory() { --objects; }
public:
    Factory() noexcept { ++objects; }
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID iid, void **out) override {
        if (!out) return E_POINTER;
        *out = nullptr;
        if (iid != IID_IUnknown && iid != IID_IClassFactory) return E_NOINTERFACE;
        *out = static_cast<IClassFactory *>(this);
        AddRef();
        return S_OK;
    }
    ULONG STDMETHODCALLTYPE AddRef() override { return InterlockedIncrement(&references); }
    ULONG STDMETHODCALLTYPE Release() override {
        const ULONG count = InterlockedDecrement(&references);
        if (!count) delete this;
        return count;
    }
    HRESULT STDMETHODCALLTYPE CreateInstance(IUnknown *outer, REFIID iid, void **out) override {
        if (!out) return E_POINTER;
        *out = nullptr;
        if (outer) return CLASS_E_NOAGGREGATION;
        auto handler = new (std::nothrow) Handler;
        if (!handler) return E_OUTOFMEMORY;
        const HRESULT result = handler->QueryInterface(iid, out);
        handler->Release();
        return result;
    }
    HRESULT STDMETHODCALLTYPE LockServer(BOOL lock) override {
        if (lock) ++objects; else --objects;
        return S_OK;
    }
};
}
extern "C" HRESULT WINAPI DllGetClassObject(REFCLSID clsid, REFIID iid, void **out) {
    if (!out) return E_POINTER;
    *out = nullptr;
    if (clsid != __uuidof(menuProbe::HandlerClass)) return CLASS_E_CLASSNOTAVAILABLE;
    auto factory = new (std::nothrow) Factory;
    if (!factory) return E_OUTOFMEMORY;
    const HRESULT result = factory->QueryInterface(iid, out);
    factory->Release();
    return result;
}
extern "C" HRESULT WINAPI DllCanUnloadNow() { return objects == 0 ? S_OK : S_FALSE; }
