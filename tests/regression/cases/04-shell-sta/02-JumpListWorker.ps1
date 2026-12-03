# Test-Category: Internal
param([string]$ProjectRoot=(Resolve-Path (Join-Path $PSScriptRoot '..\..\..\..')).Path)
$ErrorActionPreference='Stop'
. (Join-Path $PSScriptRoot '..\..\common\Native.ps1')
$test=Build-NativeTest -Name JumpListWorkerTests -CaseDirectory $PSScriptRoot -Extract JumpLists -Standard c++14 -Libraries @('Shlwapi.lib','Ole32.lib')
Invoke-TestProgram $test
