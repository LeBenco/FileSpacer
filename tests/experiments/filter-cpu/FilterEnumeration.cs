using System;
using System.Runtime.InteropServices;
using System.Runtime.InteropServices.ComTypes;
using System.Threading;

namespace FileSpacerFilterCpu {
    [ComImport, Guid("000214e3-0000-0000-c000-000000000046"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)]
    interface ShellView {
        [PreserveSig] int GetWindow(out IntPtr window);
        [PreserveSig] int ContextSensitiveHelp(bool enter);
        [PreserveSig] int TranslateAccelerator(IntPtr message);
        [PreserveSig] int EnableModeless(bool enable);
        [PreserveSig] int UIActivate(uint state);
        [PreserveSig] int Refresh();
        [PreserveSig] int CreateViewWindow(IntPtr previous,IntPtr settings,IntPtr browser,IntPtr rectangle,out IntPtr window);
        [PreserveSig] int DestroyViewWindow();
        [PreserveSig] int GetCurrentInfo(IntPtr settings);
        [PreserveSig] int AddPropertySheetPages(uint reserved,IntPtr callback,IntPtr parameter);
        [PreserveSig] int SaveViewState();
        [PreserveSig] int SelectItem(IntPtr child,uint flags);
        [PreserveSig] int GetItemObject(uint kind,ref Guid iid,out IntPtr result);
    }
    [ComVisible(true), Guid("62112AA2-EBE4-11cf-A5FB-0020AFE7292D"), InterfaceType(ComInterfaceType.InterfaceIsIDispatch)]
    public interface FolderEvents { [DispId(201)] void EnumDone(); }
    [ComVisible(true), ClassInterface(ClassInterfaceType.None)]
    public sealed class FilterEnumeration : FolderEvents, IDisposable {
        IConnectionPoint point;
        int cookie, serial;
        bool advised;
        public int Serial { get { return Interlocked.CompareExchange(ref serial,0,0); } }
        public void EnumDone() { Interlocked.Increment(ref serial); }
        // Consumes the reference returned by ViewProbe.ViewInterface.
        public FilterEnumeration(IntPtr pointer) {
            object view=null, automation=null; IntPtr dispatch=IntPtr.Zero;
            try {
                view=Marshal.GetObjectForIUnknown(pointer);
                Guid iid=new Guid("00020400-0000-0000-c000-000000000046");
                Marshal.ThrowExceptionForHR(((ShellView)view).GetItemObject(0,ref iid,out dispatch));
                automation=Marshal.GetObjectForIUnknown(dispatch);
                Guid events=typeof(FolderEvents).GUID;
                ((IConnectionPointContainer)automation).FindConnectionPoint(ref events,out point);
                point.Advise(this,out cookie); advised=true;
            } catch { Dispose(); throw; }
            finally {
                if(dispatch!=IntPtr.Zero) Marshal.Release(dispatch);
                if(pointer!=IntPtr.Zero) Marshal.Release(pointer);
                if(automation!=null) Marshal.ReleaseComObject(automation);
                if(view!=null) Marshal.ReleaseComObject(view);
            }
        }
        public void Dispose() {
            if(point==null) return;
            try { if(advised){point.Unadvise(cookie);advised=false;} }
            finally { Marshal.ReleaseComObject(point);point=null; }
        }
    }
}
