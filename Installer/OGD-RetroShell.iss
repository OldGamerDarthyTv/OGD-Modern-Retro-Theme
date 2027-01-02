; OGD RetroShell - setup (Inno Setup 7.1+)
; Copyright (C) 2026 #OGD Productions (Luigi Sestili Spurio) - GPL-3.0-or-later
;
; Built by COMPILA-TUTTO.cmd (Tools\Build-All.ps1) or the GitHub CI, which pass /DAppVersion and /DAppVerText. Before compiling, Patch\App (Electron + engine) and
; Patch\Start (OGD Start) must be built. /DIncludeMicrosoftAssets=1 adds Patch\Assets\Win10 (personal builds
; only: those files are Microsoft's and never go into public releases).

#define AppName "OGD Modern Retro Theme"
#ifndef AppVersion
  #define AppVersion "2.0.1.13"
#endif
#ifndef AppVerText
  #define AppVerText "2.0.1.13 DEV"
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
; 2.0.1.2: the program folder has the new name too. The old folder (OGD RetroShell) is renamed by CurStepChanged below, and
; Move-Folder.ps1 changes the paths of the wallpaper and of the saved themes. AppId is unchanged: one entry in Installed apps.
DefaultDirName={autopf}\OGD PRODUCTIONS\OGD Modern Retro Theme
UsePreviousAppDir=no
; No "the folder already exists" question: the setup says by itself which version it removes (Ready page).
DirExistsWarning=no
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
WizardImageBackColor=$000000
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
it.OldFound=Versione precedente, viene tolta prima di installare questa:
en.OldFound=Previous version, removed before installing this one:
it.OldKept=Restano le tue impostazioni, gli sfondi e i salvataggi per tornare indietro.
en.OldKept=Your settings, wallpapers and undo data are kept.
it.RemovingOld=Tolgo la versione precedente...
en.RemovingOld=Removing the previous version...
it.OldLocked=Alcuni file della versione precedente erano in uso e non sono stati tolti. Riavvia il PC, poi cancella questa cartella:
en.OldLocked=Some files of the previous version were in use and could not be removed. Restart the PC, then delete this folder:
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
Source: "{#SourceRoot}\Docs\LICENZE-TERZE-PARTI.md"; DestDir: "{app}\Docs"; Flags: ignoreversion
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
; The folder of 1.6.x and the old launcher go away. The one of 1.7.0.0-2.0.1.13 (OGD PRODUCTIONS\OGD RetroShell) has already been renamed to {app}.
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
; 2.0.1.2: our wallpapers may have been installed by an earlier version, in the folder before it was renamed.
Type: files; Name: "{app}\Assets\OGD-Wallpapers\OGD-*.jpg"
Type: files; Name: "{app}\Assets\OGD-Wallpapers-4K\OGD-*.jpg"
Type: files; Name: "{app}\Assets\OGD-Themes-Pack\OGD-*.jpg"
Type: files; Name: "{app}\Assets\OGD-Sfondi-Temi\OGD-*.jpg"
Type: dirifempty; Name: "{app}\Assets\OGD-Wallpapers"
Type: dirifempty; Name: "{app}\Assets\OGD-Wallpapers-4K"
Type: dirifempty; Name: "{app}\Assets\OGD-Themes-Pack"
Type: dirifempty; Name: "{app}\Assets\OGD-Sfondi-Temi"
Type: dirifempty; Name: "{app}\Assets"
Type: dirifempty; Name: "{app}"

[Code]
var
  OldDir, OldName: String;   // OldDir: the installed version, when its folder is not the one of this setup
  OldFound: String;          // the old folder, once found: it must go away even when only a part of it is left

const
  UninstKey = 'SOFTWARE\Microsoft\Windows\CurrentVersion\Uninstall\{6F0D6A52-3C1B-4E5A-9B7E-0D6E52A1C7F3}_is1';

function IsOurFolder(Dir: String): Boolean;
var
  Name: String;
begin
  Name := Lowercase(ExtractFileName(Dir));
  Result := ((Name = 'ogd retroshell') or (Name = 'ogd modern retro theme')) and
            FileExists(Dir + '\Remove-All.ps1') and FileExists(Dir + '\unins000.exe');
end;

procedure UseOld(Dir: String);
begin
  if (OldDir = '') and IsOurFolder(Dir) and (CompareText(Dir, RemoveBackslashUnlessRoot(WizardDirValue)) <> 0) then OldDir := Dir;
end;

procedure FindOld;
var
  Dir: String;
begin
  OldDir := ''; OldName := '';
  RegQueryStringValue(HKLM64, UninstKey, 'DisplayName', OldName);
  if not RegQueryStringValue(HKLM64, UninstKey, 'InstallLocation', Dir) then Dir := '';
  Dir := RemoveBackslashUnlessRoot(Dir);
  UseOld(Dir);
  // 2.0.1.11: OGD RetroShell can also be there beside the new version (then the registry only knows the new folder).
  UseOld(ExpandConstant('{autopf}\OGD PRODUCTIONS\OGD RetroShell'));
  UseOld(ExpandConstant('{autopf}\OGD RetroShell'));   // 1.6.x
end;

function UpdateReadyMemo(Space, NewLine, MemoUserInfoInfo, MemoDirInfo, MemoTypeInfo, MemoComponentsInfo, MemoGroupInfo, MemoTasksInfo: String): String;
begin
  FindOld;
  Result := '';
  if (OldName <> '') or (OldDir <> '') then
  begin
    Result := CustomMessage('OldFound') + NewLine;
    if OldName <> '' then Result := Result + Space + OldName + NewLine;
    if OldDir <> '' then Result := Result + Space + OldDir + NewLine;
    Result := Result + Space + CustomMessage('OldKept') + NewLine + NewLine;
  end;
  Result := Result + MemoDirInfo;
  if MemoTasksInfo <> '' then Result := Result + NewLine + NewLine + MemoTasksInfo;
end;

// Inno Setup 7 dropped the first parameter of RegisterExtraCloseApplicationsResource (6 is still used on the GitHub server).
procedure CloseBefore(FileName: String);
begin
#if VER >= 0x07000000
  RegisterExtraCloseApplicationsResource(FileName);
#else
  RegisterExtraCloseApplicationsResource(False, FileName);
#endif
end;

// The old app must be closed: its folder is about to be renamed.
procedure RegisterExtraCloseApplicationsResources;
begin
  FindOld;
  if OldDir = '' then exit;
  CloseBefore(OldDir + '\App\OGD-Modern-Retro-Theme.exe');
  CloseBefore(OldDir + '\App\OGD-RetroShell.exe');
  CloseBefore(OldDir + '\App\resources\engine\OGD-RetroShell-Engine.exe');
  CloseBefore(OldDir + '\Start\OGD-Start.exe');
end;

procedure CopyTree(Src, Dst: String);
var
  F: TFindRec;
begin
  if not FindFirst(Src + '\*', F) then exit;
  try
    ForceDirectories(Dst);
    repeat
      if (F.Name <> '.') and (F.Name <> '..') then
        if F.Attributes and FILE_ATTRIBUTE_DIRECTORY <> 0 then CopyTree(Src + '\' + F.Name, Dst + '\' + F.Name)
        else if not FileExists(Dst + '\' + F.Name) then
          if not CopyFile(Src + '\' + F.Name, Dst + '\' + F.Name, True) then Log('Non copiato: ' + Src + '\' + F.Name);
    until not FindNext(F);
  finally
    FindClose(F);
  end;
end;

procedure MoveOldFolder;
var
  NewDir: String;
  I: Integer;
begin
  NewDir := RemoveBackslashUnlessRoot(ExpandConstant('{app}'));
  FindOld;
  if OldDir = '' then exit;
  OldFound := OldDir;
  WizardForm.StatusLabel.Caption := CustomMessage('RemovingOld');
  // Explorer drops from the recent wallpapers the files it no longer finds: copy the list first, Move-Folder.ps1 puts it back.
  if not ExecAsOriginalUser(ExpandConstant('{sys}\reg.exe'), 'copy "HKCU\Software\Microsoft\Windows\CurrentVersion\Explorer\Wallpapers" ' +
    '"HKCU\Software\OGD\RetroShell\SfondiRecentiPrima" /s /f', '', SW_HIDE, ewWaitUntilTerminated, I) then I := -1;
  Log('Copia degli sfondi recenti: ' + IntToStr(I));
  // The normal way: the folder gets the new name, then [InstallDelete] deletes the old program files inside it.
  if not DirExists(NewDir) then
    for I := 1 to 4 do
    begin
      ForceDirectories(ExtractFileDir(NewDir));
      if RenameFile(OldDir, NewDir) then
      begin
        Log('Cartella rinominata: ' + OldDir + ' -> ' + NewDir);
        exit;
      end;
      Sleep(700);
    end;
  // Something in it is in use, or both folders exist: what belongs to the user is copied, the old folder is deleted at the end.
  Log('Cartella non rinominata, copio sfondi e report: ' + OldDir);
  CopyTree(OldDir + '\Assets\OGD-Wallpapers', NewDir + '\Assets\OGD-Wallpapers');
  CopyTree(OldDir + '\Assets\OGD-Wallpapers-4K', NewDir + '\Assets\OGD-Wallpapers-4K');
  CopyTree(OldDir + '\Assets\OGD-Themes-Pack', NewDir + '\Assets\OGD-Themes-Pack');
  CopyTree(OldDir + '\Assets\OGD-Sfondi-Temi', NewDir + '\Assets\OGD-Sfondi-Temi');
  CopyTree(OldDir + '\Assets\Win10', NewDir + '\Assets\Win10');
  CopyTree(OldDir + '\Reports', NewDir + '\Reports');
  // 2.0.1.11: removed before the new files arrive; what is in use now is tried again at the end.
  if DelTree(OldDir, True, True, True) then Log('Cartella vecchia tolta: ' + OldDir);
end;

procedure CurStepChanged(CurStep: TSetupStep);
var
  Code: Integer;
begin
  if CurStep = ssInstall then MoveOldFolder;
  if (CurStep = ssPostInstall) and (OldFound <> '') then
  begin
    if not ExecAsOriginalUser(ExpandConstant('{sys}\WindowsPowerShell\v1.0\powershell.exe'),
      '-NoProfile -NonInteractive -ExecutionPolicy Bypass -WindowStyle Hidden -File "' + ExpandConstant('{app}\Move-Folder.ps1') +
      '" -Old "' + OldFound + '" -New "' + RemoveBackslashUnlessRoot(ExpandConstant('{app}')) + '"', '', SW_HIDE, ewWaitUntilTerminated, Code) then Code := -1;
    Log('Move-Folder.ps1 uscita: ' + IntToStr(Code));
    if DirExists(OldFound) and not DelTree(OldFound, True, True, True) then
    begin
      Log('Cartella vecchia non tolta del tutto: ' + OldFound);
      if not WizardSilent then MsgBox(CustomMessage('OldLocked') + #13#10#13#10 + OldFound, mbInformation, MB_OK);
    end;
  end;
  // 2.0.1.11: the copies of OGD-Start.exe in the user's profile are part of the old version: replaced now, not at the next Apply.
  // Up to 2.0.1.13 there were two, each with its own entry at sign-in.
  if (CurStep = ssPostInstall) and FileExists(ExpandConstant('{app}\OgdStart.ps1')) then
  begin
    if not ExecAsOriginalUser(ExpandConstant('{sys}\WindowsPowerShell\v1.0\powershell.exe'),
      '-NoProfile -NonInteractive -ExecutionPolicy Bypass -WindowStyle Hidden -File "' + ExpandConstant('{app}\OgdStart.ps1') + '" -Action Update',
      '', SW_HIDE, ewWaitUntilTerminated, Code) then Code := -1;
    Log('OgdStart.ps1 -Action Update uscita: ' + IntToStr(Code));
  end;
end;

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
