# Test-Category: UI
param([string]$ProjectRoot)
$ErrorActionPreference='Stop'
. (Join-Path $PSScriptRoot '../../common/EssentialUi.ps1')
Add-Type -Path (Join-Path $PSScriptRoot '../../common/StatusText.cs') -ReferencedAssemblies @('Accessibility.dll')
$failure=$null;$status=$null
try {
 Initialize-Ui 'status-selection' -FixtureParent (Join-Path $ProjectRoot 'build')
 Set-UiPreference 'MixedFolderSorting' 0
 $mixed=Join-Path $script:UiRoot 'mixed';[void][IO.Directory]::CreateDirectory($mixed)
 for($i=0;$i-lt160;++$i){$size=if($i-eq0){1024}elseif($i-eq1){131072}else{$i+1};[IO.File]::WriteAllText((Join-Path $mixed ('f-{0:D3}.txt'-f$i)),('x'*$size))}
 for($i=0;$i-lt32;++$i){[void][IO.Directory]::CreateDirectory((Join-Path $mixed ('d-{0:D3}'-f$i)))}
 [IO.File]::WriteAllText((Join-Path $mixed 'zero.txt'),'')
 $folders=Join-Path $script:UiRoot 'folders';$zeros=Join-Path $script:UiRoot 'zeros'
 [void][IO.Directory]::CreateDirectory($folders);[void][IO.Directory]::CreateDirectory($zeros)
 for($i=0;$i-lt128;++$i){[void][IO.Directory]::CreateDirectory((Join-Path $folders ('d-{0:D3}'-f$i)));[IO.File]::WriteAllText((Join-Path $zeros ('z-{0:D3}.txt'-f$i)),'')}
 $cases=@(@{Folder=$mixed;Count=193;Bytes=144973;Known=$true;Mixed=$false},
  @{Folder=$folders;Count=128;Bytes=0;Known=$false;Mixed=$false},
  @{Folder=$zeros;Count=128;Bytes=0;Known=$true;Mixed=$false},
  @{Folder=$mixed;Count=193;Bytes=144973;Known=$true;Mixed=$true})
 foreach($case in $cases){
  Set-UiPreference 'MixedFolderSorting' ([int]$case.Mixed)
  $window=Open-UiFolder $case.Folder $case.Count;Activate-Ui $window
  Use-UiView $window {param($view) $view.SetViewModeAndIconSize(4,48)}
  Wait-UiViewMode $window 4 48
  Wait-Ui {
   $view=Get-UiView $window;if($null-eq$view){return $false}
   try{return (($view.FolderClassId-eq[guid]'E129740C-52FD-4C7B-98AA-9ED6EBF9A604')-eq$case.Mixed)}finally{$view.Dispose()}
  } 'requested native or mixed provider'
  $bars=@([FileSpacerRegression.Native]::Children($window,'msctls_statusbar32')|Where-Object {[FileSpacerRegression.Native]::IsWindowVisible($_)})
  Assert-Ui ($bars.Count-eq1) 'Expected one visible status bar.'
  $status=New-Object FileSpacerRegression.StatusText($bars[0])
  Use-UiView $window {param($view) $view.Focus()}
  [FileSpacerRegression.Native]::Keys($window,0x41,$true,$false)
  Wait-Ui {if($case.Known){$status.Matches($case.Count,$case.Count,$case.Bytes)}else{$status.MatchesWithoutSize($case.Count,$case.Count)}} 'exact selected count and size availability'
  Assert-Ui ((Use-UiView $window {param($view) $view.SelectedCount})-eq$case.Count) 'Actual selection differs.'
  if($case.Folder-eq$mixed){
   Use-UiView $window {param($view) $view.Deselect('f-000.txt');$view.Deselect('f-001.txt');$view.Select('f-000.txt',$true)}
   Wait-Ui {$status.Matches(193,192,13901)} 'first partial selection total'
   Use-UiView $window {param($view) $view.Deselect('f-000.txt');$view.Select('f-001.txt',$true)}
   Wait-Ui {$status.Matches(193,192,143949)} 'different total after replacing a selected identity at the same count'
   Use-UiView $window {param($view) $view.Select('f-000.txt')}
   Wait-Ui {$status.Matches(193,1,1024)} 'single-selection fallback'
  }
  Write-Host ('PASS: status folder='+[IO.Path]::GetFileName($case.Folder)+', mixed='+$case.Mixed+', text='+$status.Text)
  $status.Dispose();$status=$null;Close-UiFolder $window
 }
}catch{$failure=$_;throw}finally{if($status){$status.Dispose()};Stop-Ui -Failure $failure}
