# Test-Category: UI
param([string]$ProjectRoot)
. (Join-Path $PSScriptRoot 'DragBrowse.ps1')
Add-Type -AssemblyName PresentationFramework

function Get-OpeningOutline {
    [FileSpacerRegression.Native]::Top('FileSpacer Folder Opening Animation',[NullString]::Value,$owner)
}
function Set-DragLayout($Window) {
    Use-UiView $Window {param($view) $view.SetViewModeAndIconSize($mode,$size)}
    Wait-UiViewMode $Window $mode $size
}
function Enter-DragFolder($From,$Icon,$Path,$Existing,$Left,$Top,$Width,$Height) {
    $before=@(Find-UiFolder $Path)
    if ($Existing -ne [IntPtr]::Zero) {
        Assert-Ui ($before.Count -eq 1 -and $before[0] -eq $Existing) "Missing existing window for $Path"
        Assert-Ui ([FileSpacerRegression.Native]::Top('FileSpacer Item Window',[NullString]::Value,$owner)[0] -ne $Existing) "Already on top: $Path"
    } else {
        Assert-Ui (!$before.Count) "Already open: $Path"
    }
    Move-DragPointer $From $Icon
    if ($Existing -ne [IntPtr]::Zero) {
        # The existing window must actually be raised by hovering before we leave it.
        Wait-Ui { [FileSpacerRegression.Native]::Top('FileSpacer Item Window',[NullString]::Value,$owner)[0] -eq $Existing } "raise $Path" 0 5
        return $Existing
    }
    if ($animate) {
        Wait-Ui {
            $outline=@(Get-OpeningOutline)
            $outline.Count -eq 1 -and [FileSpacerRegression.Native]::IsWindowVisible($outline[0])
        } "visible opening outline for $Path" 0 5
        Wait-Ui { !(Get-OpeningOutline) } "reveal $Path"
    }
    $window=Track-UiFolder $Path
    Assert-Ui ([FileSpacerRegression.Native]::SetWindowPos($window,[IntPtr]::Zero,$Left,$Top,$Width,$Height,0x14)) "Cannot place $Path"
    Set-DragLayout $window
    return $window
}
function Assert-DragWindow($Path,$Window,[bool]$Keep) {
    if (!$Keep) {
        Wait-Ui { !(Find-UiFolder $Path) } "close temporary $Path"
        return
    }
    $windows=@(Find-UiFolder $Path)
    Assert-Ui ($windows.Count -eq 1 -and $windows[0] -eq $Window -and [FileSpacerRegression.Native]::IsWindowVisible($Window)) "Lost or replaced $Path"
}
$failure=$null
try {
    Initialize-Ui 'browse-views' -FixtureParent (Join-Path $ProjectRoot 'build')
    $animate=[System.Windows.SystemParameters]::ClientAreaAnimation
    Set-UiPreference 'OpeningAnimationEnabled' 1
    Set-UiPreference 'OpeningAnimationDuration' 400
    Set-UiPreference 'DragBrowseDelay' 250
    $source=Join-Path $script:UiRoot 'View-source'
    $via=Join-Path $source 'View-parent'
    $child=Join-Path $via 'View-child'
    [void][IO.Directory]::CreateDirectory($child)
    $original=Join-Path $source 'Payload'
    [IO.File]::WriteAllText($original,'view payload')
    $first=Open-UiFolder $source 2
    $work=[FileSpacerRegression.Native]::WorkArea($first)
    $owner=[uint32]0
    [void][FileSpacerRegression.Native]::GetWindowThreadProcessId($first,[ref]$owner)
    foreach ($preset in @(
        @('ExtraLarge',1,256),@('Large',1,96),@('Medium',1,48),@('Small',2,16),
        @('List',3,-1),@('Details',4,-1),@('Tiles',6,-1),@('Content',8,-1)
    )) {
        $layout,$mode,$size=$preset
        Write-Host "STEP: drag-and-browse in $layout, area=$($work.Width)x$($work.Height)"
        # Show the full Details row to keep its icon on screen during a drag.
        $width=if ($mode -eq 4) { 680 } else { 430 }
        $viaWidth=if ($mode -eq 4) { 680 } else { 340 }
        Assert-Ui ([FileSpacerRegression.Native]::SetWindowPos($first,[IntPtr]::Zero,($work.Left+15),$work.Top,$width,($work.Height-20),0)) 'Cannot place the view source.'
        Set-DragLayout $first
        # Reuse the actual destination from the preceding drop as the pre-opened
        # window. Test both ends of a backtrack and both destination preferences.
        $parentWindow=$childWindow=[IntPtr]::Zero
        foreach ($route in @('keep-child','return-existing-child','existing-parent','return-close')) {
            $keep=$route -in @('keep-child','return-existing-child')
            $backtrack=$route -in @('return-existing-child','return-close')
            Set-UiPreference 'KeepDropDestinationOpen' ([int]$keep)
            Write-Host "STEP: $layout $route"
            Assert-Ui ([FileSpacerRegression.Native]::SetWindowPos($first,[IntPtr]::Zero,0,0,0,0,0x13)) 'Cannot raise source before drag.'
            Focus-ShellFixture $first 'Payload'
            $from=Get-DragPoint $first 'Payload'
            $icon=Get-DragPoint $first 'View-parent'
            try {
                [FileSpacerRegression.AltDragInput]::Begin($first,$from,$false,$false)
                [FileSpacerRegression.AltDragInput]::VerifyHeld($false)
                $parentWindow=Enter-DragFolder $from $icon $via $parentWindow ($work.Right-$viaWidth-10) $work.Top $viaWidth 500
                $next=Get-DragPoint $parentWindow 'View-child'
                $childWindow=Enter-DragFolder $icon $next $child $childWindow ($work.Left+15) ($work.Top+360) 430 310
                Assert-DragWindow $via $parentWindow $true
                Assert-Ui (![FileSpacerRegression.AltDragInput]::Idle($first)) "$layout opening interrupted the drag."
                $point=Get-DragPoint $childWindow
                Move-DragPointer $next $point
                $destination=$child
                if ($backtrack) {
                    Move-DragPointer $point (Get-DragPoint $parentWindow)
                    $destination=$via
                }
                [FileSpacerRegression.AltDragInput]::ReleasePrimary()
                $target=Join-Path $destination 'Payload'
                Wait-Ui { [IO.File]::Exists($target) -and ![IO.File]::Exists($original) } "move to $destination"
                Assert-Ui ([IO.File]::ReadAllText($target) -ceq 'view payload') "$layout changed the payload."
            } catch {
                [FileSpacerRegression.AltDragInput]::EscapeHeld()
                throw
            } finally { [FileSpacerRegression.AltDragInput]::End() }
            Assert-DragWindow $via $parentWindow ($route -in @('return-existing-child','existing-parent'))
            Assert-DragWindow $child $childWindow ($route -in @('keep-child','return-existing-child'))
            Assert-DragWindow $source $first $true
            # Let both views consume the native move before resetting the fixture.
            Assert-SearchNames $first @('View-parent')
            if ($route -eq 'keep-child') { Assert-SearchNames $childWindow @('Payload') }
            if ($route -eq 'return-existing-child') { Assert-SearchNames $parentWindow @('Payload','View-child') }
            # Use a Shell move for setup too, so both views receive the change.
            $folder=$script:UiShell.NameSpace($source)
            try { $folder.MoveHere($target,4) } finally { [void][Runtime.InteropServices.Marshal]::ReleaseComObject($folder) }
            Wait-Ui { [IO.File]::Exists($original) -and ![IO.File]::Exists($target) } 'restore the fixture'
            Assert-SearchNames $first @('Payload','View-parent')
            switch ($route) {
                'keep-child' {
                    Assert-SearchNames $childWindow @()
                    $parentWindow=[IntPtr]::Zero
                }
                'return-existing-child' {
                    Assert-SearchNames $parentWindow @('View-child')
                    Close-UiFolder $childWindow
                    $childWindow=[IntPtr]::Zero
                }
                'existing-parent' {
                    Close-UiFolder $parentWindow
                    $parentWindow=$childWindow=[IntPtr]::Zero
                }
            }
            Write-Host "PASS: $layout $route, mode=$mode size=$size animation=$animate"
        }
    }
} catch {
    $failure=$_
    try { Save-ShellScreenshot $first 'source.png' -WithoutActivation } catch { Write-Warning $_ }
    throw $failure
} finally { Stop-Ui -Failure $failure }
