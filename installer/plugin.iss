; Windows (Inno Setup 6): ISCC /DName="..." /DSlug=... /DTarget=... /DGuid=... /DAppVersion=x.y.z
#define Plugin "..\build\" + Target + "_artefacts\Release\VST3\" + Name + ".vst3"

[Setup]
AppId={{{#Guid}}
AppName={#Name}
AppVersion={#AppVersion}
AppPublisher=AsthomHB
DefaultDirName={commoncf64}\VST3
DisableDirPage=yes
DisableProgramGroupPage=yes
DisableWelcomePage=no
UninstallFilesDir={commonpf64}\AsthomHB\{#Slug}
LicenseFile=LICENSE.txt
WizardStyle=modern
WizardImageFile=art\{#Slug}.bmp
ArchitecturesAllowed=x64
ArchitecturesInstallIn64BitMode=x64
PrivilegesRequired=admin
OutputDir=..\dist
OutputBaseFilename={#Slug}-{#AppVersion}-Windows

[Languages]
Name: "es"; MessagesFile: "compiler:Languages\Spanish.isl"
Name: "en"; MessagesFile: "compiler:Default.isl"

[Files]
Source: "{#Plugin}\*"; DestDir: "{commoncf64}\VST3\{#Name}.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs

[UninstallDelete]
Type: dirifempty; Name: "{commoncf64}\VST3\{#Name}.vst3"
