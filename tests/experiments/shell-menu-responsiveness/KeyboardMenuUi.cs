using System;
using System.ComponentModel;
using System.Runtime.InteropServices;
using FileSpacerRegression;

namespace FileSpacerMenuQualification {
    public static class KeyboardUi {
        [DllImport("user32.dll")] static extern IntPtr GetKeyboardLayout(uint thread);
        [DllImport("user32.dll",SetLastError=true)] static extern int GetKeyboardLayoutList(int count,[Out] IntPtr[] layouts);
        [DllImport("user32.dll",SetLastError=true)] static extern IntPtr ActivateKeyboardLayout(IntPtr layout,uint flags);
        public static IntPtr Calling() {return GetKeyboardLayout(0);}
        public static IntPtr Current(IntPtr window) {
            uint process;uint thread=Native.GetWindowThreadProcessId(window,out process);
            if(thread==0)throw new InvalidOperationException("Keyboard observation window no longer exists");
            return GetKeyboardLayout(thread);
        }
        public static IntPtr[] Loaded() {
            int count=GetKeyboardLayoutList(0,null);
            if(count<=0)throw new Win32Exception();
            var layouts=new IntPtr[count];
            int actual=GetKeyboardLayoutList(layouts.Length,layouts);
            if(actual<=0)throw new Win32Exception();
            Array.Resize(ref layouts,actual);return layouts;
        }
        public static void Request(IntPtr window,IntPtr layout) {
            if(!Native.PostMessage(window,0x50,IntPtr.Zero,layout))throw new Win32Exception();
        }
        public static void RestoreCalling(IntPtr layout) {
            if(ActivateKeyboardLayout(layout,0)==IntPtr.Zero)throw new Win32Exception();
        }
    }
}
