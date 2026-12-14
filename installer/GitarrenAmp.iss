; GitarrenAmp – Installationsprogramm (Inno Setup 6)
; Bauen:  "C:\Program Files (x86)\Inno Setup 6\ISCC.exe" installer\GitarrenAmp.iss
; Vorher Release bauen: Ziele GitarrenAmp_Standalone und GitarrenAmp_VST3 (siehe README).
; Ergebnis: dist\GitarrenAmp-Setup-<Version>.exe

#define AppName      "GitarrenAmp"
#define AppVersion   "0.1.0"
#define AppPublisher "Rene Modular"
#define BuildDir     "..\build\GitarrenAmp_artefacts\Release"

[Setup]
AppId={{6F1B6E2A-9C4D-4E8B-A6F1-52454E4D4F44}
AppName={#AppName}
AppVersion={#AppVersion}
AppVerName={#AppName} {#AppVersion}
AppPublisher={#AppPublisher}
DefaultDirName={autopf}\Rene Modular\GitarrenAmp
DefaultGroupName=Rene Modular\GitarrenAmp
DisableProgramGroupPage=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
OutputDir=..\dist
OutputBaseFilename=GitarrenAmp-Setup-{#AppVersion}
SetupIconFile=GitarrenAmp.ico
UninstallDisplayIcon={app}\GitarrenAmp.exe
WizardStyle=modern
WizardImageFile=wizard-large.bmp,wizard-large-250.bmp
WizardSmallImageFile=wizard-small.bmp,wizard-small-250.bmp
InfoBeforeFile=Lizenzhinweise.txt
Compression=lzma2/max
SolidCompression=yes
CloseApplications=yes

[Languages]
Name: "de"; MessagesFile: "compiler:Languages\German.isl"

[Types]
Name: "full";   Description: "App und VST3-Plugin"
Name: "app";    Description: "Nur die App (Standalone)"
Name: "plugin"; Description: "Nur das VST3-Plugin"
Name: "custom"; Description: "Benutzerdefiniert"; Flags: iscustom

[Components]
Name: "app";  Description: "GitarrenAmp – eigenständige App";                    Types: full app custom
Name: "vst3"; Description: "GitarrenAmp VST3-Plugin (für DAWs wie Cubase, Reaper)"; Types: full plugin custom

[Tasks]
Name: "desktopicon"; Description: "Verknüpfung auf dem Desktop anlegen"; Components: app

[Files]
; App
Source: "{#BuildDir}\Standalone\GitarrenAmp.exe"; DestDir: "{app}"; Components: app; Flags: ignoreversion
; VST3-Plugin: ganzer Bundle-Ordner in den Standard-VST3-Ordner
Source: "{#BuildDir}\VST3\GitarrenAmp.vst3\*"; DestDir: "{commoncf64}\VST3\GitarrenAmp.vst3"; Components: vst3; Flags: ignoreversion recursesubdirs createallsubdirs
; Dokumentation und Lizenzen (immer)
Source: "..\README.md";             DestDir: "{app}";          Flags: ignoreversion
Source: "..\Factory\CREDITS.md";    DestDir: "{app}";          Flags: ignoreversion
Source: "..\Factory\LICENSES\*";    DestDir: "{app}\LICENSES"; Flags: ignoreversion
Source: "Lizenzhinweise.txt";       DestDir: "{app}";          Flags: ignoreversion

[Icons]
Name: "{group}\GitarrenAmp";                 Filename: "{app}\GitarrenAmp.exe"; Components: app
Name: "{group}\Lizenzhinweise";              Filename: "{app}\Lizenzhinweise.txt"
Name: "{group}\GitarrenAmp deinstallieren";  Filename: "{uninstallexe}"
Name: "{autodesktop}\GitarrenAmp";           Filename: "{app}\GitarrenAmp.exe"; Tasks: desktopicon; Components: app

[Run]
Filename: "{app}\GitarrenAmp.exe"; Description: "GitarrenAmp jetzt starten"; Flags: nowait postinstall skipifsilent; Components: app

[UninstallDelete]
Type: filesandordirs; Name: "{commoncf64}\VST3\GitarrenAmp.vst3"
