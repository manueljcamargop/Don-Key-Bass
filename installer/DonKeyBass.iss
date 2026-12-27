; Instalador de Windows para Don-Key Bass (Inno Setup 6).
; Copia "Don-Key Bass.vst3" a la carpeta estándar de VST3 de 64 bits:
;   C:\Program Files\Common Files\VST3\
; e incluye los 12 patrones MIDI por género en Program Files\Don-Key\Don-Key Bass\MIDI\.

#ifndef AppVersion
  #define AppVersion "0.1.0"
#endif
#ifndef SourceDir
  #define SourceDir "..\build\DonKeyBass_artefacts\Release\VST3"
#endif
#ifndef MidiDir
  #define MidiDir "..\Resources\MIDI"
#endif
#ifndef OutputDir
  #define OutputDir "..\dist"
#endif

[Setup]
AppId={{6D4A7379-444B-4253-91A2-EF0191820005}
AppName=Don-Key Bass
AppVersion={#AppVersion}
AppVerName=Don-Key Bass {#AppVersion}
AppPublisher=Don-Key Audio (Manuel Camargo)
DefaultDirName={commonpf64}\Don-Key\Don-Key Bass
DisableDirPage=yes
DirExistsWarning=no
UsePreviousAppDir=no
DisableProgramGroupPage=yes
DisableReadyPage=no
LicenseFile=..\LICENSE
OutputDir={#OutputDir}
OutputBaseFilename=Don-Key Bass {#AppVersion} (Windows x64) Instalador
Compression=lzma2
SolidCompression=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
WizardStyle=modern
UninstallDisplayName=Don-Key Bass {#AppVersion} (VST3)
UninstallFilesDir={commonpf64}\Don-Key\Don-Key Bass
VersionInfoCompany=Don-Key Audio
VersionInfoDescription=Instalador de Don-Key Bass
VersionInfoProductName=Don-Key Bass
VersionInfoProductVersion={#AppVersion}

[Languages]
Name: "spanish"; MessagesFile: "compiler:Languages\Spanish.isl"
Name: "english"; MessagesFile: "compiler:Default.isl"

[Files]
Source: "{#SourceDir}\Don-Key Bass.vst3\*"; DestDir: "{commoncf64}\VST3\Don-Key Bass.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "{#MidiDir}\*.mid"; DestDir: "{commonpf64}\Don-Key\Don-Key Bass\MIDI"; Flags: ignoreversion

[InstallDelete]
Type: filesandordirs; Name: "{commoncf64}\VST3\Don-Key Bass.vst3"

[UninstallDelete]
Type: filesandordirs; Name: "{commoncf64}\VST3\Don-Key Bass.vst3"
