# Test-Category: UI
param([string]$ProjectRoot)
$ErrorActionPreference='Stop'
. (Join-Path $PSScriptRoot '../../../regression/common/EssentialUi.ps1')
Add-Type -Path (Join-Path $PSScriptRoot 'CpuCounters.cs')
$failure=$null
$providerKey='Registry::HKEY_CURRENT_USER\Software\Classes\CLSID\{E129740C-52FD-4C7B-98AA-9ED6EBF9A604}'
$registrationExisted=Test-Path -LiteralPath $providerKey
$junction=Join-Path $env:LOCALAPPDATA 'FileSpacer\TestShellView.{E129740C-52FD-4C7B-98AA-9ED6EBF9A604}'
$junctionExisted=Test-Path -LiteralPath $junction
function Wait-SortOrder([string]$Column,[bool]$Ascending) {
    $expected=if($Column-eq'Size'){@($items|Where-Object {!$_.Folder}|Sort-Object Length|ForEach-Object Name)}else{@($items|Sort-Object $(if($Column-eq'Name'){'Name'}else{'Rank'})|ForEach-Object Name)}
    if(!$Ascending){[array]::Reverse($expected)}
    $expectedJoined=$expected-join'|'
    Wait-Ui {
        $actual=@(Use-UiView $window {param($view) $view.OrderedNames()})
        if($actual.Count-ne$items.Count){return $false}
        if($Column-ne'Size'){return ($actual-join'|')-ceq$expectedJoined}
        $files=@($actual|Where-Object {$_.EndsWith('.txt')})
        $folderEnd=if($Ascending){$actual[0..1023]}else{$actual[1024..2047]}
        return ($files-join'|')-ceq$expectedJoined-and@($folderEnd|Where-Object {$_.EndsWith('.txt')}).Count-eq0
    } ('exact '+$Column+' order during CPU workload')
}
try {
    Initialize-Ui 'mixed-sort-cpu' -FixtureParent (Join-Path $ProjectRoot 'build')
    Set-UiPreference 'MixedFolderSorting' 1
    $folder=Join-Path $script:UiRoot 'items';[void][IO.Directory]::CreateDirectory($folder)
    $items=@()
    for($index=0;$index-lt2048;++$index){
        $directory=($index%2)-eq1
        $name=('item-{0:D4}'-f$index)+$(if(!$directory){'.txt'})
        $path=Join-Path $folder $name
        $rank=($index*73)%2048
        $length=1+(($index*31)%2048)
        if($directory){[void][IO.Directory]::CreateDirectory($path)}else{[IO.File]::WriteAllBytes($path,(New-Object byte[] $length))}
        $date=([datetime]'2020-01-01Z').AddMinutes($rank)
        if($directory){[IO.Directory]::SetLastWriteTimeUtc($path,$date)}else{[IO.File]::SetLastWriteTimeUtc($path,$date)}
        $items+=[pscustomobject]@{Name=$name;Rank=$rank;Length=$length;Folder=$directory}
    }
    $window=Open-UiFolder $folder $items.Count
    Wait-Ui {Use-UiView $window {param($view) $view.ContentVisible-and$view.FolderClassId-eq[guid]'E129740C-52FD-4C7B-98AA-9ED6EBF9A604'}} 'mixed provider before CPU sampling' 300
    Use-UiView $window {param($view) $view.SetViewModeAndIconSize(4,48)}
    $applicationId=[uint32]0
    $threadId=[FileSpacerRegression.Native]::GetWindowThreadProcessId($window,[ref]$applicationId)
    $process=[Diagnostics.Process]::GetProcessById([int]$applicationId)
    $processHandle=$process.Handle
    $thread=@($process.Threads|Where-Object {$_.Id-eq$threadId})[0]
    $exeSha=(Get-FileHash -LiteralPath (Get-TestBuildPath $ProjectRoot) -Algorithm SHA256).Hash
    $dllSha=(Get-FileHash -LiteralPath (Get-TestBuildPath $ProjectRoot 'FileSpacerFolder.dll') -Algorithm SHA256).Hash
    $rows=@()
    $wholeBefore=[FileSpacerCpuBench.Counters]::ProcessCpuTicks($processHandle)
    $wholeCyclesBefore=[FileSpacerCpuBench.Counters]::ProcessCycles($processHandle)
    foreach($column in @('Name','Date','Size')){
        for($repetition=-1;$repetition-lt3;++$repetition){
            $cpuBefore=[FileSpacerCpuBench.Counters]::ProcessCpuTicks($processHandle)
            $cyclesBefore=[FileSpacerCpuBench.Counters]::ProcessCycles($processHandle)
            $threadBefore=$thread.TotalProcessorTime.Ticks
            $sortCpuTicks=[uint64]0;$sortCycles=[uint64]0
            foreach($ascending in @($false,$true)){
                $property=if($column-eq'Name'){10}elseif($column-eq'Date'){14}else{12}
                # A different column prevents measuring only reversal of the
                # previous order. Complete and settle this reset before the
                # synchronous target-call counters begin.
                $reset=if($column-eq'Name'){'Date'}else{'Name'}
                $resetProperty=if($reset-eq'Date'){14}else{10}
                [void](Use-UiView $window {param($view) $view.SortByColumn([guid]'B725F130-47EF-101A-A5F1-02608C9EEBAC',$resetProperty,$true)})
                Wait-SortOrder $reset $true
                Start-Sleep -Milliseconds 500
                $sample=Use-UiView $window {param($view)
                    $beforeTicks=[FileSpacerCpuBench.Counters]::ProcessCpuTicks($processHandle)
                    $beforeCycles=[FileSpacerCpuBench.Counters]::ProcessCycles($processHandle)
                    [void]$view.SortByColumn([guid]'B725F130-47EF-101A-A5F1-02608C9EEBAC',$property,$ascending)
                    $afterCycles=[FileSpacerCpuBench.Counters]::ProcessCycles($processHandle)
                    $afterTicks=[FileSpacerCpuBench.Counters]::ProcessCpuTicks($processHandle)
                    return @{Ticks=$afterTicks-$beforeTicks;Cycles=$afterCycles-$beforeCycles}
                }
                $sortCpuTicks+=$sample.Ticks;$sortCycles+=$sample.Cycles
                Wait-SortOrder $column $ascending
            }
            # Include deferred application work in a fixed tail, not in a wall-time score.
            Start-Sleep -Milliseconds 500
            $threadAfter=$thread.TotalProcessorTime.Ticks
            $cyclesAfter=[FileSpacerCpuBench.Counters]::ProcessCycles($processHandle)
            $cpuAfter=[FileSpacerCpuBench.Counters]::ProcessCpuTicks($processHandle)
            if($repetition-ge0){$rows+=[pscustomobject]@{ExeSHA256=$exeSha;ProviderSHA256=$dllSha;Workload='column-switch';Column=$column;Repetition=$repetition;Sorts=2;ResetSorts=2;Items=$items.Count;ProcessCpuMs=($cpuAfter-$cpuBefore)/10000.0;UiThreadCpuMs=($threadAfter-$threadBefore)/10000.0;ProcessCycles=$cyclesAfter-$cyclesBefore;SynchronousSortCpuMs=$sortCpuTicks/10000.0;SynchronousSortCycles=$sortCycles}}
        }
    }
    $rows|Export-Csv -NoTypeInformation -LiteralPath (Join-Path $env:FS_REGRESSION_RUN 'sort-cpu.csv')
    Close-UiFolder $window
    Assert-Ui ($process.WaitForExit(30000)-and$process.ExitCode-eq0) 'Sort CPU process did not exit normally.'
    @{ExeSHA256=$exeSha;ProviderSHA256=$dllSha;Workload='column-switch';TargetSorts=24;ResetSorts=24;IncludesWarmup=$true;IncludesVerificationAndClose=$true;
        ProcessCpuMs=([FileSpacerCpuBench.Counters]::ProcessCpuTicks($processHandle)-$wholeBefore)/10000.0;
        ProcessCycles=[FileSpacerCpuBench.Counters]::ProcessCycles($processHandle)-$wholeCyclesBefore}|
        ConvertTo-Json|Set-Content -LiteralPath (Join-Path $env:FS_REGRESSION_RUN 'whole-sort-cpu.json') -Encoding UTF8
    Write-Host 'PASS: process CPU for mixed Name/Date/Size sorting; exact primary order and native folder grouping verified.'
}catch{$failure=$_;throw}finally{
    try { Stop-Ui -Failure $failure } finally {
        if(!$registrationExisted-and(Test-Path -LiteralPath $providerKey)){Remove-Item -LiteralPath $providerKey -Recurse -Force}
        if(!$junctionExisted-and[IO.Directory]::Exists($junction)){[IO.Directory]::Delete($junction,$false)}
    }
}
