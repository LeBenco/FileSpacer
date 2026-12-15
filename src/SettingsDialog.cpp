#include <common.h>
#include "SettingsDialog.h"
#include "Settings.h"
#include "Everything.h"
#include "Peek.h"
#include "FolderStateStore.h"
#include "CreateItemWindow.h"
#include "ItemWindow.h"
#include "ClosedWindows.h"
#include "Update.h"
#include "UpdateInstaller.h"
#include "main.h"
#include "WinUtils.h"
#include "UIStrings.h"
#include "DPI.h"
#include "ShellViewHost.h"
#include "TesseractEasterEgg.h"
#include <atlbase.h>
#include <prsht.h>
#include <shellapi.h>
#include <shlwapi.h>
#include <shobjidl_core.h>
#include <uxtheme.h>
#include <vsstyle.h>
#include <algorithm>
#include <memory>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace filespacer {

const wchar_t *SPECIAL_PATHS[] = {
    L"shell:Desktop",
    L"shell:MyComputerFolder",
    L"shell:Links",
    L"shell:Recent",
    L"shell:::{679f85cb-0220-4080-b29b-5540cc05aab6}" // Quick access
};

static HWND settingsDialog = nullptr;
static bool resetFolderStateRequested = false;

void openDocumentation(HWND owner) {
    auto reportError = [owner](DWORD error, const wchar_t *file) {
        auto message = formatString(IDS_DOCUMENTATION_ERROR, file, getErrorMessage(error).get());
        MessageBoxW(IsWindow(owner) ? owner : nullptr, message.get(), getString(IDS_ERROR_CAPTION), MB_OK | MB_ICONERROR);
    };
    std::vector<wchar_t> executable(32768);
    const DWORD length = GetModuleFileNameW(nullptr, executable.data(), static_cast<DWORD>(executable.size()));
    if (!length) {
        const DWORD error = GetLastError();
        reportError(error, L"FileSpacer.exe");
        return;
    }
    if (length >= executable.size()) {
        reportError(ERROR_INSUFFICIENT_BUFFER, L"FileSpacer.exe");
        return;
    }
    std::wstring directory(executable.data(), length);
    directory.erase(directory.find_last_of(L"\\/") + 1);
    directory += L"help\\";
    std::wstring file = directory + L"index.html";
    // Match startup's Windows display language, with English at the help root.
    ULONG count = 0, size = 0;
    if (GetUserPreferredUILanguages(MUI_LANGUAGE_NAME, &count, nullptr, &size) && size > 1) {
        std::vector<wchar_t> languages(size);
        if (GetUserPreferredUILanguages(MUI_LANGUAGE_NAME, &count, languages.data(), &size)) {
            std::wstring language(languages.data());
            const size_t separator = language.find(L'-');
            if (separator != std::wstring::npos)
                language.resize(separator);
            const std::wstring localized = directory + language + L"\\index.html";
            const DWORD attributes = GetFileAttributesW(localized.c_str());
            if (attributes != INVALID_FILE_ATTRIBUTES && !(attributes & FILE_ATTRIBUTE_DIRECTORY))
                file = localized;
        }
    }
    SHELLEXECUTEINFOW info = {sizeof(info)};
    info.fMask = SEE_MASK_NOASYNC | SEE_MASK_FLAG_NO_UI;
    info.hwnd = owner;
    info.lpVerb = L"open";
    info.lpFile = file.c_str();
    info.nShow = SW_SHOWNORMAL;
    if (!ShellExecuteExW(&info)) {
        const DWORD error = GetLastError();
        reportError(error, file.c_str());
    }
}

static bool confirmResetAllFolderState(HWND owner) {
    TASKDIALOGCONFIG config = {sizeof(config)};
    config.hwndParent = owner;
    config.hInstance = GetModuleHandle(nullptr);
    config.pszWindowTitle = MAKEINTRESOURCE(IDS_CONFIRM_CAPTION);
    config.pszMainInstruction = MAKEINTRESOURCE(IDS_RESET_FOLDER_STATE_CONFIRM);
    config.pszMainIcon = TD_WARNING_ICON;
    config.dwCommonButtons = TDCBF_YES_BUTTON | TDCBF_NO_BUTTON;
    config.nDefaultButton = IDNO;
    int button = IDNO;
    return checkHR(TaskDialogIndirect(&config, &button, nullptr, nullptr)) && button == IDYES;
}

static void resetAllFolderState() {
    int result = []() -> int {
        std::vector<HWND> windows;
        auto collect = [](HWND window, LPARAM data) -> BOOL {
            wchar_t className[64];
            // The reset empties one state database: only the windows of that
            // space (ordinary or /test) are closed.
            if (GetClassName(window, className, _countof(className))
                    && lstrcmp(className, L"FileSpacer Item Window") == 0
                    && (GetPropW(window, L"FileSpacer.PlacementTest") != nullptr) == settings::testMode)
                reinterpret_cast<std::vector<HWND> *>(data)->push_back(window);
            return TRUE;
        };
        if (!EnumWindows(collect, reinterpret_cast<LPARAM>(&windows)))
            return IDS_RESET_FOLDER_STATE_CLOSE_ERROR;

        // Close folder windows, leaving their auxiliary taskbar owners to normal destruction.
        // No folder identities or pointers from another process are needed.
        for (HWND window : windows) {
            wchar_t className[64];
            // Closing other windows can destroy an HWND in this snapshot.
            if (!GetClassName(window, className, _countof(className))
                    || lstrcmp(className, L"FileSpacer Item Window") != 0)
                continue;
            DWORD_PTR messageResult = 0;
            SendMessageTimeout(window, WM_CLOSE, 0, 0,
                SMTO_ABORTIFHUNG | SMTO_NOTIMEOUTIFNOTHUNG, 5000, &messageResult);
            if (IsWindow(window)) // cancelled, inaccessible or unresponsive
                return IDS_RESET_FOLDER_STATE_CLOSE_ERROR;
        }
        windows.clear();
        if (!EnumWindows(collect, reinterpret_cast<LPARAM>(&windows))
                || !windows.empty())
            return IDS_RESET_FOLDER_STATE_CLOSE_ERROR;

        // All folder windows have finished their normal saves. Delete rows atomically,
        // keeping global application preferences and the old Shell bags untouched.
        auto store = folderStateStore();
        if (!store) return IDS_RESET_FOLDER_STATE_STORAGE_ERROR;
        if (!store->clearAll()) return IDS_RESET_FOLDER_STATE_DELETE_ERROR;
        refreshReopenJumpLists();
        return IDS_RESET_FOLDER_STATE_SUCCESS;
    }();
    bool success = result == IDS_RESET_FOLDER_STATE_SUCCESS;
    TaskDialog(nullptr, GetModuleHandle(nullptr),
        MAKEINTRESOURCE(success ? IDS_SETTINGS_CAPTION : IDS_ERROR_CAPTION),
        MAKEINTRESOURCE(result), nullptr, TDCBF_OK_BUTTON,
        success ? TD_INFORMATION_ICON : TD_ERROR_ICON, nullptr);
}

bool chooseFolder(HWND owner, CComHeapPtr<wchar_t> &pathOut) {
    CComPtr<IFileOpenDialog> openDialog;
    if (!checkHR(openDialog.CoCreateInstance(__uuidof(FileOpenDialog))))
        return false;
    FILEOPENDIALOGOPTIONS opts;
    if (!checkHR(openDialog->GetOptions(&opts)))
        return false;
    if (!checkHR(openDialog->SetOptions(opts | FOS_PICKFOLDERS | FOS_ALLNONSTORAGEITEMS)))
        return false;
    if (!checkHR(openDialog->Show(owner)))
        return false;
    CComPtr<IShellItem> item;
    if (!checkHR(openDialog->GetResult(&item)))
        return false;
    return checkHR(item->GetDisplayName(SIGDN_DESKTOPABSOLUTEPARSING, &pathOut));
}

void setCBPath(HWND hwnd, const wchar_t *path) {
    COMBOBOXEXITEM item = {CBEIF_TEXT, -1, (wchar_t *)path};
    SendMessage(hwnd, CBEM_SETITEM, 0, (LPARAM)&item);
}

LRESULT CALLBACK pathCBProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam,
        UINT_PTR, DWORD_PTR) {
    switch (message) {
        case WM_DROPFILES: {
            UINT pathLength = DragQueryFile((HDROP)wParam, 0, nullptr, 0);
            std::vector<wchar_t> path(static_cast<size_t>(pathLength) + 1);
            if (DragQueryFile((HDROP)wParam, 0, path.data(), pathLength + 1)) {
                setCBPath(hwnd, path.data());
                SendMessage(GetParent(hwnd), WM_COMMAND,
                    MAKEWPARAM(GetDlgCtrlID(hwnd), CBN_SELCHANGE), (LPARAM)hwnd);
            }
            DragFinish((HDROP)wParam);
            return 0;
        }
    }
    return DefSubclassProc(hwnd, message, wParam, lParam);
}

void setupPathCB(HWND hwnd, const wchar_t *path) {
    checkHR(SHAutoComplete((HWND)SendMessage(hwnd, CBEM_GETEDITCONTROL, 0, 0), SHACF_FILESYS_DIRS));
    SetWindowSubclass(hwnd, pathCBProc, 0, 0);
    DragAcceptFiles(hwnd, TRUE); // TODO: this doesn't work between processes!
    setCBPath(hwnd, path);
}

bool pathCBChanged(WPARAM wParam, LPARAM lParam) {
    return HIWORD(wParam) == CBN_EDITCHANGE && SendMessage((HWND)lParam, CBEM_HASEDITCHANGED, 0, 0)
        || HIWORD(wParam) == CBN_SELCHANGE;
}

static void broadcastFolderSetting(UINT message, WPARAM value) {
    if (!message) return;
    struct Change { UINT message; WPARAM value; } setting = {message, value};
    auto notify = [](HWND window, LPARAM data) -> BOOL {
        const auto &change = *reinterpret_cast<const Change *>(data);
        wchar_t className[64];
        if (GetClassName(window, className, _countof(className))
                && lstrcmp(className, L"FileSpacer Item Window") == 0)
            checkLE(SendNotifyMessage(window, change.message, change.value, settings::testMode ? 1 : 0));
        return TRUE;
    };
    checkLE(EnumWindows(notify, reinterpret_cast<LPARAM>(&setting)));
}

void notifyWindowSettingsChanged() {
    FolderOpeningAnimation::reloadSettings();
    if (FolderOpeningAnimation::isEnabled()) FolderOpeningAnimation::prepare();
    // Carry the applied limit even if another settings change arrives first.
    broadcastFolderSetting(ItemWindow::settingsChangedMessage, settings::getSearchHistoryLimit() + 1);
}

