param([string]$VM='AgentWin11',[string]$ProjectRoot=(Resolve-Path (Join-Path $PSScriptRoot '..\..\..')).Path,[ValidateSet('Menus','Opens','Replaced','Deleted')][string]$Case='Menus')
$ErrorActionPreference='Stop'
Set-StrictMode -Version 2
function Get-ProbeHash([string]$Path) {
    $stream=[IO.File]::OpenRead($Path)
    $hash=[Security.Cryptography.SHA256]::Create()
    try {return [BitConverter]::ToString($hash.ComputeHash($stream)).Replace('-','')}
    finally {$hash.Dispose();$stream.Dispose()}
}
$ProjectRoot=(Resolve-Path -LiteralPath $ProjectRoot).Path
. (Join-Path $ProjectRoot 'tests\regression\common\Build.ps1')
Assert-ApplicationBuildAvailable -ProjectRoot $ProjectRoot -Configuration Debug
$stage=Join-Path $ProjectRoot 'tests\regression\cases\03-menus\90-AttenteControlee.ps1'
if(Test-Path -LiteralPath $stage){throw 'The staging case already exists.'}
$backup=Join-Path $ProjectRoot ('build\navigation-normal-'+[guid]::NewGuid().ToString('N'))
[void][IO.Directory]::CreateDirectory($backup)
$files=@('FileSpacer.exe','FileSpacerFolder.dll');$hashes=@{}
foreach($name in $files){$from=Join-Path $ProjectRoot ('build\debug\'+$name);$hashes[$name]=Get-ProbeHash $from;Copy-Item -LiteralPath $from -Destination (Join-Path $backup $name)}
$code=1
try {
    foreach($name in $files){Copy-Item -LiteralPath (Join-Path $ProjectRoot ('build\gated-navigation\'+$name)) -Destination (Join-Path $ProjectRoot ('build\debug\'+$name))}
    $probe=if($Case-eq'Menus'){'01-GatedMenus.ps1'}elseif($Case-eq'Opens'){'03-GatedOpens.ps1'}else{'04-ReplacedTarget.ps1'}
    Copy-Item -LiteralPath (Join-Path $PSScriptRoot $probe) -Destination $stage
    if($Case-eq'Deleted'){
        $text=[IO.File]::ReadAllText($stage).Replace("`$Mutation='Rename'","`$Mutation='Delete'")
        [IO.File]::WriteAllText($stage,$text,[Text.UTF8Encoding]::new($false))
    }
    & (Join-Path $ProjectRoot 'tests\regression\Run-Regression.ps1') -ProjectRoot $ProjectRoot -VM $VM -Pattern '03-menus\90-*' -TimeoutSeconds 180
    $code=$LASTEXITCODE
} finally {
    Assert-ApplicationBuildAvailable -ProjectRoot $ProjectRoot -Configuration Debug
    foreach($name in $files){$to=Join-Path $ProjectRoot ('build\debug\'+$name);Copy-Item -LiteralPath (Join-Path $backup $name) -Destination $to;if((Get-ProbeHash $to)-ne$hashes[$name]){throw 'Normal build restoration failed.'}}
    if(Test-Path -LiteralPath $stage){Remove-Item -LiteralPath $stage}
}
exit $code
