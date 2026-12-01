# Test-Category: UI
param([string]$ProjectRoot=(Resolve-Path (Join-Path $PSScriptRoot '..\..\..\..')).Path)
. (Join-Path $PSScriptRoot '..\..\common\EssentialUi.ps1')
Add-Type -AssemblyName UIAutomationClient,UIAutomationTypes,WindowsBase
$references=@([FileSpacerRegression.Native].Assembly.Location,[System.Windows.Automation.AutomationElement].Assembly.Location,[System.Windows.Automation.ControlType].Assembly.Location,[System.Windows.Rect].Assembly.Location)
Add-Type -Path (Join-Path $PSScriptRoot '..\15-deplacement-alt\MouseInput.cs') -ReferencedAssemblies $references
Add-Type -Path (Join-Path $PSScriptRoot '..\28-apercu-affichage\ViewMenuUi.cs') -ReferencedAssemblies ([FileSpacerRegression.Native].Assembly.Location)
$failure=$null;$window=[IntPtr]::Zero
function Open-Quick {
    Activate-Ui $window
    $command=Get-UiId 'IDM_QUICK_ACCESS'
    $bars=@([FileSpacerRegression.Native]::Children($window,'ToolbarWindow32')|Where-Object{[FileSpacerRegression.Native]::Message($_,0x419,$command,0)-ge0})
    Assert-Ui ($bars.Count-eq1) 'Quick Access toolbar is ambiguous.'
    return [FileSpacerViewMenuTests.MenuUi]::Open($window,$bars[0],$command,1)
}
try {
    Initialize-Ui 'quick-menu' -FixtureParent $RunDirectory
    Set-UiPreference 'KeepSourceWindowOpen' 1
    # Read a local pin from the dedicated guest; do not pin/unpin user destinations.
    $quickNamespace=$script:UiShell.NameSpace('shell:::{679f85cb-0220-4080-b29b-5540cc05aab6}')
    Assert-Ui ($null-ne$quickNamespace) 'Guest Quick Access namespace is unavailable.'
    $pins=@($quickNamespace.Items()|Where-Object{$_.IsFolder-and$_.ExtendedProperty('System.Home.IsPinned')-and$_.Path-match'^[A-Za-z]:\\'})
    Assert-Ui ($pins.Count-gt0) 'A local pinned guest folder is required for this integration check.'
    $pin=$pins[0];$destination=[string]$pin.Path;$label=([string]$pin.Name).Replace('&','&&')
    [IO.File]::WriteAllText((Join-Path $script:UiRoot 'keep.txt'),'keep')
    $window=Open-UiFolder $script:UiRoot 1
    Use-UiView $window {param($view)$view.Select('keep.txt')}
    $popup=Open-Quick
    $index=-1;for($i=0;$i-lt$popup.Entries.Length;$i++){if($popup.Entries[$i].Label-eq$label){$index=$i;break}}
    Assert-Ui ($index-ge0) 'The enumerated pinned namespace item is absent from the actual popup.'
    [FileSpacerViewMenuTests.MenuUi]::Escape($window)
    Wait-Ui {$null-eq[FileSpacerViewMenuTests.MenuUi]::Active($window,$true,1)} 'Quick Access cancelled'
    Assert-UiSelected $window 'keep.txt'
    $popup=Open-Quick
    $index=-1;for($i=0;$i-lt$popup.Entries.Length;$i++){if($popup.Entries[$i].Label-eq$label){$index=$i;break}}
    Assert-Ui ($index-ge0) 'Pin identity changed between menu sessions.'
    $bounds=$popup.Entries[$index].Bounds
    $point=New-Object FileSpacerRegression.MousePoint
    $point.X=($bounds.Left+$bounds.Right)/2;$point.Y=($bounds.Top+$bounds.Bottom)/2
    try{[FileSpacerRegression.AltDragInput]::BeginRight($popup.Window,$point,$false,$false)}
    finally{[FileSpacerRegression.AltDragInput]::End()}
    $shellFirst=Get-UiId 'IDM_SHELL_FIRST'
    # QueryContextMenu may reserve command offsets which are not visible items.
    # Identify the new popup by a real Shell command, not the first reserved ID.
    Wait-Ui {
        for($offset=0;$offset-lt64;$offset++){
            $candidate=[FileSpacerViewMenuTests.MenuUi]::Active($window,$true,($shellFirst+$offset))
            if($null-ne$candidate-and$candidate.Window-ne$popup.Window){
                $candidate|ConvertTo-Json -Depth 6|Set-Content (Join-Path $RunDirectory 'quick-context.json')
                return $true
            }
        }
        return $false
    } 'namespace context menu for the pinned item'
    [FileSpacerViewMenuTests.MenuUi]::Escape($window)
    Wait-Ui {$p=[FileSpacerViewMenuTests.MenuUi]::Active($window,$true,1);return $null-ne$p-and@($p.Entries|Where-Object{$_.Label-eq$label}).Count-eq1} 'original Quick Access popup after context cancellation'
    $popup=[FileSpacerViewMenuTests.MenuUi]::Active($window,$true,1)
    $index=-1;for($i=0;$i-lt$popup.Entries.Length;$i++){if($popup.Entries[$i].Label-eq$label){$index=$i;break}}
    [FileSpacerViewMenuTests.MenuUi]::Choose($popup,$index,$window)
    # Known folders can have a localized caption unrelated to their disk basename.
    $target=[IntPtr]::Zero
    Wait-Ui {
        $found=@([FileSpacerRegression.Native]::Top('FileSpacer Item Window',[string]$pin.Name,0))
        if($found.Count-ne1){return $false}
        $script:quickTarget=$found[0]
        if(!$script:UiWindows.Contains($script:quickTarget)){[void]$script:UiWindows.Add($script:quickTarget)}
        $view=Get-UiView $script:quickTarget
        if($null-eq$view){return $false}
        try{return $view.ContentVisible-and$view.FolderParsingName-eq$destination}finally{$view.Dispose()}
    } 'exact pinned destination in the registered native Shell view' 300
    $target=$script:quickTarget
    Register-UiWindowProcess $target
    Assert-Ui ([FileSpacerRegression.Native]::IsWindow($window)) 'Quick Access changed source-window policy.'
    Assert-UiSelected $window 'keep.txt'
    Close-UiFolder $target
    # Hold Ctrl before crossing into the native menu's input queue. Validation
    # must keep the original spatial inversion of the source-window preference.
    Activate-Ui $window
    $controlHeld=$false
    try {
        [FileSpacerViewMenuTests.MenuUi]::Control($window,$true);$controlHeld=$true
        $popup=Open-Quick
        $index=-1;for($i=0;$i-lt$popup.Entries.Length;$i++){if($popup.Entries[$i].Label-eq$label){$index=$i;break}}
        Assert-Ui ($index-ge0) 'The exact pin disappeared before Ctrl validation.'
        [FileSpacerViewMenuTests.MenuUi]::Choose($popup,$index,$window)
    } finally {if($controlHeld){[FileSpacerViewMenuTests.MenuUi]::Control($window,$false)}}
    Wait-Ui {
        $found=@([FileSpacerRegression.Native]::Top('FileSpacer Item Window',[string]$pin.Name,0))
        if($found.Count-ne1){return $false}
        $script:quickTarget=$found[0]
        if(!$script:UiWindows.Contains($script:quickTarget)){[void]$script:UiWindows.Add($script:quickTarget)}
        $view=Get-UiView $script:quickTarget
        if($null-eq$view){return $false}
        try{return $view.ContentVisible-and$view.FolderParsingName-eq$destination}finally{$view.Dispose()}
    } 'Ctrl opens the exact pinned destination' 300
    $target=$script:quickTarget;Register-UiWindowProcess $target
    Wait-Ui {![FileSpacerRegression.Native]::IsWindow($window)} 'Ctrl validation closes the source while KeepSourceWindowOpen is enabled'
    Close-UiFolder $target
    Write-Host 'PASS actual Quick Access discovery, namespace context/cancellation, exact destination, selection and source policy with Ctrl held before menu activation.'
} catch {$failure=$_;throw}
finally {
    [FileSpacerRegression.AltDragInput]::End()
    if($window-ne[IntPtr]::Zero-and[FileSpacerRegression.Native]::IsWindow($window)-and[FileSpacerRegression.AltDragInput]::MenuActive($window)){
        [FileSpacerViewMenuTests.MenuUi]::Escape($window)
    }
    Stop-Ui $failure
}