static bool searchHistoryLimit(HWND hwnd, DWORD *value);
static bool openingAnimationDuration(HWND hwnd, DWORD *value);
// One way to refuse a number: the message, then the field selected again once
// the property sheet has settled the focus (WM_NEXTDLGCTL selects the whole
// text of an edit control). The caller puts the stored value back first.
static void rejectNumber(HWND page, HWND edit, const wchar_t *message) {
    TaskDialog(GetParent(page), GetModuleHandle(nullptr), MAKEINTRESOURCE(IDS_ERROR_CAPTION),
        nullptr, message, TDCBF_OK_BUTTON, TD_ERROR_ICON, nullptr);
    PostMessageW(page, WM_NEXTDLGCTL, reinterpret_cast<WPARAM>(edit), TRUE);
}

static void layoutSpinner(HWND page, int labelId, int valueId, int spinId, int unitId = 0) {
    auto releaseDC = [page](HDC context) { ReleaseDC(page, context); };
    std::unique_ptr<std::remove_pointer<HDC>::type, decltype(releaseDC)> context(GetDC(page), releaseDC);
    if (!context) return;
    const HFONT font = reinterpret_cast<HFONT>(SendMessageW(page, WM_GETFONT, 0, 0));
    const HGDIOBJ previous = SelectObject(context.get(), font);
    RECT gap = {0, 0, 4, 0};
    checkLE(MapDialogRect(page, &gap));
    auto controlRect = [page](int control) {
        RECT rect = windowRect(GetDlgItem(page, control));
        MapWindowPoints(nullptr, page, reinterpret_cast<POINT *>(&rect), 2);
        return rect;
    };
    const HWND label = GetDlgItem(page, labelId);
    const int length = GetWindowTextLengthW(label);
    std::wstring text(static_cast<size_t>(length) + 1, L'\0');
    GetWindowTextW(label, &text[0], length + 1);
    RECT extent = {};
    DrawTextW(context.get(), text.c_str(), length, &extent,
        DT_CALCRECT | DT_SINGLELINE | DT_NOPREFIX);
    const RECT labelBounds = controlRect(labelId);
    const RECT valueBounds = controlRect(valueId);
    const RECT spinBounds = controlRect(spinId);
    // A long translation must not push the field out of the page: the
    // duration shares a row with a checkbox, so reserve only a gap on its right.
    RECT client = {};
    GetClientRect(page, &client);
    int reserved = (std::max)(valueBounds.right, spinBounds.right) + (unitId ? gap.right : labelBounds.left);
    if (unitId) {
        const RECT unitBounds = controlRect(unitId);
        reserved += gap.right + unitBounds.right - unitBounds.left;
    }
    const int offset = (std::min)(
        static_cast<int>(labelBounds.left + extent.right + gap.right - valueBounds.left),
        static_cast<int>(client.right) - reserved);
    const int labelWidth = (std::min)(static_cast<int>(extent.right),
        static_cast<int>(valueBounds.left + offset - gap.right - labelBounds.left));
    checkLE(SetWindowPos(label, nullptr, 0, 0, (std::max)(labelWidth, 0),
        labelBounds.bottom - labelBounds.top, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE));
    checkLE(SetWindowPos(GetDlgItem(page, valueId), nullptr,
        valueBounds.left + offset, valueBounds.top, 0, 0,
        SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE));
    checkLE(SetWindowPos(GetDlgItem(page, spinId), nullptr,
        spinBounds.left + offset, spinBounds.top, 0, 0,
        SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE));
    if (unitId) {
        const RECT unitBounds = controlRect(unitId);
        checkLE(SetWindowPos(GetDlgItem(page, unitId), nullptr,
            (std::max)(valueBounds.right, spinBounds.right) + offset + gap.right,
            unitBounds.top, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE));
    }
    SelectObject(context.get(), previous);
}

struct GeneralHelp {
    struct WindowDeleter { void operator()(HWND window) const { DestroyWindow(window); } };
    struct FontDeleter { void operator()(HFONT font) const { DeleteObject(font); } };
    using FontPtr = std::unique_ptr<std::remove_pointer<HFONT>::type, FontDeleter>;
    std::unique_ptr<std::remove_pointer<HWND>::type, WindowDeleter> tooltip;
    FontPtr infoFont;
    GLYPHMETRICS infoMetrics = {};

    explicit GeneralHelp(HWND page) {
        layout(page);
        tooltip.reset(checkLE(CreateWindowExW(WS_EX_TOPMOST | WS_EX_NOACTIVATE, TOOLTIPS_CLASSW, nullptr,
            WS_POPUP | TTS_NOPREFIX,
            CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT,
            GetParent(page), nullptr, GetModuleHandleW(nullptr), nullptr)));
        if (!tooltip) return;
        if (!checkLE(SetWindowSubclass(tooltip.get(), tooltipProc, 0, reinterpret_cast<DWORD_PTR>(this)))) {
            tooltip.reset();
            return;
        }
        for (int id : {IDC_SMART_WINDOW_PLACEMENT_HELP, IDC_GROUP_FOLDER_WINDOWS_HELP}) {
            TOOLINFOW tool = {sizeof(TOOLINFOW)};
            tool.uFlags = TTF_IDISHWND | TTF_SUBCLASS;
            tool.hwnd = page;
            tool.uId = reinterpret_cast<UINT_PTR>(GetDlgItem(page, id));
            tool.lpszText = const_cast<wchar_t *>(getString(id == IDC_SMART_WINDOW_PLACEMENT_HELP
                ? IDS_SMART_WINDOW_PLACEMENT_HELP : IDS_GROUP_FOLDER_WINDOWS_HELP));
            checkLE(SendMessageW(tooltip.get(), TTM_ADDTOOLW, 0, reinterpret_cast<LPARAM>(&tool)));
        }
        SendMessageW(tooltip.get(), TTM_SETMAXTIPWIDTH, 0, scaleDPI(360));
    }
    ~GeneralHelp() {
        if (tooltip) RemoveWindowSubclass(tooltip.get(), tooltipProc, 0);
    }
    static LRESULT CALLBACK tooltipProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam,
            UINT_PTR id, DWORD_PTR data) {
        if (message == WM_NCDESTROY) {
            // Windows can destroy the owned popup before its property page.
            auto help = reinterpret_cast<GeneralHelp *>(data);
            help->tooltip.release();
            RemoveWindowSubclass(window, tooltipProc, id);
        }
        return DefSubclassProc(window, message, wParam, lParam);
    }
    void layout(HWND page) {
        layoutSpinner(page, IDC_OPENING_ANIMATION_DURATION_LABEL, IDC_OPENING_ANIMATION_DURATION,
            IDC_OPENING_ANIMATION_SPIN, IDC_OPENING_ANIMATION_UNIT);
        auto releaseDC = [page](HDC context) { ReleaseDC(page, context); };
        std::unique_ptr<std::remove_pointer<HDC>::type, decltype(releaseDC)> context(GetDC(page), releaseDC);
        if (!context) return;
        const HFONT font = reinterpret_cast<HFONT>(SendMessageW(page, WM_GETFONT, 0, 0));
        const HGDIOBJ previous = SelectObject(context.get(), font);
        TEXTMETRICW metrics = {};
        checkLE(GetTextMetricsW(context.get(), &metrics));
        // Let GDI grid-fit the official InfoSolid glyph at an integer 16-DIP size.
        LOGFONTW icon = {};
        icon.lfHeight = -scaleDPI(16);
        icon.lfWeight = FW_NORMAL;
        icon.lfCharSet = DEFAULT_CHARSET;
        icon.lfQuality = DEFAULT_QUALITY; // Follow Windows font-smoothing settings.
        MAT2 identity = {};
        identity.eM11.value = identity.eM22.value = 1;
        infoFont.reset();
        infoMetrics = {};
        for (const wchar_t *family : {L"Segoe Fluent Icons", L"Segoe MDL2 Assets"}) {
            wcscpy_s(icon.lfFaceName, family);
            FontPtr candidate(checkLE(CreateFontIndirectW(&icon)));
            if (!candidate) continue;
            SelectObject(context.get(), candidate.get());
            wchar_t actualFace[LF_FACESIZE] = {};
            // CreateFont can silently substitute a missing font; require the requested icon family.
            const bool found = checkLE(GetTextFaceW(context.get(), _countof(actualFace), actualFace))
                && lstrcmpiW(actualFace, family) == 0
                && checkLE(GetGlyphOutlineW(context.get(), L'\uF167', GGO_METRICS,
                    &infoMetrics, 0, nullptr, &identity) != GDI_ERROR);
            SelectObject(context.get(), font);
            if (found) {
                infoFont = std::move(candidate);
                break;
            }
        }
        const int labels[] = {IDC_SMART_WINDOW_PLACEMENT, IDC_GROUP_FOLDER_WINDOWS};
        const int buttons[] = {IDC_SMART_WINDOW_PLACEMENT_HELP, IDC_GROUP_FOLDER_WINDOWS_HELP};
        for (int index = 0; index < _countof(labels); ++index) {
            const HWND label = GetDlgItem(page, labels[index]);
            const int length = GetWindowTextLengthW(label);
            std::wstring text(static_cast<size_t>(length) + 1, L'\0');
            GetWindowTextW(label, &text[0], length + 1);
            RECT extent = {};
            DrawTextW(context.get(), text.c_str(), length, &extent, DT_CALCRECT | DT_SINGLELINE);
            SIZE check = {GetSystemMetrics(SM_CXMENUCHECK), GetSystemMetrics(SM_CYMENUCHECK)};
            std::unique_ptr<std::remove_pointer<HTHEME>::type, decltype(&CloseThemeData)> theme(
                OpenThemeData(label, L"Button"), CloseThemeData);
            if (theme) {
                SIZE themed = {};
                if (SUCCEEDED(GetThemePartSize(theme.get(), context.get(), BP_CHECKBOX,
                        CBS_UNCHECKEDNORMAL, nullptr, TS_TRUE, &themed))) check = themed;
            }
            RECT bounds = windowRect(label);
            MapWindowPoints(nullptr, page, reinterpret_cast<POINT *>(&bounds), 2);
            const int labelWidth = check.cx + scaleDPI(3) + extent.right;
            const int size = scaleDPI(20);
            const int padding = (size - static_cast<int>(infoMetrics.gmBlackBoxX)) / 2;
            checkLE(SetWindowPos(label, nullptr, 0, 0, labelWidth, bounds.bottom - bounds.top,
                SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE));
            checkLE(SetWindowPos(GetDlgItem(page, buttons[index]), HWND_TOP,
                bounds.left + labelWidth + scaleDPI(4) - padding,
                bounds.top + (metrics.tmHeight - size) / 2, size, size, SWP_NOACTIVATE));
        }
        SelectObject(context.get(), previous);
    }
    bool draw(const DRAWITEMSTRUCT &item) const {
        if (item.CtlType != ODT_BUTTON || (item.CtlID != IDC_SMART_WINDOW_PLACEMENT_HELP
                && item.CtlID != IDC_GROUP_FOLDER_WINDOWS_HELP)) return false;
        const int saved = SaveDC(item.hDC);
        if (!saved) return false;
        if (FAILED(DrawThemeParentBackground(item.hwndItem, item.hDC, &item.rcItem)))
            FillRect(item.hDC, &item.rcItem, GetSysColorBrush(COLOR_BTNFACE));
        if (infoFont) {
            const COLORREF ink = GetSysColor(item.itemState & ODS_DISABLED ? COLOR_GRAYTEXT
                : item.itemState & ODS_SELECTED ? COLOR_HOTLIGHT : COLOR_BTNTEXT);
            SelectObject(item.hDC, infoFont.get());
            SetBkMode(item.hDC, TRANSPARENT);
            SetTextColor(item.hDC, ink);
            SetTextAlign(item.hDC, TA_LEFT | TA_BASELINE | TA_NOUPDATECP);
            // Center the grid-fitted ink bounds using an integer baseline and origin.
            const int x = item.rcItem.left
                + (item.rcItem.right - item.rcItem.left - static_cast<int>(infoMetrics.gmBlackBoxX)) / 2
                - infoMetrics.gmptGlyphOrigin.x;
            const int y = item.rcItem.top
                + (item.rcItem.bottom - item.rcItem.top - static_cast<int>(infoMetrics.gmBlackBoxY)) / 2
                + infoMetrics.gmptGlyphOrigin.y;
            checkLE(ExtTextOutW(item.hDC, x, y, 0, nullptr, L"\uF167", 1, nullptr));
        }
        if ((item.itemState & ODS_FOCUS) && !(item.itemState & ODS_NOFOCUSRECT))
            DrawFocusRect(item.hDC, &item.rcItem);
        RestoreDC(item.hDC, saved);
        return true;
    }
    void hide() {
        if (tooltip) SendMessageW(tooltip.get(), TTM_POP, 0, 0);
    }
};

