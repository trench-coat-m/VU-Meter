; SPDX-License-Identifier: AGPL-3.0-only
#define Bundle "..\build\VUMeter_artefacts\Release\VST3\VU Meter.vst3"
#define PluginBinary AddBackslash(SourcePath) + Bundle + "\Contents\x86_64-win\VU Meter.vst3"
#if !FileExists(PluginBinary) || !FileExists(AddBackslash(SourcePath) + Bundle + "\Contents\Resources\moduleinfo.json")
  #error Build the Release VUMeter_VST3 target before compiling the installer.
#endif
#define PluginVersion GetStringFileInfo(PluginBinary, "ProductVersion")
#define PluginDir "{commoncf64}\VST3\VU Meter.vst3"

[Setup]
AppId={{956E04FF-7B07-4813-9A02-0D0A2B83296E}
AppName=VU Meter
AppVersion={#PluginVersion}
AppPublisher=trench-coat-m
AppPublisherURL=https://github.com/trench-coat-m/VU-Meter
VersionInfoVersion={#PluginVersion}
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
DefaultDirName={autopf}\trench-coat-m\VU Meter
DisableDirPage=yes
DisableReadyPage=no
DisableProgramGroupPage=yes
OutputDir=..\build\installer
OutputBaseFilename=VU-Meter-{#PluginVersion}-Windows-x64-Setup
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
RestartApplications=no

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"
Name: "japanese"; MessagesFile: "compiler:Languages\Japanese.isl"

[CustomMessages]
english.PluginDestination=VST3 plug-in location:
japanese.PluginDestination=VST3 プラグインの配置先：
english.SupportDestination=License files and uninstaller:
japanese.SupportDestination=ライセンス文書とアンインストーラーの配置先：

[Dirs]
; Also remove empty bundle directories left by a previous manual installation.
Name: "{#PluginDir}"; Flags: uninsalwaysuninstall
Name: "{#PluginDir}\Contents"; Flags: uninsalwaysuninstall
Name: "{#PluginDir}\Contents\Resources"; Flags: uninsalwaysuninstall
Name: "{#PluginDir}\Contents\x86_64-win"; Flags: uninsalwaysuninstall

[Files]
Source: "{#Bundle}\*"; DestDir: "{#PluginDir}"; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "..\LICENSE"; DestDir: "{app}"; DestName: "LICENSE.txt"; Flags: ignoreversion
Source: "..\external\JUCE\LICENSE.md"; DestDir: "{app}"; DestName: "JUCE-LICENSE.md"; Flags: ignoreversion

[Code]
function UpdateReadyMemo(Space, NewLine, MemoUserInfoInfo, MemoDirInfo, MemoTypeInfo,
  MemoComponentsInfo, MemoGroupInfo, MemoTasksInfo: String): String;
begin
  Result := CustomMessage('PluginDestination') + NewLine + Space + ExpandConstant('{#PluginDir}')
    + NewLine + NewLine
    + CustomMessage('SupportDestination') + NewLine + Space + ExpandConstant('{app}');
end;
