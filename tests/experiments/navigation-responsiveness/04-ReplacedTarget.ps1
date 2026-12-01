# Test-Category: UI
param([string]$ProjectRoot=(Resolve-Path (Join-Path $PSScriptRoot '..\..\..\..')).Path,[ValidateSet('Rename','Delete')][string]$Mutation='Rename')
. (Join-Path $PSScriptRoot '..\..\common\EssentialUi.ps1')
Add-Type -TypeDefinition @'
using System;
using System.Runtime.InteropServices;
public static class FolderOpenProbeState {
    [DllImport("user32.dll", EntryPoint="GetPropW", CharSet=CharSet.Unicode)]
    static extern IntPtr GetProp(IntPtr window, string name);
    public static bool Pending(IntPtr window) {
        return GetProp(window, "FileSpacer.CurrentFolderOpen") != IntPtr.Zero;
    }
}
'@
$failure=$null;$entered=$release=$returned=$failed=$null
$priorGate=$env:FS_TEST_OPEN_GATE;$priorPhase=$env:FS_TEST_OPEN_GATE_PHASE
try {
    Initialize-Ui 'replaced-target' -FixtureParent $RunDirectory
    Set-UiPreference 'KeepSourceWindowOpen' 1
    $prefix='Local\FileSpacer.ReplacedProbe.'+[guid]::NewGuid().ToString('N')
    $entered=New-Object Threading.Semaphore(0,8,($prefix+'.entered'))
    $returned=New-Object Threading.Semaphore(0,8,($prefix+'.returned'))
    $release=New-Object Threading.EventWaitHandle($true,[Threading.EventResetMode]::ManualReset,($prefix+'.release'))
    $failed=New-Object Threading.EventWaitHandle($false,[Threading.EventResetMode]::ManualReset,($prefix+'.failed'))
    $env:FS_TEST_OPEN_GATE=$prefix;$env:FS_TEST_OPEN_GATE_PHASE='cleanup'
    $slot=Join-Path $script:UiRoot 'slot';$retired=Join-Path $script:UiRoot 'retired'
    [void][IO.Directory]::CreateDirectory($slot)
    [IO.File]::WriteAllText((Join-Path $slot 'old.txt'),'old')
    $source=Open-UiFolder $script:UiRoot
    $applicationId=[uint32]0
    [void][FileSpacerRegression.Native]::GetWindowThreadProcessId($source,[ref]$applicationId)
    Activate-Ui $source
    Use-UiView $source {param($view)$view.Select('slot')}
    [void]$release.Reset()
    [FileSpacerRegression.Native]::Keys($source,0x0D,$false,$false)
    Assert-Ui ($entered.WaitOne(15000)) 'Prepared target did not reach COM cleanup.'
    Assert-Ui ([FolderOpenProbeState]::Pending($source)) 'The held owner request is missing.'
    $allowed=[IO.Path]::GetFullPath($script:UiRoot).TrimEnd('\')+'\'
    foreach($path in @($slot,$retired)){Assert-Ui ([IO.Path]::GetFullPath($path).StartsWith($allowed,[StringComparison]::OrdinalIgnoreCase)) 'Mutation target leaves the owned fixture.'}
    if($Mutation-eq'Rename'){[IO.Directory]::Move($slot,$retired)}else{[IO.Directory]::Delete($slot,$true)}
    [void][IO.Directory]::CreateDirectory($slot)
    [IO.File]::WriteAllText((Join-Path $slot 'new.txt'),'new')
    [void]$release.Set()
    Assert-Ui ($returned.WaitOne(15000)-and!$failed.WaitOne(0)) 'Prepared target did not return normally.'
    Wait-Ui {![FolderOpenProbeState]::Pending($source)} 'UI publication or cancellation completed'
    $first=[IntPtr]::Zero
    $script:replacementFirst=[IntPtr]::Zero
    Wait-Ui {
        $found=@([FileSpacerRegression.Native]::Top('FileSpacer Item Window',[NullString]::Value,$applicationId)|Where-Object{$_-ne$source})
        if(!$found.Count){$script:replacementFirst=[IntPtr]::Zero;return $true}
        if($found.Count-ne1){return $false}
        $script:replacementFirst=$found[0]
        if(!$script:UiWindows.Contains($script:replacementFirst)){[void]$script:UiWindows.Add($script:replacementFirst)}
        $view=Get-UiView $script:replacementFirst
        if($null-eq$view){return $false}
        try{return $view.ContentVisible-and$view.Count-eq1}finally{$view.Dispose()}
    } 'published target after filesystem replacement'
    $first=$script:replacementFirst
    $initial='';$names=@();$actual=$slot
    if($first-ne[IntPtr]::Zero){
        $view=Get-UiView $first
        try{$initial=[string]$view.FolderParsingName;$names=@($view.Names())}finally{$view.Dispose()}
        # Native rename delivery can briefly lag a view's actual binding. Identify
        # its physical fixture by contents, then wait for the public rename state.
        Assert-Ui ($names.Count-eq1-and$names[0]-in@('old.txt','new.txt')) 'Prepared identifier opened unrelated contents.'
        $actual=if($names[0]-eq'old.txt'){$retired}else{$slot}
        Wait-Ui {
            $view=Get-UiView $first
            if($null-eq$view){return $false}
            try{return $view.ContentVisible-and$view.FolderParsingName-eq$actual}finally{$view.Dispose()}
        } 'native rename delivery matches the bound physical folder'
    }
    # An independent process computes the current canonical identity at startup.
    $fresh=Start-TestApplication -Executable $script:UiExecutable -Arguments (Join-ProcessArguments @('/test',$actual)) -OutputDirectory $RunDirectory
    [void]$script:UiProcesses.Add($fresh)
    Wait-Ui {
        if($fresh.HasExited){return $true}
        $windows=@([FileSpacerRegression.Native]::Top('FileSpacer Item Window',[NullString]::Value,[uint32]$fresh.Id))
        foreach($window in $windows){
            if(!$script:UiWindows.Contains($window)){[void]$script:UiWindows.Add($window)}
            $view=Get-UiView $window
            if($null-eq$view){continue}
            try{if($view.ContentVisible){return $true}}finally{$view.Dispose()}
        }
        return $false
    } 'fresh canonical opening reached activation or a native view'
    $same=@()
    foreach($window in @([FileSpacerRegression.Native]::Top('FileSpacer Item Window',[NullString]::Value,0))){
        $view=Get-UiView $window
        if($null-eq$view){continue}
        try{if($view.FolderParsingName-eq$actual){$same+=@($window)}}finally{$view.Dispose()}
    }
    [ordered]@{Mutation=$Mutation;PreparedPath=$slot;RetiredPath=$retired;InitialParsingName=$initial;FirstContents=$names;PreparedTargetWithdrawn=($first-eq[IntPtr]::Zero);PublishedPath=$actual;CanonicalWindowCount=$same.Count;FreshProcessExited=$fresh.HasExited}|
        ConvertTo-Json|Set-Content (Join-Path $RunDirectory 'replaced-target.json') -Encoding UTF8
    Assert-Ui ($same.Count-eq1) 'Prepared identity differs from a fresh canonical opening after replacement.'
    Write-Host "PASS current canonical identity after prepared target mutation: $Mutation"
} catch {$failure=$_;throw}
finally {
    if($null-ne$release){[void]$release.Set()}
    $env:FS_TEST_OPEN_GATE=$priorGate;$env:FS_TEST_OPEN_GATE_PHASE=$priorPhase
    try{Stop-Ui $failure}finally{foreach($handle in @($entered,$returned,$release,$failed)){if($null-ne$handle){$handle.Dispose()}}}
}
