#include <common.h>
#include "MixedFolder.h"
#include <shlobj.h>
#include <shlwapi.h>
#include <atlcom.h>
#include <propkey.h>
#include <propvarutil.h>
#include <strsafe.h>
#include <atomic>
#include <cstring>
#include <limits>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

namespace filespacer {
namespace {
const CLSID providerClass = {0x4fdd0ce1,0x6fd0,0x441c,{0xad,0x2d,0x6d,0xd0,0x56,0x61,0x0d,0xe3}};
const CLSID testProviderClass = {0xe129740c,0x52fd,0x4c7b,{0x98,0xaa,0x9e,0xd6,0xeb,0xf9,0xa6,0x04}};
const CLSID menuStateClass = {0xb6ae98a3,0xf59d,0x4f07,{0xb5,0xe8,0xca,0xd5,0x4d,0xc5,0x51,0x6c}};
const wchar_t MENU_STATE_ID[] = L"{B6AE98A3-F59D-4F07-B5E8-CAD54DC5516C}";
const GUID itemSignature = {0x3e07595c,0x9b09,0x45ba,{0xb8,0xe3,0x20,0x68,0x9d,0x72,0x91,0x2a}};
HINSTANCE moduleInstance = nullptr;
std::atomic<long> objects{0}, serverLocks{0};
// FileSpacer has one view thread. The factory is called there, whereas the
// Shell may recreate a Folder on an icon worker; its construction thread is
// therefore not a reliable way to recognize the application's UI thread.
std::atomic<DWORD> viewThread{0};
// Per process and per class (shipped, test): the effective registration has
// been checked, and written when needed, by CreateMixedFolderItem.
std::atomic<bool> registrationVerified[2]{};
constexpr USHORT absoluteItem = 1;
constexpr LONG changeEvents = SHCNE_CREATE | SHCNE_DELETE | SHCNE_MKDIR | SHCNE_RMDIR
    | SHCNE_RENAMEITEM | SHCNE_RENAMEFOLDER | SHCNE_ATTRIBUTES | SHCNE_UPDATEITEM | SHCNE_UPDATEDIR;
#pragma pack(push, 1)
struct ItemHeader { USHORT cb; GUID signature; USHORT version; USHORT kind; };
#pragma pack(pop)

// A registration value is rewritten only when it differs, so re-registering
// a matching module writes nothing.
LSTATUS ensureStringValue(CRegKey &key, const wchar_t *name, const wchar_t *value) {
    wchar_t current[MAX_PATH];
    ULONG length = ARRAYSIZE(current);
    if (key.QueryStringValue(name, current, &length) == ERROR_SUCCESS && wcscmp(current, value) == 0)
        return ERROR_SUCCESS;
    return key.SetStringValue(name, value);
}
LSTATUS ensureDWORDValue(CRegKey &key, const wchar_t *name, DWORD value) {
    DWORD current = 0;
    if (key.QueryDWORDValue(name, current) == ERROR_SUCCESS && current == value) return ERROR_SUCCESS;
    return key.SetDWORDValue(name, value);
}

// The documented in-process server entries of one class under one root:
// HKEY_LOCAL_MACHINE for all users, HKEY_CURRENT_USER for the interactive user.
// Shared by DllRegisterServer (installer) and CreateMixedFolderItem (portable).
LSTATUS registerClass(HKEY root, const wchar_t *id, const wchar_t *path) {
    wchar_t key[100];
    swprintf_s(key, L"Software\\Classes\\CLSID\\%s", id);
    CRegKey registration, server, shell;
    LSTATUS status = registration.Create(root, key);
    if (status == ERROR_SUCCESS) status = ensureStringValue(registration, nullptr, L"FileSpacer");
    if (status == ERROR_SUCCESS) status = server.Create(registration, L"InprocServer32");
    if (status == ERROR_SUCCESS) status = ensureStringValue(server, nullptr, path);
    if (status == ERROR_SUCCESS) status = ensureStringValue(server, L"ThreadingModel", L"Apartment");
    if (status == ERROR_SUCCESS) status = shell.Create(registration, L"ShellFolder");
    if (status == ERROR_SUCCESS) status = ensureDWORDValue(shell, L"Attributes", SFGAO_FOLDER | SFGAO_HASSUBFOLDER);
    return status;
}
LSTATUS unregisterClass(HKEY root, const wchar_t *id) {
    wchar_t key[100];
    swprintf_s(key, L"Software\\Classes\\CLSID\\%s", id);
    const LSTATUS status = SHDeleteKeyW(root, key);
    return status == ERROR_FILE_NOT_FOUND ? ERROR_SUCCESS : status;
}
bool fileVersion(const wchar_t *file, ULONGLONG *out) {
    DWORD ignored = 0;
    const DWORD bytes = GetFileVersionInfoSizeW(file, &ignored);
    if (!bytes) return false;
    std::vector<BYTE> data(bytes);
    if (!GetFileVersionInfoW(file, 0, bytes, data.data())) return false;
    VS_FIXEDFILEINFO *version = nullptr;
    UINT size = 0;
    if (!VerQueryValueW(data.data(), L"\\", reinterpret_cast<void **>(&version), &size)
            || size < sizeof(*version) || version->dwSignature != VS_FFI_SIGNATURE)
        return false;
    *out = (static_cast<ULONGLONG>(version->dwFileVersionMS) << 32) | version->dwFileVersionLS;
    return true;
}
// Whether the effective registration (the HKCR view merges HKCU over HKLM)
// already names this module, or a module of the same file version elsewhere,
// typically an installation's per-machine registration seen by a copy of it.
// REG_EXPAND_SZ values are expanded by SHRegGetValue before the comparison.
bool registrationMatches(const wchar_t *id, const wchar_t *path, bool acceptSameVersion) {
    wchar_t key[100], registered[MAX_PATH], full[MAX_PATH];
    swprintf_s(key, L"CLSID\\%s\\InprocServer32", id);
    DWORD bytes = sizeof(registered);
    if (SHRegGetValueW(HKEY_CLASSES_ROOT, key, nullptr, SRRF_RT_REG_SZ, nullptr, registered, &bytes) != ERROR_SUCCESS)
        return false;
    const DWORD length = GetFullPathNameW(registered, ARRAYSIZE(full), full, nullptr);
    if (!length || length >= ARRAYSIZE(full)) return false;
    if (_wcsicmp(full, path) == 0) return true;
    ULONGLONG registeredVersion = 0, ownVersion = 0;
    return acceptSameVersion && fileVersion(full, &registeredVersion) && fileVersion(path, &ownVersion)
        && registeredVersion == ownVersion;
}

// Only the root identifier under the junction is our own: it carries the
// absolute native PIDL of the folder shown. The items of that folder are the
// native folder's own child identifiers, passed to the Shell unchanged. The
// native PIDL payload is opaque; its documented SHITEMID lengths are validated
// before delegation.
HRESULT wrapItem(PCUIDLIST_RELATIVE native, USHORT kind, PITEMID_CHILD *out) {
    if (!native || !out) return E_POINTER;
    *out = nullptr;
    const UINT size = ILGetSize(native);
    if (size > USHRT_MAX - sizeof(ItemHeader)) return HRESULT_FROM_WIN32(ERROR_BUFFER_OVERFLOW);
    const size_t component = sizeof(ItemHeader) + size;
    auto *memory = static_cast<BYTE *>(CoTaskMemAlloc(component + sizeof(USHORT)));
    if (!memory) return E_OUTOFMEMORY;
    const ItemHeader header = {static_cast<USHORT>(component), itemSignature, 1, kind};
    memcpy(memory, &header, sizeof(header));
    memcpy(memory + sizeof(header), native, size);
    const USHORT end = 0;
    memcpy(memory + component, &end, sizeof(end));
    *out = reinterpret_cast<PITEMID_CHILD>(memory);
    return S_OK;
}

HRESULT unwrapItem(PCUIDLIST_RELATIVE item, USHORT kind, PCUIDLIST_RELATIVE *native) {
    if (!item || !native) return E_POINTER;
    *native = nullptr;
    const UINT size = item->mkid.cb;
    if (size < sizeof(ItemHeader) + sizeof(USHORT)) return E_INVALIDARG;
    ItemHeader header = {};
    memcpy(&header, item, sizeof(header));
    if (header.signature != itemSignature || header.version != 1 || header.kind != kind) return E_INVALIDARG;
    const BYTE *payload = reinterpret_cast<const BYTE *>(item) + sizeof(header);
    const size_t length = size - sizeof(header);
    size_t offset = 0;
    while (offset + sizeof(USHORT) <= length) {
        USHORT cb = 0;
        memcpy(&cb, payload + offset, sizeof(cb));
        if (!cb) {
            if (offset + sizeof(cb) != length) return E_INVALIDARG;
            *native = reinterpret_cast<PCUIDLIST_RELATIVE>(payload);
            return S_OK;
        }
        if (cb < sizeof(USHORT) || cb > length - offset) return E_INVALIDARG;
        offset += cb;
    }
    return E_INVALIDARG;
}

struct PropertyValue {
    PROPVARIANT value = {};
    ~PropertyValue() { PropVariantClear(&value); }
};

struct SortValueEntry {
    std::string id;
    std::shared_ptr<PropertyValue> value;
    size_t bytes = 0;
};

// Owned by one view callback. The Shell also binds folders on sort workers.
// Never hold the mutex across a native call, which can reenter the callback.
struct SortValues {
    std::string root;
    std::mutex mutex;
    std::unordered_map<ULONG_PTR, SortValueEntry> columns[3];
    size_t entries = 0, bytes = 0;
    unsigned generation = 0;
    bool active = true;
    bool full = false;
    void invalidate(bool closing = false) {
        std::lock_guard<std::mutex> lock(mutex);
        if (closing) active = false;
        ++generation;
        for (auto &column : columns) column.clear();
        entries = bytes = 0;
        full = false;
    }
};

// The Shell can bind another Folder to perform a view's comparisons. Keep
// only weak references between apartments; the view still owns and
// invalidates its values, including when it closes.
std::mutex viewSortMutex;
std::vector<std::weak_ptr<SortValues>> viewSortValues;
std::shared_ptr<SortValues> findSortValues(PCIDLIST_ABSOLUTE root) {
    if (!root) return {};
    std::lock_guard<std::mutex> lock(viewSortMutex);
    const UINT length = ILGetSize(root);
    for (auto entry = viewSortValues.begin(); entry != viewSortValues.end();) {
        const auto values = entry->lock();
        if (!values) { entry = viewSortValues.erase(entry); continue; }
        if (values->root.size() == length && memcmp(values->root.data(), root, length) == 0)
            return values;
        ++entry;
    }
    return {};
}

int cachedSortColumn(const SHCOLUMNID &key) {
    if (key.fmtid == PKEY_ItemNameDisplay.fmtid && key.pid == PKEY_ItemNameDisplay.pid) return 0;
    if (key.fmtid == PKEY_DateModified.fmtid && key.pid == PKEY_DateModified.pid) return 1;
    if (key.fmtid == PKEY_Size.fmtid && key.pid == PKEY_Size.pid) return 2;
    return -1;
}

HRESULT cachedSortValue(IShellFolder2 *source, const std::shared_ptr<SortValues> &cache,
        int column, PCUITEMID_CHILD child, const SHCOLUMNID &key,
        std::shared_ptr<PropertyValue> &out) {
    const UINT length = ILGetSize(child);
    const ULONG_PTR address = reinterpret_cast<ULONG_PTR>(child);
    auto &values = cache->columns[column];
    unsigned generation;
    {
        std::lock_guard<std::mutex> lock(cache->mutex);
        if (!cache->active) return S_FALSE;
        const auto found = values.find(address);
        // Addresses are lookup hints, never identities. A reused address must
        // match every identifier byte before its old value can be reused.
        if (found != values.end()) {
            if (found->second.id.size() == length && memcmp(found->second.id.data(), child, length) == 0) {
                out = found->second.value; return S_OK;
            }
            cache->bytes -= found->second.bytes; --cache->entries;
            values.erase(found);
        }
        // Once bounded storage is full, misses use the original stack-based
        // comparison rather than allocating values that cannot be retained.
        if (cache->full || !cache->active) return S_FALSE;
        generation = cache->generation;
    }
    std::string id(reinterpret_cast<const char *>(child), length);
    auto value = std::make_shared<PropertyValue>();
    CComVariant native;
    HRESULT hr = source->GetDetailsEx(child, &key, &native);
    if (FAILED(hr)) return hr;
    hr = VariantToPropVariant(&native, &value->value);
    if (FAILED(hr)) return hr;
    // Bound both item count and retained payload. Unexpected dynamic property
    // types are compared normally but not retained.
    size_t bytes = id.size() + sizeof(PropertyValue);
    const VARTYPE type = value->value.vt;
    bool retain = type == VT_EMPTY || type == VT_NULL || type == VT_FILETIME || type == VT_DATE
        || type == VT_UI8 || type == VT_I8 || type == VT_UI4 || type == VT_I4;
    if (type == VT_LPWSTR) { bytes += ((value->value.pwszVal ? wcslen(value->value.pwszVal) : 0) + 1) * sizeof(wchar_t); retain = true; }
    if (type == VT_BSTR) { bytes += SysStringByteLen(value->value.bstrVal); retain = true; }
    std::lock_guard<std::mutex> lock(cache->mutex);
    if (retain && cache->active && cache->generation == generation) {
        if (cache->entries >= 8192 || bytes > 2 * 1024 * 1024 - cache->bytes) cache->full = true;
        else if (values.emplace(address, SortValueEntry{std::move(id), value, bytes}).second) {
            ++cache->entries; cache->bytes += bytes;
        }
    }
    out = std::move(value);
    return S_OK;
}

// The view registers for changes of the native folder itself (SFVM_GETNOTIFY
// documents a location other than the one viewed). Its items being the native
// identifiers, the Shell's own notifications apply to them without a relay.
class ViewCallback : public IShellFolderViewCB {
    LONG references = 1;
    CComHeapPtr<ITEMIDLIST_ABSOLUTE> nativeRoot;
    std::shared_ptr<SortValues> sortValues;
public:
    ViewCallback() { ++objects; }
    ~ViewCallback() {
        if (sortValues) sortValues->invalidate(true);
        --objects;
    }
    HRESULT initialize(PCIDLIST_ABSOLUTE native, const std::shared_ptr<SortValues> &values) {
        sortValues = values;
        nativeRoot.Attach(ILCloneFull(native));
        return nativeRoot ? S_OK : E_OUTOFMEMORY;
    }
    STDMETHODIMP QueryInterface(REFIID iid, void **out) override {
        if (!out) return E_POINTER; *out = nullptr;
        if (iid != IID_IUnknown && iid != IID_IShellFolderViewCB) return E_NOINTERFACE;
        *out = static_cast<IShellFolderViewCB *>(this); AddRef(); return S_OK;
    }
    STDMETHODIMP_(ULONG) AddRef() override { return static_cast<ULONG>(InterlockedIncrement(&references)); }
    STDMETHODIMP_(ULONG) Release() override { const ULONG n = static_cast<ULONG>(InterlockedDecrement(&references)); if (!n) delete this; return n; }
    STDMETHODIMP MessageSFVCB(UINT message, WPARAM wParam, LPARAM lParam) noexcept override {
        // Clear before DefView handles the native change. Keep its default
        // handling, including the original notification identifiers.
        if (message == SFVM_FSNOTIFY && sortValues) sortValues->invalidate();
        if (message == SFVM_GETNOTIFY) {
            if (!wParam || !lParam) return E_POINTER;
            *reinterpret_cast<PCIDLIST_ABSOLUTE *>(wParam) = nativeRoot;
            *reinterpret_cast<LONG *>(lParam) = changeEvents;
            return S_OK;
        }
        return E_NOTIMPL;
    }
};

// Decorate native folder targets without replacing the Shell view's OLE
// registration. The policy is bound only for an internal spatial gesture.
class IconDropTarget : public IDropTarget, public IObjectWithSite {
    LONG references = 1;
    CComPtr<IDropTarget> native;
    CComPtr<IIconDropPolicySite> site;
    CComPtr<IIconDropPolicy> policy;
    CComPtr<IDataObject> data;
    const bool item; // An item's target or the background's, for the Debug trace.
    bool entered = false;
    DWORD allowedEffects = DROPEFFECT_NONE;
    HRESULT update(DWORD keys, POINTL point, DWORD *effect) {
        if (!effect) return E_POINTER;
        const HRESULT decision = policy ? policy->Placement(point, keys) : S_FALSE;
        if (FAILED(decision)) {
            if (entered) { native->DragLeave(); entered = false; }
            *effect = DROPEFFECT_NONE;
            return S_OK;
        }
        // Keep the native negotiation alive while placement is reserved.
        // The Shell caches a rejected target, and S is not an OLE modifier:
        // returning NONE here can prevent recovery when S is released. Drop
        // remains the authoritative veto for a reserved placement gesture.
        if (!entered) {
            *effect = allowedEffects;
            const HRESULT result = native->DragEnter(data, keys, point, effect);
            entered = SUCCEEDED(result);
            return result;
        }
        *effect = allowedEffects;
        return native->DragOver(keys, point, effect);
    }
public:
    IconDropTarget(IDropTarget *value, IIconDropPolicySite *owner, bool forItem)
        : native(value), site(owner), item(forItem) {
        ++objects;
    }
    ~IconDropTarget() { if (entered) native->DragLeave(); --objects; }
    STDMETHODIMP QueryInterface(REFIID iid, void **out) override {
        if (!out) return E_POINTER;
        *out = nullptr;
        if (iid == IID_IUnknown || iid == IID_IDropTarget) *out = static_cast<IDropTarget *>(this);
        else if (iid == IID_IObjectWithSite) {
            CComQIPtr<IObjectWithSite> attached(native);
            if (!attached) return E_NOINTERFACE;
            *out = static_cast<IObjectWithSite *>(this);
        } else {
#ifdef FILESPACER_DEBUG
            CComPtr<IUnknown> accepted;
            if (SUCCEEDED(native->QueryInterface(iid, reinterpret_cast<void **>(&accepted))) && accepted) {
                wchar_t name[40] = {};
                if (StringFromGUID2(iid, name, _countof(name)))
                    debugPrintf(L"DROP INTERFACE masked=%s target=%s\n", name, item ? L"item" : L"background");
            }
#endif
            return E_NOINTERFACE;
        }
        AddRef(); return S_OK;
    }
    STDMETHODIMP SetSite(IUnknown *value) override {
        CComPtr<IDropTarget> keepAlive(this);
        CComQIPtr<IObjectWithSite> attached(native);
        return attached ? attached->SetSite(value) : E_NOINTERFACE;
    }
    STDMETHODIMP GetSite(REFIID iid, void **out) override {
        if (!out) return E_POINTER;
        *out = nullptr;
        CComPtr<IDropTarget> keepAlive(this);
        CComQIPtr<IObjectWithSite> attached(native);
        return attached ? attached->GetSite(iid, out) : E_NOINTERFACE;
    }
    STDMETHODIMP_(ULONG) AddRef() override { return static_cast<ULONG>(InterlockedIncrement(&references)); }
    STDMETHODIMP_(ULONG) Release() override {
        const ULONG count = static_cast<ULONG>(InterlockedDecrement(&references));
        if (!count) delete this;
        return count;
    }
    STDMETHODIMP DragEnter(IDataObject *object, DWORD keys, POINTL point, DWORD *effect) override {
        CComPtr<IDropTarget> keepAlive(this);
        DragLeave();
        if (!effect) return E_POINTER;
        allowedEffects = *effect;
        data = object;
        HRESULT result = site->GetIconDropPolicy(&policy);
        if (SUCCEEDED(result)) result = update(keys, point, effect);
        // A refused entry receives no DragLeave: release what it retained.
        if (FAILED(result)) DragLeave();
        return result;
    }
    STDMETHODIMP DragOver(DWORD keys, POINTL point, DWORD *effect) override {
        CComPtr<IDropTarget> keepAlive(this);
        return update(keys, point, effect);
    }
    STDMETHODIMP DragLeave() override {
        CComPtr<IDropTarget> keepAlive(this);
        const HRESULT result = entered ? native->DragLeave() : S_OK;
        entered = false; data.Release(); policy.Release();
        return result;
    }
    STDMETHODIMP Drop(IDataObject *object, DWORD keys, POINTL point, DWORD *effect) override {
        CComPtr<IDropTarget> keepAlive(this);
        // No DragLeave follows a Drop: every exit leaves the native target.
        if (!effect) { DragLeave(); return E_POINTER; }
        if (!policy) {
            const HRESULT result = site->GetIconDropPolicy(&policy);
            if (FAILED(result)) { DragLeave(); *effect = DROPEFFECT_NONE; return result; }
        }
        const HRESULT decision = policy ? policy->Placement(point, keys) : S_FALSE;
        if (decision != S_FALSE) { DragLeave(); *effect = DROPEFFECT_NONE; return DRAGDROP_S_CANCEL; }
        HRESULT result = S_OK;
        if (!entered) {
            *effect = allowedEffects;
            result = native->DragEnter(object, keys, point, effect);
            entered = SUCCEEDED(result);
            if (entered && !*effect) { DragLeave(); return DRAGDROP_S_CANCEL; }
        }
        if (SUCCEEDED(result)) {
            *effect = allowedEffects;
            result = native->Drop(object, keys, point, effect);
        }
        entered = false; data.Release(); policy.Release();
        return result;
    }
};

HRESULT decorateDropTarget(IIconDropPolicySite *site, PCUITEMID_CHILD id, void **out) {
    CComPtr<IDropTarget> native;
    native.Attach(static_cast<IDropTarget *>(*out)); *out = nullptr;
    if (!native) return E_NOINTERFACE;
    auto decorated = new(std::nothrow) IconDropTarget(native, site, id != nullptr);
    if (!decorated) return E_OUTOFMEMORY;
    *out = static_cast<IDropTarget *>(decorated);
    return S_OK;
}

// Only background callers acquire a slot. Bound simultaneous customization
// reads across views, including slow or unavailable shares. Busy optional work
// falls back immediately instead of consuming waiting Shell workers.
class ShareIconReadSlot {
    HANDLE semaphore = nullptr; // Borrowed; this object owns one acquired slot.
public:
    ShareIconReadSlot() {
        static const std::unique_ptr<void, decltype(&CloseHandle)> slots(
            CreateSemaphoreW(nullptr, 4, 4, nullptr), &CloseHandle);
        if (slots && WaitForSingleObject(slots.get(), 0) == WAIT_OBJECT_0)
            semaphore = slots.get();
    }
    ~ShareIconReadSlot() { if (semaphore) ReleaseSemaphore(semaphore, 1, nullptr); }
    explicit operator bool() const { return semaphore != nullptr; }
    ShareIconReadSlot(const ShareIconReadSlot &) = delete;
    ShareIconReadSlot &operator=(const ShareIconReadSlot &) = delete;
};

// Shared only by icon extractors from one enumeration. No COM interface or
// window is retained by the background work. A refresh creates new entries;
// old requests can finish safely without publishing into the new enumeration.
struct ShareIconLocation {
    std::mutex mutex;
    bool loaded = false;
    std::wstring file;
    int index = 0;

