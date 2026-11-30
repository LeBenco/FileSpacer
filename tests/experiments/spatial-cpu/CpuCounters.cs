using System;
using System.ComponentModel;
using System.Runtime.InteropServices;

namespace FileSpacerCpuBench {
    public static class Counters {
        [StructLayout(LayoutKind.Sequential)]
        struct FileTime { public uint Low, High; }

        [DllImport("kernel32.dll", SetLastError=true)]
        static extern bool QueryProcessCycleTime(IntPtr process, out ulong cycles);
        [DllImport("kernel32.dll", SetLastError=true)]
        static extern bool GetProcessTimes(IntPtr process, out FileTime created,
            out FileTime exited, out FileTime kernel, out FileTime user);

        public static ulong ProcessCpuTicks(IntPtr process) {
            FileTime created, exited, kernel, user;
            if (!GetProcessTimes(process, out created, out exited, out kernel, out user))
                throw new Win32Exception(Marshal.GetLastWin32Error());
            return (((ulong)kernel.High << 32) | kernel.Low)
                + (((ulong)user.High << 32) | user.Low);
        }

        public static ulong ProcessCycles(IntPtr process) {
            ulong cycles;
            if (!QueryProcessCycleTime(process, out cycles))
                throw new Win32Exception(Marshal.GetLastWin32Error());
            return cycles;
        }
    }
}