static SIZE minimumFolderWindowSize() {
    // Preferences store the complete window size in pixels at 96 DPI.
    return {GetSystemMetricsForDpi(SM_CXMINTRACK, USER_DEFAULT_SCREEN_DPI),
        GetSystemMetricsForDpi(SM_CYMINTRACK, USER_DEFAULT_SCREEN_DPI)};
}

static bool readFolderWindowSize(HWND hwnd, SIZE &size) {
    const SIZE minimum = minimumFolderWindowSize();
    const int controls[] = {IDC_FOLDER_WINDOW_WIDTH, IDC_FOLDER_WINDOW_HEIGHT};
    const LONG minima[] = {minimum.cx, minimum.cy};
    LONG *values[] = {&size.cx, &size.cy};
    const UINT errors[] = {IDS_FOLDER_WIDTH_INVALID, IDS_FOLDER_HEIGHT_INVALID};
    for (int index = 0; index < 2; ++index) {
        HWND edit = GetDlgItem(hwnd, controls[index]);
        const int length = GetWindowTextLength(edit);
        std::wstring text(static_cast<size_t>(length) + 1, L'\0');
        text.resize(GetWindowText(edit, &text[0], length + 1));
        BOOL translated = FALSE;
        const LONG value = static_cast<int>(GetDlgItemInt(hwnd, controls[index], &translated, TRUE));
        // ES_NUMBER allows non-digit paste; GetDlgItemInt accepts numeric prefixes.
        if (translated && !text.empty()
                && text.find_first_not_of(L"0123456789") == std::wstring::npos
                && value > 0 && value >= minima[index]) {
            *values[index] = value;
            continue;
        }
        auto error = formatString(errors[index], minima[index]);
        const SIZE previous = settings::getFolderWindowSize();
        SetDlgItemInt(hwnd, controls[index], index == 0 ? previous.cx : previous.cy, TRUE);
        rejectNumber(hwnd, edit, error.get());
        return false;
    }
    return true;
}

