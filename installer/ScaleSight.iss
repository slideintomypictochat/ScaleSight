; ScaleSight Windows installer (Inno Setup 6).
; Built by the GitHub workflow:  iscc /DAppVersion=0.1.0 installer\ScaleSight.iss
; Expects the Release build in ..\build (cmake -B build, then build the VST3 and Standalone targets).

#ifndef AppVersion
  #define AppVersion "0.0.0"
#endif
#define BuildDir "..\build\ScaleSight_artefacts\Release"

[Setup]
; Never change AppId: Windows uses it to recognise an update of the same app.
AppId={{8D3B5E2A-4C1F-4B7A-9E64-2F0C5A7D1B93}
AppName=ScaleSight
AppVersion={#AppVersion}
AppVerName=ScaleSight {#AppVersion}
AppPublisher=Malachi
AppPublisherURL=https://github.com/slideintomypictochat/ScaleSight
AppUpdatesURL=https://github.com/slideintomypictochat/ScaleSight/releases
; The standalone app goes here; the VST3 always goes to the standard VST3 folder (see [Files]).
DefaultDirName={commonpf64}\ScaleSight
DisableDirPage=yes
DisableProgramGroupPage=yes
PrivilegesRequired=admin
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
OutputDir=..\dist
OutputBaseFilename=ScaleSight-Setup-{#AppVersion}
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
; FL Studio keeps the plugin file open while ScaleSight is loaded, and Windows won't replace an
; open file. These lines make the installer detect that and ask you to close FL Studio first.
CloseApplications=yes
CloseApplicationsFilter=*.vst3,*.exe
RestartApplications=no
UninstallDisplayName=ScaleSight
UninstallDisplayIcon={app}\ScaleSight.exe

[Messages]
WelcomeLabel2=This will install ScaleSight [name/ver] (VST3 plug-in and standalone app).%n%nSave your FL Studio project before continuing: if FL Studio is open, Setup will ask to close it.

[InstallDelete]
; Remove the previous version's plug-in folder completely, so no old files are left behind.
Type: filesandordirs; Name: "{commoncf64}\VST3\ScaleSight.vst3"

[Files]
Source: "{#BuildDir}\VST3\ScaleSight.vst3\*"; DestDir: "{commoncf64}\VST3\ScaleSight.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "{#BuildDir}\Standalone\ScaleSight.exe"; DestDir: "{app}"; Flags: ignoreversion

[Icons]
Name: "{autoprograms}\ScaleSight (standalone)"; Filename: "{app}\ScaleSight.exe"

[UninstallDelete]
Type: filesandordirs; Name: "{commoncf64}\VST3\ScaleSight.vst3"
