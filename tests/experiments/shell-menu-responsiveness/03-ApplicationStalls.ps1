# Test-Category: UI
param([string]$ProjectRoot=(Resolve-Path (Join-Path $PSScriptRoot '..\..\..\..')).Path)
. (Join-Path $ProjectRoot 'tests\regression\common\EssentialUi.ps1')
Add-Type -AssemblyName UIAutomationClient,UIAutomationTypes,WindowsBase
$mouseReferences=@([FileSpacerRegression.Native].Assembly.Location,[System.Windows.Automation.AutomationElement].Assembly.Location,[System.Windows.Automation.ControlType].Assembly.Location,[System.Windows.Rect].Assembly.Location)
Add-Type -Path (Join-Path $PSScriptRoot '..\15-deplacement-alt\MouseInput.cs') -ReferencedAssemblies $mouseReferences
Add-Type -Path (Join-Path $PSScriptRoot '..\28-apercu-affichage\ViewMenuUi.cs') -ReferencedAssemblies ([FileSpacerRegression.Native].Assembly.Location)
$handler=Build-NativeTest -Name MenuStallHandler -CaseDirectory $PSScriptRoot -DynamicLibrary -Standard c++14 -Libraries @('Shell32.lib','Shlwapi.lib','Ole32.lib','Uuid.lib')
$quickAccess = $false # Run-Probe selects the explicitly recorded Quick variant before packaging.
$exitDuringPreparation = $false # Run-Probe selects the separately recorded exit control.
$classKey='Software\Classes\CLSID\{D10631CB-A856-49DA-B4B3-0C6BD51E577E}'
$menuKey='Software\Classes\Directory\shellex\ContextMenuHandlers\FileSpacerProbe-'+[Guid]::NewGuid().ToString('N')
$keys=@($classKey,$menuKey)
foreach($name in $keys){$key=[Microsoft.Win32.Registry]::CurrentUser.OpenSubKey($name);if($null-ne$key){$key.Dispose();throw ('Probe registration already exists: '+$name)}}
$failure=$null;$release=$null;$entered=$null;$mapping=$null;$view=$null
try {
    $key=[Microsoft.Win32.Registry]::CurrentUser.CreateSubKey($classKey+'\InprocServer32')
    try{$key.SetValue('',$handler);$key.SetValue('ThreadingModel','Apartment')}finally{$key.Dispose()}
    $key=[Microsoft.Win32.Registry]::CurrentUser.CreateSubKey($menuKey)
    try{$key.SetValue('','{D10631CB-A856-49DA-B4B3-0C6BD51E577E}')}finally{$key.Dispose()}
    [FileSpacerViewMenuTests.MenuUi]::AssociationsChanged()
    Initialize-Ui 'application-menu-stall' -FixtureParent $RunDirectory
    Set-UiPreference 'KeepSourceWindowOpen' 1
    if($quickAccess){
        $namespace=$script:UiShell.NameSpace('shell:::{679f85cb-0220-4080-b29b-5540cc05aab6}')
        $pins=@($namespace.Items()|Where-Object{$_.IsFolder-and$_.ExtendedProperty('System.Home.IsPinned')-and$_.Path-match'^[A-Za-z]:\\'})
        Assert-Ui ($pins.Count-gt0) 'A local pinned guest directory is required.'
        $pin=$pins[0];$destination=[string]$pin.Path;$pinLabel=([string]$pin.Name).Replace('&','&&')
    }
    $phases=if($exitDuringPreparation){@(1)}else{1..4}
    foreach($phase in $phases){
        $secondHost=[IntPtr]::Zero;$capacityChecked=$false;$capacityRecovered=$false
        $folder=Join-Path $script:UiRoot ('phase'+$phase)
        [void][IO.Directory]::CreateDirectory($folder)
        $path=if($quickAccess){$destination}else{$folder}
        $prefix='Local\FileSpacerMenu-'+[Guid]::NewGuid().ToString('N')
        $mapping=[IO.MemoryMappedFiles.MemoryMappedFile]::CreateNew($prefix+'.stats',4096)
        $view=$mapping.CreateViewAccessor();$view.Write(0,[int]$phase)
        $entered=New-Object Threading.EventWaitHandle($false,[Threading.EventResetMode]::ManualReset,($prefix+'.entered'))
        $release=New-Object Threading.EventWaitHandle($false,[Threading.EventResetMode]::ManualReset,($prefix+'.release'))
        $env:FILESPACER_MENU_PROBE_FIXTURE=$path;$env:FILESPACER_MENU_PROBE_PREFIX=$prefix
        $parent=Open-UiFolder $script:UiRoot $phase
        Activate-Ui $parent
        Use-UiView $parent {param($native)$native.Select(('phase'+$phase))}
        [FileSpacerRegression.Native]::Keys($parent,0x0D,$false,$false)
        $source=Track-UiFolder $folder
        $sourcePid=[uint32]0;$parentPid=[uint32]0
        $uiThread=[FileSpacerRegression.Native]::GetWindowThreadProcessId($source,[ref]$sourcePid)
        $parentThread=[FileSpacerRegression.Native]::GetWindowThreadProcessId($parent,[ref]$parentPid)
        Assert-Ui ($sourcePid-eq$parentPid-and$uiThread-eq$parentThread) 'The sibling must share the source UI thread and process.'
        $process=@($script:UiProcesses|Where-Object{$_.Id-eq$sourcePid})[0]
        Activate-Ui $source
        $focusBefore=[FileSpacerRegression.Native]::FocusedWindowInOwningThread($source)
        $focusRootBefore=$focusBefore
        for($depth=0;$depth-lt32-and$focusRootBefore-ne[IntPtr]::Zero;$depth++){
            $focusParent=[FileSpacerRegression.Native]::GetParent($focusRootBefore)
            if($focusParent-eq[IntPtr]::Zero){break};$focusRootBefore=$focusParent
        }
        if($quickAccess){
            $id=Get-UiId 'IDM_QUICK_ACCESS'
            $bars=@([FileSpacerRegression.Native]::Children($source,'ToolbarWindow32')|Where-Object{[FileSpacerRegression.Native]::Message($_,0x419,$id,0)-ge0})
            Assert-Ui ($bars.Count-eq1) 'Quick Access toolbar is ambiguous.'
            $root=[FileSpacerViewMenuTests.MenuUi]::Open($source,$bars[0],$id,1)
            $index=@(0..($root.Entries.Length-1)|Where-Object{$root.Entries[$_].Label-eq$pinLabel})
            Assert-Ui ($index.Count-eq1) 'The exact enumerated pin is absent from the root menu.'
            $bounds=$root.Entries[$index[0]].Bounds
            $x=($bounds.Left+$bounds.Right)/2;$y=($bounds.Top+$bounds.Bottom)/2
            $hit=[FileSpacerViewMenuTests.MenuUi]::Hit($x,$y)
            [ordered]@{Phase=$phase;Destination=$destination;PinLabel=$pinLabel;Root=$root;Hit=$hit.ToInt64();HitClass=[FileSpacerRegression.Native]::Class($hit);Foreground=[FileSpacerRegression.Native]::GetForegroundWindow().ToInt64()}|ConvertTo-Json -Depth 7|Set-Content (Join-Path $RunDirectory ('quick-before-phase'+$phase+'.json'))
            # A pointer warp does not establish that the native popup processed
            # its hover. Use physical motion and observe the exact highlighted
            # item before the single right click; no retry or timed settling.
            $point=New-Object FileSpacerRegression.MousePoint
            $point.X=$x;$point.Y=$y
            [FileSpacerRegression.AltDragInput]::Move($point)
            Wait-Ui {
                $current=[FileSpacerViewMenuTests.MenuUi]::Active($source,$true,1)
                if($null-eq$current-or$current.Window-ne$root.Window){return $false}
                $selected=@($current.Entries|Where-Object{$_.Label-eq$pinLabel-and($_.State-band0x80)-ne0})
                return $selected.Count-eq1-and[FileSpacerViewMenuTests.MenuUi]::Hit($x,$y)-eq$root.Window
            } 'exact native pin highlight and exposure before right click' 0 5
            [FileSpacerViewMenuTests.MenuUi]::RightClick($x,$y,$source)
        }else{[FileSpacerRegression.Native]::Keys($source,0x79,$false,$false)}
        if($phase-gt1){
            Wait-Ui {$script:popup=[FileSpacerViewMenuTests.MenuUi]::Active($source,$true,0,'FileSpacer controlled submenu');return $null-ne$script:popup} 'real folder native root menu'
            $submenu=@(0..($script:popup.Entries.Length-1)|Where-Object{$script:popup.Entries[$_].Label-eq'FileSpacer controlled submenu'})
            Assert-Ui ($submenu.Count-eq1) 'The real directory extension was not included in the application menu.'
            [FileSpacerViewMenuTests.MenuUi]::Choose($script:popup,$submenu[0],$source)
            if($phase-ge3){
                Wait-Ui {$script:command=[FileSpacerViewMenuTests.MenuUi]::Active($source,$true,0,'Controlled command');return $null-ne$script:command-and@($script:command.Entries|Where-Object{$_.Label-eq'Controlled command'}).Count-eq1} 'real native controlled submenu'
                $index=@(0..($script:command.Entries.Length-1)|Where-Object{$script:command.Entries[$_].Label-eq'Controlled command'})[0]
                [FileSpacerViewMenuTests.MenuUi]::Choose($script:command,$index,$source)
            }
        }
        $gateEntered=$entered.WaitOne(5000)
        if(!$gateEntered){
            $native=$null;$first=Get-UiId 'IDM_SHELL_FIRST'
            for($offset=0;$offset-lt64-and$null-eq$native;$offset++){$native=[FileSpacerViewMenuTests.MenuUi]::Active($source,$true,($first+$offset))}
            [ordered]@{Phase=$phase;Destination=$path;Source=$source.ToInt64();Parent=$parent.ToInt64();FocusBefore=$focusBefore.ToInt64();FocusRootBefore=$focusRootBefore.ToInt64();SourceHost=[FileSpacerViewMenuTests.MenuUi]::ItemHost($source).ToInt64();ParentHost=[FileSpacerViewMenuTests.MenuUi]::ItemHost($parent).ToInt64();InitializedThread=$view.ReadInt32(4);HandlerThread=$view.ReadInt32(8);QueryCalls=$view.ReadInt32(12);Live=$view.ReadInt32(32);Foreground=[FileSpacerRegression.Native]::GetForegroundWindow().ToInt64();NativePopup=$native;RootPopup=[FileSpacerViewMenuTests.MenuUi]::Active($source,$true,1)}|ConvertTo-Json -Depth 7|Set-Content (Join-Path $RunDirectory ('gate-missing-phase'+$phase+'.json'))
        }
        Assert-Ui $gateEntered ('The handler gate was not entered: phase '+$phase)
        Assert-Ui ($view.ReadInt32(4)-ne[long]$uiThread) 'The extension initialized on the UI thread.'
        if($phase-lt4){Assert-Ui ($view.ReadInt32(8)-ne[long]$uiThread) 'The held handler executes on the UI thread.'}
        $hostWindow=[FileSpacerViewMenuTests.MenuUi]::ItemHost($source)
        Assert-Ui ($hostWindow-ne[IntPtr]::Zero) 'The actual application menu host is missing.'
        if($phase-eq1-and!$quickAccess-and!$exitDuringPreparation){
            [FileSpacerRegression.Native]::Keys($source,0x1B,$false,$false)
            Wait-Ui {[FileSpacerViewMenuTests.MenuUi]::ItemHost($source)-eq[IntPtr]::Zero} 'Escape cancels pending folder menu without waiting for the extension' 0 3
            [void]$entered.Reset()
            [FileSpacerRegression.Native]::Keys($source,0x79,$false,$false)
            Assert-Ui ($entered.WaitOne(5000)-and$view.ReadInt32(12)-eq2-and$view.ReadInt32(32)-eq2) 'The second request did not occupy a second independent lane.'
            $secondHost=[FileSpacerViewMenuTests.MenuUi]::ItemHost($source)
            $firstPid=[uint32]0;$secondPid=[uint32]0
            $firstThread=[FileSpacerRegression.Native]::GetWindowThreadProcessId($hostWindow,[ref]$firstPid)
            $secondThread=[FileSpacerRegression.Native]::GetWindowThreadProcessId($secondHost,[ref]$secondPid)
            Assert-Ui ($firstThread-ne$secondThread-and$firstPid-eq$sourcePid-and$secondPid-eq$sourcePid) 'The admitted handlers do not occupy two application STAs.'
            [FileSpacerRegression.Native]::Keys($source,0x1B,$false,$false)
            Wait-Ui {[FileSpacerViewMenuTests.MenuUi]::ItemHost($source)-eq[IntPtr]::Zero} 'second pending menu cancelled'
            [FileSpacerRegression.Native]::Keys($source,0x79,$false,$false)
            [FileSpacerRegression.Native]::Keys($source,0x4C,$true,$false)
            $address=Get-UiControl (Get-UiControl $source 'FileSpacer Path Bar') 'Edit'
            Wait-Ui {[FileSpacerRegression.Native]::FocusedWindowInOwningThread($source)-eq$address} 'keyboard remains usable after saturated admission' 0 3
            Assert-Ui ($view.ReadInt32(12)-eq2-and$view.ReadInt32(32)-eq2-and[FileSpacerViewMenuTests.MenuUi]::ItemHost($source)-eq[IntPtr]::Zero) 'A saturated request reached a provider or retained a stale menu session.'
            Assert-Ui (@([FileSpacerRegression.Native]::Top('FileSpacer Item Menu Owner',[NullString]::Value,$sourcePid)).Count-eq2) 'Saturation created more than two menu hosts.'
            $capacityChecked=$true
        }
        # A physical click followed by physical keyboard input, while the gate is
        # still closed. Posted message progress alone does not qualify input.
        [void][FileSpacerRegression.Native]::ActivateByCaptionClick($parent)
        Wait-Ui {[FileSpacerRegression.Native]::GetForegroundWindow()-eq$parent} 'sibling activated by physical caption click' 0 3
        [FileSpacerRegression.Native]::Keys($parent,0x4C,$true,$false)
        $edit=Get-UiControl (Get-UiControl $parent 'FileSpacer Path Bar') 'Edit'
        Wait-Ui {[FileSpacerRegression.Native]::FocusedWindowInOwningThread($parent)-eq$edit} 'physical keyboard command while extension is held' 0 3
        Assert-Ui (!$release.WaitOne(0)-and$view.ReadInt32(28)-eq0) 'The handler gate released or timed out before the UI observation.'
        Close-UiFolder $source
        if($exitDuringPreparation){
            Close-UiFolder $parent
            Wait-Ui {$process.HasExited} 'last-window process exits while menu preparation is still held' 0 5
            Assert-Ui (!$release.WaitOne(0)) 'Exit was only observed after releasing the preparation gate.'
        }elseif($phase-eq4){
            Assert-Ui ($view.ReadInt32(36)-eq0) 'SHGetThreadRef did not acquire the published invocation reference.'
            [void][FileSpacerRegression.Native]::Message($hostWindow,0,0,0)
            Close-UiFolder $parent
            Assert-Ui (!$process.HasExited-and[FileSpacerRegression.Native]::IsWindow($hostWindow)) 'The last window abandoned a retained asynchronous native invocation.'
            [void]$release.Set()
            Wait-Ui {$process.HasExited-and$view.ReadInt32(40)-eq1} 'last-window process exits after native async reference release' 0 5
        }else{
            [void]$release.Set()
            Wait-Ui {$view.ReadInt32(32)-eq0-and[FileSpacerViewMenuTests.MenuUi]::ItemSource($hostWindow)-eq[IntPtr]::Zero-and[FileSpacerViewMenuTests.MenuUi]::ItemSource($secondHost)-eq[IntPtr]::Zero} 'late native result and handler cleanup after source closure' 0 5
            Assert-Ui ([FileSpacerRegression.Native]::GetForegroundWindow()-eq$parent) 'A late result stole the sibling foreground.'
            Assert-Ui ($null-eq[FileSpacerViewMenuTests.MenuUi]::Active($parent,$true,0)) 'A stale menu appeared after source closure.'
            if($capacityChecked){
                [FileSpacerRegression.Native]::Keys($parent,0x1B,$false,$false)
                [FileSpacerRegression.Native]::Keys($parent,0x79,$false,$false)
                Wait-Ui {$null-ne[FileSpacerViewMenuTests.MenuUi]::Active($parent,$true,0)} 'native menu admission recovers after both handlers finish'
                $recoveredHost=[FileSpacerViewMenuTests.MenuUi]::ItemHost($parent)
                [FileSpacerViewMenuTests.MenuUi]::Escape($parent)
                Wait-Ui {[FileSpacerViewMenuTests.MenuUi]::ItemSource($recoveredHost)-eq[IntPtr]::Zero} 'recovered session cleanup'
                $capacityRecovered=$true
            }
            Close-UiFolder $parent
            Wait-Ui {$process.HasExited} 'isolated application process exits' 0 5
        }
        Assert-Ui ($process.ExitCode-eq0-and$view.ReadInt32(28)-eq0) 'The isolated application did not exit cleanly.'
        [ordered]@{QuickAccess=$quickAccess;ExitDuringPreparation=$exitDuringPreparation;CapacityChecked=$capacityChecked;CapacityRecovered=$capacityRecovered;Phase=$phase;UiThread=$uiThread;InitializedThread=$view.ReadInt32(4);HandlerThread=$view.ReadInt32(8);QueryCalls=$view.ReadInt32(12);SubmenuCalls=$view.ReadInt32(16);InvokeCalls=$view.ReadInt32(20);TimedOut=$view.ReadInt32(28);LiveHandlersAtProcessExit=$view.ReadInt32(32);ReferenceResult=$view.ReadInt32(36);ReferenceReleased=$view.ReadInt32(40);ProcessExit=$process.ExitCode;PhysicalClick=$true;PhysicalKeyboard=$true}|ConvertTo-Json|Set-Content (Join-Path $RunDirectory ('application-phase'+$phase+'.json'))
        $release.Dispose();$release=$null;$entered.Dispose();$entered=$null;$view.Dispose();$view=$null;$mapping.Dispose();$mapping=$null
    }
    Write-Host 'PASS actual application native QueryContextMenu/submenu/Invoke stalls, physical sibling interaction, stale source closure and asynchronous invocation lifetime.'
}catch{$failure=$_;throw}
finally {
    if($null-ne$release){[void]$release.Set();$release.Dispose()}
    if($null-ne$entered){$entered.Dispose()};if($null-ne$view){$view.Dispose()};if($null-ne$mapping){$mapping.Dispose()}
    Remove-Item Env:FILESPACER_MENU_PROBE_FIXTURE,Env:FILESPACER_MENU_PROBE_PREFIX -ErrorAction SilentlyContinue
    try {Stop-Ui $failure}
    finally {
        foreach($name in $keys){[Microsoft.Win32.Registry]::CurrentUser.DeleteSubKeyTree($name,$false)}
        [FileSpacerViewMenuTests.MenuUi]::AssociationsChanged()
        foreach($name in $keys){$key=[Microsoft.Win32.Registry]::CurrentUser.OpenSubKey($name);if($null-ne$key){$key.Dispose();throw ('Probe registration survived: '+$name)}}
    }
}
