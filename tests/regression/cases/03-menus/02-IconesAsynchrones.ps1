# Test-Category: Internal
param([string]$ProjectRoot=(Resolve-Path (Join-Path $PSScriptRoot '..\..\..\..')).Path)
$ErrorActionPreference='Stop'
. (Join-Path $PSScriptRoot '..\..\common\Native.ps1')
$test=Build-NativeTest -Name MenuIconTests -CaseDirectory $PSScriptRoot -ProductionSources @('GDIUtils.cpp') -Standard c++14 -CommonControls -Libraries @('Shell32.lib','Ole32.lib','Gdi32.lib','Comctl32.lib','Uuid.lib')
Invoke-TestProgram $test @()
