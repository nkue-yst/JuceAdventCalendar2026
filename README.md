# Pulse Paddle

![パドルで音符を打ち返し、ラリーの途中で丸から回転する立方体へ切り替えるプレイ画面](images/pulse-paddle-rally.gif)

パドルで音符を打ち返す、JUCE 製のミニゲームです。同じ C++ コードから、単体で遊べる Windows アプリと、DAW のオーディオトラックに挿して遊べる VST3 エフェクトをビルドできます。音符やパドルを図形で描き、効果音をサイン波で鳴らすので、外部の画像や音源は不要です。

## Windows でビルドして遊ぶ

Visual Studio 2022 の「C++ によるデスクトップ開発」と Windows SDK、CMake 3.22 以降を用意します。この README と同じフォルダで PowerShell を開き、次のコマンドを実行してください。初回は CMake が JUCE 9.0.6 をダウンロードします。

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --target PulsePaddle_Standalone PulsePaddle_VST3
& ".\build\PulsePaddle_artefacts\Release\Standalone\Pulse Paddle.exe"
```

- **開始・再挑戦**　盤面をクリックするか、スペースキーを押します。結果画面の家のアイコンを押すと開始画面に戻ります。
- **パドルの移動**　盤面内でマウスを左右に動かすか、左右の矢印キーを押します。音符を落とさずに 8 回打ち返すとクリアです。返球するたびに画面下のひし形がひとつ灯ります。
- **表示の切り替え**　右上の丸と立方体のアイコンで、音符の形を切り替えます。どちらも同じ当たり判定で遊べます。

単体アプリは DAW やマイクなしで起動できます。出力先を変更するには、アプリの設定でオーディオデバイスを選んでください。

## DAW で遊ぶ

1. `build/PulsePaddle_artefacts/Release/VST3/Pulse Paddle.vst3` をフォルダごと、DAW がスキャンする場所にコピーします。Windows の標準配置先の一つは `C:\Program Files\Common Files\VST3` です。
2. DAW でプラグインを再スキャンし、オーディオトラックに「Pulse Paddle」をエフェクトとして挿します。エディターを開き、盤面をクリックして開始します。
3. トラックを再生しながら打ち返すと、元の音にヒット音が重なります。DAW が矢印キーを受け取る場合は、マウスで遊べます。

エディターが破棄されると得点はリセットされます。ゲームの進行は曲のテンポから独立しています。効果音が鳴るには、DAW がプラグインの音声処理を実行している必要があります。

## コードを読む

| ファイル | 見どころ |
| --- | --- |
| [GameModel.cpp](Source/GameModel.cpp) | 1/120 秒ごとの移動、パドルに当たった位置から返球角度を決める計算、クリア・ミスの判定 |
| [PluginEditor.cpp](Source/PluginEditor.cpp) | マウスとキーの入力、60 Hz のタイマー、盤面と得点の描画 |
| [WireNote.cpp](Source/WireNote.cpp) | 立方体の 8 頂点を透視投影し、12 本の辺を 2D の線で描く処理 |
| [PluginProcessor.cpp](Source/PluginProcessor.cpp) | ヒット・ミス・クリアの通知を受け取り、入力音に効果音を加える処理 |

## テスト

ゲームルールのテストは JUCE を取得せずに実行できます。

```powershell
cmake -S . -B build-rules -G "Visual Studio 17 2022" -A x64 -DPULSE_MODEL_ONLY=ON
cmake --build build-rules --config Release
ctest --test-dir build-rules -C Release --output-on-failure
```

VST3 の読み込みとエディターの描画・効果音を確認する場合は、上の Windows ビルドで作った `build` にテスト用ターゲットを追加します。

```powershell
cmake -S . -B build -DPULSE_BUILD_HOST_PROBE=ON -DPULSE_BUILD_EDITOR_PROBE=ON
cmake --build build --config Release --target PulsePaddle_VST3 PulseHostProbe PulseEditorProbe
& ".\build\PulseHostProbe_artefacts\Release\PulseHostProbe.exe" ".\build\PulsePaddle_artefacts\Release\VST3\Pulse Paddle.vst3"
& ".\build\Release\PulseEditorProbe.exe" ".\build\screenshots"
```

- `PulseHostProbe` は指定した VST3 を読み込み、エディターの生成と、48 kHz・256 サンプルで待機中のステレオ入力と出力が一致することを確認します。末尾に `--window` を付けると、音声デバイスを開かずに画面を操作できます。
- `PulseEditorProbe` はゲーム本体のエディターを操作し、ヒット音・ミス音を測定します。生成した画面画像は `build/screenshots` に保存します。

## 依存関係

JUCE 9.0.6 のコミットとソースアーカイブの SHA-256 は [CMakeLists.txt](CMakeLists.txt) に記載しています。同じバージョンの JUCE を取得済みなら、初回の CMake コマンドに `-DFETCHCONTENT_SOURCE_DIR_JUCE=C:/path/to/JUCE` を追加してローカルのソースを使えます。

## ライセンス

[MIT](LICENSE)
