#ifndef InstallerOutput
  #define InstallerOutput "..\build\installer"
#endif
#ifndef InstallerStage
  #error "Use tools\build-installer.ps1 to verify and stage only authorized payload files."
#endif
#ifndef QaOnly
  #define QaOnly "0"
#endif

[Setup]
#if QaOnly == "1"
AppId={{303967EB-3E2E-4CEA-B18B-6FCD941E2B11}
AppName=Alkitab Klasik
DefaultDirName={localappdata}\Temp\AlkitabKlasik-Uji
OutputBaseFilename=Alkitab-Klasik-Setup-Uji
#else
AppId={{4FA8C1B4-B7B7-4D65-A3CB-8BA210005F5B}
AppName=Alkitab Klasik
DefaultDirName={localappdata}\Programs\AlkitabKlasik
OutputBaseFilename=Alkitab-Klasik-Setup-Windows-x64
#endif
AppVersion=0.1
AppPublisher=Joel Hukubun
ArchitecturesAllowed=x64os
ArchitecturesInstallIn64BitMode=x64os
PrivilegesRequired=lowest
WizardStyle=modern
DisableProgramGroupPage=yes
DefaultGroupName=Alkitab Klasik
SetupIconFile=..\src\app.ico
UninstallDisplayIcon={app}\Alkitab-Klasik.exe

OutputDir={#InstallerOutput}
Compression=lzma2
SolidCompression=yes
CloseApplications=no
RestartApplications=no
AllowCancelDuringInstall=yes

[Languages]
Name: "en"; MessagesFile: "compiler:Default.isl"

[Files]
; InstallerStage contains only entries selected and verified by build-installer.ps1.
Source: "{#InstallerStage}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

#if QaOnly == "0"
[Icons]
Name: "{group}\Alkitab Klasik"; Filename: "{app}\Alkitab-Klasik.exe"; WorkingDir: "{app}"
#endif

; No [Run] or [UninstallDelete] actions. User settings reside in a separate
; profile folder written by the app, not included in this installer.
