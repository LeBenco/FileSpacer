param(
    [string]$ProjectRoot=(Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path,
    [ValidateSet('All','Internal','UI')][string]$Category='All',
    [ValidateSet('All','Application','Tools')][string]$Scope='All',
    [ValidateSet('Regression','Stress')][string]$Suite='Regression',
    [ValidateSet('Debug','Release')][string]$Configuration='Debug',
    [switch]$BuildApplication,
    [ValidateSet(0,100,125,150)][int]$DisplayScale=0,
    [string]$Pattern='*',
    [ValidateRange(30,3600)][int]$TimeoutSeconds=300,
    [string]$RunDirectory='',
    [string]$VM='',
    [switch]$CI,
    [switch]$ListOnly,
    [switch]$Prepared
)
$ErrorActionPreference='Stop'
Set-StrictMode -Version 2
. (Join-Path $PSScriptRoot 'common\Process.ps1')
. (Join-Path $PSScriptRoot 'common\Results.ps1')
. (Join-Path $PSScriptRoot 'common\StorageSnapshot.ps1')
$ProjectRoot=(Resolve-Path -LiteralPath $ProjectRoot).Path
if ($CI -and ($VM -or $Prepared -or $env:GITHUB_ACTIONS -ne 'true')) { throw '-CI requires GitHub Actions and cannot be combined with -VM or -Prepared.' }
$preparedSelection=$null
if ($Prepared) { $preparedSelection=Get-Content -LiteralPath (Join-Path $ProjectRoot 'selection.json') -Raw | ConvertFrom-Json }
if ($Prepared -and $preparedSelection.PSObject.Properties['Suite']) {
    if ($PSBoundParameters.ContainsKey('Suite') -and $Suite -ne $preparedSelection.Suite) { throw 'Prepared suite differs from the requested suite.' }
    $Suite=[string]$preparedSelection.Suite
    if ($Suite -notin @('Regression','Stress')) { throw 'Invalid prepared suite.' }
}
if ($Prepared) {
    if($preparedSelection.PSObject.Properties['DisplayScale']){
        $preparedScale=[int]$preparedSelection.DisplayScale
        if($preparedScale -notin @(0,100,125,150)){throw 'Invalid prepared display scale.'}
        if($PSBoundParameters.ContainsKey('DisplayScale') -and $DisplayScale-ne$preparedScale){throw 'Prepared display scale differs from the request.'}
        $DisplayScale=$preparedScale
    }
    if ($BuildApplication) { throw 'A prepared guest run cannot compile the application.' }
    if (!$preparedSelection.PSObject.Properties['Configuration'] -or $preparedSelection.Configuration -notin @('Debug','Release')) { throw 'Invalid prepared build configuration.' }
    if ($PSBoundParameters.ContainsKey('Configuration') -and $Configuration -ne $preparedSelection.Configuration) { throw 'Prepared build configuration differs from the request.' }
    $Configuration=[string]$preparedSelection.Configuration
}
$caseRoot=if($Suite -eq 'Stress'){Join-Path $ProjectRoot 'tests\stress\cases'}else{Join-Path $PSScriptRoot 'cases'}
if($Suite -eq 'Stress' -and !$PSBoundParameters.ContainsKey('TimeoutSeconds')){$TimeoutSeconds=900}
$tests=@(Get-ChildItem -LiteralPath $caseRoot -Recurse -File -Filter '*.ps1' | Where-Object { $_.Name -match '^\d{2}-.+\.ps1$' } | Sort-Object FullName)
$selected=@()
foreach ($test in $tests) {
    $relative=$test.FullName.Substring($caseRoot.Length+1).Replace('/','\')
    if ($Prepared -and $relative -notin $preparedSelection.Cases) { continue }
    if ($relative -notlike $Pattern) { continue }
    $first=Get-Content -LiteralPath $test.FullName -TotalCount 1
    if ($first -notmatch '^# Test-Category: (Internal|UI)$') { throw "Missing test category: $relative" }
    $kind=$Matches[1]
    # The application is the default scope. A case of a development tool declares its own
    # on its second line, and is left out of the runs limited to the application.
    $testScope='Application'
    $second=@(Get-Content -LiteralPath $test.FullName -TotalCount 2)
    if ($second.Count -eq 2 -and $second[1] -match '^# Test-Scope: (Tools)$') { $testScope=$Matches[1] }
    if (($Scope -eq 'All' -or $Scope -eq $testScope) -and ($Category -eq 'All' -or $Category -eq $kind)) {
        $selected+=@{ File=$test; Relative=$relative; Category=$kind; Scope=$testScope }
    }
}
if (!$selected.Count) { throw 'No tests matched the requested category/pattern.' }
if($DisplayScale -and !@($selected|Where-Object Category -eq 'UI').Count){throw 'An explicit display scale requires a UI selection.'}
if ($ListOnly) {
    ConvertTo-Json -InputObject @($selected | ForEach-Object { [pscustomobject]@{Test=$_.Relative;Category=$_.Category;Scope=$_.Scope} })
    exit 0
}
if ($env:OS -ne 'Windows_NT' -or ![Environment]::Is64BitProcess) { throw 'Windows x64 is required.' }
if ($Prepared -and $selected.Count -ne @($preparedSelection.Cases).Count) { throw 'Prepared selection differs from the selected guest cases.' }
if ($Prepared) { $TimeoutSeconds=[int]$preparedSelection.TimeoutSeconds }
$env:FS_REGRESSION_CONFIGURATION=$Configuration
if ($BuildApplication) {
    . (Join-Path $PSScriptRoot 'common\Build.ps1')
    Assert-ApplicationBuildAvailable -ProjectRoot $ProjectRoot -Configuration $Configuration
    & (Join-Path $ProjectRoot 'build.cmd') ($Configuration.ToLowerInvariant())
    if ($LASTEXITCODE -ne 0) { throw ('Application build failed: '+$Configuration) }
}
if ($VM) {
    if ($Prepared) { throw 'A prepared guest run cannot dispatch another VM.' }
    . (Join-Path $PSScriptRoot 'common\Prepare-Client.ps1')
    Invoke-ClientRegression -VM $VM -Selected $selected -TimeoutSeconds $TimeoutSeconds -RunDirectory $RunDirectory -Suite $Suite -Configuration $Configuration -DisplayScale $DisplayScale
    exit $LASTEXITCODE
}
if ($Prepared) { . (Join-Path $PSScriptRoot 'common\Prepared.ps1') }
elseif (!(Get-Command cl.exe -ErrorAction SilentlyContinue)) { throw 'Run tests.cmd or use an x64 MSVC developer prompt.' }
$ui=@($selected | Where-Object { $_.Category -eq 'UI' }).Count -gt 0
if ($ui -and ![Environment]::UserInteractive) { throw 'UI tests require an interactive Windows desktop.' }
if ($ui -and @(Get-Process -Name FileSpacer -ErrorAction SilentlyContinue).Count) { throw 'Close existing FileSpacer processes before running UI tests.' }
if ($ui -and !(Test-Path -LiteralPath (Get-TestBuildPath $ProjectRoot))) { throw ('Build the '+$Configuration+' application with build.cmd '+$Configuration.ToLowerInvariant()+'.') }

if ($RunDirectory) {
    $run=[IO.Path]::GetFullPath($RunDirectory)
    if (Test-Path -LiteralPath $run) { throw 'The requested result directory already exists; previous results will not be overwritten.' }
} else { $run=Join-Path $ProjectRoot ('build\'+$Suite.ToLowerInvariant()+'\'+(Get-Date -Format 'yyyyMMdd-HHmmss')+'-'+[Guid]::NewGuid().ToString('N')) }
[void][IO.Directory]::CreateDirectory($run)
if ($CI) {
    # Reuse the VM package builder, including installer fixtures and the exact
    # selected helpers. Execute on this disposable runner, without Hyper-V.
    . (Join-Path $PSScriptRoot 'common\Prepare-Client.ps1')
    $package=Join-Path $run 'package'
    [void][IO.Directory]::CreateDirectory($package)
    [void](Start-Transcript -LiteralPath (Join-Path $run 'preparation.log'))
    try { New-ClientPackage -Selected $selected -Destination $package -TimeoutSeconds $TimeoutSeconds -Suite $Suite -Configuration $Configuration -DisplayScale $DisplayScale }
    finally { [void](Stop-Transcript) }
    & (Join-Path $PSScriptRoot 'common\Invoke-CIClient.ps1') -Package $package -RunDirectory $run
    exit $LASTEXITCODE
}
$results=New-Object Collections.Generic.List[object]
$testKey='Software\FileSpacer\Test'
$database=Join-Path $env:LOCALAPPDATA 'FileSpacer\folder-state-test.sqlite3'
$backup=Join-Path $run 'saved-test-state'
$registryPrepared=$false; $dbPrepared=$false; $dbComplete=$false; $fatal=$null
$savedRegistry=$null; $movedFiles=New-Object Collections.Generic.List[string]
$originalFiles=@{}
$desktopActivity=$null
$displaySession=$null;$displayResolution=$null;$displayRecord=$null

function Read-RegistryTree([Microsoft.Win32.RegistryKey]$Key) {
    $values=@(); $children=@()
    foreach ($name in $Key.GetValueNames()) {
        $values+=@{Name=$name; Kind=$Key.GetValueKind($name); Value=$Key.GetValue($name,$null,[Microsoft.Win32.RegistryValueOptions]::DoNotExpandEnvironmentNames)}
    }
    foreach ($name in $Key.GetSubKeyNames()) {
        $child=$Key.OpenSubKey($name)
        try { $children+=@{Name=$name; Tree=(Read-RegistryTree $child)} } finally { $child.Dispose() }
    }
    return @{Values=$values; Children=$children}
}
function Write-RegistryTree([Microsoft.Win32.RegistryKey]$Key,$Tree) {
    foreach ($entry in $Tree.Values) { $Key.SetValue($entry.Name,$entry.Value,$entry.Kind) }
    foreach ($entry in $Tree.Children) {
        $child=$Key.CreateSubKey($entry.Name)
        try { Write-RegistryTree $child $entry.Tree } finally { $child.Dispose() }
    }
}
function Write-RegressionProgress($Progress,[string]$Path) {
    $bytes=[Text.Encoding]::UTF8.GetBytes(($Progress|ConvertTo-Json)+[Environment]::NewLine)
    # The CI observer keeps a shared read handle while this snapshot is replaced.
    $stream=[IO.File]::Open($Path,[IO.FileMode]::Create,[IO.FileAccess]::Write,([IO.FileShare]::ReadWrite -bor [IO.FileShare]::Delete))
    try { $stream.Write($bytes,0,$bytes.Length) } finally { $stream.Dispose() }
}
function Initialize-TestPreferences {
    [Microsoft.Win32.Registry]::CurrentUser.DeleteSubKeyTree($testKey,$false)
    $key=[Microsoft.Win32.Registry]::CurrentUser.CreateSubKey($testKey)
    try {
        foreach ($name in @('UpdateCheckEnabled','AdminWarning')) { $key.SetValue($name,0,[Microsoft.Win32.RegistryValueKind]::DWord) }
        $key.SetValue('LastOpenedVersion',2147483647,[Microsoft.Win32.RegistryValueKind]::DWord)
        $key.SetValue('KeepSourceWindowOpen',1,[Microsoft.Win32.RegistryValueKind]::DWord)
    } finally { $key.Dispose() }
}
function Stop-TestApplication {
    # Preflight requires no existing FileSpacer. Clean up only the exact selected
    # executable under test, including its crash-recovery helper processes.
    $image=Get-TestBuildPath $ProjectRoot
    # A helper waits on its parent's exit handle. The main process can have
    # exited successfully before Windows schedules that helper's final exit.
    $deadline=[DateTime]::UtcNow.AddSeconds(5)
    do {
        $owned=@(Get-Process -Name FileSpacer -ErrorAction SilentlyContinue | Where-Object { $_.Path -eq $image })
        if (!$owned.Count) { return }
        if ([DateTime]::UtcNow -ge $deadline) { break }
        Start-Sleep -Milliseconds 100
    } while ($true)
    # Record persistent leftovers before requesting their closure.
    $diagnostics=@()
    foreach ($process in $owned) {
        $entry=[ordered]@{ProcessId=$process.Id; Image=$image; ParentProcessId=$null; CommandLine=$null; QueryError=$null}
        try {
            $details=Get-CimInstance -ClassName Win32_Process -Filter ('ProcessId='+$process.Id) -ErrorAction Stop
            if ($details) { $entry.ParentProcessId=$details.ParentProcessId; $entry.CommandLine=$details.CommandLine }
        } catch { $entry.QueryError=$_.Exception.Message }
        $diagnostics+=[pscustomobject]$entry
    }
    $diagnosticRoot=$run
    if ($env:FS_REGRESSION_RUN) { $diagnosticRoot=$env:FS_REGRESSION_RUN }
    try {
        ConvertTo-Json -InputObject $diagnostics -Depth 4 | Set-Content -LiteralPath (Join-Path $diagnosticRoot 'leftover-processes.json') -Encoding UTF8
    } catch { Write-Warning ('Cannot record leftover processes: '+$_.Exception.Message) }
    $cleanupFailures=New-Object Collections.Generic.List[string]
    foreach ($process in $owned) {
        try {
            if (!$process.HasExited) {
                [void]$process.CloseMainWindow()
                if (!$process.WaitForExit(5000)) { $cleanupFailures.Add("PID $($process.Id) remains running; normal closure required.") }
            }
        } catch { $cleanupFailures.Add($_.Exception.Message) }
        finally { $process.Dispose() }
    }
    $reason="Test left $($owned.Count) FileSpacer process(es) running after the exit grace period; cleanup attempted."
    if ($cleanupFailures.Count) { $reason+=' '+($cleanupFailures -join '; ') }
    throw $reason
}
try {
    if ($ui) {
        Add-Type -Path (Join-Path $PSScriptRoot 'common\DesktopActivity.cs')
        $desktopActivity=New-Object FileSpacerRegression.DesktopActivity
        @{OriginalScreenSaverActive=$desktopActivity.OriginalScreenSaverActive; Suspended=$true} |
            ConvertTo-Json | Set-Content -LiteralPath (Join-Path $run 'desktop-activity.json') -Encoding UTF8
        if($DisplayScale){
            Add-Type -AssemblyName UIAutomationClient
            Add-Type -AssemblyName UIAutomationTypes
            Add-Type -AssemblyName WindowsBase
            Add-Type -Path (Join-Path $PSScriptRoot 'common\DesktopDisplay.cs') -ReferencedAssemblies @([System.Windows.Automation.AutomationElement].Assembly.Location,[System.Windows.Automation.ControlType].Assembly.Location,[System.Windows.Rect].Assembly.Location)
            $originalSize=[FileSpacerRegression.Resolution]::ReadSize()
            $displayRecord=[ordered]@{RequestedPercent=$DisplayScale;OriginalDpi=[FileSpacerRegression.DisplayState]::ReadMonitorDpi();OriginalSize=$originalSize;ActualDpi=$null;RestoredDpi=$null;RestoredSize=$null;SettingsControls=@();Error=$null}
            if($DisplayScale-gt100){$displayResolution=New-Object FileSpacerRegression.Resolution 1600,1200}
            if([FileSpacerRegression.DisplayState]::ReadMonitorDpi()-ne$DisplayScale*96/100){
                $displaySession=New-Object FileSpacerRegression.DisplayScale $true
                if($displaySession.OriginalPercent*96/100-ne$displayRecord.OriginalDpi){throw 'Settings scale disagrees with actual initial DPI.'}
                $displaySession.Set($DisplayScale)
                $displaySession.Hide()
            }
            $displayRecord.ActualDpi=[FileSpacerRegression.DisplayState]::ReadMonitorDpi()
            if($displayRecord.ActualDpi-ne$DisplayScale*96/100){throw 'Actual display DPI differs from the requested scale.'}
            $displayRecord|ConvertTo-Json|Set-Content (Join-Path $run 'display-state.json') -Encoding UTF8
        }
        [void][IO.Directory]::CreateDirectory($backup)
        $key=[Microsoft.Win32.Registry]::CurrentUser.OpenSubKey($testKey)
        if ($key) {
            try { $savedRegistry=Read-RegistryTree $key } finally { $key.Dispose() }
            $savedRegistry | Export-Clixml -LiteralPath (Join-Path $backup 'registry.xml')
        }
        $registryPrepared=$true
        Initialize-TestPreferences
        [void][IO.Directory]::CreateDirectory((Split-Path $database -Parent))
        foreach ($suffix in @('','-wal','-shm')) { $originalFiles[$suffix]=Test-Path -LiteralPath ($database+$suffix) }
        $dbPrepared=$true
        foreach ($suffix in @('','-wal','-shm')) {
            $file=$database+$suffix
            if ($originalFiles[$suffix]) {
                Move-Item -LiteralPath $file -Destination (Join-Path $backup ([IO.Path]::GetFileName($file)))
                $movedFiles.Add($suffix)
            }
        }
        $dbComplete=$true
    }
    foreach ($entry in $selected) {
        $relative=$entry.Relative
        Write-Host "RUN  $relative"
        Write-RegressionProgress @{Expected=$selected.Count;Completed=$results.Count;Current=$relative} (Join-Path $run 'progress.json')
        $relativeDirectory=Join-Path ([IO.Path]::GetDirectoryName($relative)) ([IO.Path]::GetFileNameWithoutExtension($relative))
        $testRun=Join-Path $run $relativeDirectory
        [void][IO.Directory]::CreateDirectory($testRun)
        $env:FS_REGRESSION_RUN=$testRun
        $log=Join-Path $testRun 'output.log'; $errors=Join-Path $testRun 'errors.log'
        $started=Get-Date; $exitCode=-1; $status='FAIL'; $detail=''; $cleanupDetail=''; $collectionDetail=''; $timedOut=$false
        if ($entry.Category -eq 'UI') {
            # Cases are independent. Retaining previous fixtures' taskbar identities
            # makes each Shell CommitList rewrite an ever-growing set of old lists.
            $jumpLists=$testKey+'\JumpLists'
            $key=[Microsoft.Win32.Registry]::CurrentUser.OpenSubKey($jumpLists)
            $previousIdentities=0
            try { if ($key) { $previousIdentities=$key.SubKeyCount } }
            finally { if ($key) { $key.Dispose() } }
            # A preceding case may legitimately apply other gestures or enable
            # Everything. Each UI case gets the same preferences as a lone run.
            Initialize-TestPreferences
            @{RemovedJumpListIdentities=$previousIdentities;Key=$jumpLists;PreferencesReset=$true} | ConvertTo-Json |
                Set-Content -LiteralPath (Join-Path $testRun 'case-fixture.json') -Encoding UTF8
        }
        # Separate PowerShell processes prevent Add-Type and global collisions.
        $arguments='-NoProfile -ExecutionPolicy Bypass -File "'+$entry.File.FullName+'" -ProjectRoot "'+$ProjectRoot+'"'
        if ($Prepared) {
            $env:FS_REGRESSION_CASE=$relative
            $arguments='-NoProfile -ExecutionPolicy Bypass -File "'+(Join-Path $PSScriptRoot 'common\Prepared-Case.ps1')+'" -ProjectRoot "'+$ProjectRoot+'" -Case "'+$relative+'" -Suite '+$Suite
        }
        $job=Start-RecordedProcess -Executable (Join-Path $PSHOME 'powershell.exe') -Arguments $arguments -OutputPath $log -ErrorPath $errors
        $process=$job.Process
        try {
            if (!$process.WaitForExit($TimeoutSeconds*1000)) {
                $timedOut=$true
                Stop-TestCaseProcess $process
                $detail='Timeout'
            } else {
                $exitCode=[int]$process.ExitCode
                if ($exitCode -eq 0) { $status='PASS' }
            }
        } catch { $status='FAIL'; $detail=$_.Exception.Message }
        if ($entry.Category -eq 'UI') {
            try { Stop-TestApplication } catch { $status='FAIL'; $cleanupDetail=$_.Exception.Message }
            $trackingPath=Join-Path $testRun 'application-processes.json'
            if (Test-Path -LiteralPath $trackingPath) {
                try {
                    foreach ($tracked in @((Get-Content -LiteralPath $trackingPath -Raw | ConvertFrom-Json))) {
                        Save-TestApplicationDiagnostics $tracked.ProcessId ([datetime]$tracked.StartedUtc)
                    }
                } catch { Write-Warning ('Cannot collect tracked application diagnostics: '+$_.Exception.Message) }
            }
            try {
                $image=Get-TestBuildPath $ProjectRoot
                $remaining=@(Get-Process -Name FileSpacer -ErrorAction SilentlyContinue | Where-Object { $_.Path -eq $image })
                if($remaining.Count){throw 'Application processes remain before SQLite export.'}
                Copy-TestDatabaseSnapshot $database (Join-Path $testRun 'application-state')
            } catch {
                $status='FAIL'
                $cleanupDetail=(@($cleanupDetail,('SQLite export: '+$_.Exception.Message))|Where-Object{$_}) -join '; '
            }
        }
        try {
            $exitCode=Complete-RecordedProcess $job
        } catch { $status='FAIL'; $collectionDetail=$_.Exception.Message }
        finally { $process.Dispose() }
        $cleanupDetail=(@($cleanupDetail,$collectionDetail) | Where-Object { $_ }) -join '; '
        $outcome=Get-RegressionOutcome $status $exitCode $detail $errors $testRun $cleanupDetail
        $status=$outcome.Status; $detail=$outcome.Detail
        $seconds=((Get-Date)-$started).TotalSeconds
        $results.Add([pscustomobject]@{Test=$relative; Suite=$Suite; Category=$entry.Category; Status=$status; ExitCode=$exitCode; Seconds=[Math]::Round($seconds,2); Detail=$detail; Log=$log; ErrorLog=$errors})
        ConvertTo-Json -InputObject $results -Depth 5 | Set-Content -LiteralPath (Join-Path $run 'results.json') -Encoding UTF8
        Write-Host "$status $relative ($([Math]::Round($seconds,1)) s)"
        if ($detail) { Write-Warning "$relative : $detail" }
        if($timedOut){throw "$relative : timed out; descendants were preserved, so subsequent tests cannot be isolated."}
        if ($entry.Category -eq 'UI') {
            $image=Get-TestBuildPath $ProjectRoot
            $remaining=@(Get-Process -Name FileSpacer -ErrorAction SilentlyContinue | Where-Object { $_.Path -eq $image })
            if ($remaining.Count) {
                throw "$relative : cannot isolate the next test; $($remaining.Count) FileSpacer process(es) still running."
            }
        }
    }
} catch { $fatal=$_.Exception.Message; Write-Warning $fatal }
finally {
    Remove-Item Env:\FS_REGRESSION_RUN -ErrorAction SilentlyContinue
    if ($ui) {
        try { Stop-TestApplication } catch { if (!$fatal) { $fatal=$_.Exception.Message } }
        $image=Get-TestBuildPath $ProjectRoot
        $canRestore=-not @(Get-Process -Name FileSpacer -ErrorAction SilentlyContinue | Where-Object {$_.Path-eq$image}).Count
        if(!$canRestore){
            $restoreError="FileSpacer remains running. Test registry/database restoration deferred; preserved backup: $backup"
            if($fatal){$fatal+='; '+$restoreError}else{$fatal=$restoreError}
            Write-Warning $restoreError
        }
        if ($dbPrepared -and $canRestore) {
            foreach ($suffix in @('','-wal','-shm')) {
                try {
                    $file=$database+$suffix
                    $saved=Join-Path $backup ([IO.Path]::GetFileName($file))
                    if ($dbComplete -or $movedFiles.Contains($suffix)) {
                        if (Test-Path -LiteralPath $file) { Remove-Item -LiteralPath $file -Force }
                    }
                    if ($movedFiles.Contains($suffix)) { Move-Item -LiteralPath $saved -Destination $file }
                } catch { $fatal="Restore test database: $($_.Exception.Message)"; Write-Warning $fatal }
            }
        }
        if ($registryPrepared -and $canRestore) {
            try {
                [Microsoft.Win32.Registry]::CurrentUser.DeleteSubKeyTree($testKey,$false)
                if ($savedRegistry) {
                    $key=[Microsoft.Win32.Registry]::CurrentUser.CreateSubKey($testKey)
                    try { Write-RegistryTree $key $savedRegistry } finally { $key.Dispose() }
                }
            } catch { $fatal="Restore test registry: $($_.Exception.Message)"; Write-Warning $fatal }
        }
        if($displayRecord){
            $displayRecord.Error=$fatal
            if(!$displayRecord.ActualDpi){$displayRecord.SettingsControls=[FileSpacerRegression.DisplayScale]::LastSettingsControls}
            try {
                try {if($displaySession){$displaySession.Dispose()}}
                finally {if($displayResolution){$displayResolution.Dispose()}}
                $displayRecord.RestoredDpi=[FileSpacerRegression.DisplayState]::ReadMonitorDpi()
                $displayRecord.RestoredSize=[FileSpacerRegression.Resolution]::ReadSize()
                if($displayRecord.RestoredDpi-ne$displayRecord.OriginalDpi -or
                        $displayRecord.RestoredSize[0]-ne$displayRecord.OriginalSize[0] -or
                        $displayRecord.RestoredSize[1]-ne$displayRecord.OriginalSize[1]){throw 'Actual display restoration verification failed.'}
            } catch {
                $restoreError='Restore display: '+$_.Exception.Message
                if($fatal){$fatal+='; '+$restoreError}else{$fatal=$restoreError}
                $displayRecord.Error=$fatal
            }
            $displayRecord|ConvertTo-Json|Set-Content (Join-Path $run 'display-state.json') -Encoding UTF8
        }
        if ($desktopActivity) {
            try {
                $desktopActivity.Dispose()
                @{OriginalScreenSaverActive=$desktopActivity.OriginalScreenSaverActive; Restored=$true} |
                    ConvertTo-Json | Set-Content -LiteralPath (Join-Path $run 'desktop-activity.json') -Encoding UTF8
            } catch {
                $restoreError="Restore desktop activity: $($_.Exception.Message)"
                if ($fatal) { $fatal+='; '+$restoreError } else { $fatal=$restoreError }
                Write-Warning $restoreError
            }
        }
    }
}
$summary=Get-RegressionSummary @($results.ToArray()) $selected.Count $fatal
$summary|Add-Member -NotePropertyName Suite -NotePropertyValue $Suite
$summary|Add-Member -NotePropertyName Configuration -NotePropertyValue $Configuration
if($displayRecord){$summary|Add-Member -NotePropertyName DisplayScale -NotePropertyValue ([pscustomobject]$displayRecord)}
ConvertTo-Json -InputObject $results -Depth 5 | Set-Content -LiteralPath (Join-Path $run 'results.json') -Encoding UTF8
$summary | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $run 'summary.json') -Encoding UTF8
Show-RegressionSummary @($results.ToArray()) $summary $run
if ($summary.Status -ne 'PASS') { exit 1 }
exit 0
