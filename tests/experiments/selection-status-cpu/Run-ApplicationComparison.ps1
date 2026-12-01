param([Parameter(Mandatory=$true)][string]$ReferenceDirectory,
    [string]$AlternativeDirectory='',
    [ValidatePattern('^[A-Za-z0-9_-]+$')][string]$VM='AgentWin11',
    [ValidateSet('Workload','Procedure','Details','Clicks','Sort','Preview','AutoPreview')][string]$Scenario='Workload',
    [string]$CandidateDirectory='')
$ErrorActionPreference='Stop'
Import-Module (Join-Path $PSHOME 'Modules/Microsoft.PowerShell.Utility/Microsoft.PowerShell.Utility.psd1') -ErrorAction Stop
$project=[IO.Path]::GetFullPath((Join-Path $PSScriptRoot '../../..'))
$ReferenceDirectory=(Resolve-Path -LiteralPath $ReferenceDirectory).Path
$destination=Join-Path $project 'build/release'
$candidateSource=if($CandidateDirectory){(Resolve-Path -LiteralPath $CandidateDirectory).Path}else{$destination}
$stage=Join-Path $project 'tests/stress/cases/97-selection-status-app-cpu'
$prefix=if($Scenario-eq'AutoPreview'){'build/combined-auto-preview-cpu-'}elseif($Scenario-eq'Preview'){'build/selection-proof-preview-cpu-'}elseif($Scenario-in@('Clicks','Sort')){'build/combined-'+$Scenario.ToLowerInvariant()+'-cpu-'}elseif($Scenario-eq'Workload'){'build/selection-status-app-cpu-'}elseif($Scenario-eq'Procedure'){'build/selection-status-procedure-cpu-'}else{'build/selection-status-details-cpu-'}
$run=Join-Path $project ($prefix+[guid]::NewGuid().ToString('N'))
if($Scenario-eq'Procedure'-and[IO.File]::ReadAllText((Join-Path $project 'src/FolderWindow.h'))-notmatch'TIMER_UPDATE_SELECTION\s*=\s*1\s*,'){throw 'The owned selection timer identifier changed.'}
$case=if($Scenario-eq'AutoPreview'){'08-AutoPreview.ps1'}elseif($Scenario-eq'Preview'){'07-CompletePreview.ps1'}elseif($Scenario-eq'Clicks'){'02-CpuClicks.ps1'}elseif($Scenario-eq'Sort'){'01-CpuSort.ps1'}elseif($Scenario-eq'Workload'){'03-ApplicationCpu.ps1'}elseif($Scenario-eq'Procedure'){'05-StatusProcedure.ps1'}else{'06-DetailsWorkload.ps1'}
$caseSource=if($Scenario-eq'Clicks'){Join-Path $PSScriptRoot '../spatial-cpu'}elseif($Scenario-eq'Sort'){Join-Path $PSScriptRoot '../mixed-sort-cpu'}else{$PSScriptRoot}
$pattern='*97-selection-status-app-cpu\'+$case
. (Join-Path $project 'tests/regression/common/Build.ps1')
Assert-ApplicationBuildAvailable -ProjectRoot $project -Configuration Release
if(Test-Path -LiteralPath $stage){throw 'The CPU staging directory already exists.'}
$artifacts=@('FileSpacer.exe','FileSpacerFolder.dll')
$directories=@($ReferenceDirectory,$candidateSource,$destination)
if($AlternativeDirectory){$AlternativeDirectory=(Resolve-Path -LiteralPath $AlternativeDirectory).Path;$directories+=$AlternativeDirectory}
foreach($directory in $directories){
    foreach($name in $artifacts){if(!(Test-Path -LiteralPath (Join-Path $directory $name))){throw ('Missing comparison artifact: '+$directory+'/'+$name)}}
}
$different=@($artifacts|Where-Object {(Get-FileHash -LiteralPath (Join-Path $ReferenceDirectory $_)).Hash-ne(Get-FileHash -LiteralPath (Join-Path $candidateSource $_)).Hash})
if(!$different.Count){throw 'Reference and candidate application/provider pairs are identical.'}
$sequence=if($AlternativeDirectory){@('reference','alternative','candidate','candidate','alternative','reference')}else{@('reference','candidate','candidate','reference')}
foreach($arm in @($sequence|Select-Object -Unique)){
    $snapshot=Join-Path $run $arm;[void][IO.Directory]::CreateDirectory($snapshot)
    $source=if($arm-eq'reference'){$ReferenceDirectory}elseif($arm-eq'alternative'){$AlternativeDirectory}else{$candidateSource}
    foreach($name in $artifacts){Copy-Item -LiteralPath (Join-Path $source $name) -Destination (Join-Path $snapshot $name)}
}
$restore=Join-Path $run 'restore';[void][IO.Directory]::CreateDirectory($restore)
foreach($name in $artifacts){Copy-Item -LiteralPath (Join-Path $destination $name) -Destination (Join-Path $restore $name)}
$written=@()
try {
    [void][IO.Directory]::CreateDirectory($stage)
    $files=@($case,'CpuCounters.cs')
    if($Scenario-eq'AutoPreview'){$files+='07-CompletePreview.ps1'}
    foreach($name in $files){
        $source=if($name-eq'CpuCounters.cs'){Join-Path $PSScriptRoot '../spatial-cpu/CpuCounters.cs'}else{Join-Path $caseSource $name}
        $target=Join-Path $stage $name;Copy-Item -LiteralPath $source -Destination $target;$written+=$target
    }
    $index=0
    foreach($arm in $sequence){
        foreach($name in $artifacts){Copy-Item -LiteralPath (Join-Path $run ($arm+'/'+$name)) -Destination (Join-Path $destination $name)}
        $log=Join-Path $run ($index.ToString()+'-'+$arm+'.log')
        & powershell.exe -NoProfile -ExecutionPolicy Bypass -File (Join-Path $project 'tests/regression/Run-Regression.ps1') -ProjectRoot $project -VM $VM -Suite Stress -Configuration Release -Pattern $pattern -TimeoutSeconds 900 *> $log
        if($LASTEXITCODE){throw ('CPU comparison failed: '+$log)}
        $index++
    }
} finally {
    foreach($name in $artifacts){Copy-Item -LiteralPath (Join-Path $restore $name) -Destination (Join-Path $destination $name)}
    foreach($file in $written){Remove-Item -LiteralPath $file -Force}
    if((Test-Path -LiteralPath $stage)-and@(Get-ChildItem -LiteralPath $stage -Force).Count-eq0){Remove-Item -LiteralPath $stage}
}
Write-Host ('CPU comparison logs and binary snapshots: '+$run)