INT_PTR CALLBACK generalProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    auto help = reinterpret_cast<GeneralHelp *>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    switch (message) {
        case WM_INITDIALOG: {
            auto state = std::make_unique<GeneralHelp>(hwnd);
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(state.release()));
            for (int i = 0; i < _countof(SPECIAL_PATHS); i++) {
                COMBOBOXEXITEM item = {CBEIF_TEXT, -1, (wchar_t *)SPECIAL_PATHS[i]};
                SendDlgItemMessage(hwnd, IDC_START_FOLDER_PATH, CBEM_INSERTITEM, 0, (LPARAM)&item);
            }
            setupPathCB(GetDlgItem(hwnd, IDC_START_FOLDER_PATH),
                settings::getStartingFolder().get());
            CheckDlgButton(hwnd, IDC_GROUP_FOLDER_WINDOWS,
                settings::getGroupFolderWindows() ? BST_CHECKED : BST_UNCHECKED);
            CheckDlgButton(hwnd, IDC_KEEP_SOURCE_WINDOW_OPEN,
                settings::getKeepSourceWindowOpen() ? BST_CHECKED : BST_UNCHECKED);
            CheckDlgButton(hwnd, IDC_KEEP_DROP_DESTINATION_OPEN,
                settings::getKeepDropDestinationOpen() ? BST_CHECKED : BST_UNCHECKED);
            const DWORD currentDelay = settings::getDragBrowseDelay();
            for (DWORD delay : settings::DRAG_BROWSE_DELAYS) {
                const auto text = std::to_wstring(delay);
                const LRESULT index = SendDlgItemMessageW(hwnd, IDC_DRAG_BROWSE_DELAY, CB_ADDSTRING,
                    0, reinterpret_cast<LPARAM>(text.c_str()));
                if (index < 0) break;
                if (delay == currentDelay)
                    SendDlgItemMessageW(hwnd, IDC_DRAG_BROWSE_DELAY, CB_SETCURSEL, static_cast<WPARAM>(index), 0);
            }
            CheckDlgButton(hwnd, IDC_OPENING_ANIMATION_ENABLED,
                settings::getOpeningAnimationEnabled() ? BST_CHECKED : BST_UNCHECKED);
            SendDlgItemMessageW(hwnd, IDC_OPENING_ANIMATION_DURATION, EM_SETLIMITTEXT, 3, 0);
            SendDlgItemMessageW(hwnd, IDC_OPENING_ANIMATION_SPIN, UDM_SETRANGE32, 0,
                static_cast<LPARAM>(settings::MAX_OPENING_ANIMATION_DURATION));
            SendDlgItemMessageW(hwnd, IDC_OPENING_ANIMATION_SPIN, UDM_SETPOS32, 0,
                static_cast<LPARAM>(settings::getOpeningAnimationDuration()));
            for (int control : {IDC_OPENING_ANIMATION_DURATION_LABEL, IDC_OPENING_ANIMATION_UNIT,
                    IDC_OPENING_ANIMATION_DURATION, IDC_OPENING_ANIMATION_SPIN})
                EnableWindow(GetDlgItem(hwnd, control),
                    !!IsDlgButtonChecked(hwnd, IDC_OPENING_ANIMATION_ENABLED));
            CheckDlgButton(hwnd, IDC_SMART_WINDOW_PLACEMENT,
                settings::getSmartWindowPlacement() ? BST_CHECKED : BST_UNCHECKED);
            CheckDlgButton(hwnd, IDC_KEEP_SELECTION_ON_ACTIVATE,
                settings::getKeepSelectionOnActivate() ? BST_CHECKED : BST_UNCHECKED);
            CheckDlgButton(hwnd, IDC_WINDOW_STATE_LOCK_ENABLED,
                settings::getWindowStateLockEnabled() ? BST_CHECKED : BST_UNCHECKED);
            CheckDlgButton(hwnd, IDC_WINDOW_STATE_LOCK_BADGE_ENABLED,
                settings::getWindowStateLockBadgeEnabled() ? BST_CHECKED : BST_UNCHECKED);
            CheckDlgButton(hwnd, IDC_WINDOW_STATE_UNLOCK_BADGE_ENABLED,
                settings::getWindowStateUnlockBadgeEnabled() ? BST_CHECKED : BST_UNCHECKED);
            CheckDlgButton(hwnd, IDC_WINDOW_STATE_LOCK_CLICK_ENABLED,
                settings::getWindowStateLockClickEnabled() ? BST_CHECKED : BST_UNCHECKED);
            for (int control : {IDC_WINDOW_STATE_LOCK_BADGE_ENABLED,
                    IDC_WINDOW_STATE_UNLOCK_BADGE_ENABLED, IDC_WINDOW_STATE_LOCK_CLICK_ENABLED})
                EnableWindow(GetDlgItem(hwnd, control),
                    !!IsDlgButtonChecked(hwnd, IDC_WINDOW_STATE_LOCK_ENABLED));
            const SIZE minimum = minimumFolderWindowSize();
            auto widthLabel = formatString(IDS_FOLDER_WIDTH_LABEL, minimum.cx);
            auto heightLabel = formatString(IDS_FOLDER_HEIGHT_LABEL, minimum.cy);
            SetDlgItemText(hwnd, IDC_FOLDER_WINDOW_WIDTH_LABEL, widthLabel.get());
            SetDlgItemText(hwnd, IDC_FOLDER_WINDOW_HEIGHT_LABEL, heightLabel.get());
            SIZE size = settings::getFolderWindowSize();
            SetDlgItemInt(hwnd, IDC_FOLDER_WINDOW_WIDTH, size.cx, TRUE);
            SetDlgItemInt(hwnd, IDC_FOLDER_WINDOW_HEIGHT, size.cy, TRUE);
            return TRUE;
        }
        case WM_NOTIFY: {
            NMHDR *notif = (NMHDR *)lParam;
            if (notif->idFrom == IDC_OPENING_ANIMATION_SPIN && notif->code == UDN_DELTAPOS) {
                // The arrows skip the durations too short to be seen.
                auto change = reinterpret_cast<NMUPDOWN *>(notif);
                const int next = change->iPos + change->iDelta;
                const int minimum = static_cast<int>(settings::MIN_OPENING_ANIMATION_DURATION);
                if (next > 0 && next < minimum)
                    change->iDelta = (change->iDelta > 0 ? minimum : 0) - change->iPos;
                return FALSE;
            }
            if (notif->code == PSN_KILLACTIVE) {
                if (help) help->hide();
                SIZE size = {};
                DWORD duration = 0;
                SetWindowLongPtr(hwnd, DWLP_MSGRESULT,
                    !readFolderWindowSize(hwnd, size) || !openingAnimationDuration(hwnd, &duration));
                return TRUE;
            } else if (notif->code == PSN_APPLY) {
                if (help) help->hide();
                SIZE size = {};
                DWORD duration = 0;
                if (!readFolderWindowSize(hwnd, size) || !openingAnimationDuration(hwnd, &duration)) {
                    SetWindowLongPtr(hwnd, DWLP_MSGRESULT, PSNRET_INVALID_NOCHANGEPAGE);
                    return TRUE;
                }
                const bool lockEnabled = !!IsDlgButtonChecked(hwnd, IDC_WINDOW_STATE_LOCK_ENABLED);
                if (lockEnabled != settings::getWindowStateLockEnabled()) {
                    if (!lockEnabled) {
                        TASKDIALOGCONFIG config = {sizeof(config)};
                        config.hwndParent = GetParent(hwnd);
                        config.hInstance = GetModuleHandle(nullptr);
                        config.pszWindowTitle = MAKEINTRESOURCE(IDS_CONFIRM_CAPTION);
                        config.pszMainInstruction = MAKEINTRESOURCE(IDS_DISABLE_STATE_LOCK_CONFIRM);
                        config.pszMainIcon = TD_WARNING_ICON;
                        config.dwCommonButtons = TDCBF_OK_BUTTON | TDCBF_CANCEL_BUTTON;
                        config.nDefaultButton = IDCANCEL;
                        int button = IDCANCEL;
                        if (!checkHR(TaskDialogIndirect(&config, &button, nullptr, nullptr)) || button != IDOK) {
                            SetWindowLongPtr(hwnd, DWLP_MSGRESULT, PSNRET_INVALID_NOCHANGEPAGE);
                            return TRUE;
                        }
                    }
                    if (!settings::setWindowStateLockEnabled(lockEnabled)) {
                        reportFolderStateError(GetParent(hwnd));
                        SetWindowLongPtr(hwnd, DWLP_MSGRESULT, PSNRET_INVALID_NOCHANGEPAGE);
                        return TRUE;
                    }
                    notifyWindowSettingsChanged();
                }
                settings::setFolderWindowSize(size);
                int pathLength = GetWindowTextLength(GetDlgItem(hwnd, IDC_START_FOLDER_PATH));
                std::vector<wchar_t> startingFolder(static_cast<size_t>(pathLength) + 1);
                if (GetDlgItemText(hwnd, IDC_START_FOLDER_PATH,
                        startingFolder.data(), pathLength + 1))
                    settings::setStartingFolder(startingFolder.data());
                bool groupFolderWindows = !!IsDlgButtonChecked(hwnd, IDC_GROUP_FOLDER_WINDOWS);
                const bool smartPlacement = !!IsDlgButtonChecked(hwnd, IDC_SMART_WINDOW_PLACEMENT);
                const bool lockBadgeEnabled = !!IsDlgButtonChecked(hwnd, IDC_WINDOW_STATE_LOCK_BADGE_ENABLED);
                const bool unlockBadgeEnabled = !!IsDlgButtonChecked(hwnd, IDC_WINDOW_STATE_UNLOCK_BADGE_ENABLED);
                const bool lockClickEnabled = !!IsDlgButtonChecked(hwnd, IDC_WINDOW_STATE_LOCK_CLICK_ENABLED);
                const bool openingEnabled = !!IsDlgButtonChecked(hwnd, IDC_OPENING_ANIMATION_ENABLED);
                bool windowSettingsChanged = groupFolderWindows != settings::getGroupFolderWindows()
                    || openingEnabled != settings::getOpeningAnimationEnabled()
                    || duration != settings::getOpeningAnimationDuration()
                    || smartPlacement != settings::getSmartWindowPlacement()
                    || lockBadgeEnabled != settings::getWindowStateLockBadgeEnabled()
                    || unlockBadgeEnabled != settings::getWindowStateUnlockBadgeEnabled()
                    || lockClickEnabled != settings::getWindowStateLockClickEnabled();
                settings::setOpeningAnimationEnabled(openingEnabled);
                settings::setOpeningAnimationDuration(duration);
                settings::setGroupFolderWindows(groupFolderWindows);
                settings::setKeepSourceWindowOpen(!!IsDlgButtonChecked(hwnd, IDC_KEEP_SOURCE_WINDOW_OPEN));
                settings::setKeepDropDestinationOpen(!!IsDlgButtonChecked(hwnd, IDC_KEEP_DROP_DESTINATION_OPEN));
                const LRESULT delayIndex = SendDlgItemMessageW(hwnd, IDC_DRAG_BROWSE_DELAY, CB_GETCURSEL, 0, 0);
                if (delayIndex >= 0 && delayIndex < static_cast<LRESULT>(_countof(settings::DRAG_BROWSE_DELAYS)))
                    settings::setDragBrowseDelay(settings::DRAG_BROWSE_DELAYS[delayIndex]);
                settings::setSmartWindowPlacement(smartPlacement);
                settings::setKeepSelectionOnActivate(
                    !!IsDlgButtonChecked(hwnd, IDC_KEEP_SELECTION_ON_ACTIVATE));
                settings::setWindowStateLockBadgeEnabled(lockBadgeEnabled);
                settings::setWindowStateUnlockBadgeEnabled(unlockBadgeEnabled);
                settings::setWindowStateLockClickEnabled(lockClickEnabled);
                if (windowSettingsChanged)
                    notifyWindowSettingsChanged();
                SetWindowLongPtr(hwnd, DWLP_MSGRESULT, PSNRET_NOERROR);
                return TRUE;
            } else if (notif->code == PSN_HELP) {
#if 0 // Deferred public help.
                ShellExecute(nullptr, L"open",
                    L"https://github.com/vanjac/chromafiler/wiki/Settings#general",
                    nullptr, nullptr, SW_SHOWNORMAL);
#endif
                return TRUE;
            }
            return FALSE;
        }
        case WM_COMMAND:
            if (LOWORD(wParam) == IDC_START_FOLDER_BROWSE && HIWORD(wParam) == BN_CLICKED) {
                CComHeapPtr<wchar_t> selected;
                if (chooseFolder(GetParent(hwnd), selected)) {
                    setCBPath(GetDlgItem(hwnd, IDC_START_FOLDER_PATH), selected);
                    PropSheet_Changed(GetParent(hwnd), hwnd);
                }
                return TRUE;
            } else if (HIWORD(wParam) == EN_CHANGE
                    || LOWORD(wParam) == IDC_START_FOLDER_PATH && pathCBChanged(wParam, lParam)
                    || LOWORD(wParam) == IDC_GROUP_FOLDER_WINDOWS && HIWORD(wParam) == BN_CLICKED
                    || LOWORD(wParam) == IDC_KEEP_SOURCE_WINDOW_OPEN && HIWORD(wParam) == BN_CLICKED
                    || LOWORD(wParam) == IDC_KEEP_DROP_DESTINATION_OPEN && HIWORD(wParam) == BN_CLICKED
                    || LOWORD(wParam) == IDC_DRAG_BROWSE_DELAY && HIWORD(wParam) == CBN_SELCHANGE
                    || LOWORD(wParam) == IDC_OPENING_ANIMATION_ENABLED && HIWORD(wParam) == BN_CLICKED
                    || LOWORD(wParam) == IDC_SMART_WINDOW_PLACEMENT && HIWORD(wParam) == BN_CLICKED
                    || LOWORD(wParam) == IDC_WINDOW_STATE_LOCK_ENABLED && HIWORD(wParam) == BN_CLICKED
                    || LOWORD(wParam) == IDC_WINDOW_STATE_LOCK_BADGE_ENABLED && HIWORD(wParam) == BN_CLICKED
                    || LOWORD(wParam) == IDC_WINDOW_STATE_UNLOCK_BADGE_ENABLED && HIWORD(wParam) == BN_CLICKED
                    || LOWORD(wParam) == IDC_WINDOW_STATE_LOCK_CLICK_ENABLED && HIWORD(wParam) == BN_CLICKED
                    || LOWORD(wParam) == IDC_KEEP_SELECTION_ON_ACTIVATE && HIWORD(wParam) == BN_CLICKED) {
                if (LOWORD(wParam) == IDC_OPENING_ANIMATION_ENABLED && HIWORD(wParam) == BN_CLICKED)
                    for (int control : {IDC_OPENING_ANIMATION_DURATION_LABEL, IDC_OPENING_ANIMATION_UNIT,
                            IDC_OPENING_ANIMATION_DURATION, IDC_OPENING_ANIMATION_SPIN})
                        EnableWindow(GetDlgItem(hwnd, control),
                            !!IsDlgButtonChecked(hwnd, IDC_OPENING_ANIMATION_ENABLED));
                if (LOWORD(wParam) == IDC_WINDOW_STATE_LOCK_ENABLED && HIWORD(wParam) == BN_CLICKED)
                    for (int control : {IDC_WINDOW_STATE_LOCK_BADGE_ENABLED,
                            IDC_WINDOW_STATE_UNLOCK_BADGE_ENABLED, IDC_WINDOW_STATE_LOCK_CLICK_ENABLED})
                        EnableWindow(GetDlgItem(hwnd, control),
                            !!IsDlgButtonChecked(hwnd, IDC_WINDOW_STATE_LOCK_ENABLED));
                PropSheet_Changed(GetParent(hwnd), hwnd);
                return TRUE;
            }
            return FALSE;
        case WM_DRAWITEM:
            return help && help->draw(*reinterpret_cast<DRAWITEMSTRUCT *>(lParam));
        case WM_THEMECHANGED:
        case WM_SYSCOLORCHANGE:
            if (help) { help->hide(); help->layout(hwnd); }
            RedrawWindow(hwnd, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);
            return FALSE;
        case WM_DESTROY:
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, 0);
            delete help;
            return TRUE;
        default:
            return FALSE;
    }
}

void enableToolbarOptions(HWND hwnd) {
    const bool enabled = !!IsDlgButtonChecked(hwnd, IDC_TOOLBAR_ENABLED);
    const int controls[] = {IDC_QUICK_ACCESS_ENABLED, IDC_PATH_BAR_ENABLED,
        IDC_REFRESH_BUTTON_ENABLED, IDC_UP_BUTTON_ENABLED, IDC_VIEW_BUTTON_ENABLED};
    for (int control : controls)
        EnableWindow(GetDlgItem(hwnd, control), enabled);
}

