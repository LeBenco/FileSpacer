# Test-Category: UI
param([string]$ProjectRoot=(Resolve-Path (Join-Path $PSScriptRoot '..\..\..\..')).Path)
. (Join-Path $PSScriptRoot '..\..\common\ShellIntegration.ps1')
$testFailure=$null
try {
    Initialize-Ui 'reopen-navigation'
    Set-UiPreference 'KeepSourceWindowOpen' 0
    $paths=@($script:UiRoot)
    foreach ($name in 'Level-B','Level-C','Level-D') {
        $paths+=Join-Path $paths[-1] $name
    }
    # An older manual closure must never take precedence over a navigation closure.
    $older=Join-Path $paths[-1] 'Older'
    [void][IO.Directory]::CreateDirectory($older)
    Close-UiFolder (Open-UiFolder $older 0)

    $source=Open-UiFolder $paths[0] 1
    for ($i=1; $i -lt $paths.Count; ++$i) {
        $child=$paths[$i]
        Focus-ShellFixture $source ([IO.Path]::GetFileName($child))
        [FileSpacerRegression.Native]::Keys($source,0x0d,$false,$false)
        $target=Track-UiFolder $child
        Wait-Ui { ![FileSpacerRegression.Native]::IsWindow($source) } 'navigation closes the source'
        Wait-Ui { [FileSpacerRegression.Native]::GetForegroundWindow() -eq $target } "Enter activates $child"
        $source=$target
    }

    # Send each shortcut to the window activated by the previous action.
    $open=@{}
    $open[$paths[-1]]=$source
    for ($i=$paths.Count-2; $i -ge 0; --$i) {
        $parent=$paths[$i]
        $child=$paths[$i+1]
        $owner=$open[$child]
        Write-Host "STEP: Ctrl+Shift+T from $child, HWND=$owner, foreground=$([FileSpacerRegression.Native]::GetForegroundWindow())"
        try { [FileSpacerRegression.ShellIntegration]::Shortcut($owner,0x54,$true,$true) }
        catch {
            $active=[FileSpacerRegression.Native]::GetForegroundWindow()
            Write-Host "Input failed: expected HWND=$owner, foreground=$active, class=$([FileSpacerRegression.Native]::Class($active))"
            throw
        }
        Wait-Ui {
            foreach ($path in @($older)+$paths) {
                if ($path -ne $parent -and !$open.ContainsKey($path) -and @(Find-UiFolder $path).Count) {
                    [void](Track-UiFolder $path)
                    throw "Ctrl+Shift+T reopened $path instead of $parent."
                }
            }
            @(Find-UiFolder $parent).Count -eq 1
        } "Ctrl+Shift+T from $child opens $parent"
        $reopened=Track-UiFolder $parent
        $open[$parent]=$reopened
        Wait-Ui {
            [FileSpacerRegression.Native]::GetForegroundWindow() -eq $reopened -and
                ((Use-UiView $reopened {param($view) $view.ParsingNames($true)}) -join ';') -eq $child
        } "active parent $parent with only $child selected"
        foreach ($path in @($older)+$paths) {
            $found=@(Find-UiFolder $path)
            if (!$open.ContainsKey($path)) {
                Assert-Ui ($found.Count -eq 0) "Reopened too early: $path"
                continue
            }
            Assert-Ui ($found.Count -eq 1 -and $found[0] -eq $open[$path] -and
                [FileSpacerRegression.Native]::IsWindowVisible($found[0])) "Missing, replaced or duplicated window: $path"
        }
        Write-Host "PASS: Ctrl+Shift+T reopened $parent with $child selected and $($open.Count) windows visible."
    }
} catch { $testFailure=$_; throw }
finally { Stop-Ui -Failure $testFailure }
