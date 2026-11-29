param([ValidateSet('Capture','Clicks','Restore')][string]$Scenario='Capture',
    [ValidatePattern('^[a-fA-F0-9]{7,40}$')][string]$ReferenceRevision='3c898417',
    [ValidatePattern('^[A-Za-z0-9_-]+$')][string]$VM='AgentWin10')
$ErrorActionPreference='Stop'
$project=[IO.Path]::GetFullPath((Join-Path $PSScriptRoot '../../..'))
$stage=Join-Path $project 'tests/stress/cases/90-spatial-cpu'
if(Test-Path -LiteralPath $stage){throw 'The owned CPU staging directory already exists.'}
$written=@()
Push-Location $project
try {
    [void][IO.Directory]::CreateDirectory($stage)
    $names=if($Scenario-eq'Capture'){@('CpuCaptureTests.cpp','01-CpuCapture.ps1')}elseif($Scenario-eq'Restore'){@('CpuCaptureTests.cpp','03-CpuRestore.ps1')}else{@('02-CpuClicks.ps1','CpuCounters.cs')}
    foreach($name in $names){$target=Join-Path $stage $name;Copy-Item -LiteralPath (Join-Path $PSScriptRoot $name) -Destination $target;$written+=$target}
    if($Scenario-ne'Clicks'){
        $target=Join-Path $stage 'PlacementTests.cpp'
        Copy-Item -LiteralPath (Join-Path $PSScriptRoot '../reactivity/PlacementTests.cpp') -Destination $target
        $written+=$target
        $reference=& 'C:/Program Files/Git/bin/bash.exe' -lc ('git show '+$ReferenceRevision+':src/ShellViewIcons.cpp')
        if($LASTEXITCODE){throw 'Cannot read the requested reference source.'}
        $target=Join-Path $stage 'CaptureReference.inc'
        [IO.File]::WriteAllText($target,($reference-join"`r`n")+"`r`n",(New-Object Text.UTF8Encoding($false)))
        $written+=$target
    }
    $pattern=if($Scenario-eq'Capture'){'*01-CpuCapture.ps1'}elseif($Scenario-eq'Restore'){'*03-CpuRestore.ps1'}else{'*02-CpuClicks.ps1'}
    if($Scenario-ne'Clicks'){
        & $env:ComSpec /d /c tests.cmd -VM $VM -Suite Stress -Configuration Release -Pattern $pattern -TimeoutSeconds 900
    } else {
        # Compare the already built application identified by its SHA256. In
        # particular, do not rebuild a reference binary with candidate sources.
        & (Join-Path $project 'tests/regression/Run-Regression.ps1') -ProjectRoot $project -VM $VM -Suite Stress -Configuration Release -Pattern $pattern -TimeoutSeconds 900
    }
    $result=$LASTEXITCODE
} finally {
    foreach($file in $written){Remove-Item -LiteralPath $file -Force}
    if(@(Get-ChildItem -LiteralPath $stage -Force).Count-eq0){Remove-Item -LiteralPath $stage}
    Pop-Location
}
exit $result
