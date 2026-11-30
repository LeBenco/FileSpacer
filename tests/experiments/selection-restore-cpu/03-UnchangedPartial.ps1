# Test-Category: UI
param([string]$ProjectRoot)
$ErrorActionPreference='Stop'
. (Join-Path $PSScriptRoot '../../../regression/common/Native.ps1')
. (Join-Path $PSScriptRoot '../../../experiments/reactivity/Fixture.ps1')
$test=Build-NativeTest -Name SelectionRestoreCpu -CaseDirectory $PSScriptRoot -Standard c++14 -ProductionSources @('MixedFolder.cpp','ShellViewHost.cpp','ShellViewIcons.cpp','ShellViewSettings.cpp','ShellViewSelection.cpp','ShellViewOperations.cpp','ShellSelectionDiscovery.cpp','DPI.cpp') -CommonControls -Libraries @('Ole32.lib','OleAut32.lib','Shell32.lib','Shlwapi.lib','Uuid.lib','Comctl32.lib','Gdi32.lib')
$fixture=New-ReactivityFixture $ProjectRoot
try { Invoke-TestProgram $test @($fixture,(Join-Path $env:FS_REGRESSION_RUN 'selection-restore-cpu.csv'),'unchanged-partial') }
finally { Remove-ReactivityFixture $ProjectRoot $fixture }
