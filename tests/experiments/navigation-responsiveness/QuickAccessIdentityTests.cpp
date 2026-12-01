#include <common.h>
#include <windows.h>
#include <shlobj.h>
#include <shlwapi.h>
#include <propsys.h>
#include <atlbase.h>
#include <algorithm>
#include <cstdio>
#include <memory>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <vector>

namespace {
void require(bool value, const char *message) { if (!value) throw std::runtime_error(message); }
std::vector<std::wstring> verbs(IShellItem *item) {
    CComPtr<IContextMenu> handler;
    require(SUCCEEDED(item->BindToHandler(nullptr, BHID_SFUIObject, IID_PPV_ARGS(&handler))), "Context handler unavailable");
    const auto destroy = [](HMENU menu) { DestroyMenu(menu); };
    const std::unique_ptr<std::remove_pointer<HMENU>::type, decltype(destroy)> menu(CreatePopupMenu(), destroy);
    require(!!menu, "Menu allocation failed");
    const HRESULT queried = handler->QueryContextMenu(menu.get(), 0, 1, 0x7fff, CMF_NORMAL | CMF_ITEMMENU);
    require(SUCCEEDED(queried), "Native menu unavailable");
    std::vector<std::wstring> result;
    // Enumerate command offsets, not localized labels. Canonical verbs may be
    // absent on some entries, which is not an error in the menu itself.
    for (UINT id = 0; id < static_cast<UINT>(HRESULT_CODE(queried)); ++id) {
        wchar_t verb[256] = {};
        if (SUCCEEDED(handler->GetCommandString(id, GCS_VERBW, nullptr, reinterpret_cast<char *>(verb), _countof(verb))) && verb[0])
            result.emplace_back(verb);
    }
    std::sort(result.begin(), result.end());
    result.erase(std::unique(result.begin(), result.end()), result.end());
    return result;
}
}
int wmain() {
    if (FAILED(OleInitialize(nullptr))) return 2;
    int result = 0;
    try {
        CComPtr<IShellItem> home;
        require(SUCCEEDED(SHCreateItemFromParsingName(L"shell:::{679f85cb-0220-4080-b29b-5540cc05aab6}", nullptr, IID_PPV_ARGS(&home))), "Home unavailable");
        CComPtr<IEnumShellItems> items;
        require(SUCCEEDED(home->BindToHandler(nullptr, BHID_EnumItems, IID_PPV_ARGS(&items))), "Home enumeration unavailable");
        PROPERTYKEY pinned = {};
        require(SUCCEEDED(PSGetPropertyKeyFromName(L"System.Home.IsPinned", &pinned)), "Pinned property unavailable");
        unsigned checked = 0, unpin = 0;
        CComPtr<IShellItem> item;
        while (items->Next(1, &item, nullptr) == S_OK) {
            CComQIPtr<IShellItem2> properties(item);
            BOOL isPinned = FALSE;
            if (properties && SUCCEEDED(properties->GetBool(pinned, &isPinned)) && isPinned) {
                CComHeapPtr<ITEMIDLIST> id;
                CComPtr<IShellItem> restored;
                require(SUCCEEDED(SHGetIDListFromObject(item, &id)) && SUCCEEDED(SHCreateItemFromIDList(id, IID_PPV_ARGS(&restored))), "Namespace PIDL round trip failed");
                const auto before = verbs(item), after = verbs(restored);
                require(!before.empty(), "No canonical namespace verbs were qualified");
                for (const auto &verb : before) {
                    require(std::find(after.begin(), after.end(), verb) != after.end(), "Namespace command lost after PIDL round trip");
                    if (verb.find(L"unpin") != std::wstring::npos) ++unpin;
                }
                ++checked;
            }
            item.Release();
        }
        require(checked != 0, "No pinned namespace item was qualified");
        std::printf("PASS: %u pinned namespace PIDLs retained canonical verbs; unpin verbs checked=%u\n", checked, unpin);
    } catch (const std::exception &error) {
        std::fprintf(stderr, "FAIL: %s\n", error.what()); result = 1;
    }
    OleUninitialize();
    return result;
}
