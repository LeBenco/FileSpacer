# SPDX-License-Identifier: GPL-3.0-only
[CmdletBinding()]
param(
    [ValidateSet('Context','Open','Select','Search','Activate')][string]$Action='Context',
    [string]$Folder, [long]$Window, [string[]]$Paths, [AllowEmptyString()][string]$Query,
    [switch]$Items, [string]$Executable, [switch]$TestMode
)
$ErrorActionPreference='Stop'
Set-StrictMode -Version 2
if (![Environment]::Is64BitProcess -or $PSVersionTable.PSEdition -ne 'Desktop') { throw 'Use Windows PowerShell 5.1 x64.' }
if (!('SpacerDemo.View' -as [type])) {
    Add-Type -AssemblyName UIAutomationClient,UIAutomationTypes,WindowsBase
    Add-Type -Path (Join-Path $PSScriptRoot 'SpacerDemo.cs') -ReferencedAssemblies UIAutomationClient,UIAutomationTypes,WindowsBase
}
if ($Action -ne 'Context' -and !$Folder) { throw 'Supply -Folder with the full folder path.' }
if ($Action -eq 'Search' -and !$PSBoundParameters.ContainsKey('Query')) { throw 'Supply -Query.' }
if ($Action -eq 'Select' -and !$Paths) { throw 'Supply -Paths.' }
if ($Action -eq 'Open') {
    if (!$Executable -or $Window) { throw 'Open requires -Executable and no -Window.' }
    $exe=Get-Item -LiteralPath $Executable
    $dir=Get-Item -LiteralPath $Folder
    if ($exe.Name -ine 'FileSpacer.exe' -or $exe.PSIsContainer -or !$dir.PSIsContainer -or $dir.PSProvider.Name -ne 'FileSystem') {
        throw 'Expected FileSpacer.exe and a filesystem folder.'
    }
    $Executable=$exe.FullName
    $Folder=$dir.FullName
    $start=New-Object Diagnostics.ProcessStartInfo
    $start.FileName=$Executable
    $start.UseShellExecute=$false
    $start.CreateNoWindow=$true
    $start.Arguments=$(if ($TestMode) {'/test '} else {''})+'"'+$Folder.TrimEnd('\')+'\."'
    $proc=[Diagnostics.Process]::Start($start)
    $proc.Dispose()
}
$desktop=New-Object -ComObject Shell.Application
$registered=$desktop.Windows()
$views=New-Object Collections.ArrayList
$warnings=New-Object 'Collections.Generic.List[string]'
try {
    $deadline=[DateTime]::UtcNow.AddSeconds(12)
    do {
        $warnings.Clear()
        $foreground=[SpacerDemo.View]::GetForegroundWindow().ToInt64()
        for ($i=0; $i -lt $registered.Count; $i++) {
            $entry=$null
            try {
                $entry=$registered.Item($i)
                if ($null -eq $entry) { continue }
                $view=[SpacerDemo.View]::Bind($entry)
                if ($null -eq $view) { continue }
                if (($Window -and $Window -ne $view.Id) -or ($Folder -and $Folder -cne $view.Folder) -or
                    ($Executable -and $Executable -ine $view.Executable) -or ($views.Count -and $views.Id -contains $view.Id)) {
                    $view.Dispose()
                } else { [void]$views.Add($view) }
            } catch { $warnings.Add($_.Exception.GetBaseException().Message) }
            finally { if ($null -ne $entry) { [void][Runtime.InteropServices.Marshal]::ReleaseComObject($entry) } }
        }
        if ($Action -ne 'Open' -or $views.Count -or [DateTime]::UtcNow -ge $deadline) { break }
        Start-Sleep -Milliseconds 100
    } while ($true)
    if (($Action -ne 'Context' -or $Window -or $Folder) -and $views.Count -ne 1) {
        throw ('Expected one registered folder. Found '+$views.Count+' '+($warnings -join ' '))
    }
    $status='observed'
    $rows=@(foreach ($view in $views) {
        $view.Verify()
        switch ($Action) {
            'Select' { $view.Select($Paths); $status='selected' }
            'Activate' {
                if (!$view.Activate()) { throw 'Foreground not granted or not observed.' }
                $status='activated'
            }
            'Search' { $value=$view.Search($Query); $status='submitted' }
            'Open' { $status='registered' }
        }
        if ($Action -ne 'Search') {
            try { $value=$view.ReadSearch() }
            catch { $value=$null; $warnings.Add(('Window '+$view.Id+' '+$_.Exception.GetBaseException().Message)) }
        }
        $row=[ordered]@{
            id=$view.Id; pid=$view.Pid; folder=$view.Folder
            active=($view.Id -eq [SpacerDemo.View]::GetForegroundWindow().ToInt64())
            selection=$view.Paths($true); count=$view.Count(); viewMode=$view.Mode(); searchText=$value
        }
        if ($Items) { $row['items']=$view.Paths($false) }
        $view.Verify()
        [pscustomobject]$row
    })
    [ordered]@{status=$status; foregroundAtStart=$foreground; windows=$rows; warnings=$warnings.ToArray()} | ConvertTo-Json -Depth 5
} finally {
    foreach ($view in $views) { $view.Dispose() }
    [void][Runtime.InteropServices.Marshal]::ReleaseComObject($registered)
    [void][Runtime.InteropServices.Marshal]::ReleaseComObject($desktop)
}
