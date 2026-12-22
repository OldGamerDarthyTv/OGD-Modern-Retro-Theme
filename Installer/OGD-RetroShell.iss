; OGD RetroShell - setup (Inno Setup 7.1+)
; Copyright (C) 2026 #OGD Productions (Luigi Sestili Spurio) - GPL-3.0-or-later
;
; Built by COMPILA-TUTTO.cmd (Tools\Build-All.ps1) or the GitHub CI, which pass /DAppVersion and /DAppVerText. Before compiling, Patch\App (Electron + engine) and
; Patch\Start (OGD Start) must be built. /DIncludeMicrosoftAssets=1 adds Patch\Assets\Win10 (personal builds
; only: those files are Microsoft's and never go into public releases).

#define AppName "OGD Modern Retro Theme"
#ifndef AppVersion
  #define AppVersion "2.0.0.8"
#endif
#ifndef AppVerText
  #define AppVerText "2.0.0.8 ALPHA"
#endif
#define Publisher "#OGD Productions"
#ifndef IncludeMicrosoftAssets
  #define IncludeMicrosoftAssets 0
#endif
#ifndef SourceRoot
  #define SourceRoot ".."
#endif

[Setup]
AppId={{6F0D6A52-3C1B-4E5A-9B7E-0D6E52A1C7F3}
AppName={#AppName}
AppVersion={#AppVersion}
AppVerName={#AppName} {#AppVerText}
VersionInfoVersion={#AppVersion}
VersionInfoProductTextVersion={#AppVerText}
AppPublisher={#Publisher}
AppPublisherURL=https://oldgamerdarthytv.github.io/
AppSupportURL=https://github.com/OldGamerDarthyTv/OGD-Modern-Retro-Theme
AppCopyright=Copyright (C) 2026 {#Publisher} (Luigi Sestili Spurio)
DefaultDirName={autopf}\OGD PRODUCTIONS\OGD RetroShell
UsePreviousAppDir=no
; 2.0.0.8: the app was called OGD RetroShell. The folder in Program Files keeps the old name on purpose: the wallpaper
; in use points into it. AppId is unchanged, so this setup updates the old app instead of sitting next to it.
UsePreviousGroup=no
DefaultGroupName=OGD Modern Retro Theme
DisableProgramGroupPage=yes
PrivilegesRequired=admin
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=10.0.22000
LicenseFile={#SourceRoot}\LICENSE
OutputDir=Output
OutputBaseFilename=OGD-Modern-Retro-Theme-Setup-{#AppVersion}
SetupIconFile=setup.ico
UninstallDisplayIcon={app}\App\OGD-Modern-Retro-Theme.exe,0
UninstallDisplayName={#AppName} {#AppVerText}
WizardStyle=modern dark includetitlebar
WizardImageFile=wizard-100.bmp,wizard-200.bmp
WizardSmallImageFile=small-55.bmp,small-110.bmp
WizardImageBackColor=$0F0B0B
Compression=lzma2/max
SolidCompression=yes
CloseApplications=yes
RestartApplications=no
ChangesEnvironment=no
SetupLogging=yes

[Languages]
Name: "it"; MessagesFile: "compiler:Languages\Italian.isl"
Name: "en"; MessagesFile: "compiler:Default.isl"

[CustomMessages]
it.Desktop=Icona sul desktop
en.Desktop=Desktop icon
it.Wall4K=Pacchetto sfondi 4K: 60 sfondi #OGD in 4 collezioni (Originali, Cinematica V2, Minimal, Alto contrasto), circa 48 MB
en.Wall4K=4K wallpaper pack: 60 #OGD wallpapers in 4 collections (Originals, Cinematic V2, Minimal, High contrast), about 48 MB
it.DotNet=Installa il .NET 11 Desktop Runtime di Microsoft (serve a OGD Start e al Retro Debloater)
en.DotNet=Install Microsoft .NET 11 Desktop Runtime (needed by OGD Start and Retro Debloater)
it.RunApp=Avvia OGD Modern Retro Theme
en.RunApp=Start OGD Modern Retro Theme
it.Restart=Riavvia Esplora risorse
en.Restart=Restart File Explorer
it.InstallingDotNet=Installo il .NET 11 Desktop Runtime (winget)...
en.InstallingDotNet=Installing .NET 11 Desktop Runtime (winget)...
it.AskRemoveAll=RIPRISTINO COMPLETO%n%nVuoi riportare Windows com'era PRIMA di installare l'app? Tornano gli originali di tema, icone, menu, prestazioni, OGD Start e mod Windhawk.%n%nConsigliato: Si. Con No le modifiche restano attive anche dopo la disinstallazione.
en.AskRemoveAll=FULL RESTORE%n%nDo you want Windows back as it was BEFORE installing the app? The originals of theme, icons, menu, performance, OGD Start and the Windhawk mod come back.%n%nRecommended: Yes. With No the changes stay active after uninstalling.
it.AskDebloater=Fanno parte del ripristino completo anche le impostazioni cambiate dal #OGD Retro Debloater (privacy, servizi, gaming). Le rimetto com'erano?%n%nLe app tolte non tornano da sole: si reinstallano dal Microsoft Store.
en.AskDebloater=The full restore also covers the settings changed by #OGD Retro Debloater (privacy, services, gaming). Put them back?%n%nRemoved apps do not come back by themselves: reinstall them from the Microsoft Store.
it.RemoveFailed=Il ripristino non e completo: alcune voci non sono tornate com'erano. I backup sono rimasti al loro posto: reinstalla l'app e usa Ripristino, oppure guarda il registro:
en.RemoveFailed=The restore is not complete: some items did not go back. The backups are still in place: install the app again and use Restore, or read the log:
it.Pwsh=Installa PowerShell 7 di Microsoft (requisito: l'app lo usa per applicare e ripristinare)
en.Pwsh=Install Microsoft PowerShell 7 (required: the app uses it to apply and restore)
it.Windhawk=Installa Windhawk, programma gratuito di terze parti (requisito per barra, pulsante Start e finestre nel tema scelto)
en.Windhawk=Install Windhawk, a free third-party program (required for taskbar, Start button and windows in the chosen theme)
it.InstallingPwsh=Installo PowerShell 7 (winget)...
en.InstallingPwsh=Installing PowerShell 7 (winget)...
it.InstallingWindhawk=Installo Windhawk (winget)...
en.InstallingWindhawk=Installing Windhawk (winget)...
it.Removing=Annullo le modifiche di OGD Modern Retro Theme (alcuni secondi, Esplora risorse si riavvia)...
en.Removing=Undoing OGD Modern Retro Theme changes (a few seconds, File Explorer restarts)...

[Tasks]
Name: "desktop"; Description: "{cm:Desktop}"; Flags: unchecked
Name: "dotnet"; Description: "{cm:DotNet}"; Check: NeedsDotNet
; 22/12/2026 (Luis): PowerShell 7 and Windhawk are requirements too. Ticked, shown only when missing; whoever does not want them can untick.
Name: "pwsh"; Description: "{cm:Pwsh}"; Check: NeedsPwsh
Name: "windhawk"; Description: "{cm:Windhawk}"; Check: NeedsWindhawk
; 1.7.3.0: the 60 4K wallpapers (about 48 MB) are copied only with this task.
Name: "wall4k"; Description: "{cm:Wall4K}"

[Files]
; The product (launcher, modules, assets, built App and Start). Microsoft assets only in personal builds.
#if IncludeMicrosoftAssets
Source: "{#SourceRoot}\Patch\*"; DestDir: "{app}"; Flags: recursesubdirs createallsubdirs ignoreversion; Excludes: "Assets\OGD-Wallpapers-4K\*,Reports\*,*.log"
#else
Source: "{#SourceRoot}\Patch\*"; DestDir: "{app}"; Flags: recursesubdirs createallsubdirs ignoreversion; Excludes: "Assets\Win10\*,Assets\OGD-Wallpapers-4K\*,Reports\*,*.log"
#endif
Source: "{#SourceRoot}\Patch\Assets\OGD-Wallpapers-4K\*"; DestDir: "{app}\Assets\OGD-Wallpapers-4K"; Tasks: wall4k; Flags: recursesubdirs createallsubdirs ignoreversion
Source: "{#SourceRoot}\LICENSE"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#SourceRoot}\Docs\CHANGELOG-{#AppVersion}.md"; DestDir: "{app}\Docs"; Flags: ignoreversion
Source: "setup.ico"; DestDir: "{app}"; DestName: "OGD-RetroShell.ico"; Flags: ignoreversion

[Icons]
Name: "{group}\OGD Modern Retro Theme"; Filename: "{app}\App\OGD-Modern-Retro-Theme.exe"; WorkingDir: "{app}\App"; Comment: "OGD Modern Retro Theme - Windows 11 in stile Windows 10 e #OGD Retro Debloater"
Name: "{group}\{cm:Restart}"; Filename: "{app}\RIAVVIA-ESPLORA-RISORSE.cmd"; WorkingDir: "{app}"
Name: "{group}\{cm:UninstallProgram,{#AppName}}"; Filename: "{uninstallexe}"
Name: "{autodesktop}\OGD Modern Retro Theme"; Filename: "{app}\App\OGD-Modern-Retro-Theme.exe"; WorkingDir: "{app}\App"; Tasks: desktop

[Run]
Filename: "{code:WingetPath}"; Parameters: "install --id Microsoft.DotNet.DesktopRuntime.11 --exact --silent --accept-package-agreements --accept-source-agreements --disable-interactivity"; StatusMsg: "{cm:InstallingDotNet}"; Tasks: dotnet; Check: HasWinget; Flags: runhidden waituntilterminated
Filename: "{code:WingetPath}"; Parameters: "install --id Microsoft.PowerShell --source winget --exact --silent --accept-package-agreements --accept-source-agreements --disable-interactivity"; StatusMsg: "{cm:InstallingPwsh}"; Tasks: pwsh; Check: HasWinget; Flags: runhidden waituntilterminated
Filename: "{code:WingetPath}"; Parameters: "install --id RamenSoftware.Windhawk --source winget --exact --silent --accept-package-agreements --accept-source-agreements --disable-interactivity"; StatusMsg: "{cm:InstallingWindhawk}"; Tasks: windhawk; Check: HasWinget; Flags: runhidden waituntilterminated
Filename: "{app}\App\OGD-Modern-Retro-Theme.exe"; WorkingDir: "{app}\App"; Description: "{cm:RunApp}"; Flags: postinstall nowait skipifsilent shellexec

[InstallDelete]
; 1.7.0.0: new folder C:\Program Files\OGD PRODUCTIONS\OGD RetroShell - the old one (1.6.x) and the old launcher go away.
Type: filesandordirs; Name: "{autopf}\OGD RetroShell"
; 2.0.0.8: every setup first deletes the program files of ANY earlier version, so nothing old is left behind.
; Kept on purpose: Assets\OGD-Wallpapers, OGD-Wallpapers-4K, OGD-Themes-Pack, OGD-Sfondi-Temi and Win10 (the desktop wallpaper in use
; points into them), Reports, unins000.* (the uninstaller). The old uninstaller is NOT run: when silent it would also
; undo every change made to Windows. Never use "{app}\*" here.
Type: filesandordirs; Name: "{app}\App"
Type: filesandordirs; Name: "{app}\Start"
Type: filesandordirs; Name: "{app}\Shell"
Type: filesandordirs; Name: "{app}\Docs"
Type: filesandordirs; Name: "{app}\Assets\Win10Light"
Type: filesandordirs; Name: "{app}\Assets\Win10Modern"
Type: filesandordirs; Name: "{app}\Assets\OGD-Icone-Temi"
Type: filesandordirs; Name: "{app}\Assets\Windhawk"
Type: files; Name: "{app}\*.ps1"
Type: files; Name: "{app}\*.cmd"
Type: files; Name: "{app}\*.txt"
Type: files; Name: "{app}\*.md"
Type: files; Name: "{app}\OGD-RetroShell-Launcher.ps1"
; 2.0.0.8: shortcuts with the old name (all users: made only by our setup).
Type: files; Name: "{commonprograms}\OGD RetroShell\*.lnk"
Type: dirifempty; Name: "{commonprograms}\OGD RetroShell"
Type: files; Name: "{autodesktop}\OGD RetroShell.lnk"
Type: files; Name: "{app}\AVVIA.cmd"
Type: files; Name: "{app}\Startup-UI.ps1"
Type: files; Name: "{group}\#OGD Retro Debloater.lnk"
Type: files; Name: "{autodesktop}\#OGD Retro Debloater.lnk"
; Aero Lite (1.7.1.0-1.7.2.1) has been removed: its script goes away on update. Its leftovers in the registry
; are undone by Remove-All.ps1 (uninstall, "Remove all") and by the app engine (-AeroLiteLegacyOnly) at the next Apply.
Type: files; Name: "{app}\AeroLite.ps1"

[UninstallDelete]
Type: filesandordirs; Name: "{app}\Reports"
Type: filesandordirs; Name: "{app}\App"
Type: filesandordirs; Name: "{app}\Start"

[Code]
// HF1 (22/12/2026): a preview runtime (folder "11.0.0-rc...") does not run apps built for .NET 11: only a final
// 11.x (no "-" in the folder name) counts, both the desktop runtime and the base runtime the engine uses.
function HasFinal11(Dir: String): Boolean;
var
  FindRec: TFindRec;
begin
  Result := False;
  if FindFirst(ExpandConstant('{commonpf64}\dotnet\shared\') + Dir + '\11.*', FindRec) then
  try
    repeat
      if (FindRec.Attributes and FILE_ATTRIBUTE_DIRECTORY <> 0) and (Pos('-', FindRec.Name) = 0) then Result := True;
    until Result or not FindNext(FindRec);
  finally
    FindClose(FindRec);
  end;
end;

function NeedsDotNet: Boolean;
begin
  Result := not (HasFinal11('Microsoft.WindowsDesktop.App') and HasFinal11('Microsoft.NETCore.App'));
end;

function NeedsPwsh: Boolean;
begin
  Result := not (FileExists(ExpandConstant('{commonpf64}\PowerShell\7\pwsh.exe')) or
                 FileExists(ExpandConstant('{localappdata}\Microsoft\WindowsApps\pwsh.exe')));
end;

function NeedsWindhawk: Boolean;
begin
  Result := not FileExists(ExpandConstant('{commonpf64}\Windhawk\windhawk.exe'));
end;

function WingetPath(Param: String): String;
begin
  Result := ExpandConstant('{localappdata}\Microsoft\WindowsApps\winget.exe');
end;

function HasWinget: Boolean;
begin
  Result := FileExists(WingetPath(''));
end;

procedure CurUninstallStepChanged(CurUninstallStep: TUninstallStep);
var
  Args, Ps: String;
  Code: Integer;
  Undo, Debloat: Boolean;
begin
  if CurUninstallStep <> usUninstall then exit;
  // Files are still there: undo the Windows changes first (silent uninstall: undo RetroShell, keep debloater choices).
  if UninstallSilent then
  begin
    Undo := True;
    Debloat := False;
  end
  else
  begin
    Undo := MsgBox(CustomMessage('AskRemoveAll'), mbConfirmation, MB_YESNO or MB_DEFBUTTON1) = IDYES;
    Debloat := Undo and DirExists(ExpandConstant('{commonappdata}\OGD\RetroShell\Debloater')) and
               (MsgBox(CustomMessage('AskDebloater'), mbConfirmation, MB_YESNO or MB_DEFBUTTON1) = IDYES);
  end;
  if not Undo then exit;
  Args := '-NoProfile -NonInteractive -ExecutionPolicy Bypass -WindowStyle Hidden -File "' + ExpandConstant('{app}\Remove-All.ps1') + '"';
  if Debloat then Args := Args + ' -IncludeDebloater';
  UninstallProgressForm.StatusLabel.Caption := CustomMessage('Removing');
  // The uninstaller may be a 32-bit process: {sys} would then start the 32-bit PowerShell, which sees another registry.
  // Sysnative exists only for 32-bit processes; Remove-All.ps1 also checks by itself.
  Ps := ExpandConstant('{win}\Sysnative\WindowsPowerShell\v1.0\powershell.exe');
  if not FileExists(Ps) then Ps := ExpandConstant('{sys}\WindowsPowerShell\v1.0\powershell.exe');
  if not Exec(Ps, Args, ExpandConstant('{app}'), SW_HIDE, ewWaitUntilTerminated, Code) then Code := -1;
  Log('Remove-All.ps1 uscita: ' + IntToStr(Code));
  if (Code <> 0) and not UninstallSilent then
    MsgBox(CustomMessage('RemoveFailed') + #13#10#13#10 + ExpandConstant('{commonappdata}\OGD\RetroShell\disinstallazione.log'), mbError, MB_OK);
end;
