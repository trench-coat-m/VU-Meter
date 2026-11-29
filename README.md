# VU Meter

Windows x64 向けの VST3 エフェクトです。トラックやバスに挿すと、音声をそのまま通しながら左右のレベルを針で表示します。

![HEADROOM 18 dB、DELAY 0 ms の VU Meter。左は基準音で 0 VU、右は無音](docs/vu-meter.png)

[Windows x64 インストーラーの配布ページ（GitHub Releases）](https://github.com/trench-coat-m/VU-Meter/releases)

## インストールと更新

Windows x64、VST3 対応の 64 ビット DAW、Microsoft Visual C++ v14 再頒布可能パッケージ（x64）が必要です。動作確認済みの DAW は FL Studio です。

1. 配布ページで対象バージョンの **Assets** を開き、ファイル名が `Windows-x64-Setup.exe` で終わるインストーラーをダウンロードします。
2. DAW を終了してインストーラーを実行し、管理者権限を許可します。確認画面に表示された配置先を確認してインストールします。標準の配置先は `C:\Program Files\Common Files\VST3\VU Meter.vst3` です。
3. DAW を起動し、エフェクト一覧から **VU Meter** を選びます。一覧に現れない場合は、DAW のプラグイン管理画面で VST3 を再スキャンしてください。

更新時も同じ手順で上書きできます。アンインストールするには、DAW を終了し、Windows の「設定」→「アプリ」→「インストールされているアプリ」で「VU Meter」を選びます。

## 使い方

測定したいトラックやバスのエフェクトスロットに VU Meter を挿し、音声を再生します。たとえばコンプレッサーの出力を確認するには、その直後に挿します。

### 針と目盛りの読み方

上段は 0 VU を基準とする dB 目盛りです。0 より左の数字は負、右の赤い数字は正の値を表します。下段のドットは基準振幅を 100 とする線形目盛りで、上段の 0 は下段の 100、上段の −6 は下段の約 50 に対応します。針は持続する基準音に約 300 ms で定常振れ幅の 99% まで反応し、+3 VU で右端に達します。

**赤い目盛り**は基準レベルを超えた範囲です。**右上のクリップ LED** は瞬間的な入力サンプルピークを監視し、−0.009 dBFS 以上に達した側が赤く点灯します。音が止まっても点灯を保持するので、確認したらその LED をクリックしてクリアしてください。

モノ入力では左の針が動き、右の文字盤が暗くなります。ステレオ入力の片側が無音のときは、上の画像のように両方の文字盤が通常の明るさを保ちます。

### HEADROOM と DELAY

| 設定 | 範囲・初期値 | 使い方 |
|---|---|---|
| **HEADROOM** | 4〜26 dB、初期値 18 dB | 0 VU を指す基準を選びます。18 ではピーク −18 dBFS の持続サイン波が 0 VU を指します。同じ入力で 20 にすると、針は +2 VU を指します。 |
| **DELAY** | 0〜1000 ms、初期値 0 ms | 左右の針の表示を遅らせます。たとえば同じ音に対して片方のバスの針が 50 ms 早く動く場合、そのバスで 50 ms に設定します。音声とクリップ LED は元のタイミングで動作します。 |

▲ / ▼ をクリックすると 1 dB または 1 ms ずつ調整できます。数値をダブルクリックすると半角数字で直接入力できます。Enter キーまたは欄外クリックで確定し、Esc キーで取り消します。小数部は切り捨て、範囲外の値は最小値または最大値に補正します。

右下の斜線をドラッグすると、縦横比を保ったままウィンドウを拡大・縮小できます。初期サイズは 700 × 224、調整範囲は 380 × 122 から 1050 × 336 です。HEADROOM、DELAY、ウィンドウサイズはインスタンスごとに DAW のプロジェクトへ保存されます。

## 開発者向け

### ソースの取得・ビルド・テスト

Visual Studio 2026 の C++ デスクトップ開発ツール、Windows SDK、CMake を使用します。配布版をビルドするには、GitHub Releases の **Assets** から `VU-Meter-<バージョン>-Source.zip` をダウンロードしてください。この ZIP には同じ版の JUCE が含まれます。展開した `VU-Meter-<バージョン>` フォルダーを Developer PowerShell で開き、下の `cmake -S` から実行してください。

Git から取得する場合は次の手順です。特定の配布版をビルドする場合は、そのリリースのタグをチェックアウトしてからサブモジュールを取得します。

```powershell
git clone https://github.com/trench-coat-m/VU-Meter.git
cd VU-Meter
git submodule update --init --recursive
cmake -S . -B build -G "Visual Studio 18 2026" -A x64
cmake --build build --config Release --target VUMeter_VST3 VuDetectorTests
ctest --test-dir build -C Release --output-on-failure
```

VST3 バンドルの出力先は `build/VUMeter_artefacts/Release/VST3/VU Meter.vst3` です。自動テストでは検出器の校正と時間応答、クリップの検出・保持・解除、針の表示遅延を検証します。

### インストーラーの作成

Release ビルド後、Inno Setup 6.3 以降で [installer/VUMeter.iss](installer/VUMeter.iss) をコンパイルします。Inno Setup 6 をユーザー用の標準フォルダに導入した場合は、リポジトリのルートから次のコマンドを実行できます。

```powershell
& "$env:LOCALAPPDATA\Programs\Inno Setup 6\ISCC.exe" installer/VUMeter.iss
```

EXE は `build/installer/` に生成されます。ファイル名のバージョンはビルド済み VST3 から取得します。

## ライセンス

VU Meter のソースコードは AGPL-3.0-only で公開しています。[ライセンス本文](LICENSE) · [使用している JUCE のライセンス情報](https://github.com/juce-framework/JUCE/blob/654bdbc7a9db0dae90849b44abe91f339e9f0768/LICENSE.md)

インストーラーは、第三者の著作権表示とライセンス文書を `C:\Program Files\trench-coat-m\VU Meter` に配置します。[第三者ソフトウェアの一覧・著作権表示](installer/THIRD-PARTY-NOTICES.txt)
