# Test-Category: UI
param([string]$ProjectRoot)
$ErrorActionPreference='Stop'
. (Join-Path $PSScriptRoot '../../../regression/common/EssentialUi.ps1')
. (Join-Path $PSScriptRoot '../../../regression/common/SearchUi.ps1')
Add-Type -Path (Join-Path $PSScriptRoot 'CpuCounters.cs')
Add-Type -Path (Join-Path $PSScriptRoot 'FilterEnumeration.cs')
$failure=$null
$enumeration=$null
try {
 Initialize-Ui 'filter-cpu' -FixtureParent (Join-Path $ProjectRoot 'build')
 Set-UiPreference 'LiveNameSearch' 1
 Set-UiPreference 'MixedFolderSorting' 0
 $folder=Join-Path $script:UiRoot 'items';[void][IO.Directory]::CreateDirectory($folder)
 $names=@()
 for($i=0;$i-lt1024;++$i){$name=('item-{0:D4}'-f$i)+$(if($i%2-eq0){'.txt'});$path=Join-Path $folder $name;if($i%2){[void][IO.Directory]::CreateDirectory($path)}else{[IO.File]::WriteAllText($path,'fixture')};$names+=$name}
 $window=Open-UiFolder $folder $names.Count
 Use-UiView $window {param($view) $view.SetViewModeAndIconSize(4,48)}
 $edit=Get-UiSearchEdit $window
 $enumeration=Use-UiView $window {param($view) New-Object FileSpacerFilterCpu.FilterEnumeration($view.ViewInterface([guid]'000214e3-0000-0000-c000-000000000046'))}
 $applicationId=[uint32]0;[void][FileSpacerRegression.Native]::GetWindowThreadProcessId($window,[ref]$applicationId)
 $process=[Diagnostics.Process]::GetProcessById([int]$applicationId);$handle=$process.Handle
 $exe=(Get-FileHash -LiteralPath (Get-TestBuildPath $ProjectRoot)).Hash
 $dll=(Get-FileHash -LiteralPath (Get-TestBuildPath $ProjectRoot 'FileSpacerFolder.dll')).Hash
 $before=[FileSpacerCpuBench.Counters]::ProcessCpuTicks($handle)
 $cycles=[FileSpacerCpuBench.Counters]::ProcessCycles($handle)
 $queries=@('i','it','ite','item','item-','item-0','item-00','*.txt','item-01','absent','')
 $observations=@()
 for($round=0;$round-lt3;++$round){foreach($query in $queries){
  $expected=@($names|Where-Object {if(!$query){$true}elseif($query.Contains('*')){$_-like$query}else{$_.IndexOf($query,[StringComparison]::OrdinalIgnoreCase)-ge0}}|Sort-Object)
  $baseline=$enumeration.Serial
  $queryCpu=[FileSpacerCpuBench.Counters]::ProcessCpuTicks($handle)
  $queryCycles=[FileSpacerCpuBench.Counters]::ProcessCycles($handle)
  [FileSpacerRegression.Native]::SetText($edit,$query)
  Wait-Ui {
   [void](Use-UiView $window {param($view) $view.Count})
   return $enumeration.Serial-gt$baseline
  } ('public enumeration completion for '+$query)
  $queryCpu=([FileSpacerCpuBench.Counters]::ProcessCpuTicks($handle)-$queryCpu)/10000.0
  $queryCycles=[FileSpacerCpuBench.Counters]::ProcessCycles($handle)-$queryCycles
  Wait-Ui {
   $actual=@(Use-UiView $window {param($view) $view.OrderedNames()}|Sort-Object)
   return ($actual-join'|')-ceq($expected-join'|')
  } ('exact filtered identities for '+$query)
  $observations+=[pscustomobject]@{Round=$round;Query=$query;Expected=$expected.Count;Before=$baseline;After=$enumeration.Serial;EnumerationCpuMs=$queryCpu;EnumerationCycles=$queryCycles}
 }}
 $enumeration.Dispose();$enumeration=$null
 Close-UiFolder $window
 Assert-Ui ($process.WaitForExit(30000)-and$process.ExitCode-eq0) 'Filter CPU process did not exit normally.'
 [pscustomobject]@{ExeSHA256=$exe;ProviderSHA256=$dll;Items=$names.Count;Queries=$observations.Count;IncludesExactObservations=$true;IncludesClose=$true;ProcessCpuMs=([FileSpacerCpuBench.Counters]::ProcessCpuTicks($handle)-$before)/10000.0;ProcessCycles=[FileSpacerCpuBench.Counters]::ProcessCycles($handle)-$cycles;EnumerationCpuMs=($observations|Measure-Object EnumerationCpuMs -Sum).Sum;EnumerationCycles=($observations|Measure-Object EnumerationCycles -Sum).Sum}|ConvertTo-Json|Set-Content (Join-Path $env:FS_REGRESSION_RUN 'filter-app-cpu.json')
 $observations|Export-Csv (Join-Path $env:FS_REGRESSION_RUN 'observations.csv') -NoTypeInformation
 Write-Host 'PASS: exact application filter results and process CPU through normal exit.'
}catch{$failure=$_;throw}finally{if($enumeration){$enumeration.Dispose()};Stop-Ui -Failure $failure}
