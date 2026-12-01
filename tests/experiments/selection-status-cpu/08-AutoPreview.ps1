# Test-Category: UI
param([string]$ProjectRoot)
$ErrorActionPreference='Stop'
. (Join-Path $PSScriptRoot '07-CompletePreview.ps1') -ProjectRoot $ProjectRoot -AutoArrange $true
