using System;
using System.Globalization;
using System.Runtime.InteropServices;
using System.Text;
using System.Text.RegularExpressions;
using Accessibility;

namespace FileSpacerRegression {
    public sealed class StatusText : IDisposable {
        [DllImport("oleacc.dll")]
        static extern int AccessibleObjectFromWindow(IntPtr window,uint objectId,ref Guid iid,
            [MarshalAs(UnmanagedType.Interface)] out IAccessible accessible);
        [DllImport("shlwapi.dll",CharSet=CharSet.Unicode)]
        static extern IntPtr StrFormatByteSizeW(long bytes,StringBuilder text,uint count);
        IAccessible accessible;
        public StatusText(IntPtr window) {
            Guid iid=new Guid("618736e0-3c3d-11cf-810c-00aa00389b71");
            Marshal.ThrowExceptionForHR(AccessibleObjectFromWindow(window,0xfffffffc,ref iid,out accessible));
        }
        public string Text { get { return accessible.get_accName(1)??""; } }
        public bool MatchesWithoutSize(int items,int selected) {
            MatchCollection numbers=Regex.Matches(Text,"[0-9]+");
            return numbers.Count==2 && Int32.Parse(numbers[0].Value,CultureInfo.InvariantCulture)==items
                && Int32.Parse(numbers[1].Value,CultureInfo.InvariantCulture)==selected;
        }
        public bool Matches(int items,int selected,ulong bytes) {
            string text=Text;
            MatchCollection numbers=Regex.Matches(text,"[0-9]+");
            if(numbers.Count<2 || Int32.Parse(numbers[0].Value,CultureInfo.InvariantCulture)!=items
                || Int32.Parse(numbers[1].Value,CultureInfo.InvariantCulture)!=selected) return false;
            var formatted=new StringBuilder(64);
            if(StrFormatByteSizeW((long)bytes,formatted,(uint)formatted.Capacity)==IntPtr.Zero)
                throw new InvalidOperationException("Size formatting failed.");
            return text.TrimEnd().EndsWith(formatted.ToString(),StringComparison.Ordinal);
        }
        public void Dispose() {
            if(accessible!=null){Marshal.ReleaseComObject(accessible);accessible=null;}
        }
    }
}
