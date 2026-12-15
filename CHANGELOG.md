<a id="changelog"></a>

# Changelog

<a id="181"></a>

## 1.8.1

- **Drag-and-browse** (spring-loaded folders) opens a folder when you hover over it while dragging. Drop on a folder icon or on the window background. In **Settings > Windows**, adjust the hover delay (one second by default) and choose whether to keep the destination open.
- Fixed a preview error that prevented editing the title bar menu with Nilesoft Shell 1.9.15.
- Reopen Last Closed Window now restores the folder closed by navigation instead of an older window.

<a id="180"></a>

## 1.8.0

- Fixed delays when opening network drives, including in Quick Access.
- Use **View > Show hidden files** to show or hide hidden files and folders in both FileSpacer and Windows File Explorer. The setting for protected system files stays unchanged.
- Windows accessibility features let NVDA and Windows Narrator announce selected file names in FileSpacer. You can also use scripts to automate tasks such as finding and selecting files.
- The optional FileSpacer skill lets a compatible AI agent use Windows accessibility features to control FileSpacer on request. Download the skill from **Settings > Integration** and configure the agent of your choice. No coding is required.

<a id="174"></a>

## 1.7.4

- The built-in help now explains that version 1.7.2 was not released.

<a id="173"></a>

## 1.7.3

- Cancel a slow folder load when its window is closed, including with Ctrl+W.
- The title bar menu opens faster when several other FileSpacer windows are slow to respond.

<a id="172"></a>

## 1.7.2