    void load(const wchar_t *folder) {
        if (loaded) return;
        loaded = true; // Cache failures too, until the next enumeration.
        const DWORD attributes = GetFileAttributesW(folder);
        if (attributes == INVALID_FILE_ATTRIBUTES || !(attributes & FILE_ATTRIBUTE_DIRECTORY)
                || !(attributes & (FILE_ATTRIBUTE_READONLY | FILE_ATTRIBUTE_SYSTEM))) return;
        wchar_t ini[MAX_PATH], resource[MAX_PATH], expanded[MAX_PATH], absolute[MAX_PATH];
        if (!PathCombineW(ini, folder, L"desktop.ini")) return;
        const DWORD iniAttributes = GetFileAttributesW(ini);
        if (iniAttributes == INVALID_FILE_ATTRIBUTES || (iniAttributes & FILE_ATTRIBUTE_DIRECTORY)
                || !(iniAttributes & FILE_ATTRIBUTE_HIDDEN) || !(iniAttributes & FILE_ATTRIBUTE_SYSTEM)) return;
        // SHGetSetFolderCustomSettings can retain a stale Shell customization.
        // Profile APIs read the current INI; the Shell parses the resource pair.
        DWORD count = GetPrivateProfileStringW(L".ShellClassInfo", L"IconResource", L"",
            resource, ARRAYSIZE(resource), ini);
        if (count >= ARRAYSIZE(resource) - 1) return;
        int resourceIndex = 0;
        if (count) resourceIndex = PathParseIconLocationW(resource);
        else {
            count = GetPrivateProfileStringW(L".ShellClassInfo", L"IconFile", L"",
                resource, ARRAYSIZE(resource), ini);
            if (!count || count >= ARRAYSIZE(resource) - 1) return;
            resourceIndex = static_cast<int>(GetPrivateProfileIntW(L".ShellClassInfo", L"IconIndex", 0, ini));
        }
        const DWORD length = ExpandEnvironmentStringsW(resource, expanded, ARRAYSIZE(expanded));
        if (!length || length > ARRAYSIZE(expanded)) return;
        if (PathIsRelativeW(expanded)) {
            if (!PathCombineW(absolute, folder, expanded)) return;
        } else if (FAILED(StringCchCopyW(absolute, ARRAYSIZE(absolute), expanded))) return;
        const DWORD iconAttributes = GetFileAttributesW(absolute);
        if (iconAttributes == INVALID_FILE_ATTRIBUTES || (iconAttributes & FILE_ATTRIBUTE_DIRECTORY)) return;
        file = absolute;
        index = resourceIndex;
    }
};

class ShareIcon : public IExtractIconW {
    LONG references = 1;
    CComPtr<IUnknown> marshaler;
    CComHeapPtr<ITEMIDLIST_ABSOLUTE> native;
    std::wstring folder;
    std::shared_ptr<ShareIconLocation> location;
    DWORD ownerThread;

