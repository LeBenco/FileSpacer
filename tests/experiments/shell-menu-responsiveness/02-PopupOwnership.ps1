# Test-Category: UI
param([string]$ProjectRoot=(Resolve-Path (Join-Path $PSScriptRoot '..\..\..')).Path)
$ErrorActionPreference='Stop'
. (Join-Path $ProjectRoot 'tests\regression\common\Native.ps1')
$handler=Build-NativeTest -Name MenuStallHandler -CaseDirectory $PSScriptRoot -DynamicLibrary -Standard c++14 -Libraries @('Shell32.lib','Shlwapi.lib','Ole32.lib','Uuid.lib')
$probe=Build-NativeTest -Name ShellMenuApartmentProbe -CaseDirectory $PSScriptRoot -Standard c++14 -Libraries @('Shell32.lib','Shlwapi.lib','Ole32.lib','Uuid.lib','Advapi32.lib')
$classKey='Software\Classes\CLSID\{D10631CB-A856-49DA-B4B3-0C6BD51E577E}'
$existing=[Microsoft.Win32.Registry]::CurrentUser.OpenSubKey($classKey)
if($null-ne$existing){$existing.Dispose();throw 'The private probe class already exists.'}
$keys=@($classKey)
try {
    foreach($arm in @(2)){
        foreach($phase in 2..3){
        foreach($ownerMode in 1..2){
            $token=[Guid]::NewGuid().ToString('D')
            $keys+=@(('Software\Classes\.fspmenuprobe-'+$token),('Software\Classes\FileSpacer.MenuStallProbe.'+$token))
            $prefix=Join-Path $RunDirectory ('probe-arm'+$arm+'-phase'+$phase+'-mode'+$ownerMode)
            $job=Start-RecordedProcess -Executable $probe -Arguments (Join-ProcessArguments @($handler,$RunDirectory,[string]$arm,[string]$phase,$token,[string]$ownerMode)) -OutputPath ($prefix+'.stdout.log') -ErrorPath ($prefix+'.stderr.log')
            try {
                $finished=$job.Process.WaitForExit(60000)
                if(!$finished){Stop-TestCaseProcess $job.Process}
                $exitCode=Complete-RecordedProcess $job
                Get-Content -LiteralPath ($prefix+'.stdout.log')
                [Console]::Error.Write([IO.File]::ReadAllText($prefix+'.stderr.log'))
                if(!$finished){throw 'Native ownership probe exceeded its watchdog.'}
                if($exitCode-eq77-and$arm-eq1){Write-Output 'UNAVAILABLE: remaining UI-owned proxy phases were not executed.';break}
                if($exitCode-ne0){throw ('Native ownership probe failed: '+$exitCode)}
            } finally {
                if(!$job.Process.HasExited){Stop-TestCaseProcess $job.Process}
                $job.Process.Dispose()
            }
        }
        }
    }
} finally {
    foreach($key in $keys){[Microsoft.Win32.Registry]::CurrentUser.DeleteSubKeyTree($key,$false)}
    foreach($key in $keys){
        $opened=[Microsoft.Win32.Registry]::CurrentUser.OpenSubKey($key)
        if($null-ne$opened){$opened.Dispose();throw ('Probe registration survived cleanup: '+$key)}
    }
}
