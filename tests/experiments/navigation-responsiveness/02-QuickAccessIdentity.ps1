# Test-Category: Internal
param([string]$ProjectRoot=(Resolve-Path (Join-Path $PSScriptRoot '..\..\..\..')).Path)
$ErrorActionPreference='Stop'
. (Join-Path $PSScriptRoot '..\..\common\Native.ps1')
$test=Build-NativeTest -Name QuickAccessIdentityTests -CaseDirectory $PSScriptRoot -Standard c++14 -Libraries @('Shell32.lib','Shlwapi.lib','Propsys.lib','Ole32.lib','Uuid.lib')
Invoke-TestProgram $test @()