INT_PTR CALLBACK displayProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
        case WM_INITDIALOG: {
            CheckDlgButton(hwnd, IDC_LIVE_NAME_SEARCH,
                settings::getLiveNameSearch() ? BST_CHECKED : BST_UNCHECKED);
            SendDlgItemMessageW(hwnd, IDC_SEARCH_HISTORY_LIMIT, EM_SETLIMITTEXT, 2, 0);
            SendDlgItemMessageW(hwnd, IDC_SEARCH_HISTORY_SPIN, UDM_SETRANGE32, 0,
                static_cast<LPARAM>(settings::MAX_SEARCH_HISTORY_LIMIT));
            SendDlgItemMessageW(hwnd, IDC_SEARCH_HISTORY_SPIN, UDM_SETPOS32, 0,
                static_cast<LPARAM>(settings::getSearchHistoryLimit()));
            layoutSpinner(hwnd, IDC_SEARCH_HISTORY_LIMIT_LABEL, IDC_SEARCH_HISTORY_LIMIT, IDC_SEARCH_HISTORY_SPIN);
            CheckDlgButton(hwnd, IDC_STATUS_TEXT_ENABLED,
                settings::getStatusTextEnabled() ? BST_CHECKED : BST_UNCHECKED);
            CheckDlgButton(hwnd, IDC_TOOLBAR_ENABLED,
                settings::getToolbarEnabled() ? BST_CHECKED : BST_UNCHECKED);
            CheckDlgButton(hwnd, IDC_QUICK_ACCESS_ENABLED,
                settings::getQuickAccessEnabled() ? BST_CHECKED : BST_UNCHECKED);
            CheckDlgButton(hwnd, IDC_PATH_BAR_ENABLED,
                settings::getPathBarEnabled() ? BST_CHECKED : BST_UNCHECKED);
            CheckDlgButton(hwnd, IDC_REFRESH_BUTTON_ENABLED,
                settings::getRefreshButtonEnabled() ? BST_CHECKED : BST_UNCHECKED);
            CheckDlgButton(hwnd, IDC_UP_BUTTON_ENABLED,
                settings::getUpButtonEnabled() ? BST_CHECKED : BST_UNCHECKED);
            CheckDlgButton(hwnd, IDC_VIEW_BUTTON_ENABLED,
                settings::getViewButtonEnabled() ? BST_CHECKED : BST_UNCHECKED);
            enableToolbarOptions(hwnd);
            return TRUE;
        }
        case WM_NOTIFY: {
            NMHDR *notif = (NMHDR *)lParam;
            if (notif->code == PSN_KILLACTIVE) {
                DWORD limit = 0;
                SetWindowLongPtr(hwnd, DWLP_MSGRESULT, !searchHistoryLimit(hwnd, &limit));
                return TRUE;
            } else if (notif->code == PSN_APPLY) {
                DWORD limit = 0;
                if (!searchHistoryLimit(hwnd, &limit)) {
                    SetWindowLongPtr(hwnd, DWLP_MSGRESULT, PSNRET_INVALID);
                    return TRUE;
                }
                const bool historyChanged = limit != settings::getSearchHistoryLimit();
                LSTATUS registryError = ERROR_SUCCESS;
                if (!settings::setSearchHistoryLimit(limit, &registryError)) {
                    if (registryError != ERROR_SUCCESS) {
                        // The preference itself could not be written: not a database error.
                        const auto text = formatString(IDS_STORAGE_ACTION_ERROR,
                            static_cast<DWORD>(registryError), getErrorMessage(static_cast<DWORD>(registryError)).get());
                        MessageBoxW(GetParent(hwnd), text.get(), getString(IDS_ERROR_CAPTION), MB_OK | MB_ICONERROR);
                    } else {
                        reportFolderStateError(GetParent(hwnd));
                    }
                    SetWindowLongPtr(hwnd, DWLP_MSGRESULT, PSNRET_INVALID_NOCHANGEPAGE);
                    return TRUE;
                }
                bool statusTextEnabled = !!IsDlgButtonChecked(hwnd, IDC_STATUS_TEXT_ENABLED);
                bool toolbarEnabled = !!IsDlgButtonChecked(hwnd, IDC_TOOLBAR_ENABLED);
                bool quickAccessEnabled = !!IsDlgButtonChecked(hwnd, IDC_QUICK_ACCESS_ENABLED);
                bool pathBarEnabled = !!IsDlgButtonChecked(hwnd, IDC_PATH_BAR_ENABLED);
                bool refreshButtonEnabled = !!IsDlgButtonChecked(hwnd, IDC_REFRESH_BUTTON_ENABLED);
                bool upButtonEnabled = !!IsDlgButtonChecked(hwnd, IDC_UP_BUTTON_ENABLED);
                bool viewButtonEnabled = !!IsDlgButtonChecked(hwnd, IDC_VIEW_BUTTON_ENABLED);
                const bool liveNameSearch = !!IsDlgButtonChecked(hwnd, IDC_LIVE_NAME_SEARCH);
                bool windowSettingsChanged = statusTextEnabled != settings::getStatusTextEnabled()
                    || toolbarEnabled != settings::getToolbarEnabled()
                    || quickAccessEnabled != settings::getQuickAccessEnabled()
                    || pathBarEnabled != settings::getPathBarEnabled()
                    || refreshButtonEnabled != settings::getRefreshButtonEnabled()
                    || upButtonEnabled != settings::getUpButtonEnabled()
                    || viewButtonEnabled != settings::getViewButtonEnabled()
                    || liveNameSearch != settings::getLiveNameSearch() || historyChanged;
                settings::setStatusTextEnabled(statusTextEnabled);
                settings::setToolbarEnabled(toolbarEnabled);
                settings::setQuickAccessEnabled(quickAccessEnabled);
                settings::setPathBarEnabled(pathBarEnabled);
                settings::setRefreshButtonEnabled(refreshButtonEnabled);
                settings::setUpButtonEnabled(upButtonEnabled);
                settings::setViewButtonEnabled(viewButtonEnabled);
                settings::setLiveNameSearch(liveNameSearch);
                if (windowSettingsChanged)
                    notifyWindowSettingsChanged();
                SetWindowLongPtr(hwnd, DWLP_MSGRESULT, PSNRET_NOERROR);
                return TRUE;
            }
            return FALSE;
        }
        case WM_THEMECHANGED:
            layoutSpinner(hwnd, IDC_SEARCH_HISTORY_LIMIT_LABEL, IDC_SEARCH_HISTORY_LIMIT, IDC_SEARCH_HISTORY_SPIN);
            return FALSE;
        case WM_COMMAND:
            if (LOWORD(wParam) == IDC_TITLE_MENU_EDIT && HIWORD(wParam) == BN_CLICKED) {
                openTitleMenuDialog(GetParent(hwnd));
                return TRUE;
            }
            if (LOWORD(wParam) == IDC_TOOLBAR_ENABLED && HIWORD(wParam) == BN_CLICKED)
                enableToolbarOptions(hwnd);
            if ((LOWORD(wParam) == IDC_SEARCH_HISTORY_LIMIT && HIWORD(wParam) == EN_CHANGE)
                    || (HIWORD(wParam) == BN_CLICKED && (
                        LOWORD(wParam) == IDC_STATUS_TEXT_ENABLED
                        || LOWORD(wParam) == IDC_TOOLBAR_ENABLED
                        || LOWORD(wParam) == IDC_QUICK_ACCESS_ENABLED
                        || LOWORD(wParam) == IDC_PATH_BAR_ENABLED
                        || LOWORD(wParam) == IDC_REFRESH_BUTTON_ENABLED
                        || LOWORD(wParam) == IDC_UP_BUTTON_ENABLED
                        || LOWORD(wParam) == IDC_VIEW_BUTTON_ENABLED
                        || LOWORD(wParam) == IDC_LIVE_NAME_SEARCH))) {
                PropSheet_Changed(GetParent(hwnd), hwnd);
                return TRUE;
            }
            return FALSE;
        default:
            return FALSE;
    }
}

