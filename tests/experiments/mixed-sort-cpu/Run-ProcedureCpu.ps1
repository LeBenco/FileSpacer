param([ValidatePattern('^[A-Za-z0-9_-]+$')][string]$VM='AgentWin11',[switch]$Capacity,
    [ValidatePattern('^[a-fA-F0-9]{7,40}$')][string]$ReferenceRevision='0c06a2be')
$ErrorActionPreference='Stop'
$project=[IO.Path]::GetFullPath((Join-Path $PSScriptRoot '../../..'))
$stage=Join-Path $project 'tests/stress/cases/90-mixed-sort-procedure'
if(Test-Path -LiteralPath $stage){throw 'The procedure staging directory already exists.'}
$written=@()
Push-Location $project
try {
    [void][IO.Directory]::CreateDirectory($stage)
    foreach($name in @('SortProcedureCpu.cpp','02-CpuProcedure.ps1','03-Capacity.ps1')){$target=Join-Path $stage $name;Copy-Item -LiteralPath (Join-Path $PSScriptRoot $name) -Destination $target;$written+=$target}
    $source=(& 'C:/Program Files/Git/bin/bash.exe' -lc ('git show '+$ReferenceRevision+':src/MixedFolderProvider.cpp'))-join"`r`n"
    if($LASTEXITCODE){throw 'Reference source unavailable.'}
    $start=$source.IndexOf('STDMETHODIMP CompareIDs(')
    if($start-lt0){throw 'Reference comparison unavailable.'}
    $begin=$source.IndexOf('{',$start);$depth=0;$end=-1
    for($index=$begin;$index-lt$source.Length;++$index){if($source[$index]-eq'{'){$depth++};if($source[$index]-eq'}'){$depth--;if($depth-eq0){$end=$index;break}}}
    if($end-lt0){throw 'Reference comparison body is incomplete.'}
    $target=Join-Path $stage 'ReferenceCompareBody.inc'
    [IO.File]::WriteAllText($target,$source.Substring($begin,$end-$begin+1)+"`r`n",(New-Object Text.UTF8Encoding($false)));$written+=$target
    $pattern=if($Capacity){'*90-mixed-sort-procedure\03-*'}else{'*90-mixed-sort-procedure\02-*'}
    & powershell.exe -NoProfile -ExecutionPolicy Bypass -File (Join-Path $project 'tests/regression/Run-Regression.ps1') -ProjectRoot $project -VM $VM -Suite Stress -Configuration Release -Pattern $pattern -TimeoutSeconds 900
    $result=$LASTEXITCODE
} finally {
    foreach($file in $written){Remove-Item -LiteralPath $file -Force}
    if((Test-Path -LiteralPath $stage)-and@(Get-ChildItem -LiteralPath $stage -Force).Count-eq0){Remove-Item -LiteralPath $stage}
    Pop-Location
}
exit $result