    HRESULT nativeExtractor(IExtractIconW **out) const {
        CComPtr<IShellFolder> parent;
        PCUITEMID_CHILD child = nullptr;
        HRESULT hr = SHBindToParent(native, IID_PPV_ARGS(&parent), &child);
        return SUCCEEDED(hr) ? parent->GetUIObjectOf(nullptr, 1, &child, IID_IExtractIconW,
            nullptr, reinterpret_cast<void **>(out)) : hr;
    }
public:
    ShareIcon(PCIDLIST_ABSOLUTE id, const wchar_t *path,
            std::shared_ptr<ShareIconLocation> cached, DWORD thread)
        : folder(path), location(std::move(cached)), ownerThread(thread) {
        native.Attach(ILCloneFull(id));
        CoCreateFreeThreadedMarshaler(static_cast<IExtractIconW *>(this), &marshaler);
        ++objects;
    }
    ~ShareIcon() { --objects; }
    bool valid() const { return native != nullptr && marshaler != nullptr; }
    STDMETHODIMP QueryInterface(REFIID iid, void **out) override {
        if (!out) return E_POINTER;
        *out = nullptr;
        if (iid == IID_IMarshal && marshaler) return marshaler->QueryInterface(iid, out);
        if (iid == IID_IUnknown || iid == IID_IExtractIconW) *out = static_cast<IExtractIconW *>(this);
        else return E_NOINTERFACE;
        AddRef(); return S_OK;
    }
    STDMETHODIMP_(ULONG) AddRef() override { return static_cast<ULONG>(InterlockedIncrement(&references)); }
    STDMETHODIMP_(ULONG) Release() override {
        const ULONG remaining = static_cast<ULONG>(InterlockedDecrement(&references));
        if (!remaining) delete this;
        return remaining;
    }
    STDMETHODIMP GetIconLocation(UINT flags, LPWSTR file, UINT count, int *index, UINT *outFlags) override {
        if (!file || !count || !index || !outFlags) return E_POINTER;
        file[0] = 0; *index = 0; *outFlags = 0;
        // E_PENDING is the public Shell protocol for free-threaded extraction.
        // Even a synchronous caller on the view thread must never start SMB I/O.
        if (flags & GIL_DEFAULTICON) return S_FALSE;
        if (flags & GIL_ASYNC) return E_PENDING;
        if (!ownerThread || GetCurrentThreadId() == ownerThread) return S_FALSE;
        ShareIconReadSlot slot;
        if (!slot) return S_FALSE;
        try {
            std::unique_lock<std::mutex> lock(location->mutex, std::try_to_lock);
            if (!lock.owns_lock()) return S_FALSE;
            location->load(folder.c_str());
            if (!location->file.empty()) {
                const HRESULT hr = StringCchCopyW(file, count, location->file.c_str());
                if (SUCCEEDED(hr)) *index = location->index;
                return hr;
            }
        } catch (const std::bad_alloc &) { return E_OUTOFMEMORY; }
        CComPtr<IExtractIconW> fallback;
        const HRESULT hr = nativeExtractor(&fallback);
        return SUCCEEDED(hr) ? fallback->GetIconLocation(flags, file, count, index, outFlags) : S_FALSE;
    }
    STDMETHODIMP Extract(LPCWSTR file, UINT index, HICON *large, HICON *smallIcon, UINT size) override {
        if (large) *large = nullptr;
        if (smallIcon) *smallIcon = nullptr;
        if (!ownerThread || GetCurrentThreadId() == ownerThread) return S_FALSE;
        ShareIconReadSlot slot;
        if (!slot) return S_FALSE;
        // The Shell owns the returned HICONs. Its public resource extractor
        // also supports negative resource IDs and all requested icon sizes.
        const HRESULT hr = SHDefExtractIconW(file, static_cast<int>(index), 0, large, smallIcon, size);
        if (hr == S_OK) return hr;
        CComPtr<IExtractIconW> fallback;
        if (FAILED(nativeExtractor(&fallback))) return S_FALSE;
        wchar_t nativeFile[MAX_PATH]; int nativeIndex = 0; UINT nativeFlags = 0;
        if (fallback->GetIconLocation(0, nativeFile, ARRAYSIZE(nativeFile), &nativeIndex, &nativeFlags) != S_OK)
            return S_FALSE;
        return (nativeFlags & GIL_NOTFILENAME)
            ? fallback->Extract(nativeFile, static_cast<UINT>(nativeIndex), large, smallIcon, size)
            : SHDefExtractIconW(nativeFile, nativeIndex, 0, large, smallIcon, size);
    }

};

class Folder : public IShellFolder2, public IPersistFolder2, public IMixedFolder, public IShellIcon, public IShellIconOverlay, public IIconDropPolicySite {
    LONG references = 1;
    CLSID clsid;
    CComPtr<IShellFolder2> source;
    CComPtr<IIconDropPolicy> dropPolicy;
    CComPtr<IShellIcon> sourceIcons;
    CComPtr<IShellIconOverlay> sourceOverlays;
    CComHeapPtr<ITEMIDLIST_ABSOLUTE> nativeRoot, viewRoot;
    bool server = false;
    std::unordered_map<std::wstring, std::shared_ptr<ShareIconLocation>> shareIcons;
    std::weak_ptr<SortValues> sortValues;
    bool sortCacheBound = false;
    // Root (no source): our own first identifier, then native identifiers.
    // Wrapped folder: native identifiers relative to the native root.
    HRESULT nativeAbsolute(PCUIDLIST_RELATIVE id, PIDLIST_ABSOLUTE *out) {
        if (!id || !out) return E_POINTER; *out = nullptr;
        if (source) {
            *out = ILCombine(nativeRoot, id);
        } else {
            PCUIDLIST_RELATIVE native = nullptr;
            const HRESULT hr = unwrapItem(id, absoluteItem, &native);
            if (FAILED(hr)) return hr;
            CComHeapPtr<ITEMIDLIST_ABSOLUTE> first; first.Attach(ILCloneFull(reinterpret_cast<PCUIDLIST_ABSOLUTE>(native)));
            if (!first) return E_OUTOFMEMORY;
            if (!ILIsEmpty(ILNext(id))) *out = ILCombine(first, ILNext(id));
            else *out = first.Detach();
        }
        return *out ? S_OK : E_OUTOFMEMORY;
    }
    static bool folderInterface(REFIID iid) {
        return iid == IID_IUnknown || iid == IID_IShellFolder || iid == IID_IShellFolder2
            || iid == IID_IPersist || iid == IID_IPersistFolder || iid == IID_IPersistFolder2
            || iid == IID_IShellIcon || iid == IID_IShellIconOverlay || iid == __uuidof(IMixedFolder) || iid == __uuidof(IIconDropPolicySite);
    }
public:
    explicit Folder(REFCLSID value) : clsid(value) { ++objects; }
    ~Folder() { --objects; }
    HRESULT bind(PCIDLIST_ABSOLUTE native, PCIDLIST_ABSOLUTE shown, IBindCtx *context) {
        nativeRoot.Attach(ILCloneFull(native)); viewRoot.Attach(ILCloneFull(shown));
        if (!nativeRoot || !viewRoot) return E_OUTOFMEMORY;
        const HRESULT hr = SHBindToObject(nullptr, nativeRoot, context, IID_PPV_ARGS(&source));
        if (SUCCEEDED(hr)) {
            source->QueryInterface(IID_PPV_ARGS(&sourceIcons)); source->QueryInterface(IID_PPV_ARGS(&sourceOverlays));
            CComHeapPtr<wchar_t> name;
            server = SUCCEEDED(SHGetNameFromIDList(nativeRoot, SIGDN_DESKTOPABSOLUTEPARSING, &name))
                && PathIsUNCServerW(name);
        }
        return hr;
    }
    STDMETHODIMP QueryInterface(REFIID iid, void **out) override {
        if (!out) return E_POINTER; *out = nullptr;
        if (iid == IID_IUnknown || iid == IID_IShellFolder || iid == IID_IShellFolder2) *out = static_cast<IShellFolder2 *>(this);
        else if (iid == IID_IPersist || iid == IID_IPersistFolder || iid == IID_IPersistFolder2) *out = static_cast<IPersistFolder2 *>(this);
        else if (iid == IID_IShellIcon) *out = static_cast<IShellIcon *>(this);
        else if (iid == IID_IShellIconOverlay && sourceOverlays) *out = static_cast<IShellIconOverlay *>(this);
        else if (iid == __uuidof(IMixedFolder)) *out = static_cast<IMixedFolder *>(this);
        else if (iid == __uuidof(IIconDropPolicySite)) *out = static_cast<IIconDropPolicySite *>(this);
        else return E_NOINTERFACE;
        AddRef(); return S_OK;
    }
    STDMETHODIMP_(ULONG) AddRef() override { return static_cast<ULONG>(InterlockedIncrement(&references)); }
    STDMETHODIMP_(ULONG) Release() override { const ULONG n = static_cast<ULONG>(InterlockedDecrement(&references)); if (!n) delete this; return n; }
    STDMETHODIMP SetIconDropPolicy(IIconDropPolicy *policy) override { dropPolicy = policy; return S_OK; }
    STDMETHODIMP GetIconDropPolicy(IIconDropPolicy **policy) override {
        if (!policy) return E_POINTER;
        return dropPolicy.CopyTo(policy);
    }
    STDMETHODIMP GetClassID(CLSID *out) override { if (!out) return E_POINTER; *out = clsid; return S_OK; }
    STDMETHODIMP Initialize(PCIDLIST_ABSOLUTE id) override {
        if (!id) return E_POINTER;
        CComHeapPtr<ITEMIDLIST_ABSOLUTE> copy; copy.Attach(ILCloneFull(id));
        if (!copy) return E_OUTOFMEMORY;
        viewRoot.Free(); viewRoot.Attach(copy.Detach()); return S_OK;
    }
    STDMETHODIMP GetCurFolder(PIDLIST_ABSOLUTE *out) override {
        if (!out) return E_POINTER; *out = nullptr;
        if (!viewRoot) return S_FALSE;
        *out = ILCloneFull(viewRoot); return *out ? S_OK : E_OUTOFMEMORY;
    }
    // An item of the view carries the native identifier; only its parent differs.
    STDMETHODIMP NativeItem(PCUITEMID_CHILD child, REFIID iid, void **out) override {
        if (!out) return E_POINTER; *out = nullptr;
        CComHeapPtr<ITEMIDLIST_ABSOLUTE> absolute;
        const HRESULT hr = nativeAbsolute(child, &absolute);
        return SUCCEEDED(hr) ? SHCreateItemFromIDList(absolute, iid, out) : hr;
    }
    STDMETHODIMP GetIconOf(PCUITEMID_CHILD child, UINT flags, int *index) override {
        if (!child || !index) return E_POINTER;
        *index = -1;
        if (server) return S_FALSE; // Ask IExtractIconW instead of the generic share image.
        return sourceIcons ? sourceIcons->GetIconOf(child, flags, index) : S_FALSE;
    }
    // The Shell asks the folder for overlays before drawing each icon; without
    // this delegation shortcut arrows and sync states vanish from mixed views.
    STDMETHODIMP GetOverlayIndex(PCUITEMID_CHILD child, int *index) override {
        if (!child || !index) return E_POINTER;
        return sourceOverlays ? sourceOverlays->GetOverlayIndex(child, index) : E_NOTIMPL;
    }
    STDMETHODIMP GetOverlayIconIndex(PCUITEMID_CHILD child, int *index) override {
        if (!child || !index) return E_POINTER;
        return sourceOverlays ? sourceOverlays->GetOverlayIconIndex(child, index) : E_NOTIMPL;
    }
    STDMETHODIMP ParseDisplayName(HWND hwnd, IBindCtx *context, LPWSTR name, ULONG *eaten, PIDLIST_RELATIVE *out, ULONG *attributes) override {
        if (!out) return E_POINTER; *out = nullptr;
        if (source) return source->ParseDisplayName(hwnd, context, name, eaten, out, attributes);
        CComHeapPtr<ITEMIDLIST_ABSOLUTE> native;
        HRESULT hr = SHParseDisplayName(name, context, &native, attributes ? *attributes : 0, attributes);
        if (FAILED(hr)) return hr;
        hr = wrapItem(native, absoluteItem, reinterpret_cast<PITEMID_CHILD *>(out));
        if (SUCCEEDED(hr) && eaten) *eaten = static_cast<ULONG>(wcslen(name));
        return hr;
    }
    STDMETHODIMP EnumObjects(HWND hwnd, SHCONTF flags, IEnumIDList **out) override {
        if (!out) return E_POINTER; *out = nullptr;
        shareIcons.clear();
        if (source) if (auto values = findSortValues(viewRoot)) values->invalidate();
        return source ? source->EnumObjects(hwnd, flags, out) : S_FALSE;
    }
    STDMETHODIMP BindToObject(PCUIDLIST_RELATIVE id, IBindCtx *context, REFIID iid, void **out) override {
        if (!out) return E_POINTER; *out = nullptr;
        CComHeapPtr<ITEMIDLIST_ABSOLUTE> native, shown;
        HRESULT hr = nativeAbsolute(id, &native);
        if (FAILED(hr)) return hr;
        // Only the folder contract is wrapped. Any other handler (stream, property
        // store, thumbnail...) comes from the native folder with the caller's bind context.
        if (!folderInterface(iid)) return SHBindToObject(nullptr, native, context, iid, out);
        shown.Attach(ILCombine(viewRoot, id)); if (!shown) return E_OUTOFMEMORY;
        auto *folder = new(std::nothrow) Folder(clsid); if (!folder) return E_OUTOFMEMORY;
        hr = folder->bind(native, shown, context);
        if (SUCCEEDED(hr)) hr = folder->QueryInterface(iid, out);
        folder->Release(); return hr;
    }
    STDMETHODIMP BindToStorage(PCUIDLIST_RELATIVE id, IBindCtx *context, REFIID iid, void **out) override {
        if (!out) return E_POINTER; *out = nullptr;
        return source ? source->BindToStorage(id, context, iid, out) : E_NOTIMPL;
    }
    STDMETHODIMP CompareIDs(LPARAM flags, PCUIDLIST_RELATIVE left, PCUIDLIST_RELATIVE right) override {
        if (!source) return E_NOTIMPL;
        const ULONG_PTR rule = static_cast<ULONG_PTR>(flags);
        // Identity comparisons and multi-level identifiers keep the native order;
        // a column comparison of two children is the value comparison, folders included.
        if (server || (rule & static_cast<ULONG_PTR>(SHCIDS_CANONICALONLY | SHCIDS_ALLFIELDS))
                || !ILIsChild(left) || !ILIsChild(right))
            return source->CompareIDs(flags, left, right);
        SHCOLUMNID key = {};
        HRESULT hr = source->MapColumnToSCID(static_cast<UINT>(rule & static_cast<ULONG_PTR>(SHCIDS_COLUMNMASK)), &key);
        if (FAILED(hr)) return hr;
        const int column = cachedSortColumn(key);
        // Most bound folders only serve metadata or identity requests. Resolve
        // a view cache only when this object actually compares column values.
        if (column >= 0 && !sortCacheBound) {
            sortValues = findSortValues(viewRoot); sortCacheBound = true;
        }
        const auto values = sortValues.lock();
        std::shared_ptr<PropertyValue> cachedFirst, cachedSecond;
        bool cached = false;
        if (column >= 0 && values) {
            try {
                hr = cachedSortValue(source, values, column, reinterpret_cast<PCUITEMID_CHILD>(left), key, cachedFirst);
                if (FAILED(hr)) return hr;
                if (hr == S_OK) {
                    hr = cachedSortValue(source, values, column, reinterpret_cast<PCUITEMID_CHILD>(right), key, cachedSecond);
                    if (FAILED(hr)) return hr;
                    cached = hr == S_OK;
                }
            } catch (const std::bad_alloc &) {
                // The optimization is optional; keep the original comparison.
            }
        }
        PropertyValue av, bv;
        if (!cached) {
            CComVariant first, second;
            hr = source->GetDetailsEx(reinterpret_cast<PCUITEMID_CHILD>(left), &key, &first); if (FAILED(hr)) return hr;
            hr = source->GetDetailsEx(reinterpret_cast<PCUITEMID_CHILD>(right), &key, &second); if (FAILED(hr)) return hr;
            hr = VariantToPropVariant(&first, &av.value); if (FAILED(hr)) return hr;
            hr = VariantToPropVariant(&second, &bv.value); if (FAILED(hr)) return hr;
        }
        const int order = PropVariantCompareEx(cached ? cachedFirst->value : av.value,
            cached ? cachedSecond->value : bv.value, PVCU_DEFAULT, PVCF_DEFAULT);
        return MAKE_HRESULT(SEVERITY_SUCCESS, 0, static_cast<USHORT>(static_cast<short>(order)));
    }
    STDMETHODIMP CreateViewObject(HWND hwnd, REFIID iid, void **out) override {
        if (!out) return E_POINTER; *out = nullptr;
        if (!source) return E_NOINTERFACE;
        if (iid == IID_IShellView) {
            CComPtr<ViewCallback> callback; callback.Attach(new(std::nothrow) ViewCallback());
            if (!callback) return E_OUTOFMEMORY;
            std::shared_ptr<SortValues> values;
            try {
                values = std::make_shared<SortValues>();
                values->root.assign(reinterpret_cast<const char *>(viewRoot.m_pData), ILGetSize(viewRoot));
                (void)findSortValues(viewRoot); // Prune expired view references.
                std::lock_guard<std::mutex> lock(viewSortMutex);
                viewSortValues.emplace_back(values);
            } catch (const std::bad_alloc &) { values.reset(); }
            HRESULT hr = callback->initialize(nativeRoot, values); if (FAILED(hr)) return hr;
            SFV_CREATE create = {sizeof(create)}; create.pshf = this; create.psfvcb = callback;
            CComPtr<IShellView> view;
            hr = SHCreateShellFolderView(&create, &view);
            if (FAILED(hr)) return hr;
            sortValues = values;
            sortCacheBound = true;
            // This marker is queried in-process; it has no cross-process proxy.
            CComPtr<IUnknown> nativeView;
            hr = view->QueryInterface(IID_CDefView, reinterpret_cast<void **>(&nativeView));
            return SUCCEEDED(hr) ? view->QueryInterface(iid, out) : hr;
        }
        // Categories, background menu and drop target receive native identifiers:
        // the native folder's own objects serve unchanged.
        if (iid == IID_ICategoryProvider || iid == IID_IContextMenu || iid == IID_IDropTarget) {
            const HRESULT result = source->CreateViewObject(hwnd, iid, out);
            return SUCCEEDED(result) && iid == IID_IDropTarget ? decorateDropTarget(this, nullptr, out) : result;
        }
        return E_NOINTERFACE;
    }
    STDMETHODIMP GetAttributesOf(UINT count, PCUITEMID_CHILD_ARRAY ids, SFGAOF *attributes) override {
        if (!attributes || (count && !ids)) return E_POINTER;
        if (!source) {
            if (!count) { *attributes &= SFGAO_FOLDER | SFGAO_HASSUBFOLDER; return S_OK; }
            SFGAOF value = *attributes;
            for (UINT i = 0; i < count; ++i) {
                CComPtr<IShellItem> item; HRESULT hr = NativeItem(ids[i], IID_PPV_ARGS(&item)); if (FAILED(hr)) return hr;
                SFGAOF one = 0; hr = item->GetAttributes(*attributes, &one); if (FAILED(hr)) return hr; value &= one;
            }
            *attributes = value; return S_OK;
        }
        return source->GetAttributesOf(count, ids, attributes);
    }
    STDMETHODIMP GetUIObjectOf(HWND hwnd, UINT count, PCUITEMID_CHILD_ARRAY ids, REFIID iid, UINT *reserved, void **out) override {
        if (!out) return E_POINTER; *out = nullptr;
        if (count && !ids) return E_POINTER;
        if (server && count == 1 && iid == IID_IExtractIconW) {
            CComHeapPtr<ITEMIDLIST_ABSOLUTE> absolute;
            CComHeapPtr<wchar_t> path;
            HRESULT hr = nativeAbsolute(ids[0], &absolute);
            if (SUCCEEDED(hr)) hr = SHGetNameFromIDList(absolute, SIGDN_FILESYSPATH, &path);
            if (SUCCEEDED(hr) && PathIsUNCServerShareW(path)) {
                try {
                    auto &cached = shareIcons[std::wstring(path)];
                    if (!cached) cached = std::make_shared<ShareIconLocation>();
                    auto *icon = new(std::nothrow) ShareIcon(absolute, path, cached, viewThread.load());
                    if (!icon) return E_OUTOFMEMORY;
                    hr = icon->valid() ? icon->QueryInterface(iid, out) : E_OUTOFMEMORY;
                    icon->Release();
                    return hr;
                } catch (const std::bad_alloc &) { return E_OUTOFMEMORY; }
            }
        }
        if (!source) {
            if (count != 1 || !ids) return E_NOINTERFACE;
            CComHeapPtr<ITEMIDLIST_ABSOLUTE> absolute;
            HRESULT hr = nativeAbsolute(ids[0], &absolute); if (FAILED(hr)) return hr;
            CComPtr<IShellFolder> parent; PCUITEMID_CHILD child = nullptr;
            hr = SHBindToParent(absolute, IID_PPV_ARGS(&parent), &child);
            if (SUCCEEDED(hr)) hr = parent->GetUIObjectOf(hwnd, 1, &child, iid, reserved, out);
            return SUCCEEDED(hr) && iid == IID_IDropTarget ? decorateDropTarget(this, ids[0], out) : hr;
        }
        const HRESULT result = source->GetUIObjectOf(hwnd, count, ids, iid, reserved, out);
        return SUCCEEDED(result) && iid == IID_IDropTarget && count == 1 ? decorateDropTarget(this, ids[0], out) : result;
    }
    STDMETHODIMP GetDisplayNameOf(PCUITEMID_CHILD id, SHGDNF flags, STRRET *out) override {
        if (!out) return E_POINTER;
        if (!source) {
            CComHeapPtr<ITEMIDLIST_ABSOLUTE> absolute; HRESULT hr = nativeAbsolute(id, &absolute); if (FAILED(hr)) return hr;
            out->uType = STRRET_WSTR;
            return SHGetNameFromIDList(absolute, static_cast<UINT>(flags) & static_cast<UINT>(SHGDN_FORPARSING) ? SIGDN_DESKTOPABSOLUTEPARSING : SIGDN_NORMALDISPLAY, &out->pOleStr);
        }
        return source->GetDisplayNameOf(id, flags, out);
    }
    STDMETHODIMP SetNameOf(HWND hwnd, PCUITEMID_CHILD id, LPCWSTR name, SHGDNF flags, PITEMID_CHILD *out) override {
        if (out) *out = nullptr;
        const auto values = findSortValues(viewRoot);
        if (values) values->invalidate();
        const HRESULT hr = source ? source->SetNameOf(hwnd, id, name, flags, out) : E_NOTIMPL;
        if (values) values->invalidate();
        return hr;
    }
    STDMETHODIMP GetDefaultSearchGUID(GUID *out) override { return source ? source->GetDefaultSearchGUID(out) : E_NOTIMPL; }
    STDMETHODIMP EnumSearches(IEnumExtraSearch **out) override { if (!source && out) *out = nullptr; return source ? source->EnumSearches(out) : E_NOTIMPL; }
    STDMETHODIMP GetDefaultColumn(DWORD reserved, ULONG *sort, ULONG *display) override { return source ? source->GetDefaultColumn(reserved, sort, display) : E_NOTIMPL; }
    STDMETHODIMP GetDefaultColumnState(UINT column, SHCOLSTATEF *out) override {
        if (!source) return E_NOTIMPL;
        const HRESULT hr = source->GetDefaultColumnState(column, out);
        if (SUCCEEDED(hr) && !server) {
            // Folders and files are interleaved on every column. The folder's
            // own CompareIDs serves the columns carried by the item identifiers;
            // a slow column (handler-served values such as Dimensions) keeps
            // PREFER_VARCMP so that DefView compares the values it already
            // fetched: the VM probe (30-tri-melange/06) showed it then still
            // honours NOSORTBYFOLDERNESS, with ~30 CompareIDs instead of ~1000
            // and no transient empty view.
            *out |= static_cast<SHCOLSTATEF>(SHCOLSTATE_NOSORTBYFOLDERNESS);
            *out &= ~static_cast<SHCOLSTATEF>(SHCOLSTATE_PREFER_FMTCMP);
            if (!(*out & static_cast<SHCOLSTATEF>(SHCOLSTATE_SLOW)))
                *out &= ~static_cast<SHCOLSTATEF>(SHCOLSTATE_PREFER_VARCMP);
        }
        return hr;
    }
    STDMETHODIMP GetDetailsEx(PCUITEMID_CHILD id, const SHCOLUMNID *key, VARIANT *out) override {
        return source ? source->GetDetailsEx(id, key, out) : E_NOTIMPL;
    }
    STDMETHODIMP GetDetailsOf(PCUITEMID_CHILD id, UINT column, SHELLDETAILS *out) override {
        return source ? source->GetDetailsOf(id, column, out) : E_NOTIMPL;
    }
    STDMETHODIMP MapColumnToSCID(UINT column, SHCOLUMNID *out) override { return source ? source->MapColumnToSCID(column, out) : E_NOTIMPL; }
};

// Static verbs keep their normal command/DelegateExecute invocation. Only
// their visibility depends on the process hosting the Shell menu, never on
// the default association or the foreground window.
class MenuState : public IExplorerCommandState, public IInitializeCommand {
    LONG references = 1;
    enum class Command { None, FileSpacer, Explorer } command = Command::None;
public:
    MenuState() { ++objects; }
    ~MenuState() { --objects; }
    STDMETHODIMP QueryInterface(REFIID iid, void **out) override {
        if (!out) return E_POINTER;
        *out = nullptr;
        if (iid == IID_IUnknown || iid == __uuidof(IExplorerCommandState))
            *out = static_cast<IExplorerCommandState *>(this);
        else if (iid == __uuidof(IInitializeCommand))
            *out = static_cast<IInitializeCommand *>(this);
        else return E_NOINTERFACE;
        AddRef();
        return S_OK;
    }
    STDMETHODIMP_(ULONG) AddRef() override { return static_cast<ULONG>(InterlockedIncrement(&references)); }
    STDMETHODIMP_(ULONG) Release() override {
        const ULONG remaining = static_cast<ULONG>(InterlockedDecrement(&references));
        if (!remaining) delete this;
        return remaining;
    }
    STDMETHODIMP Initialize(PCWSTR name, IPropertyBag *) override {
        command = Command::None;
        if (!name) return E_INVALIDARG;
        if (_wcsicmp(name, L"filespacer") == 0) command = Command::FileSpacer;
        else if (_wcsicmp(name, L"filespacer.explorer") == 0) command = Command::Explorer;
        return S_OK;
    }
    STDMETHODIMP GetState(IShellItemArray *, BOOL, EXPCMDSTATE *state) override {
        if (!state) return E_POINTER;
        *state = ECS_HIDDEN;
        WNDCLASSW windowClass = {};
        const bool fileSpacer = GetClassInfoW(GetModuleHandleW(nullptr),
            L"FileSpacer Item Window", &windowClass) != FALSE;
        // FileSpacer offers the way back to Explorer; every other host of a
        // folder menu (Explorer, file dialogs, other file managers) offers
        // FileSpacer.
        if (command == (fileSpacer ? Command::Explorer : Command::FileSpacer))
            *state = ECS_ENABLED;
        return S_OK;
    }
};

class Factory : public IClassFactory {
    LONG references = 1;
    CLSID clsid;
public:
    explicit Factory(REFCLSID value) : clsid(value) { ++objects; }
    ~Factory() { --objects; }
    STDMETHODIMP QueryInterface(REFIID iid, void **out) override {
        if (!out) return E_POINTER; *out = nullptr;
        if (iid != IID_IUnknown && iid != IID_IClassFactory) return E_NOINTERFACE;
        *out = static_cast<IClassFactory *>(this); AddRef(); return S_OK;
    }
    STDMETHODIMP_(ULONG) AddRef() override { return static_cast<ULONG>(InterlockedIncrement(&references)); }
    STDMETHODIMP_(ULONG) Release() override { const ULONG n = static_cast<ULONG>(InterlockedDecrement(&references)); if (!n) delete this; return n; }
    STDMETHODIMP CreateInstance(IUnknown *outer, REFIID iid, void **out) override {
        if (!out) return E_POINTER; *out = nullptr;
        if (outer) return CLASS_E_NOAGGREGATION;
        if (clsid == menuStateClass) {
            auto *state = new(std::nothrow) MenuState();
            if (!state) return E_OUTOFMEMORY;
            const HRESULT hr = state->QueryInterface(iid, out);
            state->Release();
            return hr;
        }
        auto *folder = new(std::nothrow) Folder(clsid); if (!folder) return E_OUTOFMEMORY;
        const HRESULT hr = folder->QueryInterface(iid, out); folder->Release(); return hr;
    }
    STDMETHODIMP LockServer(BOOL lock) override { if (lock) ++serverLocks; else --serverLocks; return S_OK; }
};
}

extern "C" HRESULT WINAPI DllGetClassObject(REFCLSID clsid, REFIID iid, void **out) {
    if (!out) return E_POINTER; *out = nullptr;
    if (clsid != providerClass && clsid != testProviderClass && clsid != menuStateClass)
        return CLASS_E_CLASSNOTAVAILABLE;
    auto *factory = new(std::nothrow) Factory(clsid); if (!factory) return E_OUTOFMEMORY;
    const HRESULT hr = factory->QueryInterface(iid, out); factory->Release(); return hr;
}
extern "C" HRESULT WINAPI DllCanUnloadNow() { return !objects.load() && !serverLocks.load() ? S_OK : S_FALSE; }

static HRESULT registerMenuState(HKEY root, bool install) {
    if (!install) return unregisterClass(root, MENU_STATE_ID) == ERROR_SUCCESS ? S_OK : SELFREG_E_CLASS;
    wchar_t path[MAX_PATH];
    const DWORD length = GetModuleFileNameW(moduleInstance, path, ARRAYSIZE(path));
    if (!length || length == ARRAYSIZE(path)) return SELFREG_E_CLASS;
    const std::wstring key = std::wstring(L"Software\\Classes\\CLSID\\") + MENU_STATE_ID + L"\\InprocServer32";
    CRegKey server;
    LSTATUS status = server.Create(root, key.c_str());
    if (status == ERROR_SUCCESS) status = ensureStringValue(server, nullptr, path);
    if (status == ERROR_SUCCESS) status = ensureStringValue(server, L"ThreadingModel", L"Both");
    return status == ERROR_SUCCESS ? S_OK : HRESULT_FROM_WIN32(status);
}

// Per-user repair, independent of whether mixed sorting is enabled. The
// application calls it at startup only when installed verbs exist and the
// effective registration is missing or names an absent module; an existing
// registration, typically the installer's, is never redirected to this module.
extern "C" HRESULT WINAPI RegisterFileSpacerMenuState() {
    return registerMenuState(HKEY_CURRENT_USER, true);
}

// Self-registration of the shipped class (the test class belongs to /test mode
// and is written by CreateMixedFolderItem only), with the documented scopes:
// DllRegisterServer and DllUnregisterServer are per machine (HKEY_LOCAL_MACHINE,
// installation for all users); "regsvr32 /n /i:user" reaches DllInstall for the
// per-user entries (HKEY_CURRENT_USER, installation for the current user). The
// scope is the caller's choice, never inferred from its elevation: an elevated
// per-user installation must not leave per-machine entries behind.
static HRESULT registerProvider(HKEY root, bool install) {
    const HRESULT menu = registerMenuState(root, install);
    if (FAILED(menu)) return menu;
    wchar_t id[40], path[MAX_PATH];
    if (!StringFromGUID2(providerClass, id, ARRAYSIZE(id))) return SELFREG_E_CLASS;
    if (!install) return unregisterClass(root, id) == ERROR_SUCCESS ? S_OK : SELFREG_E_CLASS;
    const DWORD length = GetModuleFileNameW(moduleInstance, path, ARRAYSIZE(path));
    if (!length || length == ARRAYSIZE(path)) return SELFREG_E_CLASS;
    return registerClass(root, id, path) == ERROR_SUCCESS ? S_OK : SELFREG_E_CLASS;
}
extern "C" HRESULT WINAPI DllRegisterServer() {
    return registerProvider(HKEY_LOCAL_MACHINE, true);
}
extern "C" HRESULT WINAPI DllUnregisterServer() {
    return registerProvider(HKEY_LOCAL_MACHINE, false);
}
// Without a command line, regsvr32 calls this after DllRegisterServer: nothing
// more to do. Only "user" is a setup procedure of this DLL.
extern "C" HRESULT WINAPI DllInstall(BOOL install, PCWSTR commandLine) {
    if (!commandLine || !*commandLine) return S_OK;
    if (_wcsicmp(commandLine, L"user") != 0) return E_INVALIDARG;
    return registerProvider(HKEY_CURRENT_USER, install != FALSE);
}

extern "C" HRESULT WINAPI CreateMixedFolderItem(BOOL isolated, IShellItem *item, IShellItem **out) {
    if (!item || !out) return E_POINTER; *out = nullptr;
    DWORD unset = 0;
    viewThread.compare_exchange_strong(unset, GetCurrentThreadId());
    const CLSID &clsid = isolated ? testProviderClass : providerClass;
    wchar_t id[40], path[MAX_PATH], parsing[MAX_PATH];
    if (!StringFromGUID2(clsid, id, ARRAYSIZE(id))) return E_FAIL;
    const DWORD length = GetModuleFileNameW(moduleInstance, path, ARRAYSIZE(path));
    if (!length || length == ARRAYSIZE(path)) return HRESULT_FROM_WIN32(ERROR_INSUFFICIENT_BUFFER);
    // The effective registration is read once per process and class. One that
    // already names this module (or, for the shipped class only, the same file
    // version elsewhere) is used without writing anything. Otherwise the
    // per-user registration is written, as for a portable copy; HKCU precedes
    // HKLM in the HKCR view, so it also overrides a per-machine registration of
    // another build. The test class always requires this exact module so a
    // bench never activates another checkout's DLL of the same version. The
    // class registration is independent of the item: its failure is reported
    // with the self-registration code so the caller can tell it from a failure
    // of the junction or of the folder shown.
    std::atomic<bool> &verified = registrationVerified[isolated ? 1 : 0];
    if (!verified.load()) {
        if (!registrationMatches(id, path, !isolated)
                && registerClass(HKEY_CURRENT_USER, id, path) != ERROR_SUCCESS)
            return SELFREG_E_CLASS;
        verified.store(true);
    }
    // A documented filesystem junction keeps the namespace root internal to the
    // application's data directory, without a Desktop/This PC namespace entry.
    CComHeapPtr<wchar_t> localData;
    HRESULT location = SHGetKnownFolderPath(FOLDERID_LocalAppData, KF_FLAG_CREATE, nullptr, &localData);
    if (FAILED(location)) return location;
    location = StringCchPrintfW(parsing, ARRAYSIZE(parsing), L"%s\\FileSpacer\\%s.%s", localData.m_pData,
        isolated ? L"TestShellView" : L"ShellView", id);
    if (FAILED(location)) return location;
    const int created = SHCreateDirectoryExW(nullptr, parsing, nullptr);
    if (created != ERROR_SUCCESS && created != ERROR_ALREADY_EXISTS) return HRESULT_FROM_WIN32(created);
    // The junction is application data, not a user folder: hide it from
    // ordinary listings like other Shell-managed system folders. Only missing
    // attributes are written, and the view does not depend on them.
    constexpr DWORD hidden = FILE_ATTRIBUTE_HIDDEN | FILE_ATTRIBUTE_SYSTEM;
    const DWORD attributes = GetFileAttributesW(parsing);
    if (attributes != INVALID_FILE_ATTRIBUTES && (attributes & hidden) != hidden)
        SetFileAttributesW(parsing, attributes | hidden);
    CComHeapPtr<ITEMIDLIST_ABSOLUTE> root, native, shown;
    HRESULT hr = SHParseDisplayName(parsing, nullptr, &root, 0, nullptr);
    if (SUCCEEDED(hr)) hr = SHGetIDListFromObject(item, &native);
    CComHeapPtr<ITEMID_CHILD> child;
    if (SUCCEEDED(hr)) hr = wrapItem(native, absoluteItem, &child);
    if (FAILED(hr)) return hr;
    shown.Attach(ILCombine(root, child));
    return shown ? SHCreateItemFromIDList(shown, IID_PPV_ARGS(out)) : E_OUTOFMEMORY;
}
}

BOOL WINAPI DllMain(HINSTANCE instance, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) filespacer::moduleInstance = instance;
    return TRUE;
}
