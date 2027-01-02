# Genera l'instal·lador de tota la família amb una casella per plugin
import json, sys
plugins = json.load (open (sys.argv[1]))
L = ['; ChampinAudio · família de plugins (VST3, Windows)', '[Setup]',
     'AppId={{8F3C2B10-5A7D-4E21-9C44-2B6D0E1F7A55}', 'AppName=ChampinAudio (família)', 'AppVersion=2027.01',
     'AppPublisher=ChampinAudio Devices', 'AppPublisherURL=https://danitejedor.com',
     r'DefaultDirName={commoncf64}\VST3\ChampinAudio', 'DisableDirPage=yes', 'DisableProgramGroupPage=yes',
     'OutputDir=Output', 'OutputBaseFilename=ChampinAudio-Familia-Windows', 'ArchitecturesAllowed=x64compatible',
     'ArchitecturesInstallIn64BitMode=x64compatible', 'PrivilegesRequired=admin', 'Compression=lzma2', 'SolidCompression=yes',
     'UninstallDisplayName=ChampinAudio (família)', 'WizardStyle=modern', '',
     '[Languages]', r'Name: "es"; MessagesFile: "compiler:Languages\Spanish.isl"', r'Name: "ca"; MessagesFile: "compiler:Languages\Catalan.isl"',
     'Name: "en"; MessagesFile: "compiler:Default.isl"', '', '[Types]', 'Name: "full"; Description: "Tots"; Flags: iscustom', '', '[Components]']
for p in plugins:
    L.append ('Name: "%s"; Description: "%s"; Types: full' % (p["key"], p["show"]))
L += ['', '[Files]']
for p in plugins:
    L.append (r'Source: "{src}\*"; DestDir: "{{commoncf64}}\VST3\ChampinAudio\{prod}.vst3"; Components: {key}; Flags: recursesubdirs ignoreversion'
              .format (src = p["src"], prod = p["product"], key = p["key"]))
if any (p["key"] == 'abismo' for p in plugins):      # fins a la 1.0 es deia Abismo
    L += ['', '[InstallDelete]', r'Type: filesandordirs; Name: "{commoncf64}\VST3\ChampinAudio\Abismo.vst3"; Components: abismo']
L += ['', '[UninstallDelete]']
for p in plugins:
    L.append (r'Type: filesandordirs; Name: "{{commoncf64}}\VST3\ChampinAudio\{prod}.vst3"'.format (prod = p["product"]))
open (sys.argv[2], 'w', encoding = 'utf-8-sig').write ("\n".join (L) + "\n")
