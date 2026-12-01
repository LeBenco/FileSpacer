# Test-Category: UI
param([string]$ProjectRoot=(Resolve-Path (Join-Path $PSScriptRoot '..\..\..\..')).Path)
. (Join-Path $PSScriptRoot '..\..\common\EssentialUi.ps1')
Add-Type -AssemblyName UIAutomationClient,UIAutomationTypes,WindowsBase
$references=@([FileSpacerRegression.Native].Assembly.Location,[System.Windows.Automation.AutomationElement].Assembly.Location,[System.Windows.Automation.ControlType].Assembly.Location,[System.Windows.Rect].Assembly.Location)
Add-Type -Path (Join-Path $PSScriptRoot '..\15-deplacement-alt\MouseInput.cs') -ReferencedAssemblies $references
Add-Type -Path (Join-Path $PSScriptRoot '..\28-apercu-affichage\ViewMenuUi.cs') -ReferencedAssemblies ([FileSpacerRegression.Native].Assembly.Location)
$failure=$null;$entered=$null;$release=$null;$returned=$null;$failed=$null;$priorGate=$env:FS_TEST_NAV_GATE
function Start-Menu([IntPtr]$Window,[bool]$Quick) {
    Activate-Ui $Window
    $command=Get-UiId $(if($Quick){'IDM_QUICK_ACCESS'}else{'IDM_PREV_WINDOW'})
    $bars=@([FileSpacerRegression.Native]::Children($Window,'ToolbarWindow32')|Where-Object{[FileSpacerRegression.Native]::Message($_,0x419,$command,0)-ge0})
    Assert-Ui ($bars.Count-eq1) 'Navigation toolbar is ambiguous.'
    $rect=[FileSpacerRegression.Native]::ToolbarButton($bars[0],$command)
    $point=New-Object FileSpacerRegression.MousePoint
    $point.X=if($Quick){$rect.Right-4}else{($rect.Left+$rect.Right)/2}
    $point.Y=($rect.Top+$rect.Bottom)/2
    if($Quick){[FileSpacerRegression.Native]::ClickControl($Window,$bars[0],$point.X,$point.Y)}
    else {try{[FileSpacerRegression.AltDragInput]::BeginRight($Window,$point,$false,$false)}finally{[FileSpacerRegression.AltDragInput]::End()}}
}
try {
    Initialize-Ui 'gated-navigation' -FixtureParent $RunDirectory
    Set-UiPreference 'KeepSourceWindowOpen' 1
    $prefix='Local\FileSpacer.NavigationProbe.'+[guid]::NewGuid().ToString('N')
    $entered=New-Object Threading.Semaphore(0,16,($prefix+'.entered'))
    $returned=New-Object Threading.Semaphore(0,16,($prefix+'.returned'))
    $release=New-Object Threading.EventWaitHandle($false,[Threading.EventResetMode]::ManualReset,($prefix+'.release'))
    $failed=New-Object Threading.EventWaitHandle($false,[Threading.EventResetMode]::ManualReset,($prefix+'.failed'))
    $env:FS_TEST_NAV_GATE=$prefix
    $parent=Join-Path $script:UiRoot 'parent';$child=Join-Path $parent 'child'
    [void][IO.Directory]::CreateDirectory($child)
    [IO.File]::WriteAllText((Join-Path $child 'keep.txt'),'keep')
    $one=Open-UiFolder $child 1
    Activate-Ui $one
    [FileSpacerRegression.Native]::Keys($one,0x26,$false,$true) # Alt+Up: same-process spatial opening.
    $two=Track-UiFolder $parent
    $onePid=[uint32]0;$twoPid=[uint32]0
    $oneThread=[FileSpacerRegression.Native]::GetWindowThreadProcessId($one,[ref]$onePid)
    $twoThread=[FileSpacerRegression.Native]::GetWindowThreadProcessId($two,[ref]$twoPid)
    Assert-Ui ($onePid-eq$twoPid-and$oneThread-eq$twoThread) 'Responsiveness control must share the blocked request UI STA.'
    Start-Menu $one $false
    Assert-Ui ($entered.WaitOne(15000)) 'First preparation did not enter the controlled gate.'
    Assert-Ui (!$release.WaitOne(0)-and!$returned.WaitOne(0)) 'First preparation was not held.'
    Activate-Ui $two # Deactivation cancels the first request while its worker remains held.
    Use-UiView $two {param($view)$view.Select('child')}
    Assert-UiSelected $two 'child'
    Start-Menu $two $false
    Assert-Ui ($entered.WaitOne(15000)) 'Second parent request did not enter the gate.'
    [FileSpacerRegression.Native]::Keys($two,0x1B,$false,$false)
    Start-Menu $two $true
    Assert-Ui ($entered.WaitOne(15000)) 'Quick Access was starved by the two held parent requests.'
    [FileSpacerRegression.Native]::Keys($two,0x1B,$false,$false)
    Start-Menu $one $false
    $script:busy=[IntPtr]::Zero
    $script:busyDiagnostic=$false
    $busyText=(New-Object ComponentModel.Win32Exception(170)).Message.Trim()
    Wait-Ui {
        $all=@([FileSpacerRegression.Native]::Top('#32770',[NullString]::Value,$onePid))
        $dialogs=@($all|Where-Object{[FileSpacerRegression.Native]::IsWindowVisible($_)})
        if($dialogs.Count-ne1){return $false}
        $script:busy=$dialogs[0]
        $texts=@([FileSpacerRegression.Native]::Children($script:busy,'Static')|ForEach-Object{[FileSpacerRegression.Native]::Text($_).Trim()})
        [ordered]@{Window=$script:busy.ToInt64();Expected=$busyText;Texts=$texts;Buttons=@([FileSpacerRegression.Native]::Children($script:busy,'Button')|ForEach-Object{[ordered]@{Handle=$_.ToInt64();Text=[FileSpacerRegression.Native]::Text($_);Id=[FileSpacerRegression.Native]::Style($_,-12)}})}|
            ConvertTo-Json -Depth 4|Set-Content -LiteralPath (Join-Path $RunDirectory 'admission-dialogs.json') -Encoding UTF8
        # Win32Exception removes the terminal period; the product preserves it.
        return $busyText.TrimEnd('.')-in@($texts|ForEach-Object{$_.TrimEnd('.')})
    } 'bounded admission reported to the requesting window' 0 10
    Assert-Ui (!$entered.WaitOne(0)) 'A third parent worker was admitted.'
    Assert-Ui ([FileSpacerRegression.Native]::PostMessage($script:busy,0x10,[IntPtr]::Zero,[IntPtr]::Zero)) 'Verified busy dialog acknowledgement failed.'
    Wait-Ui {![FileSpacerRegression.Native]::IsWindow($script:busy)} 'busy dialog closed'
    [void]$release.Set()
    for($i=0;$i-lt3;$i++){Assert-Ui ($returned.WaitOne(15000)) 'Cancelled preparation did not release its admission slot.'}
    Assert-Ui (!$failed.WaitOne(0)) 'Probe failed or its watchdog released a gate.'
    Assert-Ui ($null-eq[FileSpacerViewMenuTests.MenuUi]::Active($one,$true,1)-and$null-eq[FileSpacerViewMenuTests.MenuUi]::Active($two,$true,1)) 'Cancelled request reopened a stale menu.'
    # Closing one owner while the other window keeps the same UI STA alive.
    [void]$release.Reset()
    Start-Menu $one $false
    Assert-Ui ($entered.WaitOne(15000)) 'Close-before-completion preparation was not held.'
    Close-UiFolder $one
    Assert-Ui ([FileSpacerRegression.Native]::IsWindow($two)) 'Sibling closed with the pending owner.'
    [void]$release.Set()
    Assert-Ui ($returned.WaitOne(15000)) 'Closed owner retained the preparation.'
    Start-Menu $two $false
    Assert-Ui ($entered.WaitOne(15000)-and$returned.WaitOne(15000)) 'Admission did not recover after cancellation.'
    Wait-Ui {$null-ne[FileSpacerViewMenuTests.MenuUi]::Active($two,$true,1)} 'normal parent menu after controlled release'
    [FileSpacerViewMenuTests.MenuUi]::Escape($two)
    Assert-UiSelected $two 'child'
    Close-UiFolder $two
    Assert-Ui (!$failed.WaitOne(0)) 'Probe watchdog fired.'
    [ordered]@{SameProcess=$true;SameUiThread=$true;ProcessId=$onePid;ThreadId=$oneThread;HeldParents=2;QuickAccessAdmittedWhileParentsHeld=$true;ThirdParentRejected=$true;LateMenusRejected=$true;OwnerClosedWhilePending=$true;AdmissionRecovered=$true;PhysicalInput=$true}|
        ConvertTo-Json|Set-Content -LiteralPath (Join-Path $RunDirectory 'gated-navigation.json') -Encoding UTF8
    Write-Host 'PASS same-STA responsiveness, independent admission, bounded requests, cancellation, late results and owner closure.'
} catch {$failure=$_;throw}
finally {
    [FileSpacerRegression.AltDragInput]::End()
    if($release){[void]$release.Set()}
    $env:FS_TEST_NAV_GATE=$priorGate
    Stop-Ui $failure
    foreach($handle in @($entered,$returned,$release,$failed)){if($handle){$handle.Dispose()}}
}
