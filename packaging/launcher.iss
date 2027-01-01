[Setup]
AppId=Almamu.sa_modern_launcher.{#Arch}
AppName=sa_modern Launcher
AppVersion={#Version}
VersionInfoVersion={#Version}
DefaultDirName={autopf}\sa_modern Launcher ({#Arch})
PrivilegesRequired=lowest
DisableProgramGroupPage=yes
UninstallDisplayIcon={app}\sa_modern_launcher.exe
OutputDir=..\dist
OutputBaseFilename={#Output}
Compression=lzma2
SolidCompression=yes
#if Arch == "x64"
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
#endif

[Files]
Source: "..\build\deploy-installed\bin\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{autoprograms}\sa_modern Launcher ({#Arch})"; Filename: "{app}\sa_modern_launcher.exe"
