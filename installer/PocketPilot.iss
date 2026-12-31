; PocketPilot Windows x64 Setup Installer (Inno Setup 6)
; Build via:
;   ISCC.exe /DAppVersion=2.7.1 /DSourceDir="<abs-portable-dir>" /DOutputDir="<abs-out-dir>" installer\PocketPilot.iss

#ifndef AppVersion
  #define AppVersion "2.7.1"
#endif

#ifndef SourceDir
  #define SourceDir "..\dist\PocketPilot-v" + AppVersion + "-win64-portable"
#endif

#ifndef OutputDir
  #define OutputDir "..\dist"
#endif

[Setup]
AppId={{200E4900-1573-4DDB-8506-3D748A7576FF}
AppName=PocketPilot
AppVersion={#AppVersion}
AppVerName=PocketPilot v{#AppVersion}
AppPublisher=PocketPilot
AppPublisherURL=https://github.com/mars-rift/PocketPilot
AppSupportURL=https://github.com/mars-rift/PocketPilot/issues
AppUpdatesURL=https://github.com/mars-rift/PocketPilot/releases
DefaultDirName={autopf}\PocketPilot
DefaultGroupName=PocketPilot
AllowNoIcons=yes
PrivilegesRequired=lowest
PrivilegesRequiredOverridesAllowed=dialog
OutputDir={#OutputDir}
OutputBaseFilename=PocketPilot-v{#AppVersion}-win64-setup
LicenseFile=..\LICENSE
SetupIconFile=..\resources\app_icon.ico
UninstallDisplayIcon={app}\PocketPilot.exe
UninstallDisplayName=PocketPilot v{#AppVersion}
VersionInfoVersion={#AppVersion}.0
VersionInfoProductVersion={#AppVersion}.0
VersionInfoProductName=PocketPilot
VersionInfoCompany=PocketPilot
VersionInfoDescription=PocketPilot Setup Installer
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
Compression=lzma2/ultra64
SolidCompression=yes
WizardStyle=modern
CloseApplications=yes
DisableProgramGroupPage=auto

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"; Flags: unchecked

[Files]
Source: "{#SourceDir}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{autoprograms}\PocketPilot"; Filename: "{app}\PocketPilot.exe"
Name: "{autodesktop}\PocketPilot"; Filename: "{app}\PocketPilot.exe"; Tasks: desktopicon

[Run]
Filename: "{app}\PocketPilot.exe"; Description: "{cm:LaunchProgram,PocketPilot}"; Flags: nowait postinstall skipifsilent
