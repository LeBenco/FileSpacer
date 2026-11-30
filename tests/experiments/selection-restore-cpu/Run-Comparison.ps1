param([ValidatePattern('^[a-fA-F0-9]{7,40}$')][string]$ReferenceRevision='22ffd8bd',
    [ValidatePattern('^[A-Za-z0-9_-]+$')][string]$VM='AgentWin11',
    [ValidateSet('Restore','UnchangedAll','UnchangedPartial')][string]$Scenario='Restore')
$ErrorActionPreference='Stop'
$project=[IO.Path]::GetFullPath((Join-Path $PSScriptRoot '../../..'))
$stage=Join-Path $project 'tests/stress/cases/98-selection-restore-cpu'
if(Test-Path -LiteralPath $stage){throw 'CPU staging directory already exists.'}
$written=@()
$case=if($Scenario-eq'UnchangedAll'){'02-UnchangedAll.ps1'}elseif($Scenario-eq'UnchangedPartial'){'03-UnchangedPartial.ps1'}else{'01-SelectionRestore.ps1'}
Push-Location $project
try {
    [void][IO.Directory]::CreateDirectory($stage)
    foreach($name in @('SelectionRestoreCpu.cpp',$case)) {
        $target=Join-Path $stage $name
        Copy-Item -LiteralPath (Join-Path $PSScriptRoot $name) -Destination $target
        $written+=$target
    }
    $target=Join-Path $stage 'PlacementTests.cpp'
    Copy-Item -LiteralPath (Join-Path $PSScriptRoot '../reactivity/PlacementTests.cpp') -Destination $target
    $written+=$target
    $reference=& 'C:/Program Files/Git/bin/bash.exe' -lc ('git show '+$ReferenceRevision+':src/ShellViewSelection.cpp')
    if($LASTEXITCODE){throw 'Cannot read reference source.'}
    $target=Join-Path $stage 'SelectionReference.inc'
    [IO.File]::WriteAllText($target,($reference-join"`r`n")+"`r`n",(New-Object Text.UTF8Encoding($false)))
    $written+=$target
    & $env:ComSpec /d /c tests.cmd -VM $VM -Suite Stress -Configuration Release -Pattern ('*98-selection-restore-cpu\'+$case) -TimeoutSeconds 900
    $result=$LASTEXITCODE
} finally {
    foreach($file in $written){Remove-Item -LiteralPath $file -Force}
    if(@(Get-ChildItem -LiteralPath $stage -Force).Count-eq0){Remove-Item -LiteralPath $stage}
    Pop-Location
}
exit $result
