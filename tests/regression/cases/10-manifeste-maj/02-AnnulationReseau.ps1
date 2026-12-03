# Test-Category: Internal
param([string]$ProjectRoot=(Resolve-Path (Join-Path $PSScriptRoot '..\..\..\..')).Path)
$ErrorActionPreference='Stop'
. (Join-Path $PSScriptRoot '..\..\common\Native.ps1')
$test=Build-NativeTest -Name UpdateCancellationTests -CaseDirectory $PSScriptRoot -CommonControls -Standard c++14 -ProductionSources @('UpdateManifest.cpp') -Libraries @('Wininet.lib','Ws2_32.lib','Shell32.lib','Shlwapi.lib','Comctl32.lib','Ole32.lib')
Invoke-TestProgram $test
