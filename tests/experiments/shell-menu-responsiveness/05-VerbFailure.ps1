# Test-Category: UI
param([string]$ProjectRoot=(Resolve-Path (Join-Path $PSScriptRoot '..\..\..\..')).Path)
. (Join-Path $ProjectRoot 'tests\regression\common\EssentialUi.ps1')
Add-Type -Path (Join-Path $PSScriptRoot '..\28-apercu-affichage\ViewMenuUi.cs') -ReferencedAssemblies ([FileSpacerRegression.Native].Assembly.Location)
$handler=Build-NativeTest -Name MenuStallHandler -CaseDirectory $PSScriptRoot -DynamicLibrary -Standard c++14 -Libraries @('Shell32.lib','Shlwapi.lib','Ole32.lib','Uuid.lib')
$classKey='Software\Classes\CLSID\{D10631CB-A856-49DA-B4B3-0C6BD51E577E}'
$menuKey='Software\Classes\Directory\shellex\ContextMenuHandlers\FileSpacerProbe-'+[Guid]::NewGuid().ToString('N')
$keys=@($classKey,$menuKey)
foreach($name in $keys){$key=[Microsoft.Win32.Registry]::CurrentUser.OpenSubKey($name);if($null-ne$key){$key.Dispose();throw ('Probe registration already exists: '+$name)}}
$failure=$null;$release=$null;$entered=$null;$mapping=$null;$view=$null
function Choose-Native($popup,[string]$label,[IntPtr]$owner){
    $indices=@(0..($popup.Entries.Length-1)|Where-Object{$popup.Entries[$_].Label-eq$label})
    Assert-Ui ($indices.Count-eq1) ('Controlled native entry is ambiguous: '+$label)
    $index=$indices[0];$rect=$popup.Entries[$index].Bounds
    [FileSpacerViewMenuTests.MenuUi]::Hover($popup,$index)
    Wait-Ui {
        $current=[FileSpacerViewMenuTests.MenuUi]::Active($owner,$true,0,$label)
        return $null-ne$current-and$current.Window-eq$popup.Window-and@($current.Entries|Where-Object{$_.Label-eq$label-and($_.State-band0x80)-ne0}).Count-eq1-and[FileSpacerViewMenuTests.MenuUi]::Hit(($rect.Left+$rect.Right)/2,($rect.Top+$rect.Bottom)/2)-eq$popup.Window
    } 'exact native command highlight before one click' 0 5
    [FileSpacerViewMenuTests.MenuUi]::Choose($popup,$index,$owner)
}
try {
    $key=[Microsoft.Win32.Registry]::CurrentUser.CreateSubKey($classKey+'\InprocServer32')
    try{$key.SetValue('',$handler);$key.SetValue('ThreadingModel','Apartment')}finally{$key.Dispose()}
    $key=[Microsoft.Win32.Registry]::CurrentUser.CreateSubKey($menuKey)
    try{$key.SetValue('','{D10631CB-A856-49DA-B4B3-0C6BD51E577E}')}finally{$key.Dispose()}
    [FileSpacerViewMenuTests.MenuUi]::AssociationsChanged()
    Initialize-Ui 'menu-verb-failure' -FixtureParent $RunDirectory
    $folder=Join-Path $script:UiRoot 'source'
    [void][IO.Directory]::CreateDirectory($folder)
    [IO.File]::WriteAllText((Join-Path $folder 'keep.txt'),'keep')
    $prefix='Local\FileSpacerMenu-'+[Guid]::NewGuid().ToString('N')
    $mapping=[IO.MemoryMappedFiles.MemoryMappedFile]::CreateNew($prefix+'.stats',4096)
    $view=$mapping.CreateViewAccessor();$view.Write(0,[int]5)
    $entered=New-Object Threading.EventWaitHandle($false,[Threading.EventResetMode]::ManualReset,($prefix+'.entered'))
    $release=New-Object Threading.EventWaitHandle($false,[Threading.EventResetMode]::ManualReset,($prefix+'.release'))
    $env:FILESPACER_MENU_PROBE_FIXTURE=$folder;$env:FILESPACER_MENU_PROBE_PREFIX=$prefix
    $window=Open-UiFolder $folder 1
    Activate-Ui $window
    Use-UiView $window {param($native)$native.Focus()}
    $pidValue=[uint32]0;$uiThread=[FileSpacerRegression.Native]::GetWindowThreadProcessId($window,[ref]$pidValue)
    [FileSpacerRegression.Native]::Keys($window,0x79,$false,$false)
    Wait-Ui {$script:popup=[FileSpacerViewMenuTests.MenuUi]::Active($window,$true,0,'FileSpacer controlled submenu');return $null-ne$script:popup} 'real directory extension menu'
    $hostWindow=[FileSpacerViewMenuTests.MenuUi]::ItemHost($window)
    Choose-Native $script:popup 'FileSpacer controlled submenu' $window
    Wait-Ui {$script:popup=[FileSpacerViewMenuTests.MenuUi]::Active($window,$true,0,'Controlled command');return $null-ne$script:popup} 'controlled native submenu'
    Choose-Native $script:popup 'Controlled command' $window
    Wait-Ui {$view.ReadInt32(24)-gt0-and[FileSpacerViewMenuTests.MenuUi]::ItemSource($hostWindow)-eq[IntPtr]::Zero} 'failed canonical-verb request and session cleanup'
    $focus=[FileSpacerRegression.Native]::FocusedWindowInOwningThread($window)
    [ordered]@{Phase=5;UiThread=$uiThread;InitializedThread=$view.ReadInt32(4);HandlerThread=$view.ReadInt32(8);GetStringCalls=$view.ReadInt32(24);InvokeCalls=$view.ReadInt32(20);LiveHandlers=$view.ReadInt32(32);FocusClass=[FileSpacerRegression.Native]::Class($focus);ForegroundClass=[FileSpacerRegression.Native]::Class([FileSpacerRegression.Native]::GetForegroundWindow())}|ConvertTo-Json|Set-Content (Join-Path $RunDirectory 'verb-failure.json')
    Assert-Ui ($view.ReadInt32(20)-eq1) 'Failed canonical verb output replaced native invocation with caption Rename.'
    Assert-Ui ($view.ReadInt32(4)-ne[long]$uiThread-and$view.ReadInt32(8)-ne[long]$uiThread-and$view.ReadInt32(32)-eq0) 'Native command ownership or cleanup changed.'
    Assert-Ui ([FileSpacerRegression.Native]::Class($focus)-ne'Edit') 'The failed canonical verb opened a Rename editor.'
    Assert-Ui ([IO.File]::ReadAllText((Join-Path $folder 'keep.txt'))-ceq'keep') 'The controlled command modified its folder.'
    Close-UiFolder $window
    Write-Host 'PASS failed canonical verb output is ignored; the exact native command executes on its owning STA without caption Rename.'
}catch{$failure=$_;throw}
finally {
    if($null-ne$release){[void]$release.Set();$release.Dispose()}
    if($null-ne$entered){$entered.Dispose()};if($null-ne$view){$view.Dispose()};if($null-ne$mapping){$mapping.Dispose()}
    Remove-Item Env:FILESPACER_MENU_PROBE_FIXTURE,Env:FILESPACER_MENU_PROBE_PREFIX -ErrorAction SilentlyContinue
    try{Stop-Ui $failure}
    finally{
        foreach($name in $keys){[Microsoft.Win32.Registry]::CurrentUser.DeleteSubKeyTree($name,$false)}
        [FileSpacerViewMenuTests.MenuUi]::AssociationsChanged()
        foreach($name in $keys){$key=[Microsoft.Win32.Registry]::CurrentUser.OpenSubKey($name);if($null-ne$key){$key.Dispose();throw ('Probe registration survived: '+$name)}}
    }
}
