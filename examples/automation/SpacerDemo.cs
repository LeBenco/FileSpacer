// SPDX-License-Identifier: GPL-3.0-only
// COM declarations adapted from FileSpacer tests/regression/common/EssentialUi.cs.
// Standalone, Windows PowerShell 5.1 x64. No FileSpacer assembly or database access.
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.Runtime.InteropServices;
using System.Text;
using System.Threading;
using System.Windows.Automation;

namespace SpacerDemo {
    [StructLayout(LayoutKind.Sequential)] public struct Point { public int X,Y; }
    [ComImport, Guid("6d5140c1-7436-11ce-8034-00aa006009fa"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)]
    interface Services { [PreserveSig] int QueryService(ref Guid service, ref Guid iid, out IntPtr result); }
    // IShellBrowser prefix through QueryActiveShellView, in Windows SDK order.
    [ComImport, Guid("000214e2-0000-0000-c000-000000000046"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)]
    interface BrowserWindow {
        [PreserveSig] int GetWindow(out IntPtr window);
        [PreserveSig] int ContextSensitiveHelp([MarshalAs(UnmanagedType.Bool)] bool enter);
        [PreserveSig] int InsertMenusSB(IntPtr menu,IntPtr widths);
        [PreserveSig] int SetMenuSB(IntPtr menu,IntPtr descriptor,IntPtr active);
        [PreserveSig] int RemoveMenusSB(IntPtr menu);
        [PreserveSig] int SetStatusTextSB([MarshalAs(UnmanagedType.LPWStr)] string text);
        [PreserveSig] int EnableModelessSB([MarshalAs(UnmanagedType.Bool)] bool enable);
        [PreserveSig] int TranslateAcceleratorSB(IntPtr message,ushort id);
        [PreserveSig] int BrowseObject(IntPtr pidl,uint flags);
        [PreserveSig] int GetViewStateStream(uint mode,out IntPtr stream);
        [PreserveSig] int GetControlWindow(uint id,out IntPtr window);
        [PreserveSig] int SendControlMsg(uint id,uint message,UIntPtr wParam,IntPtr lParam,out IntPtr result);
        [PreserveSig] int QueryActiveShellView(out IntPtr view);
    }
    [ComImport, Guid("cde725b0-ccc9-4519-917e-325d72fab4ce"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)]
    interface FolderView {
        [PreserveSig] int GetCurrentViewMode(out uint mode);
        [PreserveSig] int SetCurrentViewMode(uint mode);
        [PreserveSig] int GetFolder(ref Guid iid, out IntPtr folder);
        [PreserveSig] int Item(int index, out IntPtr pidl);
        [PreserveSig] int ItemCount(uint flags, out int count);
        [PreserveSig] int Items(uint flags, ref Guid iid, out IntPtr items);
        [PreserveSig] int GetSelectionMarkedItem(out int index);
        [PreserveSig] int GetFocusedItem(out int index);
        [PreserveSig] int GetItemPosition(IntPtr pidl, out Point point);
        [PreserveSig] int GetSpacing(out Point point);
        [PreserveSig] int GetDefaultSpacing(out Point point);
        [PreserveSig] int GetAutoArrange();
        [PreserveSig] int SelectItem(int index, uint flags);
        [PreserveSig] int SelectAndPositionItems(uint count, IntPtr pidls, IntPtr points, uint flags);
    }
    [ComImport, Guid("1ac3d9f0-175c-11d1-95be-00609797ea4f"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)]
    interface PersistFolder {
        [PreserveSig] int GetClassID(out Guid id);
        [PreserveSig] int Initialize(IntPtr pidl);
        [PreserveSig] int GetCurFolder(out IntPtr pidl);
    }
    [ComImport, Guid("000214f2-0000-0000-c000-000000000046"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)]
    interface EnumPidls {
        [PreserveSig] int Next(uint count, out IntPtr pidl, out uint fetched);
        [PreserveSig] int Skip(uint count);
        [PreserveSig] int Reset();
        [PreserveSig] int Clone(out EnumPidls copy);
    }

    public sealed class View : IDisposable {
        [DllImport("user32.dll")] public static extern IntPtr GetForegroundWindow();
        [DllImport("user32.dll")] static extern bool SetForegroundWindow(IntPtr window);
        [DllImport("user32.dll")] static extern bool IsIconic(IntPtr window);
        [DllImport("user32.dll")] static extern bool ShowWindowAsync(IntPtr window, int command);
        [DllImport("user32.dll",CharSet=CharSet.Unicode)] static extern int GetClassName(IntPtr window,StringBuilder name,int n);
        [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr window,out uint pid);
        [DllImport("shell32.dll")] static extern IntPtr ILCombine(IntPtr parent,IntPtr child);
        [DllImport("shell32.dll")] static extern int SHGetNameFromIDList(IntPtr pidl,uint type,out IntPtr text);

