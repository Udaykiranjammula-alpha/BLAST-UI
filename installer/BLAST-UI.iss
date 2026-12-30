; BLAST UI by Udaykiran Jammula — Inno Setup 6 Installer Script Template
;
; IMPORTANT: This template is NOT compiled against the closed-source upstream
; BubuOS-Setup.exe. Use it ONLY with a legally built/authorized "BLAST UI.exe"
; placed in ..\build\BLAST UI.exe.
;
; Compile with: ISCC.exe installer\BLAST-UI.iss

#define MyAppName      "BLAST UI"
#define MyAppPublisher "Udaykiran Jammula"
#define MyAppVersion   "2.0.0"
#define MyAppExeName   "BLAST UI.exe"
#define MyAppFullName  "BLAST UI by Udaykiran Jammula"

[Setup]
AppId={{8F9C3D2E-4B17-4A6D-9E25-7C1D0B5A6E42}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
AppVerName={#MyAppFullName} {#MyAppVersion}
AppPublisher={#MyAppPublisher}
AppComments={#MyAppFullName}
AppCopyright=BLAST UI by Udaykiran Jammula (MIT shader derived from BubuOS)
DefaultDirName={localappdata}\Programs\BLAST UI
DefaultGroupName={#MyAppName}
DisableProgramGroupPage=yes
PrivilegesRequired=lowest
OutputDir=..\build
OutputBaseFilename=BLAST-UI-Setup
SetupIconFile=..\assets\blast-ui.ico
UninstallDisplayIcon={app}\{#MyAppExeName}
UninstallDisplayName={#MyAppFullName}
Compression=lzma2/ultra64
SolidCompression=yes
WizardStyle=modern
VersionInfoVersion={#MyAppVersion}.0
VersionInfoProductName={#MyAppName}
VersionInfoProductVersion={#MyAppVersion}
VersionInfoCompany={#MyAppPublisher}
VersionInfoDescription={#MyAppFullName} Setup
VersionInfoCopyright=BLAST UI by Udaykiran Jammula
VersionInfoOriginalFileName=BLAST-UI-Setup.exe
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"

[Files]
; Authorized native executable (must be supplied separately — not included in this MIT package)
Source: "..\build\{#MyAppExeName}"; DestDir: "{app}"; Flags: ignoreversion
; Rebranded MIT-licensed shader & compiled DXBC bytecode
Source: "..\shader\glass.hlsl"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\build\glass_vs.cso"; DestDir: "{app}\shaders"; Flags: ignoreversion
Source: "..\build\glass_ps.cso"; DestDir: "{app}\shaders"; Flags: ignoreversion
; License & notices
Source: "..\LICENSE"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\NOTICE.md"; DestDir: "{app}"; Flags: ignoreversion

[Icons]
Name: "{autoprograms}\{#MyAppName}"; Filename: "{app}\{#MyAppExeName}"; Comment: "{#MyAppFullName}"
Name: "{autodesktop}\{#MyAppName}"; Filename: "{app}\{#MyAppExeName}"; Tasks: desktopicon; Comment: "{#MyAppFullName}"

[Run]
Filename: "{app}\{#MyAppExeName}"; Description: "{cm:LaunchProgram,{#StringChange(MyAppName, '&', '&&')}}"; Flags: nowait postinstall skipifsilent
