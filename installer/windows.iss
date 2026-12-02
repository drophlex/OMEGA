; Polaris Sound Lab · Windows installer for a VST3 plug-in (Inno Setup 6)
; iscc /DAppName=OMEGA /DAppVer=1.2.0 /DBundle=Omega.vst3 /DStage=dist\stage /DAppGuid={...} /DOutName=OMEGA-Setup plugin.iss
#ifndef AppName
  #error AppName
#endif
[Setup]
AppId={#AppGuid}
AppName={#AppName}
AppVersion={#AppVer}
AppVerName={#AppName} {#AppVer}
AppPublisher=Polaris Sound Lab
AppPublisherURL=https://polarissoundlab.com
AppSupportURL=mailto:hola@polarissoundlab.com
DefaultDirName={commonpf64}\Polaris Sound Lab\{#AppName}
DefaultGroupName=Polaris Sound Lab
DisableDirPage=yes
DisableProgramGroupPage=yes
DisableReadyPage=no
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
OutputDir=dist
OutputBaseFilename={#OutName}
Compression=lzma2/max
SolidCompression=yes
WizardStyle=modern
UninstallDisplayName={#AppName} (VST3) · Polaris Sound Lab
CloseApplications=yes
#ifdef SignTool
SignTool=signtool
SignedUninstaller=yes
#endif

[Languages]
Name: "en"; MessagesFile: "compiler:Default.isl"
Name: "es"; MessagesFile: "compiler:Languages\Spanish.isl"

[CustomMessages]
en.Done=Installed. Open your DAW and rescan plug-ins (Ableton: Settings → Plug-Ins → Use VST3 Plug-in System Folders → Rescan).
es.Done=Instalado. Abre tu DAW y vuelve a escanear plugins (Ableton: Configuración → Plug-Ins → Usar carpetas de sistema VST3 → Re-escanear).
en.Manual=Manual (English)
es.Manual=Manual (español)

[InstallDelete]
Type: filesandordirs; Name: "{commoncf64}\VST3\{#Bundle}"

[Files]
Source: "{#Stage}\{#Bundle}\*"; DestDir: "{commoncf64}\VST3\{#Bundle}"; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "{#Stage}\*.pdf"; DestDir: "{app}"; Flags: ignoreversion skipifsourcedoesntexist

[Icons]
Name: "{group}\{#AppName}\{cm:Manual}"; Filename: "{app}\{#ManualEN}"; Languages: en
Name: "{group}\{#AppName}\{cm:Manual}"; Filename: "{app}\{#ManualES}"; Languages: es
Name: "{group}\{#AppName}\Uninstall {#AppName}"; Filename: "{uninstallexe}"

[Run]
Filename: "{app}\{#ManualEN}"; Description: "{cm:Manual}"; Flags: postinstall shellexec skipifsilent unchecked; Languages: en
Filename: "{app}\{#ManualES}"; Description: "{cm:Manual}"; Flags: postinstall shellexec skipifsilent unchecked; Languages: es

[Messages]
en.FinishedLabel=[name] is installed.%n%nOpen your DAW and rescan plug-ins. In Ableton: Settings → Plug-Ins → turn on "Use VST3 Plug-in System Folders" → Rescan.
es.FinishedLabel=[name] quedó instalado.%n%nAbre tu DAW y vuelve a escanear plugins. En Ableton: Configuración → Plug-Ins → activa "Usar carpetas de sistema VST3" → Re-escanear.
