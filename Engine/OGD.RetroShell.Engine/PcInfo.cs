// OGD Modern Retro Theme - Engine: the hardware lines of the reports (2.0.1.11). No name of the PC or of the user.
// Copyright (C) 2026 #OGD Productions (Luigi Sestili Spurio)
// SPDX-License-Identifier: GPL-3.0-or-later
using System;
using System.IO;
using System.Runtime.InteropServices;
using System.Text.Json.Nodes;
using Microsoft.Win32;
using Microsoft.Win32.SafeHandles;

namespace OGD.RetroShell.Engine
{
    internal static class PcInfo
    {
        public static JsonObject Read() => new()
        {
            ["Windows"] = Windows(),
            ["Cpu"] = Value(@"HARDWARE\DESCRIPTION\System\CentralProcessor\0", "ProcessorNameString").Trim(),
            ["Core"] = Environment.ProcessorCount,
            ["RamGB"] = Math.Round(GC.GetGCMemoryInfo().TotalAvailableMemoryBytes / 1073741824.0, 1),
            ["Disco"] = SystemDisk(),
            ["LiberiGB"] = FreeSpace(),
        };
        static string Value(string key, string name)
        {
            try { using var k = Registry.LocalMachine.OpenSubKey(key); return k?.GetValue(name)?.ToString() ?? "?"; } catch { return "?"; }
        }
        static string Windows()
        {
            const string k = @"SOFTWARE\Microsoft\Windows NT\CurrentVersion";
            return Value(k, "DisplayVersion") + " (" + Value(k, "CurrentBuildNumber") + "." + Value(k, "UBR") + ")";
        }
        static double FreeSpace()
        {
            try { return Math.Round(new DriveInfo(Path.GetPathRoot(Environment.SystemDirectory)).AvailableFreeSpace / 1073741824.0, 1); } catch { return -1; }
        }

        // A disk that has to move its head is a hard disk (the same question Windows asks to defragment it or not).
        [StructLayout(LayoutKind.Sequential)] struct Query { public int PropertyId, QueryType; public byte Extra; }
        [StructLayout(LayoutKind.Sequential)] struct SeekPenalty { public int Version, Size; public byte Incurs; }
        [DllImport("kernel32.dll", SetLastError = true, CharSet = CharSet.Unicode)]
        static extern SafeFileHandle CreateFileW(string name, uint access, uint share, IntPtr sec, uint mode, uint flags, IntPtr template);
        [DllImport("kernel32.dll", SetLastError = true)]
        static extern bool DeviceIoControl(SafeFileHandle h, uint code, ref Query q, int qSize, out SeekPenalty r, int rSize, out int got, IntPtr overlapped);
        static string SystemDisk()
        {
            try
            {
                string drive = Path.GetPathRoot(Environment.SystemDirectory).TrimEnd('\\');
                using var h = CreateFileW(@"\\.\" + drive, 0, 3, IntPtr.Zero, 3, 0, IntPtr.Zero);
                if (h.IsInvalid) return "?";
                var q = new Query { PropertyId = 7 };   // StorageDeviceSeekPenaltyProperty, standard query
                if (!DeviceIoControl(h, 0x2D1400, ref q, Marshal.SizeOf<Query>(), out var r, Marshal.SizeOf<SeekPenalty>(), out int got, IntPtr.Zero) || got < 9) return "?";
                return r.Incurs != 0 ? "HDD" : "SSD";
            }
            catch { return "?"; }
        }
    }
}
