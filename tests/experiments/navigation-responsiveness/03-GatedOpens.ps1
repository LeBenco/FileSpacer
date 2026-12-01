# Test-Category: UI
param([string]$ProjectRoot=(Resolve-Path (Join-Path $PSScriptRoot '..\..\..\..')).Path)
. (Join-Path $PSScriptRoot '..\..\common\EssentialUi.ps1')
Add-Type -Path (Join-Path $PSScriptRoot '..\28-apercu-affichage\ViewMenuUi.cs') -ReferencedAssemblies ([FileSpacerRegression.Native].Assembly.Location)
$failure=$null;$entered=$null;$release=$null;$returned=$null;$scheduled=$null;$failed=$null
$priorGate=$env:FS_TEST_OPEN_GATE;$priorDrop=$env:FS_TEST_DROP_OPEN_POST;$priorPhase=$env:FS_TEST_OPEN_GATE_PHASE
function Start-Target([IntPtr]$Window,[string]$Name='target') {
    Activate-Ui $Window
    Use-UiView $Window {param($view)$view.Select($Name)}
    [FileSpacerRegression.Native]::Keys($Window,0x0D,$false,$false)
}
function Open-Quick([IntPtr]$Window) {
    Activate-Ui $Window
    $command=Get-UiId 'IDM_QUICK_ACCESS'
    $bars=@([FileSpacerRegression.Native]::Children($Window,'ToolbarWindow32')|Where-Object{[FileSpacerRegression.Native]::Message($_,0x419,$command,0)-ge0})
    Assert-Ui ($bars.Count-eq1) 'Quick Access toolbar is ambiguous.'
    return [FileSpacerViewMenuTests.MenuUi]::Open($Window,$bars[0],$command,1)
}
try {
    Initialize-Ui 'gated-opens' -FixtureParent $RunDirectory
    Set-UiPreference 'KeepSourceWindowOpen' 1
    $prefix='Local\FileSpacer.OpenProbe.'+[guid]::NewGuid().ToString('N')
    $entered=New-Object Threading.Semaphore(0,32,($prefix+'.entered'))
    $returned=New-Object Threading.Semaphore(0,32,($prefix+'.returned'))
    $scheduled=New-Object Threading.Semaphore(0,32,($prefix+'.scheduled'))
    $release=New-Object Threading.EventWaitHandle($true,[Threading.EventResetMode]::ManualReset,($prefix+'.release'))
    $failed=New-Object Threading.EventWaitHandle($false,[Threading.EventResetMode]::ManualReset,($prefix+'.failed'))
    $env:FS_TEST_OPEN_GATE=$prefix
    $env:FS_TEST_OPEN_GATE_PHASE='cleanup' # Hold real prepared results before COM teardown/publication.
    $env:FS_TEST_DROP_OPEN_POST='1' # Every open completion must use its native event fallback.
    $parent=Join-Path $script:UiRoot 'parent';$child=Join-Path $parent 'child';$target=Join-Path $parent 'target'
    $newest=Join-Path $parent 'newest'
    [void][IO.Directory]::CreateDirectory($child);[void][IO.Directory]::CreateDirectory($target)
    [void][IO.Directory]::CreateDirectory($newest)
    [IO.File]::WriteAllText((Join-Path $newest 'reopen.txt'),'reopen')
    [IO.File]::WriteAllText((Join-Path $child 'keep.txt'),'keep')
    $one=Open-UiFolder $child 1
    Activate-Ui $one
    [FileSpacerRegression.Native]::Keys($one,0x26,$false,$true)
    $two=Track-UiFolder $parent
    $onePid=[uint32]0;$twoPid=[uint32]0
    $thread=[FileSpacerRegression.Native]::GetWindowThreadProcessId($one,[ref]$onePid)
    Assert-Ui ($thread-eq[FileSpacerRegression.Native]::GetWindowThreadProcessId($two,[ref]$twoPid)-and$onePid-eq$twoPid) 'Opening control windows must share the same process and UI STA.'
    foreach($semaphore in @($entered,$returned,$scheduled)){while($semaphore.WaitOne(0)){}}
    [void]$release.Reset()
    Set-UiPreference 'KeepSourceWindowOpen' 0
    for($i=0;$i-lt4;$i++){
        Start-Target $two
        Assert-Ui ($scheduled.WaitOne(15000)-and$entered.WaitOne(15000)) 'An admitted open did not reach its gate.'
    }
    Assert-Ui ([FileSpacerRegression.Native]::IsWindow($two)-and!$returned.WaitOne(0)) 'Source closed before any preparation succeeded.'
    Start-Target $two # Accepted in the bounded pending queue, without a fifth worker.
    $popup=Open-Quick $two
    Assert-Ui ($null-ne$popup-and!$scheduled.WaitOne(0)) 'Pending opens blocked Quick Access or admitted a fifth worker.'
    [FileSpacerViewMenuTests.MenuUi]::Escape($two)
    [FileSpacerRegression.Native]::Keys($two,0x1B,$false,$false)
    Activate-Ui $one
    Use-UiView $one {param($view)$view.Select('keep.txt')}
    Assert-UiSelected $one 'keep.txt'
    Close-UiFolder $two
    [void]$release.Set()
    for($i=0;$i-lt4;$i++){Assert-Ui ($returned.WaitOne(15000)) 'A cancelled preparation did not return.'}
    Assert-Ui (!$failed.WaitOne(0)) 'Probe watchdog fired.'
    Set-UiPreference 'KeepSourceWindowOpen' 1
    Activate-Ui $one
    [FileSpacerRegression.Native]::Keys($one,0x26,$false,$true)
    $two=Track-UiFolder $parent
    Assert-Ui (@(Find-UiFolder $target).Count-eq0) 'A cancelled queued or running request published a late target.'
    foreach($semaphore in @($entered,$returned,$scheduled)){while($semaphore.WaitOne(0)){}}
    [void]$release.Reset()
    Set-UiPreference 'KeepSourceWindowOpen' 0
    Start-Target $two
    Assert-Ui ($entered.WaitOne(15000)) 'Superseded navigation was not held.'
    Set-UiPreference 'KeepSourceWindowOpen' 1
    Start-Target $two 'newest'
    Assert-Ui ($entered.WaitOne(15000)) 'Latest navigation was not admitted independently.'
    [void]$release.Set()
    for($i=0;$i-lt2;$i++){Assert-Ui ($returned.WaitOne(15000)) 'Latest navigation preparation did not return.'}
    $latest=Track-UiFolder $newest
    Assert-Ui (@(Find-UiFolder $target).Count-eq0-and[FileSpacerRegression.Native]::IsWindow($two)) 'An old navigation published its target or closed the source of a newer navigation.'
    Use-UiView $latest {param($view)$view.Select('reopen.txt')}
    Close-UiFolder $latest
    foreach($semaphore in @($entered,$returned,$scheduled)){while($semaphore.WaitOne(0)){}}
    [void]$release.Reset()
    Activate-Ui $two
    [FileSpacerRegression.Native]::Keys($two,0x4C,$true,$false)
    $bar=Get-UiControl $two 'FileSpacer Path Bar';$edit=Get-UiControl $bar 'Edit'
    Wait-Ui {[FileSpacerRegression.Native]::IsWindowVisible($edit)-and[FileSpacerRegression.Native]::FocusedWindowInOwningThread($two)-eq$edit} 'focused address editor before controlled submission'
    [FileSpacerRegression.Native]::SetText($edit,'target')
    [FileSpacerRegression.Native]::Keys($two,0x0D,$false,$false)
    Assert-Ui ($entered.WaitOne(15000)) 'Address preparation was not held.'
    [FileSpacerRegression.Native]::SetText($edit,'child')
    [FileSpacerRegression.Native]::Keys($two,0x1B,$false,$false)
    [void]$release.Set()
    Assert-Ui ($returned.WaitOne(15000)) 'Superseded address preparation did not return.'
    $popup=Open-Quick $two
    Assert-Ui (@(Find-UiFolder $target).Count-eq0) 'Editing or abandoning the address failed to invalidate its pending open.'
    [FileSpacerViewMenuTests.MenuUi]::Escape($two)
    foreach($semaphore in @($entered,$returned,$scheduled)){while($semaphore.WaitOne(0)){}}
    [void]$release.Reset()
    $command=Get-UiId 'IDM_REOPEN_WINDOW'
    [void][FileSpacerRegression.Native]::PostMessage($two,0x111,[IntPtr]$command,[IntPtr]::Zero)
    Assert-Ui ($entered.WaitOne(15000)) 'Closed-window reopening was not prepared in the worker.'
    Close-UiFolder $two # A deterministic acknowledgement that cancellation ran before release.
    [void]$release.Set()
    Assert-Ui ($returned.WaitOne(15000)) 'Cancelled closed-window preparation did not return.'
    [void][FileSpacerRegression.Native]::PostMessage($one,0x111,[IntPtr]$command,[IntPtr]::Zero)
    $two=Track-UiFolder $parent # The explicitly closed source is now the latest history entry.
    [void][FileSpacerRegression.Native]::PostMessage($two,0x111,[IntPtr]$command,[IntPtr]::Zero)
    $latest=Track-UiFolder $newest
    Assert-UiSelected $latest 'reopen.txt'
    Close-UiFolder $latest
    # The last window can close without waiting for this application's own preparation.
    Set-UiPreference 'KeepSourceWindowOpen' 0
    Close-UiFolder $one
    foreach($semaphore in @($entered,$returned,$scheduled)){while($semaphore.WaitOne(0)){}}
    [void]$release.Reset()
    Start-Target $two
    Assert-Ui ($entered.WaitOne(15000)) 'Final pending preparation was not held.'
    Close-UiFolder $two
    $application=@($script:UiProcesses|Where-Object{$_.Id-eq$onePid})[0]
    Wait-Ui {$application.HasExited} 'normal process exit while its abandoned preparation remains held'
    Assert-Ui ($application.ExitCode-eq0-and!$release.WaitOne(0)-and!$failed.WaitOne(0)) 'Pending preparation delayed or crashed process shutdown.'
    [ordered]@{SameProcess=$true;SameUiThread=$true;ThreadId=$thread;HeldPreparations=4;FifthQueuedWithoutThread=$true;QuickAccessAvailable=$true;SourcePreservedUntilSuccess=$true;LateTargetsRejected=$true;LatestNavigationWon=$true;ChangedAddressRejected=$true;CancelledReopenHistoryPreserved=$true;CompletionMessagesDropped=$true;EventDeliveryWorked=$true;LastWindowClosedWhileHeld=$true;ExitCode=$application.ExitCode}|
        ConvertTo-Json|Set-Content (Join-Path $RunDirectory 'gated-opens.json') -Encoding UTF8
    Write-Host 'PASS bounded independent opening preparation, event-only completion, stale results, address cancellation and normal exit with a held worker.'
} catch {$failure=$_;throw}
finally {
    if($null-ne$release){[void]$release.Set()}
    $env:FS_TEST_OPEN_GATE=$priorGate;$env:FS_TEST_DROP_OPEN_POST=$priorDrop;$env:FS_TEST_OPEN_GATE_PHASE=$priorPhase
    try {Stop-Ui $failure} finally {foreach($handle in @($entered,$returned,$scheduled,$release,$failed)){if($null-ne$handle){$handle.Dispose()}}}
}
