# PadDesk タブレット向け描画回帰テスト

## Windows PC でビルドする

リポジトリのルートで PowerShell 7 を開き、`-Zig` に手元の Zig 0.17.0 の実行ファイルを指定します。

```powershell
.\tests\android\tablet\Build-TabletTests.ps1 -Zig ..\zig\zig.exe
```

`build/tablet-tests/` の下に `arm64`、`x86`、`x64` の各フォルダーが作成され、実行ファイルが 6 本ずつ出力されます。1 種類だけ作るときは `-Arch arm64` などを追加します。ビルド時には各ファイルの形式と対象 CPU が検査されます。

## PadDesk の Windows ゲストで実行する

試すアーキテクチャのフォルダーをゲストにコピーし、そのフォルダーでコマンドプロンプトを開きます。表示試験中はウィンドウを覆わず、画面録画やキャプチャを止めます。終了コードは成功時に 0 です。

| コマンド | 確認内容 | 合格の目安 |
| --- | --- | --- |
| `present_parts.exe -cli` | 連続した部分更新で先の矩形と背景の色を保持できるか | `12/12 correct` |
| `present_scroll.exe` | 左右へのスクロールと重なる更新領域の色 | `8/8` |
| `present_twin.exe` | 2 つのウィンドウを時間差で更新したときの両方の色 | `7/7` |
| `present_pause.exe` | ウィンドウ A の更新を休止し、B へ直接表示が移った後に A をスクロール | `A 13/13` と `present_pause PASS` |
| `mapstress.exe` | D3D11 の複数画像の Map、解放、再確保と読み戻し | `PASS maps=66 verified=21` |
| `split.exe 838 492 3 all 0` | D3D9 の読み戻しから D3D11 の表示までの所要時間 | 全 6 方式で `pixel` が `OK` |

`present_` で始まる 4 本では、初期設定でハードウェア描画が使われます。`-warp` を付けると、ソフトウェア描画と比較できます。`present_parts` と `present_scroll` では、`.` が期待色と一致した点、英字などが不一致の点です。

`present_twin` と `present_pause` は `-other` で B の幅を変え、`-dual` で別々の描画デバイスを使えます。`present_twin` の `gap` は実測した更新間隔（ミリ秒）、`A-STALE` は前の青が A に残った状態です。

`present_pause` では A の描画が約 1.3 秒間停止されます。`stale` は移動すべき点のうち移動前の色が残った数です。`-control` で B の描画を省略し、`-short` で休止を約 175 ミリ秒に短縮できます。`-three` は 3 バッファ、`-bgra` は BGRA 形式、`-left` は左へのスクロールを試します。

`split` の引数は幅、高さ、計測枚数、方式、垂直同期（0 で無効、1 で有効）です。先頭行には環境情報が、2 行目以降には計測結果が CSV 形式で出力されます。時間は CPU 側の 1 枚あたりの平均です。`d9_ms` は読み戻しまで、`write_ms` は Map 先への書き込み、`total_ms` は全体の時間です。`byte` の `write_ms` と `heap` の `heap_ms + write_ms` を同じ条件で比べます。`copy` では色変換を省くため、赤と青が逆に見えるのが正常です。
