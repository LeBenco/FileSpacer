function Assert-ApplicationBuildAvailable([string]$ProjectRoot,
    [ValidateSet('Debug','Release')][string]$Configuration='Debug') {
    $directory=Join-Path ([IO.Path]::GetFullPath($ProjectRoot)) ('build\'+$Configuration.ToLowerInvariant())
    $files=@('FileSpacer.exe','FileSpacerFolder.dll' | ForEach-Object { Join-Path $directory $_ } | Where-Object { Test-Path -LiteralPath $_ -PathType Leaf })
    if (!$files.Count) { return }
    if (!('FileSpacerRegression.BuildResources' -as [type])) {
        Add-Type -TypeDefinition @'
using System;
using System.ComponentModel;
using System.Runtime.InteropServices;
using System.Text;
namespace FileSpacerRegression {
    public static class BuildResources {
        [StructLayout(LayoutKind.Sequential)]
        public struct UniqueProcess { public uint Id; public System.Runtime.InteropServices.ComTypes.FILETIME Started; }
        [StructLayout(LayoutKind.Sequential, CharSet=CharSet.Unicode)]
        public struct ProcessInfo {
            public UniqueProcess Process;
            [MarshalAs(UnmanagedType.ByValTStr, SizeConst=256)] public string Name;
            [MarshalAs(UnmanagedType.ByValTStr, SizeConst=64)] public string Service;
            public uint Type, Status, Session;
            [MarshalAs(UnmanagedType.Bool)] public bool Restartable;
        }
        [DllImport("rstrtmgr.dll", CharSet=CharSet.Unicode)]
        static extern uint RmStartSession(out uint session, uint flags, StringBuilder key);
        [DllImport("rstrtmgr.dll")]
        static extern uint RmEndSession(uint session);
        [DllImport("rstrtmgr.dll", CharSet=CharSet.Unicode)]
        static extern uint RmRegisterResources(uint session, uint count, string[] files,
            uint applications, IntPtr processes, uint services, IntPtr names);
        [DllImport("rstrtmgr.dll", CharSet=CharSet.Unicode)]
        static extern uint RmGetList(uint session, out uint needed, ref uint count,
            [In,Out] ProcessInfo[] processes, out uint reasons);
        static void Check(uint error) { if(error!=0) throw new Win32Exception((int)error); }
        // Query only: never ask Restart Manager to stop or restart a process.
        public static ProcessInfo[] Users(string[] files) {
            uint session; Check(RmStartSession(out session,0,new StringBuilder(33)));
            try {
                Check(RmRegisterResources(session,(uint)files.Length,files,0,IntPtr.Zero,0,IntPtr.Zero));
                ProcessInfo[] result=null;
                for(int attempt=0;attempt<8;++attempt) {
                    uint count=result==null ? 0 : (uint)result.Length, needed, reasons;
                    uint error=RmGetList(session,out needed,ref count,result,out reasons);
                    if(error==234) { result=new ProcessInfo[needed]; continue; }
                    Check(error);
                    if(result==null) return new ProcessInfo[0];
                    Array.Resize(ref result,(int)count); return result;
                }
                throw new InvalidOperationException("Resource users kept changing during the build check.");
            } finally { Check(RmEndSession(session)); }
        }
    }
}
'@
    }
    try { $users=@([FileSpacerRegression.BuildResources]::Users([string[]]$files)) }
    catch { throw ('Unable to check build target usage for '+$directory+': '+$_.Exception.Message) }
    if ($users.Count) {
        $owners=@($users | ForEach-Object { $_.Name+' (PID '+$_.Process.Id+')' }) -join ', '
        throw ('Close processes using the '+$Configuration+' build targets: '+$owners+'. Files: '+($files -join ', '))
    }
}
