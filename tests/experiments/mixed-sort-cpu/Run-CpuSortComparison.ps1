param([Parameter(Mandatory=$true)][string]$ReferenceDirectory,
    [string]$AlternativeDirectory='',
    [ValidatePattern('^[A-Za-z0-9_-]+$')][string]$VM='AgentWin11')
$ErrorActionPreference='Stop'
Import-Module (Join-Path $PSHOME 'Modules/Microsoft.PowerShell.Utility/Microsoft.PowerShell.Utility.psd1') -ErrorAction Stop
$project=[IO.Path]::GetFullPath((Join-Path $PSScriptRoot '../../..'))
$ReferenceDirectory=(Resolve-Path -LiteralPath $ReferenceDirectory).Path
$destination=Join-Path $project 'build/release'
$stage=Join-Path $project 'tests/stress/cases/90-mixed-sort-cpu'
$run=Join-Path $project ('build/mixed-sort-cpu-'+[guid]::NewGuid().ToString('N'))
if(Get-Process FileSpacer -ErrorAction SilentlyContinue|Where-Object {$_.Path-and$_.Path.StartsWith($destination+'\',[StringComparison]::OrdinalIgnoreCase)}){throw 'Close the worktree Release application before replacing its artifacts.'}
if(Test-Path -LiteralPath $stage){throw 'The CPU staging directory already exists.'}
$artifacts=@('FileSpacer.exe','FileSpacerFolder.dll')
$directories=@($ReferenceDirectory,$destination)
if($AlternativeDirectory){$AlternativeDirectory=(Resolve-Path -LiteralPath $AlternativeDirectory).Path;$directories+=$AlternativeDirectory}
foreach($directory in $directories){
    foreach($name in $artifacts){if(!(Test-Path -LiteralPath (Join-Path $directory $name))){throw ('Missing comparison artifact: '+$directory+'/'+$name)}}
}
$different=@($artifacts|Where-Object {(Get-FileHash -LiteralPath (Join-Path $ReferenceDirectory $_)).Hash-ne(Get-FileHash -LiteralPath (Join-Path $destination $_)).Hash})
if(!$different.Count){throw 'Reference and candidate application/provider pairs are identical.'}
$sequence=if($AlternativeDirectory){@('reference','alternative','candidate','candidate','alternative','reference')}else{@('reference','candidate','candidate','reference')}
foreach($arm in @($sequence|Select-Object -Unique)){
    $snapshot=Join-Path $run $arm;[void][IO.Directory]::CreateDirectory($snapshot)
    $source=if($arm-eq'reference'){$ReferenceDirectory}elseif($arm-eq'alternative'){$AlternativeDirectory}else{$destination}
    foreach($name in $artifacts){Copy-Item -LiteralPath (Join-Path $source $name) -Destination (Join-Path $snapshot $name)}
}
$written=@()
try {
    [void][IO.Directory]::CreateDirectory($stage)
    foreach($name in @('01-CpuSort.ps1','CpuCounters.cs')){
        $source=if($name-eq'CpuCounters.cs'){Join-Path $PSScriptRoot '../spatial-cpu/CpuCounters.cs'}else{Join-Path $PSScriptRoot $name}
        $target=Join-Path $stage $name;Copy-Item -LiteralPath $source -Destination $target;$written+=$target
    }
    $index=0
    foreach($arm in $sequence){
        foreach($name in $artifacts){Copy-Item -LiteralPath (Join-Path $run ($arm+'/'+$name)) -Destination (Join-Path $destination $name)}
        $log=Join-Path $run ($index.ToString()+'-'+$arm+'.log')
        & powershell.exe -NoProfile -ExecutionPolicy Bypass -File (Join-Path $project 'tests/regression/Run-Regression.ps1') -ProjectRoot $project -VM $VM -Suite Stress -Configuration Release -Pattern '*90-mixed-sort-cpu\01-*' -TimeoutSeconds 900 *> $log
        if($LASTEXITCODE){throw ('CPU comparison failed: '+$log)}
        $index++
    }
} finally {
    foreach($name in $artifacts){Copy-Item -LiteralPath (Join-Path $run ('candidate/'+$name)) -Destination (Join-Path $destination $name)}
    foreach($file in $written){Remove-Item -LiteralPath $file -Force}
    if((Test-Path -LiteralPath $stage)-and@(Get-ChildItem -LiteralPath $stage -Force).Count-eq0){Remove-Item -LiteralPath $stage}
}
Write-Host ('CPU comparison logs and binary snapshots: '+$run)
