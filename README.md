# VU Meter

Windows x64 向けの VST3 エフェクトです。現在の開発版はモノラルまたはステレオの入力をそのまま出力します。VU 表示とキャリブレーションは今後実装します。

## ビルド

Visual Studio の C++ デスクトップ開発ツール、Windows SDK、CMake が必要です。リポジトリのルートで、Visual Studio 2026 の Developer PowerShell から実行します。

```powershell
git submodule update --init --recursive
cmake -S . -B build -G "Visual Studio 18 2026" -A x64
cmake --build build --config Release --target VUMeter_VST3
```

生成物は `build/VUMeter_artefacts/Release/VST3/VU Meter.vst3` です。インストール時はこのフォルダ全体をコピーしてください。

## ライセンス

プラグインのソースコードは AGPL-3.0-only で公開します。本文は [LICENSE](LICENSE)、JUCE とその依存ライブラリのライセンスは [JUCE のライセンス情報](external/JUCE/LICENSE.md) を参照してください。
