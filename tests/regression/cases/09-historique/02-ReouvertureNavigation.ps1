# Test-Category: UI
param([string]$ProjectRoot=(Resolve-Path (Join-Path $PSScriptRoot '..\..\..\..')).Path)
. (Join-Path $PSScriptRoot '..\..\common\ShellIntegration.ps1')
$testFailure=$null
try {
    Initialize-Ui 'reopen-navigation'
    $parent=$script:UiRoot
    $child=Join-Path $parent 'Child'
    [void](New-Item -ItemType Directory -Path $child)
    Set-UiPreference 'KeepSourceWindowOpen' 0
    $older=Join-Path $child 'Older'
    [void](New-Item -ItemType Directory -Path $older)
    Close-UiFolder (Open-UiFolder $older 0)

    $source=Open-UiFolder $parent
    Focus-ShellFixture $source ([IO.Path]::GetFileName($child))
    [FileSpacerRegression.Native]::Keys($source,0x0d,$false,$false)
    $target=Track-UiFolder $child
    Wait-Ui { ![FileSpacerRegression.Native]::IsWindow($source) } 'navigation closes the source'

    Wait-Ui { [FileSpacerRegression.Native]::GetForegroundWindow() -eq $target } 'child activated by Enter'
    [FileSpacerRegression.ShellIntegration]::Shortcut($target,0x54,$true,$true)
    Wait-Ui { @(Find-UiFolder $parent).Count -or @(Find-UiFolder $older).Count } 'Ctrl+Shift+T opens a folder'
    if (@(Find-UiFolder $older).Count) {
        [void](Track-UiFolder $older)
        throw "Ctrl+Shift+T reopened $older instead of $parent."
    }
    $reopened=Track-UiFolder $parent
    Wait-Ui { (Use-UiView $reopened {param($view) $view.ParsingNames($true)}) -contains $child } 'original child selected in the reopened parent'
    Assert-Ui ([FileSpacerRegression.Native]::IsWindowVisible($target)) 'Reopening closed the child.'
    Write-Host "PASS: Ctrl+Shift+T reopened $parent with $child selected and still open."
} catch { $testFailure=$_; throw }
finally { Stop-Ui -Failure $testFailure }