INT_PTR CALLBACK filesProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
        case WM_INITDIALOG:
            CheckDlgButton(hwnd, IDC_MIXED_FOLDER_SORTING,
                settings::getMixedFolderSorting() ? BST_CHECKED : BST_UNCHECKED);
            CheckDlgButton(hwnd, IDC_FULL_NAMES_ON_SELECTION,
                settings::getFullNamesOnSelection() ? BST_CHECKED : BST_UNCHECKED);
            CheckDlgButton(hwnd, IDC_VIEW_MENU_PREVIEW_ENABLED,
                settings::getViewMenuPreviewEnabled() ? BST_CHECKED : BST_UNCHECKED);
            CheckDlgButton(hwnd, IDC_DETAILS_COLUMNS_ENABLED,
                settings::getDetailsColumnsEnabled() ? BST_CHECKED : BST_UNCHECKED);
            CheckDlgButton(hwnd, IDC_DETAILS_COLUMNS_DEFERRED,
                settings::getDetailsColumnsDeferred() ? BST_CHECKED : BST_UNCHECKED);
            EnableWindow(GetDlgItem(hwnd, IDC_DETAILS_COLUMNS_DEFERRED),
                IsDlgButtonChecked(hwnd, IDC_DETAILS_COLUMNS_ENABLED) == BST_CHECKED);
            CheckDlgButton(hwnd, IDC_SELECTION_SYMBOLS,
                settings::getSelectionSymbolsDownload() ? BST_CHECKED : BST_UNCHECKED);
            CheckDlgButton(hwnd, IDC_ICON_SPACING_ENABLED, settings::getIconSpacingEnabled() ? BST_CHECKED : BST_UNCHECKED);
            CheckDlgButton(hwnd, IDC_ICON_SPACING_DYNAMIC, settings::getIconSpacingDeferred() ? BST_UNCHECKED : BST_CHECKED);
            EnableWindow(GetDlgItem(hwnd, IDC_ICON_SPACING_DYNAMIC), settings::getIconSpacingEnabled());
            return TRUE;
        case WM_NOTIFY: {
            const auto *header = reinterpret_cast<const NMHDR *>(lParam);
            if (header->code != PSN_APPLY) return FALSE;
            int64_t generation = 0;
            if (GetWindowLongPtrW(hwnd, DWLP_USER)) { // The user requested a reset on this page.
                auto store = folderStateStore();
                if (!store || !store->resetIconSpacing(generation)) {
                    reportFolderStateError(GetParent(hwnd));
                    SetWindowLongPtr(hwnd, DWLP_MSGRESULT, PSNRET_INVALID);
                    return TRUE;
                }
                SetWindowLongPtrW(hwnd, DWLP_USER, FALSE);
                EnableWindow(GetDlgItem(hwnd, IDC_ICON_SPACING_RESET), TRUE);
            }
            bool mixedFolderSorting = !!IsDlgButtonChecked(hwnd, IDC_MIXED_FOLDER_SORTING);
            bool fullNamesOnSelection = !!IsDlgButtonChecked(hwnd, IDC_FULL_NAMES_ON_SELECTION);
            bool viewMenuPreviewEnabled = !!IsDlgButtonChecked(hwnd, IDC_VIEW_MENU_PREVIEW_ENABLED);
            bool detailsColumnsEnabled = !!IsDlgButtonChecked(hwnd, IDC_DETAILS_COLUMNS_ENABLED);
            const bool detailsColumnsDeferred = !!IsDlgButtonChecked(hwnd, IDC_DETAILS_COLUMNS_DEFERRED);
            const bool enabled = IsDlgButtonChecked(hwnd, IDC_ICON_SPACING_ENABLED) == BST_CHECKED;
            const bool deferred = IsDlgButtonChecked(hwnd, IDC_ICON_SPACING_DYNAMIC) != BST_CHECKED;
            const bool symbols = IsDlgButtonChecked(hwnd, IDC_SELECTION_SYMBOLS) == BST_CHECKED;
            const bool changed = enabled != settings::getIconSpacingEnabled() || deferred != settings::getIconSpacingDeferred()
                || symbols != settings::getSelectionSymbolsDownload()
                || mixedFolderSorting != settings::getMixedFolderSorting()
                || fullNamesOnSelection != settings::getFullNamesOnSelection()
                || viewMenuPreviewEnabled != settings::getViewMenuPreviewEnabled()
                || detailsColumnsEnabled != settings::getDetailsColumnsEnabled()
                || detailsColumnsDeferred != settings::getDetailsColumnsDeferred();
            settings::setMixedFolderSorting(mixedFolderSorting);
            // Applying the preference gives a provider disabled for the
            // process another chance at the next navigation.
            if (mixedFolderSorting) ShellViewHost::resetMixedProviderAvailability();
            settings::setFullNamesOnSelection(fullNamesOnSelection);
            settings::setViewMenuPreviewEnabled(viewMenuPreviewEnabled);
            settings::setDetailsColumnsEnabled(detailsColumnsEnabled);
            settings::setDetailsColumnsDeferred(detailsColumnsDeferred);
            settings::setIconSpacingEnabled(enabled);
            settings::setIconSpacingDeferred(deferred);
            settings::setSelectionSymbolsDownload(symbols);
            if (generation) broadcastFolderSetting(settings::iconSpacingResetMessage(), static_cast<WPARAM>(generation));
            if (changed) notifyWindowSettingsChanged();
            SetWindowLongPtr(hwnd, DWLP_MSGRESULT, PSNRET_NOERROR);
            return TRUE;
        }
        case WM_COMMAND:
            if (HIWORD(wParam) != BN_CLICKED) return FALSE;
            switch (LOWORD(wParam)) {
                case IDC_ICON_SPACING_RESET:
                    SetWindowLongPtrW(hwnd, DWLP_USER, TRUE);
                    EnableWindow(GetDlgItem(hwnd, IDC_ICON_SPACING_RESET), FALSE);
                    break;
                case IDC_ICON_SPACING_ENABLED:
                    EnableWindow(GetDlgItem(hwnd, IDC_ICON_SPACING_DYNAMIC),
                        IsDlgButtonChecked(hwnd, IDC_ICON_SPACING_ENABLED) == BST_CHECKED);
                    break;
                case IDC_DETAILS_COLUMNS_ENABLED:
                    EnableWindow(GetDlgItem(hwnd, IDC_DETAILS_COLUMNS_DEFERRED),
                        IsDlgButtonChecked(hwnd, IDC_DETAILS_COLUMNS_ENABLED) == BST_CHECKED);
                    break;
                case IDC_ICON_SPACING_DYNAMIC: case IDC_DETAILS_COLUMNS_DEFERRED:
                case IDC_MIXED_FOLDER_SORTING: case IDC_FULL_NAMES_ON_SELECTION:
                case IDC_VIEW_MENU_PREVIEW_ENABLED: case IDC_SELECTION_SYMBOLS:
                    break;
                default: return FALSE;
            }
            PropSheet_Changed(GetParent(hwnd), hwnd);
            return TRUE;
        default: return FALSE;
    }
}

void changeDefaultBrowser(HWND owner, bool value) {
    HINSTANCE instance = GetModuleHandle(nullptr);
    if (!settings::supportsDefaultBrowser()) {
        TaskDialog(owner, instance, MAKEINTRESOURCE(IDS_BROWSER_SET_FAILED),
            nullptr, MAKEINTRESOURCE(IDS_REQUIRE_CONTEXT), 0, TD_ERROR_ICON, nullptr);
        return;
    }
    const settings::DefaultBrowserResult result = settings::setDefaultBrowser(value);
    const LSTATUS statuses[] = {result.directory, result.compressedFolder, result.drive,
        result.networkServer, result.networkShare, result.computerFolder};
    const UINT labels[] = {IDS_BROWSER_DIRECTORY, IDS_BROWSER_COMPRESSED_FOLDER, IDS_BROWSER_DRIVE,
        IDS_BROWSER_NETWORK_SERVER, IDS_BROWSER_NETWORK_SHARE, IDS_BROWSER_COMPUTER_FOLDER};
    std::wstring failures;
    for (int index = 0; index < _countof(statuses); ++index) {
        if (statuses[index] == ERROR_SUCCESS)
            continue;
        auto error = getErrorMessage(static_cast<DWORD>(statuses[index]));
        auto line = formatString(IDS_BROWSER_ASSOCIATION_ERROR, getString(labels[index]),
            static_cast<DWORD>(statuses[index]), error.get());
        if (!failures.empty())
            failures += L"\n\n";
        failures += line.get();
    }
    if (failures.empty()) {
        TaskDialog(owner, instance, MAKEINTRESOURCE(IDS_SUCCESS_CAPTION), nullptr,
            MAKEINTRESOURCE(value ? IDS_BROWSER_SET : IDS_BROWSER_RESET), 0, nullptr, nullptr);
    } else {
        auto message = formatString(IDS_BROWSER_ASSOCIATIONS_FAILED, failures.c_str());
        TaskDialog(owner, instance, MAKEINTRESOURCE(IDS_BROWSER_SET_FAILED),
            nullptr, message.get(), TDCBF_OK_BUTTON, TD_ERROR_ICON, nullptr);
    }
}

static bool openingAnimationDuration(HWND hwnd, DWORD *value) {
    const HWND edit = GetDlgItem(hwnd, IDC_OPENING_ANIMATION_DURATION);
    wchar_t text[16] = {};
    const int length = GetWindowTextLengthW(edit);
    GetDlgItemTextW(hwnd, IDC_OPENING_ANIMATION_DURATION, text, _countof(text));
    BOOL translated = FALSE;
    const UINT number = GetDlgItemInt(hwnd, IDC_OPENING_ANIMATION_DURATION, &translated, FALSE);
    bool valid = translated && length > 0 && length <= 3
        && number <= settings::MAX_OPENING_ANIMATION_DURATION
        && (!number || number >= settings::MIN_OPENING_ANIMATION_DURATION);
    for (int index = 0; valid && index < length; ++index)
        valid = text[index] >= L'0' && text[index] <= L'9';
    if (valid) {
        *value = number;
        return true;
    }
    if (!IsDlgButtonChecked(hwnd, IDC_OPENING_ANIMATION_ENABLED)) {
        *value = settings::getOpeningAnimationDuration();
        return true;
    }
    SendDlgItemMessageW(hwnd, IDC_OPENING_ANIMATION_SPIN, UDM_SETPOS32, 0,
        static_cast<LPARAM>(settings::getOpeningAnimationDuration()));
    rejectNumber(hwnd, edit, getString(IDS_OPENING_ANIMATION_DURATION_INVALID));
    return false;
}

static bool searchHistoryLimit(HWND hwnd, DWORD *value) {
    wchar_t text[16] = {};
    const int length = GetWindowTextLengthW(GetDlgItem(hwnd, IDC_SEARCH_HISTORY_LIMIT));
    GetDlgItemTextW(hwnd, IDC_SEARCH_HISTORY_LIMIT, text, _countof(text));
    DWORD number = 0;
    bool valid = length > 0 && length < 3;
    for (int index = 0; valid && index < length; ++index) {
        valid = text[index] >= L'0' && text[index] <= L'9';
        if (valid) number = number * 10 + text[index] - L'0';
    }
    if (valid && number <= settings::MAX_SEARCH_HISTORY_LIMIT) {
        *value = number;
        return true;
    }
    SetDlgItemInt(hwnd, IDC_SEARCH_HISTORY_LIMIT, settings::getSearchHistoryLimit(), FALSE);
    rejectNumber(hwnd, GetDlgItem(hwnd, IDC_SEARCH_HISTORY_LIMIT), getString(IDS_SEARCH_HISTORY_INVALID));
    return false;
}

