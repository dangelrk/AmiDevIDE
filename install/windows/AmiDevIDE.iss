; SPDX-License-Identifier: GPL-3.0-or-later
; Copyright (C) 2026 Ronny Krueger
;
; Windows-Installer fuer die Qt-IDE von AmiDevIDE (Inno Setup 7). Nicht
; direkt aufrufen: make_setup.sh stellt die Dateien zusammen und uebergibt
;   AppVer   Version (aus aide_version.h)
;   Stage    Ordner mit gui/, licenses/
;
; Die Toolchain (vbcc, vasm, vlink, NDK) ist nicht dabei, sie darf nicht
; weitergegeben werden. info-*.txt erklaert das am Ende der Installation.

#ifndef AppVer
  #error AppVer fehlt -- bitte make_setup.sh benutzen
#endif
#ifndef Stage
  #error Stage fehlt -- bitte make_setup.sh benutzen
#endif

[Setup]
; Die AppId nie aendern: daran erkennt Setup eine vorhandene Installation
AppId={{C2028FAC-54F8-4606-82EE-D8D5984BDA0B}
AppName=AmiDevIDE
AppVersion={#AppVer}
AppVerName=AmiDevIDE {#AppVer}
AppPublisher=Ronny Krueger
AppPublisherURL=https://github.com/dangelrk/AmiDevIDE
AppSupportURL=https://github.com/dangelrk/AmiDevIDE/issues
AppCopyright=Copyright (C) 2026 Ronny Krueger
VersionInfoVersion={#AppVer}
DefaultDirName={autopf}\AmiDevIDE
DefaultGroupName=AmiDevIDE
DisableProgramGroupPage=yes
DisableDirPage=no
DisableWelcomePage=no
LicenseFile={#Stage}\licenses\LICENSE.txt
; ohne Adminrechte fuer den aktuellen Benutzer, auf Wunsch fuer alle
PrivilegesRequired=lowest
PrivilegesRequiredOverridesAllowed=dialog commandline
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=10.0.17763
CloseApplications=yes
RestartApplications=no
UninstallDisplayName=AmiDevIDE
UninstallDisplayIcon={app}\amigaide.exe
SetupIconFile={#Stage}\amigaide.ico
WizardStyle=modern dynamic
Compression=lzma2/max
SolidCompression=yes
OutputBaseFilename=AmiDevIDE-Setup-{#AppVer}

[Languages]
Name: "de"; MessagesFile: "compiler:Languages\German.isl"; InfoAfterFile: "info-de.txt"
Name: "en"; MessagesFile: "compiler:Default.isl"; InfoAfterFile: "info-en.txt"

[CustomMessages]
de.GroupStart=Einträge im Startmenü:
en.GroupStart=Start menu entries:
de.GroupDesk=Symbole auf dem Desktop:
en.GroupDesk=Desktop icons:
de.NameUninstall=AmiDevIDE deinstallieren
en.NameUninstall=Uninstall AmiDevIDE
de.StillRunning=%1 läuft noch. Bitte das Programm beenden und dann auf „Wiederholen“ klicken.
en.StillRunning=%1 is still running. Please quit it, then click "Retry".

[Tasks]
Name: "startide"; Description: "AmigaIDE"; GroupDescription: "{cm:GroupStart}"
Name: "startuninstall"; Description: "{cm:NameUninstall}"; GroupDescription: "{cm:GroupStart}"; Flags: unchecked
Name: "deskide"; Description: "AmigaIDE"; GroupDescription: "{cm:GroupDesk}"; Flags: unchecked

; Aendern einer Installation: Abgewaehltes wieder entfernen
[InstallDelete]
Type: files; Name: "{group}\AmigaIDE.lnk"; Tasks: not startide
; Name haengt von der Sprache ab: immer weg, [Icons] legt ihn neu an
Type: files; Name: "{group}\{cm:NameUninstall}.lnk"
Type: files; Name: "{autodesktop}\AmigaIDE.lnk"; Tasks: not deskide

[Files]
Source: "{#Stage}\gui\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs
Source: "{#Stage}\licenses\*"; DestDir: "{app}\licenses"; Flags: ignoreversion recursesubdirs

[Icons]
Name: "{group}\AmigaIDE"; Filename: "{app}\amigaide.exe"; WorkingDir: "%USERPROFILE%"; Tasks: startide
Name: "{group}\{cm:NameUninstall}"; Filename: "{uninstallexe}"; Tasks: startuninstall
Name: "{autodesktop}\AmigaIDE"; Filename: "{app}\amigaide.exe"; WorkingDir: "%USERPROFILE%"; Tasks: deskide

[Run]
Filename: "{app}\amigaide.exe"; Description: "{cm:LaunchProgram,AmigaIDE}"; WorkingDir: "{%USERPROFILE}"; Flags: nowait postinstall skipifsilent unchecked

[Code]
{ eine laufende .exe laesst sich nicht zum Schreiben oeffnen }
function InUse(const FileName: String): Boolean;
var
  F: TFileStream;
begin
  Result := False;
  if not FileExists(FileName) then exit;
  try
    F := TFileStream.Create(FileName, fmOpenReadWrite);
    F.Free;
  except
    Result := True;
  end;
end;

function WaitClosed(const Exe, Name: String): Boolean;
begin
  Result := True;
  while InUse(ExpandConstant('{app}\') + Exe) do
    if SuppressibleMsgBox(FmtMessage(CustomMessage('StillRunning'), [Name]),
                          mbError, MB_RETRYCANCEL, IDCANCEL) <> IDRETRY then begin
      Result := False;
      exit;
    end;
end;

{ Projekte, Einstellungen und die Toolchain bleiben erhalten }
function InitializeUninstall: Boolean;
begin
  Result := WaitClosed('amigaide.exe', 'AmigaIDE');
end;
