<a id="invoice-example"></a>

# Select two invoices in FileSpacer

[Français](README.fr.md) · [Technical guide](../../docs/en/automation.md)

You can run this local script to select two invoices in FileSpacer without opening them. The script does not compare the invoices or send anything to an AI service. Before sharing the JSON output, review the names, paths and search terms it contains.

<a id="try-it"></a>

## Try it in a test folder

1. Open a local folder in FileSpacer. Use two sample files named `Invoice 01.pdf` and `Invoice 02.pdf` and a third file named `Notes.txt`. Clear any filter.
2. Save [SpacerDemo.ps1](SpacerDemo.ps1) and [SpacerDemo.cs](SpacerDemo.cs) together. Open **Windows PowerShell 5.1 (64-bit)** in their directory. The script loads the C# helper on first use. Review both files before running them. Follow your computer’s rules for loading C# code and [signing the script](../../docs/en/automation.md#example-signing).
3. Replace the path below with the full path of the open folder. Run the blocks in order in the same session.

**Read the folder first.** Check the path and the three items before changing the selection.

```powershell
$demo = Join-Path $PWD 'SpacerDemo.ps1'
$folder = 'C:\Demo\Documents'
$view = (& $demo -Folder $folder -Items | ConvertFrom-Json).windows[0]
$view.folder
$view.items
```

**Select both invoices.** This replaces the current selection. The two paths should appear in `selection` and both invoices should be highlighted in FileSpacer.

```powershell
$target = @{ Folder = $folder; Window = $view.id }
$files = @("$folder\Invoice 01.pdf", "$folder\Invoice 02.pdf")
& $demo @target -Action Select -Paths $files
```

<a id="other-actions"></a>

## Other actions

With the same folder and variables, try one command at a time. Search can bring the window forward and update its search history. Allow the view to refresh before reading it.

```powershell
& $demo @target -Action Search -Query 'Invoice'
& $demo @target -Items
& $demo @target -Action Search -Query ''
& $demo @target -Action Activate
```

The filter leaves just the two invoices. An empty query restores all three entries. Activation requests the foreground. Windows can decline.

To open a closed folder first, supply the path to **your trusted FileSpacer executable** and the folder. Then repeat the read step to obtain the current window ID.

```powershell
$exe = 'C:\Program Files\FileSpacer\FileSpacer.exe'
& $demo -Action Open -Executable $exe -Folder $folder
```

<a id="results"></a>

## Reading the result

- Calling `& $demo` without arguments returns all registered FileSpacer folder views. `-Items` also lists the contents of each view, including off-screen items. Limit the request to one folder when possible.
- Use the exact paths returned, including case. One path also works with `-Paths`. A missing or filtered file is rejected before the selection is replaced. If a folder changes during a command, read the view again.
- `registered` means the window is registered. `submitted` means a search was sent. Check the actual items before acting on them. If the toolbar is hidden, the search field can be unavailable. Show it to try the search.
- Read `warnings` and handle PowerShell exceptions. Use this example interactively with small local folders. It is independent of the installer.

The COM declarations are adapted from [FileSpacer’s test helper](../../tests/regression/common/EssentialUi.cs). [GPL v3](../../LICENSE).