INT_PTR CALLBACK browserProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
        case WM_INITDIALOG:
            CheckDlgButton(hwnd, IDC_PEEK_ENABLED, settings::getPeekEnabled() ? BST_CHECKED : BST_UNCHECKED);
            CheckDlgButton(hwnd, IDC_EVERYTHING_ENABLED,
                settings::getEverythingEnabled() ? BST_CHECKED : BST_UNCHECKED);
            SetDlgItemTextW(hwnd, IDC_EVERYTHING_PATH, settings::getEverythingPath().get());
            SendDlgItemMessageW(hwnd, IDC_EVERYTHING_PATH, EM_SETCUEBANNER, TRUE,
                reinterpret_cast<LPARAM>(getString(IDS_EVERYTHING_AUTO)));
            SendDlgItemMessageW(hwnd, IDC_EVERYTHING_SCOPE, CB_ADDSTRING, 0,
                reinterpret_cast<LPARAM>(getString(IDS_EVERYTHING_FOLDER)));
            SendDlgItemMessageW(hwnd, IDC_EVERYTHING_SCOPE, CB_ADDSTRING, 0,
                reinterpret_cast<LPARAM>(getString(IDS_EVERYTHING_EVERYWHERE)));
            SendDlgItemMessageW(hwnd, IDC_EVERYTHING_SCOPE, CB_SETCURSEL,
                static_cast<WPARAM>(settings::getEverythingScope()), 0);
            return TRUE;
        case WM_NOTIFY: {
            NMHDR *notif = (NMHDR *)lParam;
            if (notif->idFrom == IDC_SKILL_DOWNLOAD && (notif->code == NM_CLICK || notif->code == NM_RETURN)) {
                ShellExecuteW(hwnd, L"open",
                    L"https://raw.githubusercontent.com/LeBenco/FileSpacer/main/examples/automation/filespacer.zip",
                    nullptr, nullptr, SW_SHOWNORMAL);
                return TRUE;
            }
            if (notif->idFrom == IDC_PEEK_SETTINGS && (notif->code == NM_CLICK || notif->code == NM_RETURN)) {
                const DWORD error = openPeekSettings();
                if (error) {
                    const auto errorText = formatString(IDS_PEEK_SETTINGS_ERROR, getErrorMessage(error).get());
                    MessageBoxW(GetParent(hwnd), errorText.get(), getString(IDS_ERROR_CAPTION), MB_OK | MB_ICONERROR);
                }
                return TRUE;
            }
            if (notif->code == PSN_KILLACTIVE) {
                SetWindowLongPtr(hwnd, DWLP_MSGRESULT, FALSE);
                return TRUE;
            } else if (notif->code == PSN_APPLY) {
                const int length = GetWindowTextLengthW(GetDlgItem(hwnd, IDC_EVERYTHING_PATH));
                std::vector<wchar_t> path(static_cast<size_t>(length) + 1);
                GetDlgItemTextW(hwnd, IDC_EVERYTHING_PATH, path.data(), length + 1);
                // A path pasted from "Copy as path" carries quotes and spaces
                // that launchEverything would only refuse at search time.
                StrTrimW(path.data(), L" \t");
                PathUnquoteSpacesW(path.data());
                StrTrimW(path.data(), L" \t");
                // Refuse at apply time what launchEverything refuses at search
                // time (relative path, extension other than .exe), and a path
                // naming no file. An empty field keeps automatic detection.
                if (path[0]) {
                    const DWORD attributes = GetFileAttributesW(path.data());
                    if (PathIsRelativeW(path.data())
                            || _wcsicmp(PathFindExtensionW(path.data()), L".exe") != 0
                            || attributes == INVALID_FILE_ATTRIBUTES
                            || (attributes & FILE_ATTRIBUTE_DIRECTORY)) {
                        const auto text = formatString(IDS_EVERYTHING_PATH_INVALID, path.data());
                        MessageBoxW(GetParent(hwnd), text.get(), getString(IDS_ERROR_CAPTION),
                            MB_OK | MB_ICONERROR);
                        SetFocus(GetDlgItem(hwnd, IDC_EVERYTHING_PATH));
                        SendDlgItemMessageW(hwnd, IDC_EVERYTHING_PATH, EM_SETSEL, 0, -1);
                        SetWindowLongPtr(hwnd, DWLP_MSGRESULT, PSNRET_INVALID_NOCHANGEPAGE);
                        return TRUE;
                    }
                }
                settings::setEverythingPath(path.data());
                settings::setEverythingEnabled(!!IsDlgButtonChecked(hwnd, IDC_EVERYTHING_ENABLED));
                settings::setPeekEnabled(!!IsDlgButtonChecked(hwnd, IDC_PEEK_ENABLED));
                const LRESULT scope = SendDlgItemMessageW(hwnd, IDC_EVERYTHING_SCOPE, CB_GETCURSEL, 0, 0);
                settings::setEverythingScope(scope == 1 ? settings::EverythingScope::Everywhere
                    : settings::EverythingScope::Folder);
                notifyWindowSettingsChanged();
                SetWindowLongPtr(hwnd, DWLP_MSGRESULT, PSNRET_NOERROR);
                return TRUE;
            } else if (notif->code == PSN_HELP) {
#if 0 // Deferred public help.
                ShellExecute(nullptr, L"open",
                    L"https://github.com/vanjac/chromafiler/wiki/Settings#default-browser",
                    nullptr, nullptr, SW_SHOWNORMAL);
#endif
                return TRUE;
            }
            return FALSE;
        }
        case WM_COMMAND:
            if (LOWORD(wParam) == IDC_EVERYTHING_DETECT && HIWORD(wParam) == BN_CLICKED) {
                const auto path = findEverything();
                if (path.empty()) MessageBoxW(GetParent(hwnd), getString(IDS_EVERYTHING_NOT_FOUND),
                    getString(IDS_ERROR_CAPTION), MB_OK | MB_ICONERROR);
                else SetDlgItemTextW(hwnd, IDC_EVERYTHING_PATH, path.c_str());
                return TRUE;
            }
            if (LOWORD(wParam) == IDC_EVERYTHING_BROWSE && HIWORD(wParam) == BN_CLICKED) {
                CComPtr<IFileOpenDialog> dialog;
                if (SUCCEEDED(dialog.CoCreateInstance(__uuidof(FileOpenDialog)))) {
                    const COMDLG_FILTERSPEC filter = {getString(IDS_EVERYTHING_EXECUTABLE), L"*.exe"};
                    dialog->SetFileTypes(1, &filter);
                    if (SUCCEEDED(dialog->Show(GetParent(hwnd)))) {
                        CComPtr<IShellItem> item;
                        CComHeapPtr<wchar_t> path;
                        if (SUCCEEDED(dialog->GetResult(&item))
                                && SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH, &path)))
                            SetDlgItemTextW(hwnd, IDC_EVERYTHING_PATH, path);
                    }
                }
                return TRUE;
            }
            if ((LOWORD(wParam) == IDC_EVERYTHING_ENABLED && HIWORD(wParam) == BN_CLICKED)
                    || (LOWORD(wParam) == IDC_PEEK_ENABLED && HIWORD(wParam) == BN_CLICKED)
                    || (LOWORD(wParam) == IDC_EVERYTHING_SCOPE && HIWORD(wParam) == CBN_SELCHANGE)
                    || (LOWORD(wParam) == IDC_EVERYTHING_PATH && HIWORD(wParam) == EN_CHANGE))
                PropSheet_Changed(GetParent(hwnd), hwnd);
            if (LOWORD(wParam) == IDC_SET_DEFAULT_BROWSER && HIWORD(wParam) == BN_CLICKED) {
                changeDefaultBrowser(GetParent(hwnd), true);
                return TRUE;
            } else if (LOWORD(wParam) == IDC_RESET_DEFAULT_BROWSER
                    && HIWORD(wParam) == BN_CLICKED) {
                changeDefaultBrowser(GetParent(hwnd), false);
                return TRUE;
            }
            return FALSE;
    }
    return FALSE;
}

INT_PTR CALLBACK aboutProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
        case WM_INITDIALOG: {
            const auto *page = reinterpret_cast<const PROPSHEETPAGE *>(lParam);
            SendDlgItemMessageW(hwnd, IDC_ABOUT_ICON, STM_SETICON,
                static_cast<WPARAM>(page->lParam), 0);
            SendDlgItemMessage(hwnd, IDC_LEGAL_INFO, EM_SETTABSTOPS, 1, (LPARAM)tempPtr(16u));
            CheckDlgButton(hwnd, IDC_AUTO_UPDATE,
                settings::getUpdateCheckEnabled() ? BST_CHECKED : BST_UNCHECKED);

            SetDlgItemText(hwnd, IDC_VERSION, _T(FILESPACER_VERSION_STRING));
            SetDlgItemText(hwnd, IDC_LEGAL_INFO, getString(IDS_LEGAL_INFO));
            initUpdateControls(hwnd);
            return TRUE;
        }
        case WM_NOTIFY: {
            NMHDR *notif = (NMHDR *)lParam;
            if (notif->code == PSN_KILLACTIVE) {
                SetWindowLongPtr(hwnd, DWLP_MSGRESULT, FALSE);
                return TRUE;
            } else if (notif->code == PSN_APPLY) {
                bool updatesEnabled = !!IsDlgButtonChecked(hwnd, IDC_AUTO_UPDATE);
                bool enableNow = updatesEnabled && !settings::getUpdateCheckEnabled();
                settings::setUpdateCheckEnabled(updatesEnabled);
                if (enableNow)
                    autoUpdateCheck();

                SetWindowLongPtr(hwnd, DWLP_MSGRESULT, PSNRET_NOERROR);
                return TRUE;
            } else if (notif->code == PSN_HELP) {
#if 0 // Deferred public help.
                ShellExecute(nullptr, L"open",
                    L"https://github.com/vanjac/chromafiler/wiki/Settings#updateabout",
                    nullptr, nullptr, SW_SHOWNORMAL);
#endif
                return TRUE;
            }
            return FALSE;
        }
        case WM_COMMAND:
            if (LOWORD(wParam) == IDC_HELP_LINK && HIWORD(wParam) == BN_CLICKED) {
                openDocumentation(hwnd);
                return TRUE;
            }
            // A double-click on the logo, whose template style includes SS_NOTIFY.
            if (LOWORD(wParam) == IDC_ABOUT_ICON && HIWORD(wParam) == STN_DBLCLK) {
                showTesseractEasterEgg(GetParent(hwnd));
                return TRUE;
            }
#if 0 // Deferred public help, website and donation links.
            if (LOWORD(wParam) == IDC_HELP_LINK && HIWORD(wParam) == BN_CLICKED) {
                ShellExecute(nullptr, L"open", L"https://github.com/vanjac/chromafiler/wiki",
                    nullptr, nullptr, SW_SHOWNORMAL);
                return TRUE;
            } else if (LOWORD(wParam) == IDC_WEBSITE_LINK && HIWORD(wParam) == BN_CLICKED) {
                ShellExecute(nullptr, L"open", L"https://chroma.zone/chromafiler/",
                    nullptr, nullptr, SW_SHOWNORMAL);
                return TRUE;
            } else if (LOWORD(wParam) == IDC_DONATE_LINK && HIWORD(wParam) == BN_CLICKED) {
                ShellExecute(nullptr, L"open", L"https://chroma.zone/donate",
                    nullptr, nullptr, SW_SHOWNORMAL);
                return TRUE;
            }
#endif
            if (LOWORD(wParam) == IDC_RESET_FOLDER_STATE && HIWORD(wParam) == BN_CLICKED) {
                const HWND dialog = GetParent(hwnd);
                if (confirmResetAllFolderState(dialog) && settingsDialog == dialog && IsWindow(dialog))
                    resetFolderStateRequested = !!checkLE(PostMessageW(dialog, PSM_PRESSBUTTON, PSBTN_CANCEL, 0));
                return TRUE;
            } else if (LOWORD(wParam) == IDC_AUTO_UPDATE && HIWORD(wParam) == BN_CLICKED) {
                PropSheet_Changed(GetParent(hwnd), hwnd);
                return TRUE;
            }
            return FALSE;
    }
    return FALSE;
}

void requestSettingsDialogClose() {
    if (settingsDialog)
        PostMessageW(settingsDialog, PSM_PRESSBUTTON, PSBTN_CANCEL, 0);
}

