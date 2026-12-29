// OGD Modern Retro Theme - OGD Start: closes the menu at the first click outside it.
// Copyright (C) 2026 #OGD Productions (Luigi Sestili Spurio)
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Windows does not always give the focus to a window opened from the background: without focus the menu never
// "lost" it and stayed open. The hook lives only while the menu is on screen (and for a moment after).
using System;
using System.Diagnostics;
using System.Runtime.InteropServices;
using System.Windows.Threading;

namespace OGD.Start
{
    internal static class ClickWatcher
    {
        static readonly MouseProc proc = HookProc;
        static readonly uint ownPid = (uint)Environment.ProcessId;
        static IntPtr hook;
        static Action outside;
        static Dispatcher ui;
        static DispatcherTimer release;
        static bool watching, down;
        static int clicks, closingClick = -1;
        static long upAt;

        /// <summary>True while the click that closed the menu is still going on: on the Start button the same click
        /// also asks to open it, and the menu came straight back.</summary>
        public static bool SameClickAsClose => closingClick == clicks && (down || Environment.TickCount64 - upAt < 700);

        public static void Begin(Dispatcher dispatcher, Action onOutside)
        {
            ui = dispatcher; outside = onOutside; watching = true; closingClick = -1;
            release?.Stop();
            if (hook != IntPtr.Zero) return;
            hook = SetWindowsHookEx(14 /*WH_MOUSE_LL*/, proc, GetModuleHandle(null), 0);
            if (hook == IntPtr.Zero) Log.Write("controllo dei clic non attivo: " + Marshal.GetLastWin32Error());
        }

        public static void End()
        {
            watching = false;
            if (hook == IntPtr.Zero || ui == null) return;
            if (release == null)
            {
                release = new DispatcherTimer(DispatcherPriority.Background, ui) { Interval = TimeSpan.FromSeconds(1) };
                release.Tick += (_, _) =>
                {
                    if (watching) { release.Stop(); return; }
                    if (down) return;
                    release.Stop();
                    UnhookWindowsHookEx(hook); hook = IntPtr.Zero;
                };
            }
            release.Stop(); release.Start();
        }

        internal static string State => $"controllo={(hook != IntPtr.Zero)} clic visti={clicks} ultimo sopra il processo {lastPid} (noi {ownPid})";
        static uint lastPid;

        static IntPtr HookProc(int code, IntPtr w, IntPtr l)
        {
            if (code >= 0)
            {
                int msg = w.ToInt32();
                if (msg is 0x201 or 0x204 or 0x207) Pressed(Marshal.PtrToStructure<POINT>(l));
                else if (msg is 0x202 or 0x205 or 0x208) Released();
            }
            return CallNextHookEx(hook, code, w, l);
        }

        static void Pressed(POINT p)
        {
            var h = WindowFromPoint(p);
            GetWindowThreadProcessId(h, out uint pid);
            lastPid = pid;
            Pressed(pid == ownPid && !IsPanel(h));   // the menu itself and its pop-up menus
        }

        /// <summary>"Impostazioni OGD" and "Proprieta del computer" are windows of this process too, but not part of the menu.</summary>
        internal static bool IsPanel(IntPtr h) =>
            System.Windows.Interop.HwndSource.FromHwnd(h)?.RootVisual is SettingsWindow or ComputerWindow or PickerWindow;

        internal static void Pressed(bool inside)
        {
            clicks++; down = true;
            if (!watching || inside) return;
            closingClick = clicks;
            ui.BeginInvoke(outside);
        }

        internal static void Released() { down = false; upAt = Environment.TickCount64; }

        [StructLayout(LayoutKind.Sequential)] struct POINT { public int x, y; }
        delegate IntPtr MouseProc(int code, IntPtr w, IntPtr l);
        [DllImport("user32.dll", SetLastError = true)] static extern IntPtr SetWindowsHookEx(int id, MouseProc fn, IntPtr mod, uint thread);
        [DllImport("user32.dll")] static extern bool UnhookWindowsHookEx(IntPtr h);
        [DllImport("user32.dll")] static extern IntPtr CallNextHookEx(IntPtr h, int code, IntPtr w, IntPtr l);
        [DllImport("kernel32.dll", CharSet = CharSet.Unicode)] static extern IntPtr GetModuleHandle(string name);
        [DllImport("user32.dll")] static extern IntPtr WindowFromPoint(POINT p);
        [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr h, out uint pid);
    }
}
