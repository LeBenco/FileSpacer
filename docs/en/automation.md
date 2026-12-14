<a id="automation-and-accessibility"></a>

# Automation and accessibility

[Français](../fr/automation.md) · [User guide](user-guide.md#automation) · [Try the PowerShell example](../../examples/automation/README.md) · [Download the FileSpacer skill (ZIP)](https://raw.githubusercontent.com/LeBenco/FileSpacer/main/examples/automation/filespacer.zip)

The technical sections of this guide explain how to write or adapt a script to control FileSpacer.

**Using a compatible AI agent?** The FileSpacer skill tells it how to use Windows accessibility features. You have no code to write or sign. Go straight to [installation and permissions](#skill-setup).

**Privacy first.** FileSpacer has no built-in AI and sends no data to AI services. You can use standard Windows interfaces to query FileSpacer from a local script. When you run the example, you can retrieve paths, selections and search terms without opening documents or contacting an AI service. If you choose to use an external assistant, check its permissions and what data it shares with third parties.

<a id="choose-an-interface"></a>

## Choose a Windows interface

| Task | Starting point | Confirm success |
| --- | --- | --- |
| Find folder windows | `Shell.Application.Windows()` and `IShellBrowser` | Match the window, process and folder |
| Read or change a selection by name | UI Automation (UIA) | Read back all selected items |
| Identify files by full path | `IFolderView` | Compare complete item identities |
| Find a control and read its state | UI Automation (UIA) | Check scope, control type and supported patterns |
| Filter a folder by name | UIA value and invoke patterns | Read the resulting Shell items |
| Open a folder | Run FileSpacer.exe with a folder path | Wait for registration and then the expected contents |
| Activate or restore a window | `ShowWindowAsync` and `SetForegroundWindow` | Read the foreground HWND and minimized state |

The [example](../../examples/automation/README.md) runs outside FileSpacer in Windows PowerShell 5.1 x64. Its parameters belong to the script. FileSpacer supplies no built-in MCP server or dedicated JSON endpoint. For example, you can use the script to select two invoices. To compare them, you can then pass the two paths to a local tool of your choice.

<a id="find-the-view"></a>

## Find the right view

1. Enumerate the Shell windows registered in the current interactive session. For each entry, query `IServiceProvider` for `SID_STopLevelBrowser`, then use `IShellBrowser::GetWindow`. FileSpacer [registers its folder windows](../../src/ItemWindow.cpp) with the Shell.
2. Check the window class (`FileSpacer Item Window`), process and, when needed, the expected executable path. The example also accepts a folder and an optional window handle. Two folders called *Documents* can be open at once.
3. Ask the same provider for `SID_SFolderView` and `IFolderView`. Call `GetFolder` for `IPersistFolder2` and read `GetCurFolder`. [FolderWindow](../../src/FolderWindow.cpp) exposes these services. Some browser dispatch methods, including `get_LocationURL`, are unimplemented.
4. Compare the handle with `GetForegroundWindow()`. If the terminal or assistant owns the foreground, no FileSpacer window may be active. A foreground snapshot cannot identify the folder used before switching to another app.

Handles and process IDs can be reused. Recheck the target before each action and reacquire a view after navigation or a renderer change. Do not select a window by its title, position or enumeration order.

<a id="selection"></a>

## Read and change the selection

In the file list, check that both names are unique and multiple selection is available. Use `SelectionItemPattern` to call `Select` on the first item and `AddToSelection` on the second. Read back the full selection with `GetSelection`. Row IDs can change. If extensions are hidden or the list is incomplete, verify paths through the Shell before changing the selection.

Use [IFolderView](https://learn.microsoft.com/en-us/windows/win32/api/shobjidl_core/nn-shobjidl_core-ifolderview) with `SVGIO_SELECTION` or `SVGIO_ALLVIEW`. Combine each relative item ID list (PIDL) with the folder PIDL using `ILCombine`. Request `SIGDN_DESKTOPABSOLUTEPARSING` from `SHGetNameFromIDList`. This yields absolute paths for ordinary files. Virtual items may have Shell parsing names instead. Never build an identity from a displayed label or a list row number.

The example resolves every requested path in the current view before changing selection. It rechecks each index and calls [SelectItem](https://learn.microsoft.com/en-us/windows/win32/api/shobjidl_core/nf-shobjidl_core-ifolderview-selectitem) with `SVSI_SELECT | SVSI_NOTAKEFOCUS`, adding `SVSI_DESELECTOTHERS | SVSI_ENSUREVISIBLE` for the first item. It then reads the selection back. A missing or filtered item fails the initial lookup. A concurrent change can leave a partial selection. Selection, keyboard focus and the foreground window are distinct.

<a id="json"></a>

## Understand the JSON

| Field | Meaning |
| --- | --- |
| `status` | Observation or command outcome. `registered` and `submitted` are intermediate states |
| `foregroundAtStart`, `windows[].active` | Foreground at the start of enumeration and when each row was read |
| `id`, `pid`, `folder` | Window handle, process ID and folder parsing name |
| `selection`, `count`, `items` | Selected paths, number of entries in the current view, optional paths with `-Items` |
| `viewMode`, `searchText` | Shell view mode and text in the search field. An inaccessible field returns `null` |
| `warnings` | Nonfatal discovery or read failures. Treat the snapshot as potentially incomplete |

The result spans several calls. The client can observe changes between them. A failed command raises a PowerShell exception. Check the view before retrying. Listing a large folder and selecting by path may involve many cross-process calls.

<a id="control-identifiers"></a>

## Control identifiers and accessible names

Start with the target window. Scope each lookup to its control or popup. The table lists FileSpacer’s numeric **Win32 child IDs**. UIA can expose them as decimal strings in `AutomationId`. Inspect the actual provider and [available control patterns](https://learn.microsoft.com/en-us/dotnet/framework/ui-automation/ui-automation-control-patterns-overview) before using a control. Accessible names are localized. Keep them separate from a field’s editable value.

**Version boundary.** The 1.7.4 source defines 1601. IDs 1602–1614 below describe the separate accessibility preview tested at `be712785`. They are absent from 1.7.4. Detect capabilities at runtime. These are implementation identifiers, with no cross-version stability guarantee.

| ID | Constant | Control or purpose |
| ---: | --- | --- |
| 1601 | `IDC_SEARCH_SUBMIT` | Submit a local search · `InvokePattern` |
| 1602 | `IDC_SEARCH_BOX` | Search container |
| 1603 | `IDC_SEARCH_EDIT` | Query · `ValuePattern` |
| 1604 | `IDC_SEARCH_LIST` | Suggestions in the open popup |
| 1605 | `IDC_SEARCH_SPLITTER` | Search field resize handle |
| 1606 | `IDC_PATH_BAR` | Path bar container |
| 1607 | `IDC_PATH_EDIT` | Address in edit mode |
| 1608 | `IDC_PATH_TOOLBAR` | Breadcrumb buttons |
| 1609 | `IDC_COMMAND_TOOLBAR` | Folder commands and search |
| 1610 | `IDC_QUICK_ACCESS_TOOLBAR` | Quick access |
| 1611 | `IDC_PARENT_TOOLBAR` | Parent folder |
| 1612 | `IDC_TITLE_TOOLBAR` | Title menu |
| 1613 | `IDC_LOCK_TOOLBAR` | Layout lock indicator or action |
| 1614 | `IDC_SPACING_TRACK` | Icon spacing slider in the open popup |

Some controls exist only while editing or while a popup is open. The two spacing sliders share 1614. Check the accessible name of the axis within the popup. The title menu button was exposed as `Item 1019` under toolbar 1612. Other toolbar children can have provider-specific IDs. A lock badge may describe a state or an action. Its absence cannot establish whether the layout is locked. The script does not infer a lock flag.

Do not assign persistent meaning to Shell row IDs. Use the Shell identities above. The preview improves control names and identification. Screen-reader speech and full keyboard accessibility require separate testing.

<a id="local-search"></a>

## Submit a local search

The [C# helper](../../examples/automation/SpacerDemo.cs) loads the .NET client-side providers on an MTA thread. It looks for 1603 and 1601. On 1.7.4 it checks that the parent of 1601 is `FileSpacer Search Box` and contains one edit control. It sets the query using `ValuePattern`, reads it back and invokes the button using `InvokePattern`. An empty query clears the local filter.

Typing, submitting and finishing a refresh are separate events. The search can update local history and bring a window forward. Compare the actual items, especially when two queries return the same count. See [search and Everything](search-integration.md) for the distinction between local filtering and an external search.

With the toolbar hidden, UIA did not expose the field in the tested configuration. A separate Win32 probe set the edit text with `WM_SETTEXT`, checked it and sent `BM_CLICK` to the submit button. It verified the resulting items and preserved the foreground in those trials. This relies on the child hierarchy. The example reports the missing field and leaves this fallback out.

<a id="activation"></a>

## Activation and assistants

[Windows may refuse foreground activation](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-setforegroundwindow). The example requests restoration only for a minimized window, requests activation once and checks the outcome. It neither simulates input nor reads pixels.

The [FileSpacer skill](https://raw.githubusercontent.com/LeBenco/FileSpacer/main/examples/automation/filespacer.zip) contains only instructions, metadata and the license. You can also download it from **Settings > Integration**. The link opens your browser. FileSpacer installs neither the skill nor an AI agent.

<a id="skill-setup"></a>

### Installation and permissions

1. **Install the skill.** Inspect the ZIP, then import it into a compatible client or extract the `filespacer` folder into your agent’s skills directory. When replacing an older version, remove old copies of the example from the skill folder. The skill requires neither PowerShell nor changes to `AllSigned`.
2. **Configure access.** The agent needs a tool that can read and operate Windows controls in the same session as FileSpacer. Installing the skill grants no desktop access. Verifying full paths may also require Windows Shell access.
3. **Limit shared data.** Decide which folders and actions to allow. Check what the agent sends and to whom. Names, paths and searches can be sensitive even when files stay closed.

For a first check, open a single folder named `Receipts`, select two test files and ask “In FileSpacer, list only the names of the files selected in Receipts without opening them.”

In a Windows 10 VM, a test harness used UI Automation alone to filter files, select two invoices and read back the selection in five view modes. The Shell independently verified the result. These tests do not validate the tools provided by individual AI clients.

[Skill instructions](../../examples/automation/filespacer/SKILL.md) · [Packaging script](../../examples/automation/package_skill.py). From the repository root, run `python examples/automation/package_skill.py --check` to verify the archive. Omit `--check` to rebuild `examples/automation/filespacer.zip`.

<a id="example-signing"></a>

### Signing the optional PowerShell example

The [PowerShell example](../../examples/automation/README.md) stays in the repository. These instructions apply only if you choose to run it yourself.

The example `SpacerDemo.ps1` is unsigned. Under `AllSigned`, have it reviewed and [signed](https://learn.microsoft.com/en-us/powershell/module/microsoft.powershell.core/about/about_signing?view=powershell-5.1) with a trusted code signing certificate. You or your administrator manage publisher trust. Unattended execution requires prior approval of the publisher. Review `SpacerDemo.cs` before loading it, as the script signature does not cover this file.

From the example directory, run `Get-AuthenticodeSignature -LiteralPath .\SpacerDemo.ps1`. Check for `Valid` status and verify the signer’s identity. After updates, check both files and have the script signed again if changed or replaced by an unsigned copy.

<a id="compatibility"></a>

## Compatibility and scope

The example targets small local folders in an interactive Windows session. It was exercised on Windows 10 x64 with 1.7.4 and the accessibility preview, using a standard account with isolated test data. UIA behavior depends on visible controls and installed providers. Test other Windows versions, virtual folders, elevation boundaries and large selections separately. See [native Shell view architecture](native-shell-view.md) for view lifetime and identity rules.
