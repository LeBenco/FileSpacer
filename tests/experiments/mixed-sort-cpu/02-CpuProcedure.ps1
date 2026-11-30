# Test-Category: UI
param([string]$ProjectRoot,[switch]$Capacity)
$ErrorActionPreference='Stop'
. (Join-Path $PSScriptRoot '../../../regression/common/Native.ps1')
$test=Build-NativeTest -Name SortProcedureCpu -CaseDirectory $PSScriptRoot -Standard c++14 -Configuration Release -Defines @('STRICT_TYPED_ITEMIDS') -ProductionSources @('MixedFolder.cpp','ShellViewHost.cpp') -CommonControls -Libraries @('Ole32.lib','OleAut32.lib','Shell32.lib','Shlwapi.lib','Uuid.lib','Comctl32.lib','Propsys.lib','Advapi32.lib')
if($env:FS_REGRESSION_PREPARING){return}
$folder=Join-Path $ProjectRoot ('build/sort-procedure-fixture-'+[guid]::NewGuid().ToString('N'))
[void][IO.Directory]::CreateDirectory($folder)
$count=if($Capacity){9000}else{2048}
for($index=0;$index-lt$count;++$index){
    $directory=($index%2)-eq1
    $name=('item-{0:D4}'-f$index)+$(if(!$directory){'.txt'})
    $path=Join-Path $folder $name
    if($directory){[void][IO.Directory]::CreateDirectory($path)}else{[IO.File]::WriteAllBytes($path,(New-Object byte[] (1+(($index*31)%2048))))}
    $date=([datetime]'2020-01-01Z').AddMinutes(($index*73)%2048)
    if($directory){[IO.Directory]::SetLastWriteTimeUtc($path,$date)}else{[IO.File]::SetLastWriteTimeUtc($path,$date)}
}
$key='Registry::HKEY_CURRENT_USER\Software\Classes\CLSID\{E129740C-52FD-4C7B-98AA-9ED6EBF9A604}'
$class='HKCU\Software\Classes\CLSID\{E129740C-52FD-4C7B-98AA-9ED6EBF9A604}'
$existed=Test-Path -LiteralPath $key
$backup=Join-Path $RunDirectory 'provider.reg'
if($existed){& reg.exe export $class $backup /y|Out-Host;if($LASTEXITCODE){throw 'Registry backup failed.'}}
$junction=Join-Path $env:LOCALAPPDATA 'FileSpacer\TestShellView.{E129740C-52FD-4C7B-98AA-9ED6EBF9A604}'
$junctionExisted=Test-Path -LiteralPath $junction
try {
    Copy-Item -LiteralPath (Get-TestBuildPath $ProjectRoot 'FileSpacerFolder.dll') -Destination (Join-Path (Split-Path $test) 'FileSpacerFolder.dll')
    $arguments=@($folder,(Join-Path $RunDirectory 'procedure-cpu.csv'))
    if($Capacity){$arguments+='capacity'}
    Invoke-TestProgram $test $arguments
} finally {
    if(Test-Path -LiteralPath $key){Remove-Item -LiteralPath $key -Recurse -Force}
    if($existed){& reg.exe import $backup|Out-Host;if($LASTEXITCODE){throw 'Registry restore failed.'}}
    if(!$junctionExisted-and[IO.Directory]::Exists($junction)){[IO.Directory]::Delete($junction,$false)}
}
