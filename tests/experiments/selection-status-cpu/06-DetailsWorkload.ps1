# Test-Category: UI
param([string]$ProjectRoot)
$ErrorActionPreference='Stop'
. (Join-Path $PSScriptRoot '../../../regression/common/EssentialUi.ps1')
Add-Type -Path (Join-Path $PSScriptRoot '../../../regression/common/StatusText.cs') -ReferencedAssemblies @('Accessibility.dll')
Add-Type -Path (Join-Path $PSScriptRoot 'CpuCounters.cs')
$failure=$null;$status=$null
try {
 Initialize-Ui 'status-details-cpu' -FixtureParent (Join-Path $ProjectRoot 'build')
 Set-UiPreference 'MixedFolderSorting' 0
 $folder=Join-Path $script:UiRoot 'items';[void][IO.Directory]::CreateDirectory($folder)
 for($i=0;$i-lt5000;++$i){[IO.File]::WriteAllText((Join-Path $folder ('item-{0:D5}.txt'-f$i)),('x'*(1+$i%127)))}
 $window=Open-UiFolder $folder 5000;Activate-Ui $window
 Use-UiView $window {param($view) $view.SetViewModeAndIconSize(4,48)}
 Wait-UiViewMode $window 4 48
 $bars=@([FileSpacerRegression.Native]::Children($window,'msctls_statusbar32')|Where-Object {[FileSpacerRegression.Native]::IsWindowVisible($_)})
 Assert-Ui ($bars.Count-eq1) 'Expected one application status bar.'
 $status=New-Object FileSpacerRegression.StatusText($bars[0])
 Use-UiView $window {param($view) $view.Select('item-00000.txt');$view.Focus()}
 Wait-Ui {$status.Matches(5000,1,1)} 'single selection before warm-up'
 [FileSpacerRegression.Native]::Keys($window,0x41,$true,$false)
 Wait-Ui {$status.Matches(5000,5000,318120)} 'warm-up exact total'
 $applicationId=[uint32]0;[void][FileSpacerRegression.Native]::GetWindowThreadProcessId($window,[ref]$applicationId)
 $process=[Diagnostics.Process]::GetProcessById([int]$applicationId);$handle=$process.Handle
 $exe=(Get-FileHash -LiteralPath (Get-TestBuildPath $ProjectRoot)).Hash
 $provider=(Get-FileHash -LiteralPath (Get-TestBuildPath $ProjectRoot 'FileSpacerFolder.dll')).Hash
 $rows=@();$wholeCpu=[FileSpacerCpuBench.Counters]::ProcessCpuTicks($handle);$wholeCycles=[FileSpacerCpuBench.Counters]::ProcessCycles($handle)
 for($round=0;$round-lt32;++$round){
  Use-UiView $window {param($view) $view.Select('item-00000.txt');$view.Focus()}
  Wait-Ui {$status.Matches(5000,1,1)} 'exact single-selection reset'
  $cpu=[FileSpacerCpuBench.Counters]::ProcessCpuTicks($handle);$cycles=[FileSpacerCpuBench.Counters]::ProcessCycles($handle)
  [FileSpacerRegression.Native]::Keys($window,0x41,$true,$false)
  Wait-Ui {$status.Matches(5000,5000,318120)} 'exact total after native Ctrl+A'
  $cpu=([FileSpacerCpuBench.Counters]::ProcessCpuTicks($handle)-$cpu)/10000.0;$cycles=[FileSpacerCpuBench.Counters]::ProcessCycles($handle)-$cycles
  Assert-Ui ((Use-UiView $window {param($view) $view.SelectedCount})-eq5000) 'Native selection is incomplete.'
  $rows+=[pscustomobject]@{Round=$round;ProcessCpuMs=$cpu.ToString('R',[Globalization.CultureInfo]::InvariantCulture);ProcessCycles=$cycles;Status=$status.Text}
 }
 $status.Dispose();$status=$null;Close-UiFolder $window
 Assert-Ui ($process.WaitForExit(30000)-and$process.ExitCode-eq0) 'Details workload did not exit normally.'
 [pscustomobject]@{ExeSHA256=$exe;ProviderSHA256=$provider;Items=5000;Selections=32;Mode='Details';IncludesStartupModeChangeWarmup=$false;IncludesResetsObservationsAndClose=$true;ProcessCpuMs=([FileSpacerCpuBench.Counters]::ProcessCpuTicks($handle)-$wholeCpu)/10000.0;ProcessCycles=[FileSpacerCpuBench.Counters]::ProcessCycles($handle)-$wholeCycles}|ConvertTo-Json|Set-Content (Join-Path $env:FS_REGRESSION_RUN 'status-details-cpu.json')
 $rows|Export-Csv (Join-Path $env:FS_REGRESSION_RUN 'status-details-cpu.csv') -NoTypeInformation -Encoding UTF8
 Write-Host 'PASS: complete native Details selection workload through normal exit.'
}catch{$failure=$_;throw}finally{if($status){$status.Dispose()};Stop-Ui -Failure $failure}
