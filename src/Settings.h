#pragma once
#include <common.h>

#include <WinUtils.h>
#include "WindowShortcuts.h"
#include "TitleMenu.h"

namespace filespacer {

namespace settings {

extern bool testMode;

// http://smallvoid.com/article/winnt-shell-keyword.html
const DWORD     DEFAULT_LAST_OPENED_VERSION = 0;
const bool      DEFAULT_UPDATE_CHECK_ENABLED= false;
const LONGLONG  DEFAULT_LAST_UPDATE_CHECK   = 0;
const LONGLONG  DEFAULT_UPDATE_CHECK_RATE   = 10000000LL * 60 * 60 * 24 * 7; // 1 week
const bool      DEFAULT_ADMIN_WARNING       = true;
const wchar_t   DEFAULT_STARTING_FOLDER[]   = L"shell:Desktop";
const SIZE      DEFAULT_FOLDER_WINDOW_SIZE  = {580, 435};
const bool      DEFAULT_STATUS_TEXT_ENABLED = true;
const bool      DEFAULT_TOOLBAR_ENABLED     = true;
const bool      DEFAULT_QUICK_ACCESS_ENABLED = true;
const bool      DEFAULT_PATH_BAR_ENABLED     = true;
const bool      DEFAULT_REFRESH_BUTTON_ENABLED = true;
const bool      DEFAULT_UP_BUTTON_ENABLED    = true;
const bool      DEFAULT_VIEW_BUTTON_ENABLED  = true;
const bool      DEFAULT_VIEW_MENU_PREVIEW_ENABLED = true;
const bool      DEFAULT_GROUP_FOLDER_WINDOWS = false;
const bool      DEFAULT_DESELECT_ON_OPEN    = true;
const bool      DEFAULT_KEEP_SOURCE_WINDOW_OPEN = false;
const DWORD     DRAG_BROWSE_DELAYS[] = {250, 500, 750, 1000, 1500, 2000, 3000};
const DWORD     DEFAULT_DRAG_BROWSE_DELAY = 1000;
const bool      DEFAULT_OPENING_ANIMATION_ENABLED = true;
const DWORD     DEFAULT_OPENING_ANIMATION_DURATION = 200;
const DWORD     MAX_OPENING_ANIMATION_DURATION = 999;
// Shorter than a few frames, the effect cannot be seen. 0 still turns it off.
const DWORD     MIN_OPENING_ANIMATION_DURATION = 50;
const bool      DEFAULT_SMART_WINDOW_PLACEMENT = true;
const bool      DEFAULT_KEEP_SELECTION_ON_ACTIVATE = true;
const bool      DEFAULT_LIVE_NAME_SEARCH     = false;
const DWORD     DEFAULT_SEARCH_HISTORY_LIMIT = 5;
const DWORD     MAX_SEARCH_HISTORY_LIMIT = 20;
enum class EverythingScope : DWORD { Folder, Everywhere };
const bool      DEFAULT_FULL_NAMES_ON_SELECTION = true;

DWORD getLastOpenedVersion();
void setLastOpenedVersion(DWORD value);
bool getUpdateCheckEnabled();
void setUpdateCheckEnabled(bool value);
LONGLONG getLastUpdateCheck();
void setLastUpdateCheck(LONGLONG value);
LONGLONG getUpdateCheckRate();
void setUpdateCheckRate(LONGLONG value); // TODO: add to Settings

bool getAdminWarning();
void setAdminWarning(bool value);

wstr_ptr getStartingFolder();
void setStartingFolder(wchar_t *value);

SIZE getFolderWindowSize(); // assuming 96 dpi
void setFolderWindowSize(SIZE value);

bool getStatusTextEnabled();
void setStatusTextEnabled(bool value);
bool getToolbarEnabled();
void setToolbarEnabled(bool value);
bool getQuickAccessEnabled();
void setQuickAccessEnabled(bool value);
bool getPathBarEnabled();
void setPathBarEnabled(bool value);
bool getRefreshButtonEnabled();
void setRefreshButtonEnabled(bool value);
bool getUpButtonEnabled();
void setUpButtonEnabled(bool value);
bool getViewButtonEnabled();
void setViewButtonEnabled(bool value);
bool getViewMenuPreviewEnabled();
void setViewMenuPreviewEnabled(bool value);
bool getDetailsColumnsEnabled();
void setDetailsColumnsEnabled(bool value);
bool getDetailsColumnsDeferred();
bool getIconSpacingEnabled();
void setIconSpacingEnabled(bool value);
UINT iconSpacingResetMessage();
bool getIconSpacingDeferred();
void setIconSpacingDeferred(bool value);
void setDetailsColumnsDeferred(bool value);
bool getGroupFolderWindows();
void setGroupFolderWindows(bool value);
bool getKeepSourceWindowOpen();
void setKeepSourceWindowOpen(bool value);
bool getKeepDropDestinationOpen();
void setKeepDropDestinationOpen(bool value);
DWORD getDragBrowseDelay();
void setDragBrowseDelay(DWORD value);
bool getOpeningAnimationEnabled();
void setOpeningAnimationEnabled(bool value);
DWORD getOpeningAnimationDuration();
void setOpeningAnimationDuration(DWORD value);
bool getSmartWindowPlacement();
void setSmartWindowPlacement(bool value);
bool getKeepSelectionOnActivate();
void setKeepSelectionOnActivate(bool value);
bool getLiveNameSearch();
void setLiveNameSearch(bool value);
DWORD getSearchHistoryLimit();
// On failure, registryError receives the error of the preference write itself;
// it stays ERROR_SUCCESS when the folder-state database refused the change.
bool setSearchHistoryLimit(DWORD value, LSTATUS *registryError = nullptr);
bool getEverythingEnabled();
bool getPeekEnabled();
void setPeekEnabled(bool value);
// Whether the Microsoft symbol files of the fast selection may be downloaded.
bool getSelectionSymbolsDownload();
void setSelectionSymbolsDownload(bool value);
void setEverythingEnabled(bool value);
wstr_ptr getEverythingPath(); // Empty selects automatic detection.
void setEverythingPath(wchar_t *value);
EverythingScope getEverythingScope();
void setEverythingScope(EverythingScope value);
bool getWindowStateLockEnabled();
bool setWindowStateLockEnabled(bool value);
bool getWindowStateLockBadgeEnabled();
void setWindowStateLockBadgeEnabled(bool value);
bool getWindowStateUnlockBadgeEnabled();
void setWindowStateUnlockBadgeEnabled(bool value);
bool getWindowStateLockClickEnabled();
void setWindowStateLockClickEnabled(bool value);
bool getMixedFolderSorting();
void setMixedFolderSorting(bool value);
bool getFullNamesOnSelection();
void setFullNamesOnSelection(bool value);
LSTATUS resetGlobalOptions();
WindowShortcuts getWindowShortcuts();
bool powerToysOverridesWindowGestures(HWND window);
LSTATUS setWindowShortcuts(const WindowShortcuts &value);
std::vector<int> getTitleMenu();
LSTATUS setTitleMenu(const std::vector<int> &items);
struct FolderGroup { std::wstring name; std::vector<std::wstring> paths; };
LSTATUS getFolderGroups(std::vector<FolderGroup> &groups);
LSTATUS setFolderGroup(const FolderGroup &group);
LSTATUS removeFolderGroup(const std::wstring &name);

bool getDeselectOnOpen();
void setDeselectOnOpen(bool value); // TODO: add to Settings

bool supportsDefaultBrowser();
struct DefaultBrowserResult {
    LSTATUS directory;
    LSTATUS compressedFolder;
    LSTATUS drive;
    LSTATUS networkServer;
    LSTATUS networkShare;
    LSTATUS computerFolder;
    LSTATUS status() const {
        return directory ? directory : compressedFolder ? compressedFolder : drive ? drive
            : networkServer ? networkServer : networkShare ? networkShare : computerFolder;
    }
};
DefaultBrowserResult setDefaultBrowser(bool value);
DefaultBrowserResult synchronizeContextMenus();
// Installer cleanup, optionally for a hive temporarily mounted under HKEY_USERS.
LSTATUS restoreOpenVerbs(const wchar_t *userHive = nullptr);

}} // namespace
