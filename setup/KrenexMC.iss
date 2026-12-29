#include "out\inno\version.iss"
#ifdef SandboxId
  #define ProductId SandboxId
  #define DesktopPath "{app}\test-desktop"
  #define StartPath "{app}\test-menu"
#else
  #define ProductId "KrenexMC.Inno"
  #define DesktopPath "{userdesktop}"
  #define StartPath "{userprograms}"
#endif

[Setup]
AppId={#ProductId}
AppName=KrenexMC
AppVersion={#ReleaseVersion}
AppPublisher=Krenex Team
AppCopyright=Copyright (c) 2026 Krenex Team
VersionInfoVersion={#ReleaseVersion}.0.0
VersionInfoProductName=KrenexMC
VersionInfoDescription=KrenexMC Setup
DefaultDirName={localappdata}\Programs\KrenexMC
DisableDirPage=no
DisableProgramGroupPage=yes
DisableWelcomePage=no
DisableReadyPage=no
ShowLanguageDialog=yes
PrivilegesRequired=lowest
SetupArchitecture=x64
ArchitecturesAllowed=x64os
ArchitecturesInstallIn64BitMode=x64os
MinVersion=10.0.17763
Compression=zip/9
SolidCompression=no
OutputDir=out
OutputBaseFilename=KrenexMC-Setup
SetupIconFile=..\cpp\KrenexMC.ico
UninstallDisplayIcon={app}\KrenexMC.exe
UninstallDisplayName=KrenexMC
SetupMutex=Local\{#ProductId}.Setup
UsePreviousAppDir=yes
UsePreviousTasks=yes
CloseApplications=no
RestartApplications=no
AllowCancelDuringInstall=yes
AllowNoIcons=yes
WizardStyle=modern dark
WizardBackColor=#101619
WizardImageFile=out\inno\wizard.bmp
WizardSmallImageFile=out\inno\logo.png
WizardImageBackColor=#101619
WizardSmallImageBackColor=#101619
#ifdef WithSignature
SignTool=KrenexAuthenticode
SignedUninstaller=yes
#endif

[Languages]
Name: "ru"; MessagesFile: "compiler:Languages\Russian.isl"
Name: "en"; MessagesFile: "compiler:Default.isl"

[Messages]
ru.WelcomeLabel1=Добро пожаловать в KrenexMC
en.WelcomeLabel1=Welcome to KrenexMC
ru.WelcomeLabel2=Установка или восстановление KrenexMC {#ReleaseVersion} для вашей учётной записи. Перед продолжением закройте KrenexMC. Данные хранятся отдельно.%n%nKrenexMC — неофициальный проект Krenex Team для Minecraft. Он не связан с Mojang или Microsoft и не одобрен ими.
en.WelcomeLabel2=Install or repair KrenexMC {#ReleaseVersion} for your Windows account. Close KrenexMC before continuing. Your data is stored separately.%n%nKrenexMC is an unofficial Minecraft project by Krenex Team. It is not affiliated with or approved by Mojang or Microsoft.

[CustomMessages]
ru.Desktop=Создать ярлык на рабочем столе
en.Desktop=Create a desktop shortcut
ru.Menu=Добавить KrenexMC в меню «Пуск»
en.Menu=Add KrenexMC to the Start menu
ru.Start=Запустить KrenexMC
en.Start=Launch KrenexMC
ru.BadDir=Выберите пустую папку на локальном диске. Для восстановления используйте прежнюю папку установки Inno Setup. Данные игры и сторонние каталоги заменять нельзя.
en.BadDir=Choose an empty folder on a local drive. Use the previous Inno Setup folder for repair. Game data and unrelated directories cannot be replaced.
ru.CloseApp=Закройте KrenexMC и повторите попытку.
en.CloseApp=Close KrenexMC and try again.
ru.NoRuntime=Установите Microsoft Edge WebView2 Runtime с сайта https://developer.microsoft.com/microsoft-edge/webview2/ и повторите проверку.
en.NoRuntime=Install Microsoft Edge WebView2 Runtime from https://developer.microsoft.com/microsoft-edge/webview2/ and try again.
ru.BackupError=Не удалось подготовить резервные копии. Проверьте права доступа и свободное место.
en.BackupError=Could not prepare backups. Check permissions and available disk space.
ru.Damaged=Проверка установленного файла не пройдена.
en.Damaged=Installed file verification failed.
ru.System=Требования
en.System=Requirements
ru.Restore=Обновление или восстановление
en.Restore=Update or repair

[Tasks]
Name: "desktop"; Description: "{cm:Desktop}"
Name: "startmenu"; Description: "{cm:Menu}"

[Files]
#include "out\inno\files.iss"

[Icons]
Name: "{#DesktopPath}\KrenexMC"; Filename: "{app}\KrenexMC.exe"; WorkingDir: "{app}"; Tasks: desktop; Check: CanCreateDesktop
Name: "{#StartPath}\KrenexMC"; Filename: "{app}\KrenexMC.exe"; WorkingDir: "{app}"; Tasks: startmenu; Check: CanCreateMenu

[Run]
Filename: "{app}\KrenexMC.exe"; WorkingDir: "{app}"; Description: "{cm:Start}"; Flags: nowait postinstall skipifsilent unchecked

[Code]
const
  RegPath = 'Software\Microsoft\Windows\CurrentVersion\Uninstall\{#ProductId}_is1';
  RuntimeKey = 'Software\Microsoft\EdgeUpdate\Clients\{F3017226-FE2A-4295-8BDF-00C3A9A7E4C5}';

var
  BackedUp: TStringList;
  InstallStarted, Committed: Boolean;
  Target: String;

function Attributes(Name: String): LongWord;
  external 'GetFileAttributesW@kernel32.dll stdcall';

function Linked(const Name: String): Boolean;
var
  Attr: LongWord;
begin
  Attr := Attributes(Name);
  Result := (Attr <> $FFFFFFFF) and ((Attr and $400) <> 0);
end;

function HasRuntime: Boolean;
var
  Version: String;
begin
  Result := RegQueryStringValue(HKLM32, RuntimeKey, 'pv', Version) and
            (Version <> '') and (Version <> '0.0.0.0');
  if not Result then
    Result := RegQueryStringValue(HKCU, RuntimeKey, 'pv', Version) and
              (Version <> '') and (Version <> '0.0.0.0');
end;

function CanCreateDesktop: Boolean;
begin
  Result := not FileExists(ExpandConstant('{#DesktopPath}\KrenexMC.lnk'));
end;

function CanCreateMenu: Boolean;
begin
  Result := not FileExists(ExpandConstant('{#StartPath}\KrenexMC.lnk'));
end;

function EmptyFolder(const Dir: String): Boolean;
var
  Entry: TFindRec;
begin
  Result := True;
  if FindFirst(AddBackslash(Dir) + '*', Entry) then
  try
    repeat
      if (Entry.Name <> '.') and (Entry.Name <> '..') then begin
        Result := False;
        Break;
      end;
    until not FindNext(Entry);
  finally
    FindClose(Entry);
  end;
end;

function SafeTarget(const Dir: String): Boolean;
var
  Parent, DataDir, Registered: String;
begin
  Result := False;
  if (Length(Dir) < 4) or (Length(Dir) > 195) or (Copy(Dir, 2, 2) <> ':\') then Exit;
  DataDir := AddBackslash(ExpandConstant('{localappdata}\KrenexMC'));
  if Pos(Uppercase(DataDir), Uppercase(AddBackslash(Dir))) = 1 then Exit;
  Parent := Dir;
  while Length(Parent) > 3 do begin
    if Linked(Parent) then Exit;
    Parent := ExtractFileDir(Parent);
  end;
  if Linked(Dir + '\assets') then Exit;
  if RegQueryStringValue(HKCU64, RegPath, 'InstallLocation', Registered) then
    Result := CompareText(RemoveBackslashUnlessRoot(Registered), Dir) = 0
  else
    Result := not FileExists(Dir) and (not DirExists(Dir) or EmptyFolder(Dir));
end;

function NextButtonClick(CurPageID: Integer): Boolean;
begin
  Result := True;
  if CurPageID = wpSelectDir then begin
    Result := SafeTarget(RemoveBackslashUnlessRoot(ExpandFileName(WizardDirValue)));
    if not Result then SuppressibleMsgBox(CustomMessage('BadDir'), mbError, MB_OK, IDOK);
  end;
end;

function UpdateReadyMemo(Space, NewLine, UserInfo, DirInfo, SetupType, Components, GroupInfo, Tasks: String): String;
begin
  Result := DirInfo + NewLine + NewLine + Tasks + NewLine + NewLine +
    CustomMessage('System') + ':' + NewLine + Space + 'Windows 10 (1809)+ x64' + NewLine;
  if HasRuntime then Result := Result + Space + 'Microsoft Edge WebView2 Runtime   OK'
  else Result := Result + Space + CustomMessage('NoRuntime');
  if RegKeyExists(HKCU64, RegPath) then
    Result := CustomMessage('Restore') + NewLine + NewLine + Result;
end;

procedure InitializeWizard;
begin
  WizardForm.WelcomeLabel1.Font.Color := $00BCF068;
  WizardForm.FinishedHeadingLabel.Font.Color := $00BCF068;
  WizardForm.PageNameLabel.Font.Color := $00BCF068;
end;

function SnapshotFile(Relative: String): Boolean;
var
  Path, Backup: String;
begin
  Result := False;
  Path := Target + Relative;
  if Linked(Path) or DirExists(Path) then Exit;
  if FileExists(Path) then begin
    Backup := ExpandConstant('{tmp}\previous\') + Relative;
    if not ForceDirectories(ExtractFileDir(Backup)) then Exit;
    if not CopyFile(Path, Backup, True) then Exit;
    if GetSHA256OfFile(Path) <> GetSHA256OfFile(Backup) then Exit;
    BackedUp.Add(Relative);
  end;
  Result := True;
end;

function PrepareToInstall(var NeedsRestart: Boolean): String;
var
  Dir: String;
begin
  Result := CustomMessage('BadDir');
  Dir := RemoveBackslashUnlessRoot(ExpandFileName(WizardDirValue));
  if not SafeTarget(Dir) then Exit;
  Result := CustomMessage('NoRuntime');
  if not HasRuntime then Exit;
#ifndef SandboxId
  Result := CustomMessage('CloseApp');
  if FindWindowByClassName('KrenexMCHost') <> 0 then Exit;
#endif
  Result := CustomMessage('BackupError');
  Target := AddBackslash(Dir);
  if BackedUp = nil then BackedUp := TStringList.Create;
  BackedUp.Clear;
#include "out\inno\snapshot.iss"
  Result := '';
end;

procedure CurStepChanged(Step: TSetupStep);
begin
  if Step = ssInstall then begin
    InstallStarted := True;
#ifdef SandboxId
    { Make the last payload path unwritable after the preflight checks. }
    if ExpandConstant('{param:TestCancel|0}') = '1' then
      CreateDir(Target + 'assets\jersey-OFL.txt');
#endif
  end;
  if Step = ssPostInstall then Committed := True;
end;

procedure DeinitializeSetup;
var
  I: Integer;
  OldFile, Dest: String;
begin
  if BackedUp = nil then Exit;
  if InstallStarted and not Committed then begin
    for I := 0 to BackedUp.Count - 1 do begin
      OldFile := ExpandConstant('{tmp}\previous\') + BackedUp[I];
      Dest := Target + BackedUp[I];
      if not Linked(ExtractFileDir(Dest)) and not Linked(Dest) then begin
        ForceDirectories(ExtractFileDir(Dest));
        if not CopyFile(OldFile, Dest, False) then Log('Restore failed: ' + BackedUp[I]);
      end;
    end;
  end;
  BackedUp.Free;
end;

function InitializeUninstall: Boolean;
begin
#ifdef SandboxId
  Result := True;
#else
  Result := FindWindowByClassName('KrenexMCHost') = 0;
  if not Result then SuppressibleMsgBox(CustomMessage('CloseApp'), mbError, MB_OK, IDOK);
#endif
end;