        public long Id { get { return hwnd.ToInt64(); } }
        public string Folder { get; private set; }
        public uint Pid { get; private set; }
        public string Executable { get; private set; }
        IntPtr hwnd, parent;
        FolderView view;
        View() {}
        static void Check(int hr) { if(hr<0) Marshal.ThrowExceptionForHR(hr); }
        static void Release(object obj) { if(obj!=null) Marshal.ReleaseComObject(obj); }
        static object Take(IntPtr p) {
            if(p==IntPtr.Zero) throw new InvalidOperationException("No Shell service.");
            try { return Marshal.GetObjectForIUnknown(p); } finally { Marshal.Release(p); }
        }
        static string ParseName(IntPtr pidl) {
            IntPtr p;
            Check(SHGetNameFromIDList(pidl,0x80028000,out p)); // SIGDN_DESKTOPABSOLUTEPARSING
            try { return Marshal.PtrToStringUni(p); } finally { Marshal.FreeCoTaskMem(p); }
        }
        IntPtr Location() {
            Guid iid=typeof(PersistFolder).GUID;
            IntPtr p;
            Check(view.GetFolder(ref iid,out p));
            var folder=(PersistFolder)Take(p);
            try { IntPtr id; Check(folder.GetCurFolder(out id)); return id; }
            finally { Release(folder); }
        }
        public static View Bind(object entry) {
            var service=entry as Services;
            if(service==null) return null;
            Guid top=new Guid("4c96be40-915c-11cf-99d3-00aa004ae837"), iid=typeof(BrowserWindow).GUID;
            IntPtr p, window;
            if(service.QueryService(ref top,ref iid,out p)<0 || p==IntPtr.Zero) return null;
            var browser=(BrowserWindow)Take(p);
            try { if(browser.GetWindow(out window)<0) return null; } finally { Release(browser); }
            var name=new StringBuilder(128);
            GetClassName(window,name,name.Capacity);
            if(name.ToString()!="FileSpacer Item Window") return null;
            uint pid;
            if(GetWindowThreadProcessId(window,out pid)==0) return null;
            string exe;
            using(var proc=Process.GetProcessById((int)pid)) {
                if(!String.Equals(proc.ProcessName,"FileSpacer",StringComparison.OrdinalIgnoreCase)) return null;
                exe=proc.MainModule.FileName;
            }
            Guid sid=typeof(FolderView).GUID;
            iid=sid;
            Check(service.QueryService(ref sid,ref iid,out p));
            var v=new View { hwnd=window, Pid=pid, Executable=exe, view=(FolderView)Take(p) };
            try { v.parent=v.Location(); v.Folder=ParseName(v.parent); return v; }
            catch { v.Dispose(); throw; }
        }
        public void Dispose() {
            Marshal.FreeCoTaskMem(parent); parent=IntPtr.Zero;
            Release(view); view=null;
        }
        public void Verify() {
            uint pid;
            if(GetWindowThreadProcessId(hwnd,out pid)==0 || pid!=Pid)
                throw new InvalidOperationException("Window closed or replaced.");
            IntPtr current=Location();
            try { if(ParseName(current)!=Folder) throw new InvalidOperationException("Folder changed."); }
            finally { Marshal.FreeCoTaskMem(current); }
        }
        public string Mode() {
            uint n; Check(view.GetCurrentViewMode(out n));
            string[] modes={"Auto","Icons","SmallIcons","List","Details","Thumbnails","Tiles","Thumbstrip","Content"};
            return n<modes.Length ? modes[n] : n.ToString();
        }
        public int Count() { int n; Check(view.ItemCount(2,out n)); return n; }
        string Absolute(IntPtr child) {
            IntPtr full=ILCombine(parent,child);
            if(full==IntPtr.Zero) throw new OutOfMemoryException();
            try { return ParseName(full); } finally { Marshal.FreeCoTaskMem(full); }
        }
        public string[] Paths(bool selected) {
            var names=new List<string>();
            uint flags=selected?1u:2u;
            int n; Check(view.ItemCount(flags,out n));
            if(n==0) return names.ToArray();
            Guid iid=typeof(EnumPidls).GUID;
            IntPtr p; Check(view.Items(flags,ref iid,out p));
            var items=(EnumPidls)Take(p);
            try {
                for(;;) {
                    IntPtr child; uint fetched;
                    Check(items.Next(1,out child,out fetched));
                    if(fetched==0) break;
                    try { names.Add(Absolute(child)); } finally { Marshal.FreeCoTaskMem(child); }
                }
            } finally { Release(items); }
            if(names.Count!=n) throw new InvalidOperationException("View changed while enumerating.");
            names.Sort(StringComparer.Ordinal);
            return names.ToArray();
        }
        string At(int index) {
            IntPtr item; Check(view.Item(index,out item));
            if(item==IntPtr.Zero) throw new InvalidOperationException("Item disappeared.");
            try { return Absolute(item); } finally { Marshal.FreeCoTaskMem(item); }
        }
        public void Select(string[] paths) {
            if(paths==null || paths.Length==0) throw new ArgumentException("Supply at least one absolute path.");
            var targets=new Dictionary<string,int>(StringComparer.Ordinal);
            foreach(string path in paths) targets.Add(path,-1);
            // Resolve every target before changing anything. Use full Shell identities, never labels.
            int n=Count();
            for(int i=0;i<n;++i) {
                string path=At(i);
                if(!targets.ContainsKey(path)) continue;
                if(targets[path]>=0) throw new InvalidOperationException("Ambiguous item: "+path);
                targets[path]=i;
            }
            foreach(string path in paths) if(targets[path]<0)
                throw new InvalidOperationException("Absent or filtered: "+path);
            const uint select=1, clearOthers=4, ensureVisible=8, noTakeFocus=0x40000000;
            for(int i=0;i<paths.Length;++i) {
                Verify();
                int index=targets[paths[i]];
                if(At(index)!=paths[i]) throw new InvalidOperationException("View reordered.");
                Check(view.SelectItem(index,select|noTakeFocus|(i==0?clearOthers|ensureVisible:0u)));
            }
            var actual=Paths(true);
            if(actual.Length!=paths.Length || !new HashSet<string>(actual).SetEquals(paths))
                throw new InvalidOperationException("Selection changed or incomplete.");
        }
        public bool Activate() {
            Verify();
            if(IsIconic(hwnd)) ShowWindowAsync(hwnd,9);
            SetForegroundWindow(hwnd);
            for(int i=0;i<25;++i) {
                if(GetForegroundWindow()==hwnd && !IsIconic(hwnd)) return true;
                Thread.Sleep(20);
            }
            return false;
        }
        static readonly Lazy<bool> providers=new Lazy<bool>(delegate {
            ClientSettings.RegisterClientSideProviderAssembly(new System.Reflection.AssemblyName(
                "UIAutomationClientsideProviders, Version=4.0.0.0, Culture=neutral, PublicKeyToken=31bf3856ad364e35"));
            return true;
        });
        static AutomationElement Find(AutomationElement root,string id) {
            var hits=root.FindAll(TreeScope.Descendants,new PropertyCondition(AutomationElement.AutomationIdProperty,id));
            if(hits.Count>1) throw new InvalidOperationException("Ambiguous control "+id);
            return hits.Count==1 ? hits[0] : null;
        }
        public string ReadSearch() { return Search(null); }
        // A null query reads only. An empty query explicitly clears the local filter.
        public string Search(string query) {
            Verify();
            string value=null;
            Exception failure=null;
            var thread=new Thread(delegate() {
                try {
                    bool initialized=providers.Value;
                    var root=AutomationElement.FromHandle(hwnd);
                    var submit=Find(root,"1601");
                    var edit=Find(root,"1603");
                    if(edit==null && submit!=null) {
                        // Older build without the edit ID: require a single edit in the search container.
                        var box=TreeWalker.RawViewWalker.GetParent(submit);
                        if(box!=null && box.Current.ClassName=="FileSpacer Search Box") {
                            var fields=box.FindAll(TreeScope.Children,new PropertyCondition(
                                AutomationElement.ControlTypeProperty,ControlType.Edit));
                            if(fields.Count==1) edit=fields[0];
                        }
                    }
                    if(edit==null) throw new InvalidOperationException("Search field unavailable.");
                    var field=(ValuePattern)edit.GetCurrentPattern(ValuePattern.Pattern);
                    if(query!=null) {
                        if(query.Length>1024 || query.IndexOf('\0')>=0) throw new ArgumentException("Invalid query.");
                        if(submit==null || !submit.Current.IsEnabled) throw new InvalidOperationException("No search button.");
                        var invoke=(InvokePattern)submit.GetCurrentPattern(InvokePattern.Pattern);
                        field.SetValue(query);
                        if(field.Current.Value!=query) throw new InvalidOperationException("Query was not accepted.");
                        invoke.Invoke();
                    }
                    value=field.Current.Value;
                } catch(Exception e) { failure=e; }
            });
            thread.IsBackground=true;
            thread.SetApartmentState(ApartmentState.MTA);
            thread.Start();
            if(!thread.Join(5000)) throw new TimeoutException("UI Automation timeout. Outcome unknown.");
            if(failure!=null) throw new InvalidOperationException("UI Automation: "+failure.Message,failure);
            return value;
        }
    }
}
