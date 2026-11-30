# Test-Category: UI
param([string]$ProjectRoot)
$ErrorActionPreference='Stop'
. (Join-Path $PSScriptRoot '../../../regression/common/EssentialUi.ps1')
Add-Type -Path (Join-Path $PSScriptRoot '../../../regression/common/StatusText.cs') -ReferencedAssemblies @('Accessibility.dll')
Add-Type -Path (Join-Path $PSScriptRoot 'CpuCounters.cs')
$failure=$null;$status=$null
try {
 Initialize-Ui 'status-cpu' -FixtureParent (Join-Path $ProjectRoot 'build')
 Set-UiPreference 'MixedFolderSorting' 0
 $folder=Join-Path $script:UiRoot 'items';[void][IO.Directory]::CreateDirectory($folder)
 for($i=0;$i-lt5000;++$i){[IO.File]::WriteAllText((Join-Path $folder ('item-{0:D5}.txt'-f$i)),('x'*(1+$i%127)))}
 $window=Open-UiFolder $folder 5000
 Activate-Ui $window
 $bars=@([FileSpacerRegression.Native]::Children($window,'msctls_statusbar32')|Where-Object {[FileSpacerRegression.Native]::IsWindowVisible($_)})
 Assert-Ui ($bars.Count-eq1) 'Expected exactly one visible application status bar.'
 $status=New-Object FileSpacerRegression.StatusText($bars[0])
 $applicationId=[uint32]0;[void][FileSpacerRegression.Native]::GetWindowThreadProcessId($window,[ref]$applicationId)
 $process=[Diagnostics.Process]::GetProcessById([int]$applicationId);$handle=$process.Handle
 $exe=(Get-FileHash -LiteralPath (Get-TestBuildPath $ProjectRoot)).Hash
 $provider=(Get-FileHash -LiteralPath (Get-TestBuildPath $ProjectRoot 'FileSpacerFolder.dll')).Hash
 $rows=@()
 $wholeCpu=[FileSpacerCpuBench.Counters]::ProcessCpuTicks($handle)
 $wholeCycles=[FileSpacerCpuBench.Counters]::ProcessCycles($handle)
 foreach($mode in @(@{Name='details';Value=4;Auto=$true},@{Name='icons-auto';Value=1;Auto=$true},@{Name='icons-free';Value=1;Auto=$false})){
  Write-Host ('STEP: changing view mode to '+$mode.Name)
  Use-UiView $window {param($view) $view.SetViewModeAndIconSize($mode.Value,48)}
  Wait-UiViewMode $window $mode.Value 48
  if($mode.Value-eq1){
   Use-UiView $window {param($view) $view.AutoArrange=$mode.Auto}
   Wait-Ui {
    $view=Get-UiView $window
    if($null-eq$view){return $false}
    try{return $view.Mode-eq1-and$view.AutoArrange-eq$mode.Auto}finally{$view.Dispose()}
   } 'requested native arrangement after the view transition'
  }
  for($round=-1;$round-lt6;++$round){
   Use-UiView $window {param($view) $view.Select('item-00000.txt');$view.Focus()}
   Wait-Ui {$status.Matches(5000,1,1)} 'single-selection status before the measured action'
   $cpu=[FileSpacerCpuBench.Counters]::ProcessCpuTicks($handle)
   $cycles=[FileSpacerCpuBench.Counters]::ProcessCycles($handle)
   [FileSpacerRegression.Native]::Keys($window,0x41,$true,$false)
   Wait-Ui {$status.Matches(5000,5000,318120)} 'complete selected count and exact total size'
   $cpu=([FileSpacerCpuBench.Counters]::ProcessCpuTicks($handle)-$cpu)/10000.0
   $cycles=[FileSpacerCpuBench.Counters]::ProcessCycles($handle)-$cycles
   Assert-Ui ((Use-UiView $window {param($view) $view.SelectedCount})-eq5000) 'The actual selection is incomplete.'
   if($round-ge0){$rows+=[pscustomobject]@{Mode=$mode.Name;Round=$round;ProcessCpuMs=$cpu.ToString('R',[Globalization.CultureInfo]::InvariantCulture);ProcessCycles=$cycles;Status=$status.Text}}
  }
 }
 $status.Dispose();$status=$null
 Close-UiFolder $window
 Assert-Ui ($process.WaitForExit(30000)-and$process.ExitCode-eq0) 'CPU workload did not exit normally.'
 [pscustomobject]@{ExeSHA256=$exe;ProviderSHA256=$provider;Items=5000;MeasuredSelections=$rows.Count;IncludesWarmupResetsObservationsAndClose=$true;ProcessCpuMs=([FileSpacerCpuBench.Counters]::ProcessCpuTicks($handle)-$wholeCpu)/10000.0;ProcessCycles=[FileSpacerCpuBench.Counters]::ProcessCycles($handle)-$wholeCycles}|ConvertTo-Json|Set-Content (Join-Path $env:FS_REGRESSION_RUN 'status-app-cpu.json')
 $rows|Export-Csv (Join-Path $env:FS_REGRESSION_RUN 'status-app-cpu.csv') -NoTypeInformation -Encoding UTF8
 Write-Host 'PASS: FileSpacer process CPU, exact status totals and native selected counts.'
}catch{$failure=$_;throw}finally{if($status){$status.Dispose()};Stop-Ui -Failure $failure}
