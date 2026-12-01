param([ValidateSet('AgentWin10','AgentWin11')][string]$VM='AgentWin11',
    [ValidateSet('Apartment','Popup','Application','ApplicationQuick','ApplicationExit','Attributes','VerbFailure')][string]$Case='Apartment',
    [string]$ProjectRoot=(Resolve-Path (Join-Path $PSScriptRoot '..\..\..')).Path)
$ErrorActionPreference='Stop'
$names=if($Case-eq'Attributes'){@('KeyboardMenuUi.cs')}else{@('MenuProbeControl.h','MenuStallHandler.cpp','ShellMenuApartmentProbe.cpp')}
$folder=Join-Path $ProjectRoot 'tests\regression\cases\03-menus'
$script=Join-Path $folder $(if($Case-eq'Attributes'){'93-NativeOwnerAttributes.ps1'}else{'90-ApartmentOwnership.ps1'})
$targets=@($script)+@($names|ForEach-Object{Join-Path $folder $_})
foreach($target in $targets){if(Test-Path -LiteralPath $target){throw ('Staging target exists: '+$target)}}
try {
    foreach($name in $names){Copy-Item -LiteralPath (Join-Path $PSScriptRoot $name) -Destination (Join-Path $folder $name)}
    $probe=if($Case-eq'VerbFailure'){'05-VerbFailure.ps1'}elseif($Case-eq'Attributes'){'04-NativeOwnerAttributes.ps1'}elseif($Case-like'Application*'){'03-ApplicationStalls.ps1'}elseif($Case-eq'Popup'){'02-PopupOwnership.ps1'}else{'01-ApartmentOwnership.ps1'}
    Copy-Item -LiteralPath (Join-Path $PSScriptRoot $probe) -Destination $script
    if($Case-eq'ApplicationQuick'){
        $text=[IO.File]::ReadAllText($script).Replace('$quickAccess = $false # Run-Probe','$quickAccess = $true # Run-Probe')
        [IO.File]::WriteAllText($script,$text,(New-Object Text.UTF8Encoding($false)))
    }
    if($Case-eq'ApplicationExit'){
        $text=[IO.File]::ReadAllText($script).Replace('$exitDuringPreparation = $false # Run-Probe','$exitDuringPreparation = $true # Run-Probe')
        [IO.File]::WriteAllText($script,$text,(New-Object Text.UTF8Encoding($false)))
    }
    $pattern=if($Case-eq'Attributes'){'03-menus\93-*'}else{'03-menus\90-*'}
    & (Join-Path $ProjectRoot 'tests\regression\Run-Regression.ps1') -ProjectRoot $ProjectRoot -VM $VM -Pattern $pattern -TimeoutSeconds 300
    $code=$LASTEXITCODE
} finally {
    foreach($target in $targets){if(Test-Path -LiteralPath $target){Remove-Item -LiteralPath $target}}
}
exit $code
