param([ValidateSet('AgentWin10','AgentWin11')][string]$VM='AgentWin11',
    [string]$ProjectRoot=(Resolve-Path (Join-Path $PSScriptRoot '..\..\..')).Path)
$ErrorActionPreference='Stop'
$names=@('MenuProbeControl.h','MenuStallHandler.cpp','ShellMenuApartmentProbe.cpp')
$folder=Join-Path $ProjectRoot 'tests\regression\cases\03-menus'
$script=Join-Path $folder '90-ApartmentOwnership.ps1'
$targets=@($script)+@($names|ForEach-Object{Join-Path $folder $_})
foreach($target in $targets){if(Test-Path -LiteralPath $target){throw ('Staging target exists: '+$target)}}
try {
    foreach($name in $names){Copy-Item -LiteralPath (Join-Path $PSScriptRoot $name) -Destination (Join-Path $folder $name)}
    Copy-Item -LiteralPath (Join-Path $PSScriptRoot '01-ApartmentOwnership.ps1') -Destination $script
    & (Join-Path $ProjectRoot 'tests\regression\Run-Regression.ps1') -ProjectRoot $ProjectRoot -VM $VM -Pattern '03-menus\90-*' -TimeoutSeconds 300
    $code=$LASTEXITCODE
} finally {
    foreach($target in $targets){if(Test-Path -LiteralPath $target){Remove-Item -LiteralPath $target}}
}
exit $code
