# VU Meter

Windows x64 向けの VST3 エフェクトです。入力をそのまま出力しながら、左右のレベルを針と数値（0.1 VU 単位）で表示します。0 VU を超える目盛は赤色です。+3 VU を超えると針は右端で止まり、数値表示は測定値を示します。モノラル入力では左のメーターが動作し、右欄には「—」を表示します。

0 VU の基準はピーク −18 dBFS の定常サイン波です。全波整流した信号に 2 次ローパスフィルターを適用し、基準音を入れてから約 300 ms で定常振れ幅の 99% に達するようにしています。指示値が −80 VU を下回ると「−∞」を表示します。

## ビルド

Visual Studio の C++ デスクトップ開発ツール、Windows SDK、CMake が必要です。リポジトリのルートで、Visual Studio 2026 の Developer PowerShell から実行します。

```powershell
git submodule update --init --recursive
cmake -S . -B build -G "Visual Studio 18 2026" -A x64
cmake --build build --config Release --target VUMeter_VST3
```

生成物は `build/VUMeter_artefacts/Release/VST3/VU Meter.vst3` です。インストール時はこのフォルダ全体をコピーしてください。

## 動作確認

検出器の校正と時間応答は次のコマンドでテストできます。

```powershell
cmake --build build --config Release --target VuDetectorTests
ctest --test-dir build -C Release --output-on-failure
```

FL Studio では、終了後に `C:\Program Files\Common Files\VST3\VU Meter.vst3` をビルドしたフォルダで更新してから起動します。Vital の 440 Hz サイン波を使い、VU Meter の直前のピークメーターで各チャンネルが −18 dBFS になるよう調整すると、持続音の表示は約 0.0 VU になります。入力を 6 dB 下げると約 −6.0 VU になります。

## ライセンス

プラグインのソースコードは AGPL-3.0-only で公開します。本文は [LICENSE](LICENSE)、JUCE とその依存ライブラリのライセンスは [JUCE のライセンス情報](external/JUCE/LICENSE.md) を参照してください。
