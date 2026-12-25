; Compilar con Inno Setup despues de generar el plugin en Release
[Setup]
AppName=Dragon String One
AppVersion=1.0.0
AppPublisher=Dragon
DefaultDirName={commoncf64}\VST3\DragonStringOne.vst3
DisableDirPage=yes
DisableProgramGroupPage=yes
UninstallFilesDir={autopf}\Dragon\DragonStringOne
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
OutputDir=Output
OutputBaseFilename=DragonStringOne-1.0.0-Instalador
Compression=lzma2
SolidCompression=yes

[Languages]
Name: "es"; MessagesFile: "compiler:Languages\Spanish.isl"

[Files]
Source: "..\build\DragonStringOne_artefacts\Release\VST3\DragonStringOne.vst3\*"; DestDir: "{app}"; Flags: recursesubdirs createallsubdirs ignoreversion
