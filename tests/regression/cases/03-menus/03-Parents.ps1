# Test-Category: UI
param([string]$ProjectRoot=(Resolve-Path (Join-Path $PSScriptRoot '..\..\..\..')).Path)
. (Join-Path $PSScriptRoot '..\..\common\EssentialUi.ps1')
Add-Type -AssemblyName UIAutomationClient,UIAutomationTypes,WindowsBase
$references=@([FileSpacerRegression.Native].Assembly.Location,[System.Windows.Automation.AutomationElement].Assembly.Location,[System.Windows.Automation.ControlType].Assembly.Location,[System.Windows.Rect].Assembly.Location)
Add-Type -Path (Join-Path $PSScriptRoot '..\15-deplacement-alt\MouseInput.cs') -ReferencedAssemblies $references
Add-Type -Path (Join-Path $PSScriptRoot '..\28-apercu-affichage\ViewMenuUi.cs') -ReferencedAssemblies ([FileSpacerRegression.Native].Assembly.Location)
$failure=$null;$window=[IntPtr]::Zero
function Open-Parents {
    Activate-Ui $window
    $command=Get-UiId 'IDM_PREV_WINDOW'
    $toolbars=@([FileSpacerRegression.Native]::Children($window,'ToolbarWindow32')|Where-Object{[FileSpacerRegression.Native]::Message($_,0x419,$command,0)-ge0})
    Assert-Ui ($toolbars.Count-eq1) 'Parent toolbar is ambiguous.'
    $rect=[FileSpacerRegression.Native]::ToolbarButton($toolbars[0],$command)
    $point=New-Object FileSpacerRegression.MousePoint
    $point.X=($rect.Left+$rect.Right)/2;$point.Y=($rect.Top+$rect.Bottom)/2
    try{[FileSpacerRegression.AltDragInput]::BeginRight($window,$point,$false,$false)}
    finally{[FileSpacerRegression.AltDragInput]::End()}
    Wait-Ui {$null-ne[FileSpacerViewMenuTests.MenuUi]::Active($window,$false,1)} 'real parent menu with immediate ancestor command'
    return [FileSpacerViewMenuTests.MenuUi]::Active($window,$false,1)
}
try {
    Initialize-Ui 'parent-menu' -FixtureParent $RunDirectory
    Set-UiPreference 'KeepSourceWindowOpen' 1
    $parent=Join-Path $script:UiRoot 'parent'
    $child=Join-Path $parent 'child'
    [void][IO.Directory]::CreateDirectory($child)
    [IO.File]::WriteAllText((Join-Path $child 'keep.txt'),'keep')
    $window=Open-UiFolder $child 1
    Use-UiView $window {param($view)$view.Select('keep.txt')}
    $popup=Open-Parents
    Assert-Ui ($popup.Entries[0].Command-eq1-and$popup.Entries[0].Label-eq'parent') 'Parent label/command identity changed.'
    [FileSpacerViewMenuTests.MenuUi]::Escape($window)
    Wait-Ui {$null-eq[FileSpacerViewMenuTests.MenuUi]::Active($window,$false,1)} 'parent menu cancelled'
    Assert-UiSelected $window 'keep.txt'
    $popup=Open-Parents
    [FileSpacerViewMenuTests.MenuUi]::Choose($popup,0,$window)
    $target=Track-UiFolder $parent
    Assert-Ui ([FileSpacerRegression.Native]::IsWindow($window)) 'Parent menu changed source-window policy.'
    Assert-UiSelected $window 'keep.txt'
    Close-UiFolder $target
    Close-UiFolder $window
    Write-Host 'PASS actual parent popup, cancellation, exact ancestor and source selection/policy.'
} catch {$failure=$_;throw}
finally {
    [FileSpacerRegression.AltDragInput]::End()
    if($window-ne[IntPtr]::Zero-and[FileSpacerRegression.Native]::IsWindow($window)-and[FileSpacerRegression.AltDragInput]::MenuActive($window)){
        [FileSpacerViewMenuTests.MenuUi]::Escape($window)
    }
    Stop-Ui $failure
}
