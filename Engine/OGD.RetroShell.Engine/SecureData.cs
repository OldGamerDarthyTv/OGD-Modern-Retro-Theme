// OGD Modern Retro Theme - Engine: the shared data folder (C:\ProgramData\OGD\RetroShell) writable by administrators only.
// Copyright (C) 2026 #OGD Productions (Luigi Sestili Spurio)
// SPDX-License-Identifier: GPL-3.0-or-later
//
// 2.0.1.3: Windows lets every user create files under C:\ProgramData. The app reads its backups from there while it runs
// as administrator, so a normal account could have left a fake one for "Ripristina" to apply. The folder now keeps
// SYSTEM and Administrators in control, everybody else reads. Backups are also checked against the catalog (Debloater).
using System;
using System.IO;
using System.Security.AccessControl;
using System.Security.Principal;

namespace OGD.RetroShell.Engine
{
    internal static class SecureData
    {
        static readonly SecurityIdentifier System_ = new(WellKnownSidType.LocalSystemSid, null);
        static readonly SecurityIdentifier Admins = new(WellKnownSidType.BuiltinAdministratorsSid, null);
        static readonly SecurityIdentifier Users = new(WellKnownSidType.BuiltinUsersSid, null);
        static readonly SecurityIdentifier Creator = new(WellKnownSidType.CreatorOwnerSid, null);
        static readonly SecurityIdentifier Installer = new("S-1-5-80-956008885-3418522649-1831038044-1853292631-2271478464");
        const InheritanceFlags Deep = InheritanceFlags.ContainerInherit | InheritanceFlags.ObjectInherit;
        const FileSystemRights Control = FileSystemRights.Delete | FileSystemRights.DeleteSubdirectoriesAndFiles | FileSystemRights.ChangePermissions | FileSystemRights.TakeOwnership;

        /// <summary>Protects the folder (administrator only; quick when it is already done). Null = fine, else why it is not.</summary>
        public static string Protect()
        {
            string ogd = Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.CommonApplicationData), "OGD");
            return Protect(ogd, Path.Combine(ogd, "RetroShell"));
        }

        internal static string Protect(string parent, string folder)
        {
            try
            {
                Directory.CreateDirectory(folder);
                if (IsLink(parent) || IsLink(folder)) return "la cartella dei dati e un collegamento a un altra cartella: " + folder;
                ProtectParent(new DirectoryInfo(parent));
                var dir = new DirectoryInfo(folder);
                if (IsProtected(dir)) return null;
                // The root first: from here on nobody else can add files while the old ones are put right.
                var sec = new DirectorySecurity();
                sec.SetAccessRuleProtection(true, false);
                foreach (FileSystemAccessRule r in sec.GetAccessRules(true, true, typeof(SecurityIdentifier))) sec.RemoveAccessRuleSpecific(r);
                sec.AddAccessRule(new FileSystemAccessRule(System_, FileSystemRights.FullControl, Deep, PropagationFlags.None, AccessControlType.Allow));
                sec.AddAccessRule(new FileSystemAccessRule(Admins, FileSystemRights.FullControl, Deep, PropagationFlags.None, AccessControlType.Allow));
                sec.AddAccessRule(new FileSystemAccessRule(Users, FileSystemRights.ReadAndExecute, Deep, PropagationFlags.None, AccessControlType.Allow));
                sec.SetOwner(Admins);
                dir.SetAccessControl(sec);
                var bad = Reset(dir);
                if (bad != null) return bad;
                return IsProtected(dir) ? null : "permessi non applicati a " + folder;
            }
            catch (Exception ex) { return ex.Message; }
        }

        static bool IsLink(string p) => (File.GetAttributes(p) & FileAttributes.ReparsePoint) != 0;

        static bool IsProtected(DirectoryInfo dir)
        {
            var s = dir.GetAccessControl(AccessControlSections.Access | AccessControlSections.Owner);
            if (!s.AreAccessRulesProtected || !Trusted(s.GetOwner(typeof(SecurityIdentifier)))) return false;
            foreach (FileSystemAccessRule r in s.GetAccessRules(true, true, typeof(SecurityIdentifier)))
                if (r.AccessControlType == AccessControlType.Allow && !Trusted(r.IdentityReference) &&
                    (r.FileSystemRights & ~(FileSystemRights.ReadAndExecute | FileSystemRights.Synchronize)) != 0) return false;
            return true;
        }
        static bool Trusted(IdentityReference id) => id.Equals(System_) || id.Equals(Admins) || id.Equals(Installer);

        // C:\ProgramData\OGD may belong to other #OGD programs: it is changed only if somebody else could swap our folder.
        static void ProtectParent(DirectoryInfo dir)
        {
            var s = dir.GetAccessControl(AccessControlSections.Access | AccessControlSections.Owner);
            bool risky = false;
            foreach (FileSystemAccessRule r in s.GetAccessRules(true, true, typeof(SecurityIdentifier)))
                risky |= r.AccessControlType == AccessControlType.Allow && !Trusted(r.IdentityReference) && !r.IdentityReference.Equals(Creator) && (r.FileSystemRights & Control) != 0;
            if (!risky && Trusted(s.GetOwner(typeof(SecurityIdentifier)))) return;
            if (risky)
            {
                // Same rights Windows gives to a new folder in ProgramData, without the personal ones.
                s.SetAccessRuleProtection(true, false);
                foreach (FileSystemAccessRule r in s.GetAccessRules(true, false, typeof(SecurityIdentifier))) s.RemoveAccessRuleSpecific(r);
                s.AddAccessRule(new FileSystemAccessRule(System_, FileSystemRights.FullControl, Deep, PropagationFlags.None, AccessControlType.Allow));
                s.AddAccessRule(new FileSystemAccessRule(Admins, FileSystemRights.FullControl, Deep, PropagationFlags.None, AccessControlType.Allow));
                s.AddAccessRule(new FileSystemAccessRule(Creator, FileSystemRights.FullControl, Deep, PropagationFlags.InheritOnly, AccessControlType.Allow));
                s.AddAccessRule(new FileSystemAccessRule(Users, FileSystemRights.ReadAndExecute, Deep, PropagationFlags.None, AccessControlType.Allow));
                s.AddAccessRule(new FileSystemAccessRule(Users, FileSystemRights.CreateFiles | FileSystemRights.CreateDirectories, InheritanceFlags.ContainerInherit, PropagationFlags.None, AccessControlType.Allow));
            }
            s.SetOwner(Admins);
            dir.SetAccessControl(s);
        }

        // Files that were already there: owner Administrators, only the rights inherited from the folder.
        static string Reset(DirectoryInfo dir)
        {
            foreach (var e in dir.EnumerateFileSystemInfos())
            {
                if ((e.Attributes & FileAttributes.ReparsePoint) != 0) return "collegamento inatteso nella cartella dei dati: " + e.FullName;
                FileSystemSecurity s = e is DirectoryInfo d0 ? d0.GetAccessControl(AccessControlSections.Access) : ((FileInfo)e).GetAccessControl(AccessControlSections.Access);
                foreach (FileSystemAccessRule r in s.GetAccessRules(true, false, typeof(SecurityIdentifier))) s.RemoveAccessRuleSpecific(r);
                s.SetAccessRuleProtection(false, false);
                s.SetOwner(Admins);
                if (e is DirectoryInfo d) { d.SetAccessControl((DirectorySecurity)s); var bad = Reset(d); if (bad != null) return bad; }
                else ((FileInfo)e).SetAccessControl((FileSecurity)s);
            }
            return null;
        }
    }
}
