using System;
using System.Collections.Generic;
using System.ComponentModel;
using System.Diagnostics;
using System.Runtime.InteropServices;
using System.Threading;
using FileSpacerRegression;

namespace FileSpacerViewMenuTests {
    [StructLayout(LayoutKind.Sequential)] struct MenuBarInfo {
        public uint Size; public Rect Bar; public IntPtr Menu, Window; public uint Flags;
    }
    [StructLayout(LayoutKind.Sequential)] struct MenuItemInfo {
        public uint Size, Mask, Type, State, Id;
        public IntPtr SubMenu, Checked, Unchecked, Data, Text;
        public uint TextLength; public IntPtr Bitmap;
    }
    [StructLayout(LayoutKind.Explicit,Size=40)] struct Input {
        [FieldOffset(0)] public uint Type;
        [FieldOffset(8)] public ushort VirtualKey;
        [FieldOffset(12)] public uint KeyFlags;
        [FieldOffset(20)] public uint MouseFlags;
    }
    public sealed class Entry { public uint Command; public IntPtr SubMenu; public string Label; public Rect Bounds; public uint State, Type; public bool SeparatorBefore; }
    public sealed class Popup { public IntPtr Window; public Entry[] Entries; }
    public static class MenuUi {
        [StructLayout(LayoutKind.Sequential)] struct GuiThreadInfo {
            public uint Size,Flags;
            public IntPtr Active,Focus,Capture,MenuOwner,MoveSize,Caret;
            public Rect CaretBounds;
        }
        [DllImport("user32.dll",SetLastError=true)] static extern bool GetGUIThreadInfo(uint thread,ref GuiThreadInfo info);
        [DllImport("user32.dll",EntryPoint="GetPropW",CharSet=CharSet.Unicode)] static extern IntPtr GetProp(IntPtr window,string name);
        [DllImport("user32.dll",SetLastError=true)] static extern bool GetLayeredWindowAttributes(IntPtr window,out uint color,out byte alpha,out uint flags);
        [DllImport("user32.dll")] static extern IntPtr WindowFromPoint(Point point);
        [DllImport("user32.dll",SetLastError=true)] static extern bool GetMenuBarInfo(IntPtr window,int obj,int item,ref MenuBarInfo info);
        [DllImport("user32.dll")] static extern int GetMenuItemCount(IntPtr menu);
        [DllImport("user32.dll",EntryPoint="GetMenuItemInfoW",CharSet=CharSet.Unicode,SetLastError=true)] static extern bool GetMenuItemInfo(IntPtr menu,uint index,bool position,ref MenuItemInfo info);
        [DllImport("user32.dll",SetLastError=true)] static extern bool GetMenuItemRect(IntPtr window,IntPtr menu,uint index,out Rect rect);
        [DllImport("user32.dll",SetLastError=true)] static extern uint SendInput(uint count,Input[] input,int size);
        static uint Owner(IntPtr window) {uint id;Native.GetWindowThreadProcessId(window,out id);return id;}
        static IntPtr OwnerParent(IntPtr window) {
            uint process;uint thread=Native.GetWindowThreadProcessId(window,out process);
            var info=new GuiThreadInfo{Size=(uint)Marshal.SizeOf(typeof(GuiThreadInfo))};
            if(thread==0||!GetGUIThreadInfo(thread,ref info))throw new Win32Exception();
            if(info.MenuOwner==IntPtr.Zero||Owner(info.MenuOwner)!=process)throw new InvalidOperationException("Menu owner is outside the test process");
            return Native.GetParent(info.MenuOwner);
        }
        public static string OwnerParentClass(IntPtr window) {return Native.Class(OwnerParent(window));}
        public static string OwnerParentTitle(IntPtr window) {return Native.Text(OwnerParent(window));}
        [DllImport("shell32.dll")] static extern void SHChangeNotify(int change,uint flags,IntPtr before,IntPtr after);
        public static void AssociationsChanged() {SHChangeNotify(0x08000000,0x1000,IntPtr.Zero,IntPtr.Zero);} // ASSOCCHANGED, IDLIST | FLUSH
        public static IntPtr Hit(int x,int y) {return WindowFromPoint(new Point{X=x,Y=y});}
        public static void Move(int x,int y) {if(!Native.SetCursorPos(x,y))throw new Win32Exception();}
        public static void Click(int x,int y,IntPtr owner) {
            if(Owner(WindowFromPoint(new Point{X=x,Y=y}))!=Owner(owner))throw new InvalidOperationException("Input target belongs to another process");
            Move(x,y);
            if(SendInput(2,new Input[]{new Input{MouseFlags=2},new Input{MouseFlags=4}},40)!=2)throw new Win32Exception();
        }
        public static void RightClick(int x,int y,IntPtr owner) {
            if(Owner(WindowFromPoint(new Point{X=x,Y=y}))!=Owner(owner))throw new InvalidOperationException("Input target belongs to another process");
            Move(x,y);
            if(SendInput(2,new Input[]{new Input{MouseFlags=8},new Input{MouseFlags=16}},40)!=2)throw new Win32Exception();
        }
        public static void Escape(IntPtr owner) {
            InputOwner(owner);
            if(SendInput(2,new Input[]{new Input{Type=1,VirtualKey=27},new Input{Type=1,VirtualKey=27,KeyFlags=2}},40)!=2)throw new Win32Exception();
        }
        public static void Key(IntPtr owner,ushort key,int count) {
            InputOwner(owner);
            uint flags=key>=0x21&&key<=0x28?1u:0u; // Navigation keys are extended keys.
            for(int i=0;i<count;++i) {
                if(SendInput(2,new Input[]{new Input{Type=1,VirtualKey=key,KeyFlags=flags},new Input{Type=1,VirtualKey=key,KeyFlags=flags|2u}},40)!=2)throw new Win32Exception();
                Thread.Sleep(80);
            }
        }
        public static void Control(IntPtr owner,bool down) {
            if(down)InputOwner(owner);
            // Release our injected modifier even if choosing a destination
            // has already closed the original window.
            if(SendInput(1,new Input[]{new Input{Type=1,VirtualKey=0x11,KeyFlags=down?0u:2u}},40)!=1)throw new Win32Exception();
        }
        static void InputOwner(IntPtr owner) {
            IntPtr foreground=Native.GetForegroundWindow();
            if(foreground==owner)return;
            IntPtr token=GetProp(foreground,"FileSpacer.ItemMenuToken");
            if(Native.Class(foreground)=="FileSpacer Item Menu Owner"&&Owner(foreground)==Owner(owner)
                &&GetProp(foreground,"FileSpacer.ItemMenuSource")==owner&&token!=IntPtr.Zero
                &&GetProp(owner,"FileSpacer.ItemMenuToken")==token) {
                uint process;uint thread=Native.GetWindowThreadProcessId(foreground,out process);
                var info=new GuiThreadInfo{Size=(uint)Marshal.SizeOf(typeof(GuiThreadInfo))};
                if(GetGUIThreadInfo(thread,ref info)&&info.MenuOwner==foreground)return;
            }
            throw new InvalidOperationException("Menu input target is not the source or its current native menu host");
        }
        public static IntPtr ItemHost(IntPtr source) {
            IntPtr token=GetProp(source,"FileSpacer.ItemMenuToken");
            if(token==IntPtr.Zero)return IntPtr.Zero;
            foreach(IntPtr window in Native.Top("FileSpacer Item Menu Owner",null,Owner(source)))
                if(GetProp(window,"FileSpacer.ItemMenuSource")==source&&GetProp(window,"FileSpacer.ItemMenuToken")==token)return window;
            return IntPtr.Zero;
        }
        public static IntPtr ItemSource(IntPtr host) {return GetProp(host,"FileSpacer.ItemMenuSource");}
        public static byte Alpha(IntPtr window) {
            uint color,flags;byte alpha;
            if(!GetLayeredWindowAttributes(window,out color,out alpha,out flags))throw new Win32Exception();
            return alpha;
        }
        [DllImport("dwmapi.dll",PreserveSig=true)] static extern int DwmGetWindowAttribute(IntPtr window,int attribute,out uint value,int size);
        public static bool Cloaked(IntPtr window) {
            uint value;
            Marshal.ThrowExceptionForHR(DwmGetWindowAttribute(window,14,out value,4));
            return (value&1u)!=0;
        }
        public static Popup Active(IntPtr owner,bool includeAll=false,uint requiredCommand=0,string requiredLabel=null) {
            foreach(IntPtr window in Native.Top("#32768",null,Owner(owner))) {
                if(!Native.IsWindowVisible(window))continue;
                var bar=new MenuBarInfo{Size=(uint)Marshal.SizeOf(typeof(MenuBarInfo))};
                if(!GetMenuBarInfo(window,-4,0,ref bar)||bar.Menu==IntPtr.Zero)continue;
                var entries=new List<Entry>();bool vanished=false,separatorBefore=false;
                int count=GetMenuItemCount(bar.Menu);
                for(uint i=0;i<count;++i) {
                    IntPtr text=Marshal.AllocHGlobal(1024);
                    try {
                        var info=new MenuItemInfo{Size=(uint)Marshal.SizeOf(typeof(MenuItemInfo)),Mask=0x147,Text=text,TextLength=512};
                        if(!GetMenuItemInfo(bar.Menu,i,true,ref info)) {
                            int error=Marshal.GetLastWin32Error();
                            if(!Native.IsWindowVisible(window)||GetMenuItemCount(bar.Menu)<0){vanished=true;break;}
                            throw new Win32Exception(error);
                        }
                        if((info.Type&0x800)!=0){separatorBefore=true;if(includeAll)continue;break;}
                        Rect bounds;
                        if(!GetMenuItemRect(window,bar.Menu,i,out bounds)) {
                            int error=Marshal.GetLastWin32Error();
                            if(!Native.IsWindowVisible(window)||GetMenuItemCount(bar.Menu)<0){vanished=true;break;}
                            throw new Win32Exception(error);
                        }
                        entries.Add(new Entry{Command=info.Id,SubMenu=info.SubMenu,Label=Marshal.PtrToStringUni(text),Bounds=bounds,State=info.State,Type=info.Type,SeparatorBefore=separatorBefore});
                        separatorBefore=false;
                    }finally{Marshal.FreeHGlobal(text);}
                }
                if(!vanished&&(requiredLabel!=null?entries.Exists(entry=>entry.Label==requiredLabel):(requiredCommand==0?entries.Count>=6:entries.Exists(entry=>entry.Command==requiredCommand))))return new Popup{Window=window,Entries=entries.ToArray()};
            }
            return null;
        }
        public static Popup Open(IntPtr window,IntPtr toolbar,int command,uint requiredCommand=0) {
            Rect previous=new Rect(),button=new Rect();double stable=-1;
            var watch=Stopwatch.StartNew();
            while(watch.ElapsedMilliseconds<10000) {
                Native.Message(window,0,0,0);
                button=Native.ToolbarButton(toolbar,command);
                bool same=button.Left==previous.Left&&button.Top==previous.Top&&button.Right==previous.Right&&button.Bottom==previous.Bottom;
                if(same&&Native.GetForegroundWindow()==window&&Owner(WindowFromPoint(new Point{X=button.Right-4,Y=(button.Top+button.Bottom)/2}))==Owner(window)) {
                    if(stable<0)stable=watch.Elapsed.TotalMilliseconds;
                    if(watch.Elapsed.TotalMilliseconds-stable>=100)break;
                }else stable=-1;
                previous=button;Thread.Sleep(10);
            }
            if(stable<0||watch.Elapsed.TotalMilliseconds-stable<100)throw new InvalidOperationException("Toolbar geometry or exposure did not stabilize");
            Click(button.Right-4,(button.Top+button.Bottom)/2,window);
            watch.Restart();
            while(watch.ElapsedMilliseconds<15000){var popup=Active(window,requiredCommand!=0,requiredCommand);if(popup!=null)return popup;Thread.Sleep(10);}
            throw new TimeoutException("The native View menu did not open");
        }
        public static void Hover(Popup popup,int index) {var r=popup.Entries[index].Bounds;Move((r.Left+r.Right)/2,(r.Top+r.Bottom)/2);}
        public static void Choose(Popup popup,int index,IntPtr owner) {var r=popup.Entries[index].Bounds;Click((r.Left+r.Right)/2,(r.Top+r.Bottom)/2,owner);}
        public static void Leave(Popup popup,IntPtr owner) {
            Rect view=Native.ClientBounds(owner);
            int x=view.Right-12,y=view.Bottom-12;
            if(Owner(WindowFromPoint(new Point{X=x,Y=y}))!=Owner(owner))throw new InvalidOperationException("Outside-hover target is covered");
            Move(x,y);
        }
        public static void Outside(IntPtr owner) {
            Rect r=Native.Bounds(owner);
            foreach(int divisor in new int[]{3,2,4}) {
                int x=r.Left+r.Width/divisor,y=r.Top+10;
                long packed=unchecked((uint)((x&0xffff)|((y&0xffff)<<16)));
                if(Owner(WindowFromPoint(new Point{X=x,Y=y}))==Owner(owner)&&Native.Message(owner,0x84,0,packed)==2){Click(x,y,owner);return;}
            }
            throw new InvalidOperationException("No exposed caption for outside click");
        }
    }
}