- This version was not released. Its changes are included in [version 1.7.3](#173).

<a id="171"></a>

## 1.7.1

- Fix updates failing while Folder Options opened from FileSpacer are open, and fall back to the standard Windows dialog when it cannot be adapted.
- Fix saved icon positions not being applied after a file was removed (also: a spurious "not found" message in the address bar, stuck item menus, and Explorer icon spacing skipped on slow startups).
- Show the FileSpacer icon next to FileSpacer Settings.

<a id="170"></a>

## 1.7.0

- Use less CPU in large folders (measured savings: around 10% in Icon view and 8% in Details view).
- Improved responsiveness, especially when locations respond slowly, and reduced shutdown delays from background tasks.

<a id="161"></a>

## 1.6.1

- Adjust horizontal and vertical icon spacing per folder from the View menu, with optional live updates and separate resets.
- Reorganize preferences and add a Files tab with a command to restore the default icon spacing in all folders.

<a id="160"></a>

## 1.6.0

- Allow Nilesoft Shell rules to target the View menu separately from the toolbar application menu.
- Open Windows Folder Options from the toolbar menu with options filtered for FileSpacer, and refresh open folder windows when changes are applied.
- Support custom network share icons using the standard Windows `desktop.ini` format.

<a id="152"></a>

## 1.5.2

- Fix the placement of a never-visited folder, which ignored the window it was opened from when opening the folder closed that window.
- Fix taskbar grouping: use the FileSpacer icon for grouped windows, allow pinning the application, and apply grouping changes immediately to open folder windows.
- Fix misplaced icons when reopening a large folder whose layout was saved by an older version at a different display scale.

<a id="151"></a>

## 1.5.1

- Fix **Close all windows** on the taskbar button closing only some of the folder windows.

<a id="150"></a>

## 1.5.0

- Keep free icon positions when switching to Content and back, including after reopening the folder.
- Add three mutually exclusive icon placement modes: Automatic, On a grid and Free, with a destination preview while dragging in Automatic or On a grid.
- Open the View menu faster while retaining Nilesoft menu customization.
- Keep Tiles and Content in their native ordered layout, without free icon placement, realignment or Snap.
- Add File Explorer's eight view modes: Extra large icons, Large icons, Medium icons, Small icons, List, Details, Tiles and Content, with Ctrl+Shift+1 to 8 shortcuts.
- Add the **Realign icons** command to realign the current layout once, and **Snap** while dragging: hold **S** to align only the dragged icons to the Windows grid without moving the others, with an icon-sized translucent destination frame.
- Rebuild the database in case of corruption.
- Offer "Open in FileSpacer" in the folder context menus of every program.
- Fix several view and input issues (free icon positions loss on Small icons, Ctrl+wheel steps unlike File Explorer, Backspace auto-repeat, invalid numeric preferences, opening animation origin for various DPI, scroll position on reopening under Windows 11, long freeze and scattered icons when reopening a large folder at display scales above 100 %).
- Keep the proportions of Details columns that fill the window when a folder is closed and reopened.
- Add an option to turn off the Microsoft symbol download that speeds up large folders, and show a notification when it happens.
- Stop the daily retry of the large-folder speed-up preparation once it has failed the same way three times, and remove its data for replaced Windows versions.
- Restore the large-folder selection speed-up on current Windows 11 builds, where a Windows update had turned it off.
- Make Ctrl+Backspace invert the source window setting, like Ctrl with every other way of opening a folder.
- Show a loading bar in the address bar and on the taskbar button while a large or slow folder is being listed.

<a id="142--2026-11-12"></a>

## 1.4.2 — 2026-11-12

- Add native right-click context menus for folders in Quick access.
- Fix the Quick access button icon on Windows 11.
- Fix navigation button icon colors to match the Windows theme.
- Extend the massive speedup for Select All and clearing selections of thousands of files in classic Shell views to Windows 11.
- Fix all folder windows becoming unresponsive during long drag-and-drop copies between FileSpacer windows.
- Show only the "Open in..." command for the other file manager in folder context menus.
- Add a smooth dotted-outline animation when opening folders, with global enable/disable and duration controls in General preferences.

<a id="141--2026-11-09"></a>

## 1.4.1 — 2026-11-09

- Explain folder state database errors with a copyable diagnostic, access to the data folder and process identification when available. Offer a confirmed reset with a complete backup when the database cannot be loaded or recovered.
- Avoid unnecessary search history writes when applying unchanged preferences, so an unavailable folder state database does not block this step before an automatic update.
- Fix toolbar resizing remaining frozen after opening its menu or Preferences, including in Details view with deferred column resizing.

<a id="140--2026-11-09"></a>

## 1.4.0 — 2026-11-09

- Preserve saved free icon positions when the Shell reports an empty completion before loading the folder contents.
- Keep the View menu and free icon placement available while saved folder state is temporarily unreadable.
- Load the Quick access button icon directly from the Windows Shell.
- Add automatic column resizing in Details view, with optional live updates.
- Add File Explorer shortcuts and spatial adaptations (Ctrl+N and Ctrl+Backspace).
- Massively speed up reducing large selections by clicking an item or the background in classic Shell views, with automatic silent fallback when the private Windows capability is unavailable.
- Speed up reading complete and large partial selections in freely positioned icon views through public Windows APIs.
- Toggle the global Windows thumbnail setting from the View menu.
- Restore the scroll position when reopening a folder window.
- Place new windows using the normal size and position of existing FileSpacer windows, including maximized, minimized and snapped windows.
- Massively accelerate Select All and clearing selections of thousands of files in classic Shell views. This optimization uses private Windows functions whose availability and behavior are not guaranteed. If these functions are missing or incompatible, FileSpacer automatically and silently falls back to public functions, without the performance gains.

<a id="132--2026-11-04"></a>

## 1.3.2 — 2026-11-04

- Add Polish, Dutch and Ukrainian to the application.

<a id="131--2026-11-03"></a>

## 1.3.1 — 2026-11-03

- Fix default file-manager opening selecting another application instead of FileSpacer.

<a id="130--2026-11-02"></a>

## 1.3.0 — 2026-11-02

- Fix concurrent folder-state access, preserve edits during delayed recovery and reduce redraws when restoring large free-icon layouts.
- Fix stray window movement and unintended context menus after interrupted window gestures.

- Add optional PowerToys Peek previews and defer conflicting window gestures to Grab And Move.
- Customize the title bar menu in seven languages, with drag and drop, defaults and native or Nilesoft Shell appearance.
- Add saved-layout actions, fit-to-content, closing descendants or other windows, named folder groups and stable Nilesoft commands.
- Fix seams between the green faces of the application icon.

<a id="123--2026-10-30"></a>

## 1.2.3 — 2026-10-30

- Restore folder windows with the same FileSpacer installation after an update.
- Fix mixed sorting identities, overlays and folder notifications. Keep free icon positions and use native views when the provider is unavailable or incompatible.
- Fix Preferences uniqueness across processes, shortcut validation, Everything paths, keyboard mnemonics and regional translations.
- Fix folder closing, activation clicks and View menu preview restoration.
- Fix Jump List refreshes.
- Add multilingual offline help through F1 and About.

<a id="122--2026-10-28"></a>

## 1.2.2 — 2026-10-28

- Fix mixed sorting using the custom folder provider in free icon layouts. Use the native provider for free placement and switch providers when committing a sorted layout, preserving saved icon positions, selection and focus.

<a id="121--2026-10-28"></a>

## 1.2.1 — 2026-10-28

- Reduce transient generic icons when opening folders with mixed sorting. Prepare the visible icons in the Windows cache before revealing the native view, with a bounded wait for slow icon handlers.

<a id="120--2026-10-28"></a>

## 1.2.0 — 2026-10-28

- Add an optional mixed sort for files and folders in filesystem directories, under Display → Files, while retaining the native Windows view and saved folder state. The option is off by default.
- Add German, Italian, Spanish, Portuguese (Portugal) and Greek interface translations alongside English and French.

[Full changes](https://github.com/LeBenco/FileSpacer/compare/v1.1.10...v1.2.0)

<a id="1110--2026-10-27"></a>

## 1.1.10 — 2026-10-27

- Fix shutdown crashes caused by eager initialization of thread-local folder data on late Shell worker threads.
- Offer Open in Windows File Explorer in folder context menus when FileSpacer is the default file manager, and Open in FileSpacer otherwise.
- Fix network server and share shortcuts opening in Windows File Explorer when FileSpacer is the default file manager.
- Enlarge the About tab's application icon to 48 pixels at 100% scaling, with text positioned beside it.
- Keep maximized window titles fully visible and stretch the toolbar across the available width.

[Full changes](https://github.com/LeBenco/FileSpacer/compare/v1.1.9...v1.1.10)

<a id="119--2026-10-27"></a>

## 1.1.9 — 2026-10-27

- Preview display modes while hovering over the View menu, with progressive restoration when cancelling and a default-on option under Display settings.

[Full changes](https://github.com/LeBenco/FileSpacer/compare/v1.1.8...v1.1.9)

<a id="118--2026-10-27"></a>

## 1.1.8 — 2026-10-27

- Replace the application icon with a projected tesseract design, retaining optimized small sizes.
- Clarify English and French settings labels and group window-locking options together.
- Add an option to hide the padlock badge on locked folder windows without changing their saved state locks.
- Use native Windows theme backgrounds throughout settings pages and shortcut controls.
- Explain window placement and taskbar grouping with standard Windows hover tooltips beside their options.
- Tie settings to the folder window that opened them and discard pending edits when it closes. Confirmed folder-state maintenance closes settings without applying pending changes.

[Full changes](https://github.com/LeBenco/FileSpacer/compare/v1.1.7...v1.1.8)

<a id="117--2026-10-26"></a>

## 1.1.7 — 2026-10-26

- Minimize new-window overlap with exact geometry, first looking for free space. Rename the General option to "Minimize window overlap".

[Full changes](https://github.com/LeBenco/FileSpacer/compare/v1.1.6...v1.1.7)

<a id="116--2026-10-26"></a>

## 1.1.6 — 2026-10-26

- Fix folder windows remaining open when an ancestor folder is deleted or moved to the Recycle Bin.
- Fix Jump Lists offering to reopen folders that are no longer available.
- Reduce overlap when placing folder windows without a saved position, ignoring the source being replaced during spatial navigation. Enable this by default with an option under General > Folder navigation.
- Move folder-state maintenance from General to About.
- Open new folder windows at a balanced 4:3 default size (580 × 435 at 96 DPI), retaining the existing height and honoring configured dimensions and each folder's saved size.

[Full changes](https://github.com/LeBenco/FileSpacer/compare/v1.1.5...v1.1.6)

<a id="115--2026-10-26"></a>

## 1.1.5 — 2026-10-26

- Fix Alt + double-click followed by mouse movement creating an unintended shortcut. Preserve native Properties, selection and focus without replaying a held button press.

[Full changes](https://github.com/LeBenco/FileSpacer/compare/v1.1.4...v1.1.5)

<a id="114--2026-10-25"></a>

## 1.1.4 — 2026-10-25

This release builds on 1.1.3, which already provides configurable keyboard/mouse gestures for moving and resizing windows.

- Add optional external Everything search with automatic detection, a manual executable path, current-folder/subfolder or everywhere scope, and explicit launch errors.
- Show Everything and recent searches automatically when entering the existing search field, without an extra button. Keep native search, instant filtering and local recent-query reuse.
- Remember five recent searches per folder across sessions by default, configurable from zero to twenty independently of Everything. Preserve existing folder/search data and clean history with the existing conservative folder-state policy.
- Display Everything's executable icon at the appropriate size, with background extraction and a memory cache refreshed when its executable changes.

[Full changes](https://github.com/LeBenco/FileSpacer/compare/v1.1.3...v1.1.4)

<a id="113--2026-10-25"></a>

## 1.1.3 — 2026-10-25

- Add a Shortcuts settings tab to configure or disable window move/resize gestures using modifier keys and left, middle or right mouse buttons, with direct input capture and conflict validation.
- Leave Alt + double-click Properties handling to the native Explorer view.
- Restore full labels on opaque backgrounds for a single selected item in Icons view. Multiple selection retains native Windows rendering, and the preference now describes this scope.

[Full changes](https://github.com/LeBenco/FileSpacer/compare/v1.1.2...v1.1.3)

<a id="112--2026-10-25"></a>

## 1.1.2 — 2026-10-25

- Add optional locking of a folder window's saved geometry and view settings from its title menu. Temporary changes remain possible, and individual file icon positions keep saving normally.
- Show a Small & Flat padlock badge on locked folder icons, with native multi-resolution ICO rendering, DPI scaling and high-contrast colors.
- Confirm global disabling of window state locking, clear locks for open and closed folders, and resume normal saving across processes.
- Reopening a closed window (Ctrl+Shift+T, Jump List) scrolls Details and List views back to the row that was at the top when the window was closed.
- Crash diagnostics keep writing a minidump and a report to the application's local data. The attribution to the former full-name rendering, its automatic preference change and restart are removed.

[Full changes](https://github.com/LeBenco/FileSpacer/compare/v1.1.1...v1.1.2)

<a id="111--2026-10-24"></a>

## 1.1.1 — 2026-10-24

- Restore the selection-preserving activation click: the first click on the empty background of an inactive folder window activates it without clearing the selection (preference re-enabled).
- Fix a crash when a folder window is closed while the Shell view is refreshing (Refresh command, name filter, Refresh/New verbs).

[Full changes](https://github.com/LeBenco/FileSpacer/compare/v1.1.0...v1.1.1)

<a id="110--2026-10-24"></a>

## 1.1.0 — 2026-10-24

- Refactor folder views to use Windows Shell implementations through public COM APIs instead of adapting internal Shell controls.
- Keep spatial window state, selection/focus, icon positions and filtering connected to the production SQLite store and public Shell events.
- Preserve native file commands and FileSpacer Alt move/resize and Properties gestures.
- Open Control Panel in its native Windows window while preserving the source folder and selection.
- Remove automatic origin-folder selection when navigating to a parent or ancestor for ergonomic reasons: subsequent Ctrl selections must not accidentally open both folders.
- Accept three behavior differences in this release: custom full selected names with opaque backgrounds, selection preservation on activation click, and exact reopened scroll offsets are unavailable. Disable the two inactive Settings controls while retaining their saved preferences.

[Full changes](https://github.com/LeBenco/FileSpacer/compare/v1.0.8...v1.1.0)

<a id="108--2026-10-22"></a>

## 1.0.8 — 2026-10-22

- Move folder windows with Alt + left drag and resize them with Alt + right drag from the main file area, preserving the file selection.
- Keep the classic Shell view enabled independently of the selected-item full-name display preference.
- Apply Nilesoft Shell theming to the view-mode menu.
- Avoid long shutdown delays caused by passive Shell icon caches while retaining the lifetime references acquired by explicitly invoked Shell commands.

[Full changes](https://github.com/LeBenco/FileSpacer/compare/v1.0.7...v1.0.8)

<a id="107--2026-10-20"></a>

## 1.0.7 — 2026-10-20

- Select the originating child folder when opening a parent or ancestor, preserving selection in already-open windows.
- Fix folder name filtering when submitting, changing or clearing a query.
- Restore the native Windows Quick access icon and center the Quick access and configuration buttons.

[Full changes](https://github.com/LeBenco/FileSpacer/compare/v1.0.6...v1.0.7)

<a id="106--2026-10-11"></a>

## 1.0.6 — 2026-10-11

- Automatically restore open folder windows after an in-app update, preserving their saved positions, sizes and view settings.

[Full changes](https://github.com/LeBenco/FileSpacer/compare/v1.0.5...v1.0.6)

<a id="105--2026-10-11"></a>

## 1.0.5 — 2026-10-11

- Check for updates asynchronously from the About page, with an adaptive installation button and status text.
- Download updates in a separate cancellable progress dialog while folder windows remain usable.
- Verify the update size and SHA-256 before closing FileSpacer to apply it.

[Full changes](https://github.com/LeBenco/FileSpacer/compare/v1.0.4...v1.0.5)

<a id="104--2026-10-11"></a>

## 1.0.4 — 2026-10-11

- Add a title-bar command to close open parent-folder windows.
- Reopen closed folders from the title-bar menu, Ctrl+Shift+T or taskbar Jump Lists, restoring their saved view, selection and scroll position.
- Add Explorer Quick access folders with native Shell icons to taskbar Jump Lists.
- Show the reopening command only when the last closed folder is not already open, using its name and native icon.
- Exclude the current window from the title-bar window-switching list.

[Full changes](https://github.com/LeBenco/FileSpacer/compare/v1.0.3...v1.0.4)

<a id="103--2026-10-11"></a>

## 1.0.3 — 2026-10-11

- Restore manual update checks and optional weekly checks using FileSpacer GitHub releases, disabled by default.


- Preserve native Shell handling of Alt+double-click and Alt+Enter on folders.

[Full changes](https://github.com/LeBenco/FileSpacer/compare/v1.0.2...v1.0.3)

<a id="102--2026-10-11"></a>

## 1.0.2 — 2026-10-11

- Apply Nilesoft Shell themes to the title-bar folder menu independently of file selection, preserving native Shell commands.
- Allow separate Nilesoft customization of the title-bar and toolbar menus.
- Center the title-bar drop-down arrow.

[Full changes](https://github.com/LeBenco/FileSpacer/compare/v1.0.1...v1.0.2)

<a id="101--2026-10-09"></a>

## 1.0.1 — 2026-10-09

- Enable native minimize and maximize controls and fix caption buttons in maximized windows.
- Save and restore maximized state separately from normal window geometry.
- Use native taskbar animations and per-folder taskbar relaunch properties.
- Apply taskbar grouping preferences to newly created windows and clarify this behavior in Settings.
- Allow deletion of open folders and remove their saved state.
- Stop the application and its recovery helper from locking folders through their working directory.
- Preserve absolute folder paths during crash recovery.
- Restore normal filename labels immediately after deselection when full-name display is enabled.
- Release cached Shell interfaces when folder windows close and correct Shell notification handling.

[Full changes](https://github.com/LeBenco/FileSpacer/compare/v1.0.0...v1.0.1)

<a id="100--2026-10-09"></a>

## 1.0.0 — 2026-10-09

- Initial FileSpacer release for Windows 10 or later, x64, based on ChromaFiler.
- Provide spatial navigation with one window per folder and persistent window position, size, view settings and icon positions stored in SQLite.
- Follow folder moves and renames and activate an existing window when its folder is opened again.
- Close the source window by default when opening a folder or its parent, with a configurable default and Ctrl to reverse the behavior.
- Add a breadcrumb and editable path bar, plus a folder name filter with optional filtering while typing.
- Provide configurable toolbar elements, a bottom status bar and taskbar grouping preferences.
- Add optional experimental full-name display for selected items.
- Provide English and French interfaces, with English as the fallback.
- Add crash recovery and maintenance commands to reset preferences or saved folder state.
- Remove Miller-column navigation, the built-in text editor, preview windows and the floating tray.

[Release history](https://github.com/LeBenco/FileSpacer/commits/v1.0.0)

