; Instalador de ChampinAudio Toque para Windows (VST3)
#define AppName "ChampinAudio Toque"
#define AppVersion "2.0.0"

[Setup]
AppId={{6C1E2A47-9B1D-4C8E-A0F3-70C2D1E5B7A1}
AppName={#AppName}
AppVersion={#AppVersion}
AppPublisher=ChampinAudio Devices
AppPublisherURL=https://danitejedor.com
DefaultDirName={commoncf64}\VST3
DisableDirPage=yes
DisableProgramGroupPage=yes
OutputBaseFilename=ChampinAudio-Toque-{#AppVersion}-Windows
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
Compression=lzma2
SolidCompression=yes
UninstallDisplayName={#AppName}

[Languages]
Name: "es"; MessagesFile: "compiler:Languages\Spanish.isl"
Name: "ca"; MessagesFile: "compiler:Languages\Catalan.isl"
Name: "en"; MessagesFile: "compiler:Default.isl"

[Files]
Source: "..\build\Toque_artefacts\Release\VST3\Toque.vst3\*"; DestDir: "{commoncf64}\VST3\ChampinAudio\Toque.vst3"; Flags: recursesubdirs ignoreversion
; Versiones anteriores, para comparar
Source: "..\build\versions\v1-tecnica\ToqueTecnica_artefacts\Release\VST3\Toque Tecnica.vst3\*"; DestDir: "{commoncf64}\VST3\ChampinAudio\Toque Tecnica.vst3"; Flags: recursesubdirs ignoreversion
Source: "..\build\versions\v1.1-rueda\ToqueRueda_artefacts\Release\VST3\Toque Rueda.vst3\*"; DestDir: "{commoncf64}\VST3\ChampinAudio\Toque Rueda.vst3"; Flags: recursesubdirs ignoreversion
