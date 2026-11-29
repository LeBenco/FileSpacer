# Test-Category: UI
param([string]$ProjectRoot)
$ErrorActionPreference='Stop'
. (Join-Path $PSScriptRoot '../../../regression/cases/28-apercu-affichage/GridDrag.ps1')
Add-Type -Path (Join-Path $PSScriptRoot 'CpuCounters.cs')
$failure=$null
try {
    Initialize-Ui 'spatial-click-cpu' -FixtureParent (Join-Path $ProjectRoot 'build')
    $folder=Join-Path $script:UiRoot 'ClickFixture'
    [void][IO.Directory]::CreateDirectory($folder)
    for($i=0;$i-lt3000;++$i){[void][IO.Directory]::CreateDirectory((Join-Path $folder ('item-{0:D4}'-f$i)))}
    $window=Open-UiFolder $folder 3000
    Set-GridMode
    Use-UiView $window {param($view) $view.SnapToGrid=$false}
    Wait-Ui {Use-UiView $window {param($view) !$view.AutoArrange-and!$view.SnapToGrid}} 'explicit free icon placement before CPU sampling' 150
    Activate-Ui $window
    $body=Use-UiView $window {param($view) $view.Window}
    $targets=@('item-0000','item-0001')
    $points=@($targets|ForEach-Object {[FileSpacerRegression.AltDragInput]::ItemPoint($body,$_ )})
    $initial=Use-UiView $window {param($view) $view.Positions()}
    $applicationId=[uint32]0
    $threadId=[FileSpacerRegression.Native]::GetWindowThreadProcessId($window,[ref]$applicationId)
    $process=[Diagnostics.Process]::GetProcessById([int]$applicationId)
    $processHandle=$process.Handle
    $thread=@($process.Threads|Where-Object {$_.Id-eq$threadId})[0]
    $sha=(Get-FileHash -LiteralPath (Get-TestBuildPath $ProjectRoot) -Algorithm SHA256).Hash
    $rows=@()
    $wholeBefore=[FileSpacerCpuBench.Counters]::ProcessCpuTicks($processHandle)
    $wholeCyclesBefore=[FileSpacerCpuBench.Counters]::ProcessCycles($processHandle)
    # The cadence deliberately includes the application's existing 250 ms save
    # timer. It is a workload definition, never the reported performance metric.
    for($repetition=-1;$repetition-lt3;++$repetition){
        $process.Refresh()
        $processBefore=$process.TotalProcessorTime.Ticks
        $threadBefore=$thread.TotalProcessorTime.Ticks
        $cyclesBefore=[FileSpacerCpuBench.Counters]::ProcessCycles($processHandle)
        for($click=0;$click-lt12;++$click){
            $target=$click%2
            [FileSpacerRegression.AltDragInput]::Begin($window,$points[$target],$false,$false)
            [FileSpacerRegression.AltDragInput]::ReleasePrimary()
            Start-Sleep -Milliseconds 600
            Assert-Ui (Use-UiView $window {param($view) (@($view.Selected())-join';')-eq$targets[$target]}) 'Native click did not select its exact target.'
        }
        Start-Sleep -Milliseconds 800
        $threadAfter=$thread.TotalProcessorTime.Ticks
        $cyclesAfter=[FileSpacerCpuBench.Counters]::ProcessCycles($processHandle)
        $process.Refresh()
        $processAfter=$process.TotalProcessorTime.Ticks
        if($repetition-ge0){$rows+=[pscustomobject]@{BinarySHA256=$sha;Placement='free-icons';Repetition=$repetition;Clicks=12;ProcessCpuMs=(($processAfter-$processBefore)/10000.0).ToString('R',[Globalization.CultureInfo]::InvariantCulture);UiThreadCpuMs=(($threadAfter-$threadBefore)/10000.0).ToString('R',[Globalization.CultureInfo]::InvariantCulture);ProcessCycles=$cyclesAfter-$cyclesBefore}}
        Assert-Ui ((Use-UiView $window {param($view) $view.Positions()})-eq$initial) 'CPU click workload changed icon positions.'
    }
    $rows|Export-Csv -NoTypeInformation -LiteralPath (Join-Path $env:FS_REGRESSION_RUN 'click-cpu.csv')
    Close-UiFolder $window
    Assert-Ui ($process.WaitForExit(30000)-and$process.ExitCode-eq0) 'CPU workload process did not exit normally.'
    # This second interval ends only after normal exit: no pending save or
    # background work can fall outside it because the UI was descheduled.
    @{BinarySHA256=$sha;Placement='free-icons';Items=3000;Clicks=48;IncludesWarmup=$true;IncludesVerificationAndClose=$true;
        ProcessCpuMs=([FileSpacerCpuBench.Counters]::ProcessCpuTicks($processHandle)-$wholeBefore)/10000.0;
        ProcessCycles=[FileSpacerCpuBench.Counters]::ProcessCycles($processHandle)-$wholeCyclesBefore}|
        ConvertTo-Json|Set-Content -LiteralPath (Join-Path $env:FS_REGRESSION_RUN 'whole-workload-cpu.json') -Encoding UTF8
} catch { $failure=$_;throw }
finally { [FileSpacerRegression.AltDragInput]::End(); Stop-Ui -Failure $failure }
