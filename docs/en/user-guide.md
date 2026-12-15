<a id="using-filespacer"></a>

# Using FileSpacer

FileSpacer remembers each window’s position and appearance between visits. Folders return to their familiar places, like objects arranged on a desk. It also offers configurable shortcuts, quick actions and an uncluttered, customizable interface.

<a id="window-navigation-and-layout"></a>

## Window navigation and layout

<div id="window-navigation"></div>
<div id="window-placement"></div>
<div id="managing-windows"></div>

**Each folder has its own window.** If it is already open, FileSpacer brings that window forward. Position, size, view settings, icon layout and scroll position are remembered, even after moving or renaming the folder. Windows without a saved position are placed to limit overlap (option under **Settings > Windows**).

<div id="locking-a-saved-layout"></div>

**A folder’s current position, size and view settings can be locked to restore them whenever it is reopened.** Later changes are temporary. Icon positions continue to be saved. The **locked layout can be restored** without closing the window.

**Unlock window state** keeps the current layout and allows changes to be saved again.

Enable locking under **Settings > Windows**. The same settings let you customize the padlock on the left of the title bar and enable clicking it to lock or unlock the window state. The command can also be [added to the title-bar menu](#customize-the-title-bar-menu). Turning off the feature removes all locks and hides the padlock.

<img src="images/locked-title.png" alt="Close-up of the folder title and its padlock badge." width="280">

Opening a folder or its parent closes the source window by default. **Holding Ctrl while opening** does the opposite, however the folder is opened. This behavior can be changed under **Settings > Windows**. Opening several selected folders keeps the source window open.

The menu beside the title switches between open folders and closes parent windows. **Ctrl+Shift+T** reopens the last closed folder with its layout and selection. The taskbar Jump List also provides recently closed folders and folders pinned in Quick access.

| Shortcut | Action |
| --- | --- |
| Ctrl+N | Open the starting folder chosen in Settings, or activate its existing window, keeping the source window open. |
| Ctrl+W | Close the window, including from the address or search field. |
| Backspace | Open the parent, respecting the setting for keeping the source window open. |
| Ctrl+Backspace | Open or activate the parent, inverting the setting for keeping the source window open. |
| F4, Ctrl+L or Alt+D | Select the address. |
| F3, Ctrl+E or Ctrl+F | Focus search. |
| F5 or Ctrl+R | Refresh the folder, including while typing in the address or search field. |

In the address, search and file rename fields, Backspace and Ctrl+Backspace retain their text-editing behavior. Text files can still be created from the **New** context menu.

<div id="folder-groups"></div>

**Save / recall a folder group** in the title menu reopens several folders together with their saved layouts.

<div id="drag-and-browse"></div>

**Drag-and-browse (spring-loaded folders).** When dragging from a FileSpacer window with the left mouse button, pause over a folder to open it temporarily without closing the source window. Continue into subfolders or return to an earlier window, then drop on the background or a folder icon. Dropping on an icon does not require waiting for the folder to open. **Ctrl** copies, **Shift** moves and **Esc** cancels.

Windows that were already open stay open. Of those opened during the drag, only the destination stays by default. Entering a subfolder, then returning to drop in its parent, keeps the parent and closes the subfolder. Under **Settings > Windows**, choose the hover delay (one second by default), or turn off **Keep the destination folder open after dropping** to close all windows opened during the drag.

![Browsing into a subfolder while dragging, then returning to drop in its parent.](images/drag-and-browse.gif)

<a id="folder-contents-and-display"></a>

## Folder contents and display

FileSpacer extends standard Windows folder icons to network shares. In a server view such as `\\server`, a share uses the icon specified by `IconResource` or `IconFile` and `IconIndex` in its `desktop.ini` file. See [Microsoft’s guide to customizing folder icons](https://learn.microsoft.com/en-us/windows/win32/shell/how-to-customize-folders-with-desktop-ini).

**Ctrl+mouse wheel** steps through icon sizes and view modes. The touchpad zoom gesture uses the same action when forwarded by Windows. **Ctrl+Shift+1 to 8** selects, in order: extra large icons, large icons, medium icons, small icons, list, details, tiles and content. The chosen mode is remembered for the folder; the saved-state lock keeps its usual behavior.

<div id="view-and-layout"></div>
<div id="icon-layout"></div>

In **View > Placement**, choose how icons are arranged:

- **Automatic** keeps icons together without gaps.
- **On a grid** lets you choose their positions on the grid and leave gaps.
- **Free** lets you place them anywhere, as on the Windows desktop.

These choices are available at every icon size. **List**, **Details** and **Content** keep their ordered layout.

**Realign icons** aligns the current layout to the Windows grid once, without changing the placement mode or filling the gaps.

In **Free** mode, hold **S** while dragging and until you release the mouse button to align only the dragged icons to the grid. Other icons stay in place. Releasing **S** before the drop keeps free placement. In Icon view, a grey frame previews the destination.

**Horizontal icon spacing** and **Vertical icon spacing** in **View** adjust spacing between icons, separately for each folder. They apply to every icon size, but not to **List**, **Details**, **Tiles** or **Content**. Enable them under **Settings > Files**, with **Allow custom spacing for each folder**. In **Free** placement, icons that are already placed keep their positions.

Drag the slider to adjust the spacing. **100%** is the usual Windows spacing. The settings also let icons move while dragging the slider and reset spacing for all folders.

<div id="details-columns"></div>

In **Details** view, columns can automatically fill the entire window width. Allow this under **Settings > Files**, then enable or disable it for each folder from its **View** menu.

![Filling the window with Details columns, then widening the Name column.](images/details-columns.gif)

**Live updates** are also available in the settings and can make resizing less smooth. As a precaution, avoid enabling them with more than a few dozen files.

<div id="view-options"></div>

By default, folders are grouped before files, as in File Explorer. **Mix folders and files when sorting** under **Settings > Files** sorts them together, as on [macOS](https://support.apple.com/en-au/guide/mac-help/mchlp1745/27/mac/27) and [Linux](https://www.gnu.org/s/coreutils/manual/html_node/Sorting-the-output.html). This applies to Details, List and automatically arranged Icons views. Virtual folders and archives keep Windows’ ordering.

![Files and folders sharing the same alphabetical order.](images/mixed-sorting.png)

In the same settings, **Show the full name of a selected file** makes the entire name readable in Icons view, even when it is very long. It applies when a single file is selected.

![A long selected filename displayed in full in Icons view.](images/selected-name.png)

<div id="selection-and-activation"></div>

By default, clicking the background of an inactive window clears its selection, as in File Explorer. **Keep the current selection when clicking an inactive window** under **Settings > Windows** activates it without losing the selection.

<a id="accessibility"></a>

## Accessibility

When the toolbar is visible, press **Ctrl+L** to select the address or **Ctrl+F** to focus the search box.

Press **Ctrl+Shift+1** for extra large icons. In Icons view you can also [show the full name of a selected file](#view-options).

A compatible screen reader can announce the selected file’s name and read the folder path in the address bar.

<a id="integration"></a>

## Integration

<a id="windows-integration"></a>

### Windows integration

FileSpacer can be set as the default file manager during installation, or under **Settings > Integration** with **Set as default browser**. When FileSpacer is the default file manager, its folder context menu offers **Open in Windows File Explorer**. If File Explorer remains the default, its folder context menu offers **Open in FileSpacer**.

<div id="customization"></div>

<a id="changing-the-interface"></a>

### Customizing the interface

<div id="customize-the-title-bar-menu"></div>

Customize the **title-bar menu** under **Settings > Interface > Interface elements**. Drag and drop commands to add or reorder them. Drag an entry out of the menu to remove it.

![Adding an action to the title-bar menu and removing another.](images/customize-title-menu.gif)

![The customized title-bar menu with Restore the locked layout added.](images/customized-title-menu.png)

Entries managed by Nilesoft Shell are changed in its configuration because its rules take priority over FileSpacer’s ([see its integration below](#nilesoft-shell)).

<div id="moving-and-resizing"></div>

**Mouse shortcuts can be configured to move or resize a window** directly from its contents, including by dragging over a file. Defaults:

| Action | Shortcut |
| --- | --- |
| Move | Alt + left-button drag |
| Resize | Alt + right-button drag |

![Moving a window with Alt and a left-button drag.](images/move-window.gif)

![Resizing a window with Alt and a right-button drag.](images/resize-window.gif)

If files are selected, the selection is preserved. Escape cancels the action. Customize shortcuts under **Settings > Shortcuts**. The left button requires Alt. Used alone, the right button acts only when dragged from the folder background; a right-click without dragging still opens the menu. The middle button can be used alone.

<a id="automation"></a>

### Automation

You can work with your AI assistant directly in FileSpacer folder windows. You can point out the files you want it to work on, and it can show you the files it has found, created or changed at your request.

**Show your assistant which files to work on**

Select files in FileSpacer, then ask your assistant to compare, summarize or rename them.

- “Compare the two invoices I selected.”
- “Summarize the articles selected in my Research folder.”
- “Rename the selected files using the date each photo was taken.”

**Ask your assistant to show you files**

Your assistant can also show you the results of its work directly in FileSpacer.

- “Find the manual for the coffee machine and select it in FileSpacer.”
- “Select the documents in this folder that discuss the energy transition.”
- “Show me the files you just edited in FileSpacer.”

You can then review the files, adjust the selection and continue working on your own or with your assistant.

**What does the FileSpacer skill do?**

Your assistant uses its own tools to find, analyze and edit files. The skill simply explains how to interact with FileSpacer through standard Windows interfaces.

Download the skill from **Settings > Integration** (or [directly from the website](https://raw.githubusercontent.com/LeBenco/FileSpacer/main/examples/automation/filespacer.zip)) and install it in the compatible assistant of your choice. [Installation and permissions](automation.md#skill-setup).

<div class="fs-warning" role="note">
<strong>Privacy and permissions</strong>
<p>FileSpacer has no built-in AI and sends no data to AI services. Installing the skill gives your assistant no additional permissions on your computer or files.</p>
<p>If you use an external assistant, check what data it sends and to whom. <a href="#privacy">Learn more about privacy</a>.</p>
</div>

**Automation with scripts**

You can also automate FileSpacer without an AI assistant by writing your own scripts, for example in PowerShell. Standard Windows interfaces include UI Automation and the Windows Shell COM interfaces. The [sample script](../../examples/automation/SpacerDemo.ps1) shows how to use both together.

[Technical guide](automation.md)

<a id="powertoys"></a>

### PowerToys

[PowerToys](https://learn.microsoft.com/en-us/windows/powertoys/) is a collection of Microsoft utilities for extending and customizing Windows.

<div id="powertoys-peek"></div>

**Peek** previews files. In FileSpacer, **Preview with Space** under **Settings > Integration** opens it with Space. Peek must be enabled in PowerToys. Minimum version: 0.96, or 0.102 for multiple selection.

<div id="powertoys-grab-and-move"></div>

**Grab And Move** moves and resizes windows from their contents. With the same shortcuts, it takes priority over FileSpacer’s equivalent gestures. To keep them available, exclude `FileSpacer.exe` in Grab And Move or turn off that tool.

<div id="search-and-history"></div>

<a id="everything"></a>

### Everything

[Everything](https://www.voidtools.com/) is a search tool that quickly finds files and folders by name. FileSpacer can launch it from a folder’s search field. Enable this integration under **Settings > Integration**, with automatic detection or a portable version selected manually.

**Search in Everything** runs [the search](https://www.voidtools.com/support/everything/searching/) in the folder and its subfolders, or across all [indexed files](https://www.voidtools.com/support/everything/indexes/) with **Everywhere**. Results open in Everything. Choose Everywhere for virtual folders. A successful launch clears FileSpacer’s search field and local filter.

![A query in FileSpacer with the matching Everything results alongside it.](images/everything-search.png)

<a id="nilesoft-shell"></a>

### Nilesoft Shell

[Nilesoft Shell](https://nilesoft.org/) is a Windows extension for customizing the appearance and commands of context menus. If used, it can also manage FileSpacer’s menus.

FileSpacer builds the title-bar menu, then Nilesoft Shell applies its rules, which take priority. See the [configuration reference](nilesoft-shell.md) for visual settings and access to FileSpacer actions.

If menus open with a delay, Nilesoft Shell’s `showdelay` setting can remove it, globally or only for FileSpacer ([configuration](nilesoft-shell.md#menu-opening-delay)).

[Square corners](nilesoft-shell.md#recommended-menu-appearance) are recommended for the title-bar drop-down, **…** and **View** menus.

**Navigation menu**

| Default corners | Recommended square corners |
| --- | --- |
| <img src="images/nilesoft-navigation-default.png" alt="Navigation menu with default rounded corners." width="320"> | <img src="images/nilesoft-navigation-adapted.png" alt="The same menu with square corners." width="320"> |

**Main menu**

| Default corners | Recommended square corners |
| --- | --- |
| <img src="images/nilesoft-main-menu-default.png" alt="Main menu with default rounded corners." width="320"> | <img src="images/nilesoft-main-menu-adapted.png" alt="The same menu with square corners." width="320"> |

<a id="updates-and-troubleshooting"></a>

## Updates and troubleshooting

<div id="settings-and-updates"></div>

**Settings > About** provides update checks and optional weekly checks, which are off by default. Downloading and installing require confirmation.

<div id="local-data"></div>

On the same page, **Maintenance > Reset all folder state** closes windows and clears their layouts, history and locks. Files and general preferences are preserved.

Preference resets and advanced troubleshooting are covered in the [technical note](README.md#local-data).

<a id="privacy"></a>

## Privacy

FileSpacer has no telemetry, usage tracking or advertising. Crash reports are never sent automatically. Sharing them is optional and may reveal file paths or portions of memory.

**AI and automation**

FileSpacer has no built-in AI and sends no data to AI services.

FileSpacer’s [automation features](#automation) use standard Windows interfaces, including those used by accessibility software. They require no connection to an AI service.

**Installing FileSpacer or its skill grants no additional permissions to AI assistants on your computer.** The skill contains only instructions for the assistant, metadata and a license. It contains no executable code and changes no Windows permissions.

An assistant must already have the tools and permissions it needs to interact with your desktop or access your files.

If you use an assistant or another external tool, check what data it may share with third parties. File names, paths, selections and search terms can be sensitive even when the files remain closed.

**Updates**

Update checks contact GitHub, which receives the IP address and application version, but no file paths or folder state.

**Symbol downloads**

To speed up the handling of large folders (a thousand items or more), FileSpacer downloads symbol files from Microsoft, which receives the IP address and the version of the Windows components concerned, but no file paths or folder state. A notification reports each download, which can be turned off under **Settings > Files**.

**Network drives**

Network-drive credentials are handled directly by Windows. FileSpacer neither reads nor stores them.

**Everything**

An Everything search sends the query and, when limited to a folder, its path to the local Everything application.
