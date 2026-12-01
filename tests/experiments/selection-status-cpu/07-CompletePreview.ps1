# Test-Category: UI
param([string]$ProjectRoot,[bool]$AutoArrange=$false)
$ErrorActionPreference='Stop'
. (Join-Path $PSScriptRoot '../../../regression/cases/28-apercu-affichage/ViewMenu.ps1')
Add-Type -Path (Join-Path $PSScriptRoot 'CpuCounters.cs')
$failure=$null
function Invoke-CompletePreview {
    $popup=Open-PreviewMenu $window
    [FileSpacerViewMenuTests.MenuUi]::Hover($popup,0)
    Wait-PreviewMode $window @{Mode=1;Size=256}
    Wait-Ui {Use-UiView $window {param($view) $view.SelectedCount-eq5000-and$view.AutoArrange-eq$AutoArrange}} 'complete selection and requested placement in extra-large preview'
    [FileSpacerViewMenuTests.MenuUi]::Hover($popup,2)
    Wait-PreviewMode $window @{Mode=1;Size=48}
    Wait-Ui {Use-UiView $window {param($view) $view.SelectedCount-eq5000-and$view.AutoArrange-eq$AutoArrange}} 'complete selection and requested placement in medium preview'
    [FileSpacerViewMenuTests.MenuUi]::Escape($window)
    Wait-PreviewMenuClosed $window
    Wait-PreviewMode $window @{Mode=1;Size=48}
    Wait-Ui {Use-UiView $window {param($view) $view.SelectedCount-eq5000-and$view.AutoArrange-eq$AutoArrange}} 'complete selection and requested placement after cancellation'
}
try {
    Initialize-Ui 'complete-preview-cpu' -FixtureParent (Join-Path $ProjectRoot 'build')
    Set-UiPreference 'MixedFolderSorting' 0
    Set-UiPreference 'ViewMenuPreviewEnabled' 1
    $folder=New-PreviewFolder 5000
    $window=Open-UiFolder $folder 5000
    Use-UiView $window {param($view) $view.SetViewModeAndIconSize(1,48)}
    Wait-PreviewMode $window @{Mode=1;Size=48}
    Use-UiView $window {param($view) $view.AutoArrange=$AutoArrange}
    Wait-Ui {Use-UiView $window {param($view) $view.Mode-eq1-and$view.AutoArrange-eq$AutoArrange}} 'stable requested icon placement'
    Activate-Ui $window
    [FileSpacerRegression.Native]::Keys($window,0x41,$true,$false)
    Wait-Ui {(Use-UiView $window {param($view) $view.SelectedCount})-eq5000} 'initial complete selection'
    $expected=@(Use-UiView $window {param($view) $view.Selected()}|Sort-Object)-join';'
    $expectedNames=@(0..4999|ForEach-Object {'item-{0:D4}.txt'-f$_}|Sort-Object)-join';'
    Assert-Ui ($expected-ceq$expectedNames) 'Initial selection identities differ from the fixture.'
    $focus=Use-UiView $window {param($view) $view.Focused()}
    Invoke-CompletePreview
    $applicationId=[uint32]0;[void][FileSpacerRegression.Native]::GetWindowThreadProcessId($window,[ref]$applicationId)
    $process=[Diagnostics.Process]::GetProcessById([int]$applicationId);$handle=$process.Handle
    $exe=(Get-FileHash -LiteralPath (Get-TestBuildPath $ProjectRoot)).Hash
    $provider=(Get-FileHash -LiteralPath (Get-TestBuildPath $ProjectRoot 'FileSpacerFolder.dll')).Hash
    $rows=@()
    $wholeCpu=[FileSpacerCpuBench.Counters]::ProcessCpuTicks($handle)
    $wholeCycles=[FileSpacerCpuBench.Counters]::ProcessCycles($handle)
    for($round=0;$round-lt8;++$round){
        $cpu=[FileSpacerCpuBench.Counters]::ProcessCpuTicks($handle)
        $cycles=[FileSpacerCpuBench.Counters]::ProcessCycles($handle)
        Invoke-CompletePreview
        $delta=([FileSpacerCpuBench.Counters]::ProcessCpuTicks($handle)-$cpu)/10000.0
        $cycleDelta=[FileSpacerCpuBench.Counters]::ProcessCycles($handle)-$cycles
        $rows+=[pscustomobject]@{Round=$round;ProcessCpuMs=$delta.ToString('R',[Globalization.CultureInfo]::InvariantCulture);ProcessCycles=$cycleDelta}
    }
    Assert-Ui ((@(Use-UiView $window {param($view) $view.Selected()}|Sort-Object)-join';')-ceq$expected) 'Final selection identities changed.'
    Assert-Ui ((Use-UiView $window {param($view) $view.Focused()})-ceq$focus) 'Focused identity changed.'
    Close-UiFolder $window
    Assert-Ui ($process.WaitForExit(30000)-and$process.ExitCode-eq0) 'Preview workload did not exit normally.'
    [pscustomobject]@{ExeSHA256=$exe;ProviderSHA256=$provider;Items=5000;Rounds=8;AutoArrange=$AutoArrange;HoverModes=@(256,48);IncludesStartupSetupWarmup=$false;IncludesObservationAndClose=$true;ProcessCpuMs=([FileSpacerCpuBench.Counters]::ProcessCpuTicks($handle)-$wholeCpu)/10000.0;ProcessCycles=[FileSpacerCpuBench.Counters]::ProcessCycles($handle)-$wholeCycles}|ConvertTo-Json|Set-Content (Join-Path $env:FS_REGRESSION_RUN 'complete-preview-cpu.json') -Encoding UTF8
    $rows|Export-Csv (Join-Path $env:FS_REGRESSION_RUN 'complete-preview-cpu.csv') -NoTypeInformation -Encoding UTF8
    Write-Host 'PASS: actual application preview/cancellation CPU through normal exit; complete selection and focus preserved.'
}catch{$failure=$_;throw}finally{Stop-Ui -Failure $failure}
