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

Source: "THIRD-PARTY-NOTICES.txt"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\external\JUCE\JUCE.spdx.json"; DestDir: "{app}"; Flags: ignoreversion
Source: "Unicode-LICENSE.txt"; DestDir: "{app}\licenses"; Flags: ignoreversion
Source: "..\external\JUCE\modules\juce_core\zip\zlib\LICENSE"; DestDir: "{app}\licenses"; DestName: "zlib-LICENSE.txt"; Flags: ignoreversion
Source: "..\external\JUCE\modules\juce_graphics\fonts\harfbuzz\COPYING"; DestDir: "{app}\licenses"; DestName: "HarfBuzz-COPYING.txt"; Flags: ignoreversion
Source: "..\external\JUCE\modules\juce_graphics\unicode\sheenbidi\LICENSE"; DestDir: "{app}\licenses"; DestName: "SheenBidi-LICENSE.txt"; Flags: ignoreversion
Source: "..\external\JUCE\modules\juce_graphics\unicode\sheenbidi\JUCE_UPSTREAM.txt"; DestDir: "{app}\licenses"; DestName: "SheenBidi-JUCE-changes.txt"; Flags: ignoreversion
Source: "..\external\JUCE\modules\juce_graphics\drawables\lunasvg\LICENSE"; DestDir: "{app}\licenses"; DestName: "LunaSVG-LICENSE.txt"; Flags: ignoreversion
Source: "..\external\JUCE\modules\juce_graphics\drawables\lunasvg\plutovg\LICENSE"; DestDir: "{app}\licenses"; DestName: "PlutoVG-LICENSE.txt"; Flags: ignoreversion
Source: "..\external\JUCE\modules\juce_graphics\drawables\lunasvg\plutovg\source\FTL.TXT"; DestDir: "{app}\licenses"; DestName: "FreeType-FTL.txt"; Flags: ignoreversion
Source: "..\external\JUCE\modules\juce_graphics\image_formats\pnglib\LICENSE"; DestDir: "{app}\licenses"; DestName: "libpng-LICENSE.txt"; Flags: ignoreversion
Source: "..\external\JUCE\modules\juce_graphics\image_formats\jpglib\README"; DestDir: "{app}\licenses"; DestName: "IJG-README.txt"; Flags: ignoreversion
Source: "..\external\JUCE\modules\juce_graphics\image_formats\libwebp\COPYING"; DestDir: "{app}\licenses"; DestName: "libwebp-COPYING.txt"; Flags: ignoreversion
Source: "..\external\JUCE\modules\juce_graphics\image_formats\libwebp\PATENTS"; DestDir: "{app}\licenses"; DestName: "libwebp-PATENTS.txt"; Flags: ignoreversion
Source: "..\external\JUCE\modules\juce_graphics\image_formats\libwebp\AUTHORS"; DestDir: "{app}\licenses"; DestName: "libwebp-AUTHORS.txt"; Flags: ignoreversion
Source: "..\external\JUCE\modules\juce_audio_processors_headless\format_types\VST3_SDK\LICENSE.txt"; DestDir: "{app}\licenses"; DestName: "VST3-SDK-LICENSE.txt"; Flags: ignoreversion

[Code]
function UpdateReadyMemo(Space, NewLine, MemoUserInfoInfo, MemoDirInfo, MemoTypeInfo,
  MemoComponentsInfo, MemoGroupInfo, MemoTasksInfo: String): String;
begin
  Result := CustomMessage('PluginDestination') + NewLine + Space + ExpandConstant('{#PluginDir}')
    + NewLine + NewLine
    + CustomMessage('SupportDestination') + NewLine + Space + ExpandConstant('{app}');
end;
