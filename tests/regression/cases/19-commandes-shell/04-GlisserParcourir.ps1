# Test-Category: UI
param([string]$ProjectRoot=(Resolve-Path (Join-Path $PSScriptRoot '..\..\..\..')).Path)
. (Join-Path $PSScriptRoot '..\..\common\ShellIntegration.ps1')
Add-Type -AssemblyName UIAutomationClient
Add-Type -AssemblyName UIAutomationTypes
Add-Type -AssemblyName WindowsBase
$references=@([System.Windows.Automation.AutomationElement].Assembly.Location,[System.Windows.Automation.ControlType].Assembly.Location,[System.Windows.Rect].Assembly.Location)
Add-Type -Path (Join-Path $PSScriptRoot '..\15-deplacement-alt\MouseInput.cs') -ReferencedAssemblies $references
$failure=$null
$controlHeld=$false
function Move-DragPointer($From,$To) {
    for ($step=1;$step -le 8;++$step) {
        $point=New-Object FileSpacerRegression.MousePoint
        $point.X=[int]($From.X+($To.X-$From.X)*$step/8)
        $point.Y=[int]($From.Y+($To.Y-$From.Y)*$step/8)
        [FileSpacerRegression.AltDragInput]::Move($point)
        Start-Sleep -Milliseconds 35
    }
}
function Get-DragPoint([IntPtr]$Window,[string]$Name='') {
    $body=Use-UiView $Window {param($view) $view.Window}
    if ($Name) { return [FileSpacerRegression.AltDragInput]::ItemPoint($body,$Name) }
    return [FileSpacerRegression.AltDragInput]::BackgroundPoint($body)
}
try {
    Initialize-Ui 'spring-folders' -FixtureParent (Join-Path $ProjectRoot 'build')
    Set-UiPreference 'FolderWindow2Width' 430
    Set-UiPreference 'FolderWindow2Height' 310
    $source=Join-Path $script:UiRoot 'Browse-source'
    $via=Join-Path $source 'Browse-via'
    $arrival=Join-Path $via 'Browse-arrival'
    $direct=Join-Path $via 'Browse-direct'
    foreach ($path in @($arrival,$direct)) { [void][IO.Directory]::CreateDirectory($path) }
    $original=Join-Path $source 'Payload'
    [IO.File]::WriteAllText($original,'spring payload')
    [IO.File]::WriteAllText((Join-Path $source 'ReturnPayload'),'spring payload')
    [IO.File]::WriteAllText((Join-Path $via 'Other'),'not a drop target')
    $first=Open-UiFolder $source 3
    # Keep both the parent and child targets exposed for the return gesture.
    $work=[FileSpacerRegression.Native]::WorkArea($first)
    Assert-Ui ([FileSpacerRegression.Native]::SetWindowPos($first,[IntPtr]::Zero,($work.Left+15),($work.Top+20),430,310,0x14)) 'Cannot place the source.'
    foreach ($route in @('return','cancel','copy','move')) {
        if ($route -eq 'move') {
            [void](Show-UiSettings $first)
            $page=Set-UiPage 0
            $delay=[FileSpacerRegression.Native]::GetDlgItem($page,(Get-UiId 'IDC_DRAG_BROWSE_DELAY'))
            Assert-Ui ([FileSpacerRegression.Native]::Text($delay) -eq '1000') 'Unexpected default hover delay.'
            [void][FileSpacerRegression.Native]::Message($delay,0x14e,6,0) # CB_SETCURSEL, 3000 ms
            Set-UiCheck $page 'IDC_KEEP_DROP_DESTINATION_OPEN' $false
            Press-UiSettings 3
            Assert-Ui ((Get-UiPreference 'DragBrowseDelay') -eq 3000) 'Hover delay was not saved.'
            Assert-Ui ((Get-UiPreference 'KeepDropDestinationOpen') -eq 0) 'Destination preference was not saved.'
            Use-UiView $first {param($view) $view.SetViewModeAndIconSize(1,48)}
            Wait-UiViewMode $first 1 48
        }
        $name=if ($route -eq 'return') { 'ReturnPayload' } else { 'Payload' }
        Focus-ShellFixture $first $name
        $from=Get-DragPoint $first $name
        $middle=Get-DragPoint $first 'Browse-via'
        try {
            [FileSpacerRegression.AltDragInput]::Begin($first,$from,$false,$false)
            [FileSpacerRegression.AltDragInput]::VerifyHeld($false)
            if ($route -eq 'copy') {
                $controlHeld=$true
                [FileSpacerRegression.ShellIntegration]::Control($true)
                Wait-Ui { [FileSpacerRegression.ShellIntegration]::ControlDown } 'Ctrl held during traversal'
            }
            Move-DragPointer $from $middle
            Assert-Ui (@(Find-UiFolder $via).Count -eq 0) 'Crossing a folder opened it immediately.'
            if ($route -eq 'move') {
                Start-Sleep -Milliseconds 1500
                Assert-Ui (@(Find-UiFolder $via).Count -eq 0) 'The previous hover delay is still in effect.'
            }
            $intermediate=Track-UiFolder $via
            Assert-Ui ([FileSpacerRegression.Native]::SetWindowPos($intermediate,[IntPtr]::Zero,($work.Left+465),($work.Top+20),430,310,0x14)) 'Cannot place the parent.'
            Assert-Ui (![FileSpacerRegression.AltDragInput]::Idle($first)) 'Opening a folder interrupted the drag.'
            if ($route -eq 'cancel') {
                [FileSpacerRegression.AltDragInput]::EscapeHeld()
                Wait-Ui { [FileSpacerRegression.AltDragInput]::Idle($first) } 'Escape ends the native drag'
            } else {
                if ($route -in @('copy','return')) {
                    $next=Get-DragPoint $intermediate 'Browse-arrival'
                    Move-DragPointer $middle $next
                    $last=Track-UiFolder $arrival
                    Assert-Ui ([FileSpacerRegression.Native]::SetWindowPos($last,[IntPtr]::Zero,($work.Left+15),($work.Top+360),430,310,0x14)) 'Cannot place the child.'
                    Assert-Ui ((Find-UiFolder $via)[0] -eq $intermediate) 'Opening a child closed its temporary parent.'
                    $childPoint=Get-DragPoint $last
                    Move-DragPointer $next $childPoint
                    $destination=$arrival
                    if ($route -eq 'return') {
                        # The Shell treats a plain file as part of the folder background.
                        Move-DragPointer $childPoint (Get-DragPoint $intermediate 'Other')
                        $destination=$via
                    }
                } else {
                    Move-DragPointer $middle (Get-DragPoint $intermediate 'Browse-direct')
                    $destination=$direct
                }
                Start-Sleep -Milliseconds 200
                [FileSpacerRegression.AltDragInput]::ReleasePrimary()
                $target=Join-Path $destination $name
                Wait-Ui { try { [IO.File]::ReadAllText($target) -ceq 'spring payload' } catch [IO.IOException] { $false } } "exact bytes after $route"
            }
            if ($route -in @('move','return')) {
                Wait-Ui { !(Test-Path -LiteralPath (Join-Path $source $name)) } 'move removes the source'
            } else {
                Assert-Ui ([IO.File]::ReadAllText($original) -ceq 'spring payload') 'The original file changed.'
            }
            Assert-Ui ((Find-UiFolder $source)[0] -eq $first) 'The original window was lost.'
            if ($route -eq 'return') {
                Wait-Ui { @(Find-UiFolder $arrival).Count -eq 0 } 'temporary child closes after backtracking'
                Assert-Ui (@(Find-UiFolder $via) -contains $intermediate) 'Returning to the parent closed the actual destination.'
                Close-UiFolder $intermediate
            } else {
                Wait-Ui { @(Find-UiFolder $via).Count -eq 0 } "temporary parent closes after $route"
            }
            if ($route -eq 'cancel') {
                Assert-SearchNames $first @('Browse-via','Payload')
                Assert-Ui (!(Test-Path -LiteralPath (Join-Path $via 'Payload'))) 'Escape transferred a file.'
            } elseif ($route -ne 'return') {
                Assert-Ui ((Find-UiFolder $arrival)[0] -eq $last) 'The destination or a previously open window was closed.'
                Assert-Ui (@(Find-UiFolder $direct).Count -eq 0) 'A direct drop opened the closed target.'
            }
            Write-Host "PASS: spring-loaded folders, $route"
        } finally {
            [FileSpacerRegression.AltDragInput]::End()
            if ($controlHeld) { [FileSpacerRegression.ShellIntegration]::Control($false);$controlHeld=$false }
        }
    }
} catch { $failure=$_; throw }
finally { Stop-Ui -Failure $failure }
