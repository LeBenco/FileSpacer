# Test-Category: UI
param([string]$ProjectRoot=(Resolve-Path (Join-Path $PSScriptRoot '..\..\..\..')).Path)
. (Join-Path $PSScriptRoot '..\..\common\EssentialUi.ps1')
$probe=Build-NativeTest -Name FolderStateProbe -CaseDirectory $PSScriptRoot -ProductionSources @('FolderIdentity.cpp') -Sqlite
Add-Type -TypeDefinition @'
using System;
using System.Runtime.InteropServices;
public static class LateFolderNotification {
    [DllImport("shell32.dll", CharSet=CharSet.Unicode)]
    static extern int SHParseDisplayName(string name, IntPtr context, out IntPtr id, uint flags, out uint attributes);
    [DllImport("shell32.dll")]
    static extern void SHChangeNotify(int change, uint flags, IntPtr before, IntPtr after);
    public static IntPtr Parse(string path) {
        IntPtr id; uint attributes;
        int result=SHParseDisplayName(path, IntPtr.Zero, out id, 0, out attributes);
        if(result<0) Marshal.ThrowExceptionForHR(result);
        return id;
    }
    public static void Deliver(IntPtr before, IntPtr after, bool rename) {
        SHChangeNotify(rename ? 0x20000 : 0x10, 0x1000, before, after); // IDLIST, FLUSH
    }
}
'@
$failure=$null;$beforeId=$afterId=[IntPtr]::Zero
function Assert-State([string]$Key) {
    $value=& $probe --exists (Join-Path $env:LOCALAPPDATA 'FileSpacer\folder-state-test.sqlite3') $Key
    Assert-Ui ($LASTEXITCODE-eq0-and$value-eq'1') 'A stale notification removed the current folder state.'
}
try {
    Initialize-Ui 'late-folder-notify' -FixtureParent $RunDirectory
    foreach($rename in @($false,$true)){
        $name=if($rename){'renamed-slot'}else{'deleted-slot'}
        $slot=Join-Path $script:UiRoot $name;$retired=Join-Path $script:UiRoot ($name+'-retired')
        [void][IO.Directory]::CreateDirectory($slot)
        [IO.File]::WriteAllText((Join-Path $slot 'old.txt'),'old')
        $beforeId=[LateFolderNotification]::Parse($slot)
        $allowed=[IO.Path]::GetFullPath($script:UiRoot).TrimEnd('\')+'\'
        foreach($path in @($slot,$retired)){Assert-Ui ([IO.Path]::GetFullPath($path).StartsWith($allowed,[StringComparison]::OrdinalIgnoreCase)) 'Mutation target leaves the owned fixture.'}
        if($rename){
            [IO.Directory]::Move($slot,$retired)
            $afterId=[LateFolderNotification]::Parse($retired)
        }else{[IO.Directory]::Delete($slot,$true)}
        [void][IO.Directory]::CreateDirectory($slot)
        [IO.File]::WriteAllText((Join-Path $slot 'new.txt'),'new')
        $window=Open-UiFolder $slot 1
        Use-UiView $window {param($view)$view.SetViewModeAndIconSize(1,96)}
        Wait-UiViewMode $window 1 96
        $key=& $probe --key $slot
        Assert-Ui ($LASTEXITCODE-eq0-and$key) 'Current NTFS identity lookup failed.'
        Use-UiView $window {param($view)$view.Select('new.txt')}
        Assert-State $key
        [LateFolderNotification]::Deliver($beforeId,$afterId,$rename)
        Activate-Ui $window
        [FileSpacerRegression.Native]::Keys($window,0x74,$false,$false)
        Wait-Ui {
            if(![FileSpacerRegression.Native]::IsWindow($window)){throw 'A stale notification closed the current folder.'}
            $view=Get-UiView $window
            if($null-eq$view){return $false}
            try{return $view.ContentVisible-and$view.Count-eq1-and$view.Names()[0]-eq'new.txt'-and$view.FolderParsingName-eq$slot}finally{$view.Dispose()}
        } 'current folder survives delivered stale notification and refresh' 300
        Assert-UiSelected $window 'new.txt'
        Assert-State $key
        Close-UiFolder $window
        $window=Open-UiFolder $slot 1
        Wait-UiViewMode $window 1 96
        Assert-State $key
        Close-UiFolder $window
        foreach($id in @($beforeId,$afterId)){if($id-ne[IntPtr]::Zero){[Runtime.InteropServices.Marshal]::FreeCoTaskMem($id)}}
        $beforeId=$afterId=[IntPtr]::Zero
        Write-Host "PASS retained current window, selection and SQLite state after stale notification; rename=$rename"
    }
} catch {$failure=$_;throw}
finally {
    foreach($id in @($beforeId,$afterId)){if($id-ne[IntPtr]::Zero){[Runtime.InteropServices.Marshal]::FreeCoTaskMem($id)}}
    Stop-Ui $failure
}
