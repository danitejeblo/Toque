; ChampinAudio · instal·lador Windows d'un plugin de la família (VST3)
; ISCC /DName="Fusta" /DProduct="Fusta" /DVer="3.0.0" /DId="{...}" /DSrc="..\build\Fusta\Fusta_artefacts\Release\VST3\Fusta.vst3" plugin.iss
#define AppName "ChampinAudio " + Name

[Setup]
AppId={#Id}
AppName={#AppName}
AppVersion={#Ver}
AppPublisher=ChampinAudio Devices
AppPublisherURL=https://danitejedor.com
DefaultDirName={commoncf64}\VST3\ChampinAudio
DisableDirPage=yes
DisableProgramGroupPage=yes
OutputDir=Output
OutputBaseFilename=ChampinAudio-{#Name}-{#Ver}-Windows
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
Compression=lzma2
SolidCompression=yes
UninstallDisplayName={#AppName}
WizardStyle=modern

[Languages]
Name: "es"; MessagesFile: "compiler:Languages\Spanish.isl"
Name: "ca"; MessagesFile: "compiler:Languages\Catalan.isl"
Name: "en"; MessagesFile: "compiler:Default.isl"

[Files]
Source: "{#Src}\*"; DestDir: "{commoncf64}\VST3\ChampinAudio\{#Product}.vst3"; Flags: recursesubdirs ignoreversion

[UninstallDelete]
Type: filesandordirs; Name: "{commoncf64}\VST3\ChampinAudio\{#Product}.vst3"