// The Preferences dialog another FileSpacer process may already show: the
// property sheet owned by a window of the caller's class, with the dialog's
// caption. Nothing else of that class owns a window with this caption.
static HWND findSettingsDialog(HWND owner) {
    struct Search { wchar_t ownerClass[64]; std::wstring caption; HWND found; bool test; } search = {};
    if (!GetClassNameW(owner, search.ownerClass, ARRAYSIZE(search.ownerClass))) return nullptr;
    search.caption = getString(IDS_SETTINGS_CAPTION);
    search.test = GetPropW(owner, L"FileSpacer.PlacementTest") != nullptr;
    EnumWindows([](HWND window, LPARAM data) -> BOOL {
        auto &search = *reinterpret_cast<Search *>(data);
        wchar_t windowClass[64] = {}, caption[128] = {};
        const HWND dialogOwner = GetWindow(window, GW_OWNER);
        if (dialogOwner && IsWindowVisible(window)
                && (GetPropW(dialogOwner, L"FileSpacer.PlacementTest") != nullptr) == search.test
                && GetClassNameW(window, windowClass, ARRAYSIZE(windowClass))
                && lstrcmpW(windowClass, L"#32770") == 0
                && GetClassNameW(dialogOwner, windowClass, ARRAYSIZE(windowClass))
                && lstrcmpW(windowClass, search.ownerClass) == 0
                && (GetPropW(window, L"FileSpacer.Preferences")
                    || (GetWindowTextW(window, caption, ARRAYSIZE(caption)) && search.caption == caption))) {
            search.found = window;
            return FALSE;
        }
        return TRUE;
    }, reinterpret_cast<LPARAM>(&search));
    return search.found;
}

namespace {
struct SettingsMutexDeleter {
    void operator()(HANDLE mutex) const { ReleaseMutex(mutex); CloseHandle(mutex); }
};
struct SettingsRequest {
    HWND owner = nullptr;
    LONG_PTR identity = 0;
    SettingsPage page = SETTINGS_GENERAL;
    UINT_PTR timer = 0;
    bool processLocked = false;
    CComPtr<ItemWindow> lifetime;
    void cancel() {
        if (timer) KillTimer(nullptr, timer);
        timer = 0; owner = nullptr; lifetime.Release();
        if (processLocked) { processLocked = false; unlockProcess(); }
    }
};
SettingsRequest settingsRequest;

void CALLBACK retrySettings(HWND, UINT, UINT_PTR timer, DWORD) {
    if (timer != settingsRequest.timer) return;
    const HWND owner = settingsRequest.owner;
    const SettingsPage page = settingsRequest.page;
    CComPtr<ItemWindow> lifetime = settingsRequest.lifetime;
    const bool current = IsWindow(owner)
        && GetWindowLongPtrW(owner, GWLP_USERDATA) == settingsRequest.identity;
    settingsRequest.cancel();
    if (current) openSettingsDialog(owner, page);
}

void queueSettings(HWND owner, SettingsPage page) {
    settingsRequest.owner = owner;
    settingsRequest.identity = GetWindowLongPtrW(owner, GWLP_USERDATA);
    settingsRequest.page = page;
    settingsRequest.lifetime = ItemWindow::fromChildWindow(owner);
    // Documented exception to the "no catch-up timer" principle (docs/en/build.md):
    // this 50 ms thread timer polls the Local\ mutex held by another FileSpacer
    // process whose property sheet is not visible yet. No public event marks that
    // sheet's appearance across processes, and the mutex cannot be awaited from
    // the message loop. Elapsed time never grants ownership: each tick retries
    // openSettingsDialog, which finds the remote sheet or acquires the mutex, and
    // the request ends when the owner window closes or its identity changes.
    settingsRequest.timer = SetTimer(nullptr, 0, 50, retrySettings);
    if (checkLE(settingsRequest.timer != 0)) {
        lockProcess();
        settingsRequest.processLocked = true;
    } else settingsRequest.cancel();
}
}

void openSettingsDialog(HWND owner, SettingsPage page) {
    INITCOMMONCONTROLSEX controls = {sizeof(controls), ICC_LINK_CLASS | ICC_UPDOWN_CLASS};
    InitCommonControlsEx(&controls);
    settingsRequest.cancel();
    if (!IsWindow(owner)) return;
    if (settingsDialog) {
        SetActiveWindow(settingsDialog);
        PropSheet_SetCurSel(settingsDialog, nullptr, page);
        return;
    }
    const wchar_t *mutexName = GetPropW(owner, L"FileSpacer.PlacementTest")
        ? L"Local\\FileSpacer.Test.Preferences" : L"Local\\FileSpacer.Preferences";
    std::unique_ptr<void, decltype(&CloseHandle)> mutex(CreateMutexW(nullptr, FALSE, mutexName), &CloseHandle);
    if (!checkLE(mutex != nullptr)) return;
    const DWORD waited = WaitForSingleObject(mutex.get(), 0);
    if (!checkLE(waited != WAIT_FAILED)) return;
    const bool acquired = waited == WAIT_OBJECT_0 || waited == WAIT_ABANDONED;
    // Keep the reservation until the modal PropertySheet has been destroyed,
    // including its initialization and all close-time cleanup.
    std::unique_ptr<void, SettingsMutexDeleter> reservation(acquired ? mutex.release() : nullptr);
    if (const HWND remote = findSettingsDialog(owner)) {
        DWORD process = 0;
        GetWindowThreadProcessId(remote, &process);
        AllowSetForegroundWindow(process);
        if (IsIconic(remote)) ShowWindow(remote, SW_RESTORE);
        SetForegroundWindow(remote);
        PropSheet_SetCurSel(remote, nullptr, page);
        return;
    }
    if (!acquired) {
        queueSettings(owner, page);
        return;
    }
    resetFolderStateRequested = false;

    HINSTANCE hInstance = GetModuleHandle(nullptr);
    const int aboutIconSize = scaleDPI(48);
    std::unique_ptr<std::remove_pointer_t<HICON>, decltype(&DestroyIcon)> aboutIcon(
        static_cast<HICON>(checkLE(LoadImageW(hInstance, MAKEINTRESOURCEW(IDR_APP_ICON),
            IMAGE_ICON, aboutIconSize, aboutIconSize, 0))), DestroyIcon);
    PROPSHEETPAGE pages[NUM_SETTINGS_PAGES];

    pages[SETTINGS_GENERAL] = {sizeof(PROPSHEETPAGE)};
    // pages[SETTINGS_GENERAL].dwFlags = PSP_HASHELP; // Deferred public help.
    pages[SETTINGS_GENERAL].hInstance = hInstance;
    pages[SETTINGS_GENERAL].pszTemplate = MAKEINTRESOURCE(IDD_SETTINGS_GENERAL);
    pages[SETTINGS_GENERAL].pfnDlgProc = generalProc;

    pages[SETTINGS_DISPLAY] = {sizeof(PROPSHEETPAGE)};
    pages[SETTINGS_DISPLAY].hInstance = hInstance;
    pages[SETTINGS_DISPLAY].pszTemplate = MAKEINTRESOURCE(IDD_SETTINGS_DISPLAY);
    pages[SETTINGS_DISPLAY].pfnDlgProc = displayProc;

    pages[SETTINGS_FILES] = {sizeof(PROPSHEETPAGE)};
    pages[SETTINGS_FILES].hInstance = hInstance;
    pages[SETTINGS_FILES].pszTemplate = MAKEINTRESOURCE(IDD_SETTINGS_FILES);
    pages[SETTINGS_FILES].pfnDlgProc = filesProc;

    pages[SETTINGS_SHORTCUTS] = {sizeof(PROPSHEETPAGE)};
    pages[SETTINGS_SHORTCUTS].hInstance = hInstance;
    pages[SETTINGS_SHORTCUTS].pszTemplate = MAKEINTRESOURCE(IDD_SETTINGS_SHORTCUTS);
    pages[SETTINGS_SHORTCUTS].pfnDlgProc = shortcutsProc;

    pages[SETTINGS_BROWSER] = {sizeof(PROPSHEETPAGE)};
    // pages[SETTINGS_BROWSER].dwFlags = PSP_HASHELP; // Deferred public help.
    pages[SETTINGS_BROWSER].hInstance = hInstance;
    pages[SETTINGS_BROWSER].pszTemplate = MAKEINTRESOURCE(IDD_SETTINGS_BROWSER);
    pages[SETTINGS_BROWSER].pfnDlgProc = browserProc;

    pages[SETTINGS_ABOUT] = {sizeof(PROPSHEETPAGE)};
    // pages[SETTINGS_ABOUT].dwFlags = PSP_HASHELP; // Deferred public help.
    pages[SETTINGS_ABOUT].hInstance = hInstance;
    pages[SETTINGS_ABOUT].pszTemplate = MAKEINTRESOURCE(IDD_SETTINGS_ABOUT);
    pages[SETTINGS_ABOUT].pfnDlgProc = aboutProc;
    pages[SETTINGS_ABOUT].lParam = reinterpret_cast<LPARAM>(aboutIcon.get());

    PROPSHEETHEADER sheet = {sizeof(sheet)};
    sheet.dwFlags = PSH_PROPSHEETPAGE | PSH_USEICONID | PSH_NOCONTEXTHELP | PSH_USECALLBACK;
    sheet.hInstance = hInstance;
    sheet.hwndParent = owner;
    sheet.pszIcon = MAKEINTRESOURCE(IDR_APP_ICON);
    sheet.pszCaption = MAKEINTRESOURCE(IDS_SETTINGS_CAPTION);
    sheet.nPages = _countof(pages);
    sheet.nStartPage = page;
    sheet.ppsp = pages;
    sheet.pfnCallback = [](HWND window, UINT message, LPARAM) -> int {
        if (message == PSCB_INITIALIZED) {
            settingsDialog = window;
            checkLE(SetPropW(window, L"FileSpacer.Preferences", reinterpret_cast<HANDLE>(1)));
        }
        return 0;
    };

    lockProcess();
    std::vector<HWND> disabledWindows;
    auto disable = [](HWND window, LPARAM data) -> BOOL {
        if (IsWindowVisible(window) && IsWindowEnabled(window)) {
            reinterpret_cast<std::vector<HWND> *>(data)->push_back(window);
            EnableWindow(window, FALSE);
        }
        return TRUE;
    };
    checkLE(EnumThreadWindows(GetCurrentThreadId(), disable,
        reinterpret_cast<LPARAM>(&disabledWindows)));
    // PropertySheet runs its native modal message loop and destroys the dialog.
    checkLE(PropertySheet(&sheet) != -1);
    settingsDialog = nullptr;
    const bool resetRequested = resetFolderStateRequested;
    resetFolderStateRequested = false;
    // Maintenance closes folder windows only after the settings pages are gone.
    if (resetRequested) resetAllFolderState();
    for (HWND window : disabledWindows) {
        if (IsWindow(window)) // Maintenance may have closed it.
            EnableWindow(window, TRUE);
    }
    if (IsWindow(owner))
        SetActiveWindow(owner);
    unlockProcess();
}

} // namespace
