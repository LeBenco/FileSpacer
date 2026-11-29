# Test-Category: UI
param([string]$ProjectRoot)
& (Join-Path $PSScriptRoot '02-CpuProcedure.ps1') -ProjectRoot $ProjectRoot -Capacity
