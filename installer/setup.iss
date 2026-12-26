; One role-aware Inno Setup package. Build on Windows with ISCC.
#ifndef PackageDir
  #define PackageDir "..\build\package"
#endif
#ifndef OutputDir
  #define OutputDir "..\build"
#endif
#ifndef AppVersion
  #define AppVersion "0.4.0"
#endif
[Setup]
AppId={{3350E448-92C2-45BE-9511-6F9F0A0A1455}
AppName=RemoteAudio
AppVersion={#AppVersion}
AppPublisher=RemoteAudio
AppPublisherURL=https://github.com/sepisotoni/remote-audio
AppSupportURL=https://github.com/sepisotoni/remote-audio/issues
DefaultDirName={autopf}\RemoteAudio
DefaultGroupName=RemoteAudio
DisableProgramGroupPage=yes
DisableDirPage=auto
PrivilegesRequired=admin
MinVersion=10.0.17763
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
WizardStyle=modern
Compression=lzma2
SolidCompression=yes
OutputDir={#OutputDir}
OutputBaseFilename=RemoteAudio-Setup
SetupIconFile={#PackageDir}\remote-audio.ico
UninstallDisplayIcon={app}\RemoteAudioSettings.exe
UninstallDisplayName=RemoteAudio
CloseApplications=yes
RestartApplications=no
UsePreviousAppDir=yes
VersionInfoVersion={#AppVersion}

[Files]
Source: "{#PackageDir}\machine.ps1"; Flags: dontcopy noencryption
Source: "{#PackageDir}\RemoteAudioSettings.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#PackageDir}\ra-sender.exe"; DestDir: "{app}"; Flags: ignoreversion; Check: IsHost
Source: "{#PackageDir}\ra-receiver.exe"; DestDir: "{app}"; Flags: ignoreversion; Check: IsReceiver
Source: "{#PackageDir}\LANAudio.exe"; DestDir: "{app}"; Flags: ignoreversion; Check: IsReceiver
Source: "{#PackageDir}\ra-driver.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#PackageDir}\driver\*"; DestDir: "{app}\driver"; Flags: ignoreversion recursesubdirs createallsubdirs; Check: IsHost
Source: "{#PackageDir}\machine.ps1"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#PackageDir}\user-state.ps1"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#PackageDir}\README.md"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#PackageDir}\third_party\*"; DestDir: "{app}\third_party"; Flags: ignoreversion recursesubdirs createallsubdirs

[InstallDelete]
Type: files; Name: "{app}\setup.ps1"
Type: files; Name: "{app}\uninstall.ps1"
Type: files; Name: "{app}\host.ps1"
Type: files; Name: "{app}\receiver.ps1"
Type: files; Name: "{app}\ra-sender.exe"; Check: NotHost
Type: files; Name: "{app}\ra-receiver.exe"; Check: NotReceiver
Type: files; Name: "{app}\LANAudio.exe"; Check: NotReceiver
Type: filesandordirs; Name: "{app}\driver"; Check: NotHost
Type: files; Name: "{commonprograms}\RemoteAudio\Configure LAN Audio Host.lnk"
Type: files; Name: "{commonprograms}\RemoteAudio\Configure LAN Audio Receiver.lnk"
Type: files; Name: "{commonprograms}\RemoteAudio\Pair a new receiver.lnk"
Type: files; Name: "{commonprograms}\RemoteAudio\Stop LAN Audio Host.lnk"
Type: files; Name: "{commonprograms}\RemoteAudio\LAN Audio Tray.lnk"
Type: files; Name: "{commondesktop}\Configure LAN Audio Receiver.lnk"
Type: files; Name: "{commondesktop}\Share this PC (host).lnk"
Type: files; Name: "{commondesktop}\Connect to a PC.lnk"
Type: files; Name: "{commondesktop}\Repair LAN Audio Host.lnk"
Type: files; Name: "{group}\Repair LAN Audio Host.lnk"; Check: NotHost
Type: files; Name: "{group}\LAN Audio Receiver.lnk"; Check: NotReceiver

[Icons]
Name: "{group}\RemoteAudio Settings"; Filename: "{app}\RemoteAudioSettings.exe"; IconFilename: "{app}\RemoteAudioSettings.exe"
Name: "{group}\Repair LAN Audio Host"; Filename: "{app}\RemoteAudioSettings.exe"; Parameters: "--host-repair"; IconFilename: "{app}\RemoteAudioSettings.exe"; Check: IsHost
Name: "{commondesktop}\Repair LAN Audio Host"; Filename: "{app}\RemoteAudioSettings.exe"; Parameters: "--host-repair"; IconFilename: "{app}\RemoteAudioSettings.exe"; Check: IsHost
Name: "{group}\Stop LAN Audio Host"; Filename: "{app}\RemoteAudioSettings.exe"; Parameters: "--stop-host"; IconFilename: "{app}\RemoteAudioSettings.exe"; Check: IsHost
Name: "{group}\LAN Audio Receiver"; Filename: "{app}\LANAudio.exe"; IconFilename: "{app}\LANAudio.exe"; Check: IsReceiver
Name: "{group}\Uninstall RemoteAudio"; Filename: "{uninstallexe}"
Name: "{commondesktop}\RemoteAudio Settings"; Filename: "{app}\RemoteAudioSettings.exe"; IconFilename: "{app}\RemoteAudioSettings.exe"

[Registry]
Root: HKLM64; Subkey: "Software\RemoteAudio"; ValueType: string; ValueName: "Role"; ValueData: "{code:GetRole}"; Flags: uninsdeletekey

[Run]
Filename: "{app}\RemoteAudioSettings.exe"; Description: "Open RemoteAudio settings"; Flags: postinstall nowait skipifsilent runasoriginaluser

[Code]
var
  RolePage, DriverPage, ConfigPage: TInputOptionWizardPage;
  DriverSupported, Existing: Boolean;
  RemoveConfig: Boolean;

function GetRole(Param: String): String;
begin
  case RolePage.SelectedValueIndex of
    0: Result := 'host';
    1: Result := 'receiver';
  else
    Result := 'both';
  end;
end;

function IsHost: Boolean;
begin Result := GetRole('') <> 'receiver'; end;
function IsReceiver: Boolean;
begin Result := GetRole('') <> 'host'; end;
function NotHost: Boolean;
begin Result := not IsHost; end;
function NotReceiver: Boolean;
begin Result := not IsReceiver; end;

function HasParam(Name: String): Boolean;
var I: Integer;
begin
  Result := False;
  for I := 1 to ParamCount do
    if CompareText(ParamStr(I), '/'+Name) = 0 then Result := True;
end;

procedure InitializeWizard;
var V: TWindowsVersion; OldRole: String;
begin
  GetWindowsVersionEx(V);
  DriverSupported := V.Build >= 22000;
  Existing := RegQueryStringValue(HKLM64, 'Software\RemoteAudio', 'Role', OldRole) or FileExists(ExpandConstant('{autopf}\RemoteAudio\ra-sender.exe'));
  RolePage := CreateInputOptionPage(wpSelectDir, 'Choose how to use RemoteAudio', 'Select the role of this computer.', 'Computer audio and microphone are configured separately. Microphone is optional and never enabled automatically.', True, False);
  RolePage.Add('Send sound from this PC - share apps and desktop audio over the LAN');
  RolePage.Add('Listen to another PC - receive audio on your own speakers or headphones');
  RolePage.Add('Both - send and receive on this computer');
  OldRole := Lowercase(ExpandConstant('{param:ROLE|'+GetPreviousData('Role', OldRole)+'}'));
  if OldRole = 'host' then RolePage.SelectedValueIndex := 0
  else if OldRole = 'both' then RolePage.SelectedValueIndex := 2
  else RolePage.SelectedValueIndex := 1;
  DriverPage := CreateInputOptionPage(RolePage.ID, 'Virtual audio device', 'Optional signed virtual audio driver', 'Install a virtual output to route host audio without playing it locally. The included driver is verified against its signed publisher before installation. Existing compatible sound devices can also be used.', False, False);
  DriverPage.Add('Install the signed virtual audio driver (recommended for sending)');
  DriverPage.Values[0] := DriverSupported and not HasParam('NODRIVER');
  ConfigPage := CreateInputOptionPage(DriverPage.ID, 'Existing settings', 'Keep or reset saved configuration', 'Pairing codes and audio devices are saved per Windows user. Keeping these settings avoids pairing again. Reset clears only RemoteAudio configuration for this user.', True, False);
  ConfigPage.Add('Keep existing settings and pairing (recommended)');
  ConfigPage.Add('Reset existing settings and pairing');
  if HasParam('RESETCONFIG') then ConfigPage.SelectedValueIndex := 1 else ConfigPage.SelectedValueIndex := 0;
end;

function ShouldSkipPage(PageID: Integer): Boolean;
begin
  Result := ((PageID = DriverPage.ID) and (not DriverSupported or not IsHost)) or ((PageID = ConfigPage.ID) and not Existing and not HasParam('RESETCONFIG'));
end;

procedure RegisterPreviousData(PreviousDataKey: Integer);
begin SetPreviousData(PreviousDataKey, 'Role', GetRole('')); end;

function PowerShell: String;
begin Result := ExpandConstant('{sys}\WindowsPowerShell\v1.0\powershell.exe'); end;

function PrepareToInstall(var NeedsRestart: Boolean): String;
var Code: Integer;
begin
  Result := '';
  ExtractTemporaryFile('machine.ps1');
  if not Exec(PowerShell, '-NoProfile -NonInteractive -ExecutionPolicy Bypass -File "'+ExpandConstant('{tmp}\machine.ps1')+'" -Mode Preflight -InstallDir "'+ExpandConstant('{app}')+'"', '', SW_HIDE, ewWaitUntilTerminated, Code) or (Code <> 0) then
    Result := 'Could not stop the existing RemoteAudio installation. Close it and try again.';
end;

procedure CurStepChanged(CurStep: TSetupStep);
var Code: Integer; DriverArg, ResetArg, StartArg: String;
begin
  if CurStep = ssPostInstall then begin
    DriverArg := '';
    if IsHost and DriverSupported and DriverPage.Values[0] then DriverArg := ' -InstallDriver';
    if not Exec(PowerShell, '-NoProfile -NonInteractive -ExecutionPolicy Bypass -File "'+ExpandConstant('{app}\machine.ps1')+'" -Mode Install -InstallDir "'+ExpandConstant('{app}')+'" -Role '+GetRole('')+DriverArg, '', SW_HIDE, ewWaitUntilTerminated, Code) or (Code <> 0) then
      RaiseException('RemoteAudio could not configure the requested machine role or signed driver. Retry Setup (uncheck virtual driver if not needed).');
    ResetArg := ''; if ConfigPage.SelectedValueIndex = 1 then ResetArg := ' -Reset';
    StartArg := ''; if HasParam('NOSTART') then StartArg := ' -NoStart';
    if not ExecAsOriginalUser(PowerShell, '-NoProfile -ExecutionPolicy Bypass -File "'+ExpandConstant('{app}\user-state.ps1')+'"'+ResetArg+StartArg, '', SW_HIDE, ewWaitUntilTerminated, Code) or (Code <> 0) then
      RaiseException('Could not synchronize RemoteAudio settings for this user.');
  end;
end;

function InitializeUninstall: Boolean;
begin
  RemoveConfig := HasParam('RESETCONFIG');
  if not UninstallSilent then
    RemoveConfig := MsgBox('Also delete saved device settings and pairing for the current Windows user? Choose No to retain them for reinstallation.', mbConfirmation, MB_YESNO) = IDYES;
  Result := True;
end;

procedure CurUninstallStepChanged(CurUninstallStep: TUninstallStep);
var Code: Integer; ResetArg: String;
begin
  if CurUninstallStep = usUninstall then begin
    ResetArg := ''; if RemoveConfig then ResetArg := ' -Reset';
    Exec(PowerShell, '-NoProfile -ExecutionPolicy Bypass -File "'+ExpandConstant('{app}\user-state.ps1')+'" -Uninstall'+ResetArg, '', SW_HIDE, ewWaitUntilTerminated, Code);
    Exec(PowerShell, '-NoProfile -NonInteractive -ExecutionPolicy Bypass -File "'+ExpandConstant('{app}\machine.ps1')+'" -Mode Uninstall -InstallDir "'+ExpandConstant('{app}')+'"', '', SW_HIDE, ewWaitUntilTerminated, Code);
  end;
end;
