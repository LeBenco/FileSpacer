param([Parameter(Mandatory=$true)][string]$ReferenceDirectory,
    [string]$CandidateDirectory='', [ValidatePattern('^[A-Za-z0-9_-]+$')][string]$VM='AgentWin10')
$ErrorActionPreference='Stop'
$project=[IO.Path]::GetFullPath((Join-Path $PSScriptRoot '../../..'))
if(Get-Process FileSpacer -ErrorAction SilentlyContinue){throw 'Close FileSpacer before preparing the CPU comparison.'}
if(!$CandidateDirectory){$CandidateDirectory=Join-Path $project 'build/release'}
$ReferenceDirectory=(Resolve-Path -LiteralPath $ReferenceDirectory).Path
$CandidateDirectory=(Resolve-Path -LiteralPath $CandidateDirectory).Path
$destination=Join-Path $project 'build/release'
$run=Join-Path $project ('build/spatial-cpu-'+[Guid]::NewGuid().ToString('N'))
foreach($directory in @($ReferenceDirectory,$CandidateDirectory,$destination)){
    foreach($name in @('FileSpacer.exe','FileSpacerFolder.dll')){
        if(!(Test-Path -LiteralPath (Join-Path $directory $name))){throw ('Missing comparison artifact: '+$directory+'/'+$name)}
    }
}
$before=(Get-FileHash -LiteralPath (Join-Path $ReferenceDirectory 'FileSpacer.exe')).Hash
$after=(Get-FileHash -LiteralPath (Join-Path $CandidateDirectory 'FileSpacer.exe')).Hash
if($before-eq$after){throw 'Reference and candidate executables are identical.'}
[void][IO.Directory]::CreateDirectory($run)
foreach($arm in @('reference','candidate','restore')){[void][IO.Directory]::CreateDirectory((Join-Path $run $arm))}
foreach($name in @('FileSpacer.exe','FileSpacerFolder.dll')){
    Copy-Item -LiteralPath (Join-Path $ReferenceDirectory $name) -Destination (Join-Path $run ('reference/'+$name))
    Copy-Item -LiteralPath (Join-Path $CandidateDirectory $name) -Destination (Join-Path $run ('candidate/'+$name))
    Copy-Item -LiteralPath (Join-Path $destination $name) -Destination (Join-Path $run ('restore/'+$name))
}
Push-Location $project
try {
    $index=0
    foreach($arm in @('reference','candidate','candidate','reference')){
        foreach($name in @('FileSpacer.exe','FileSpacerFolder.dll')){
            Copy-Item -LiteralPath (Join-Path $run ($arm+'/'+$name)) -Destination (Join-Path $destination $name)
        }
        $log=Join-Path $run ($index.ToString()+'-'+$arm+'.log')
        & powershell.exe -NoProfile -ExecutionPolicy Bypass -File (Join-Path $PSScriptRoot 'Run-CpuComparison.ps1') -Scenario Clicks -VM $VM *> $log
        if($LASTEXITCODE){throw ('CPU comparison failed: '+$log)}
        $index++
    }
} finally {
    foreach($name in @('FileSpacer.exe','FileSpacerFolder.dll')){
        Copy-Item -LiteralPath (Join-Path $run ('restore/'+$name)) -Destination (Join-Path $destination $name)
    }
    Pop-Location
}
Write-Host ('CPU comparison logs and binary snapshots: '+$run)
