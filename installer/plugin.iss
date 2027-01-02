; ChampinAudio · instal·lador Windows d'un plugin de la família (VST3)
; ISCC /DPName=... /DPProduct=... /DPVer=... /DPId=... /DPSrc=... plugin.iss
#define AppName "ChampinAudio " + PName

[Setup]
AppId={#PId}
AppName={#AppName}
AppVersion={#PVer}
AppPublisher=ChampinAudio Devices
AppPublisherURL=https://danitejedor.com
DefaultDirName={commoncf64}\VST3\ChampinAudio
DisableDirPage=yes
DisableProgramGroupPage=yes
OutputDir=Output
OutputBaseFilename=ChampinAudio-{#PName}-{#PVer}-Windows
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
Source: "{#PSrc}\*"; DestDir: "{commoncf64}\VST3\ChampinAudio\{#PProduct}.vst3"; Flags: recursesubdirs ignoreversion

#if PProduct == "Abisme"
; fins a la 1.0 es deia Abismo: els dos alhora confondrien el DAW
[InstallDelete]
Type: filesandordirs; Name: "{commoncf64}\VST3\ChampinAudio\Abismo.vst3"
#endif

[UninstallDelete]
Type: filesandordirs; Name: "{commoncf64}\VST3\ChampinAudio\{#PProduct}.vst3"
