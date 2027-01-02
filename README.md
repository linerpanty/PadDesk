# <img src="site/static/paddesk.svg" alt="" width="48" height="48" align="center"> PadDesk

Android スマホ・タブレットで Windows アプリを使うための実行環境です。タスクバーを指で操作したり、画面を縦にして文書を読んだりできます。外部モニターにもデスクトップを映せます。パソコンや root 権限は不要です。

**[PadDesk 0.3.21 をダウンロード](https://github.com/linerpanty/PadDesk/releases/latest)**　·　[SHA-256](https://github.com/linerpanty/PadDesk/releases/latest/download/PadDesk.apk.sha256)　·　[初回セットアップ](docs/install.md)　·　[タブレットの設定](docs/tablet.md)　·　[変更履歴](CHANGELOG.md)

## 0.3.21 の変更点

PocketNT 0.6.2～0.6.5 の不具合修正と改善のうち、PadDesk に必要なものを取り込みました。

- エクスプローラーを開いた後に Direct3D 9 のゲームを全画面で起動すると、画面が真っ白になる問題を修正しました。
- 同時に動かせるプログラムを 64 個から 256 個に増やしました。
- 古い形式（ANSI）のプログラムで、日本語が「?」になる問題や途中で切れる問題を修正しました。
- Windows がインターネット接続を認識し、ファイアウォールと BITS（バックグラウンド転送）が動くようになりました。

ファイアウォールなどのサービスが常駐するため、メモリの使用量が約 50 MiB 増えます。

[すべての変更点](CHANGELOG.md)　·　[実機での確認結果](docs/programs.md)

## 使い方

| やりたいこと | 操作と設定 |
| --- | --- |
| 指でウィンドウを切り替える | タスクバーのボタンをタップします。ボタンが収まらないときはタスクビューから選びます。 |
| 常駐アプリのメニューを開く | 通知領域のアイコンを長押しします。隠れたアイコンは「∧」から開きます。 |
| 通知や端末の状態を確認する | 時計をタップすると通知センターに最大 20 件の履歴が表示されます。ネットワーク、音量、電池のアイコンから Android の該当画面を開けます。 |
| 文書を縦向きで読む | 端末を縦にすると、画面が縦向きに切り替わります。縦向きと横向きで解像度と縦横比を個別に保存できます。 |
| 画面キーボードで入力する | キーボードを開くと、その上にデスクトップ全体が表示されます。閉じると元の大きさに戻ります。 |
| 外部モニターで作業する | モニター用の解像度、縦横比、拡大率を設定できます。手元のタブレットをタッチパッド、キーボード、テンキーとして使えます。 |

内蔵画面で GPU を使って全画面表示する場合は、「☰ → ディスプレイ → 解像度 → 自動」を選びます。たとえば 2560 × 1600 の画面では、縦横比を保ったまま 1920 × 1200 で描画され、画素数が約 44% 減ります。分割画面、外部モニター、CPU 描画にはこの設定は適用されません。

[内蔵画面の描画方式を選ぶ](docs/tablet.md#内蔵画面の描画方式を選ぶ)　·　[解像度と拡大率を選ぶ](docs/tablet.md#解像度を選ぶ)　·　[タッチ操作と右クリック](docs/use.md#タッチ操作)　·　[キーボードとマウス](docs/use.md#キーボードマウストラックパッド)　·　[ファイル共有](docs/use.md#ファイル)

Steam やブラウザーの使用中に Windows が突然終了する場合は、対応端末で Android の「開発者向けオプション」→ **「子プロセスの制限を無効化」** をオンにすることを推奨します。この設定は端末全体に適用されます。メモリ不足による終了は防げません。[設定手順](docs/use.md#android-が-windows-を終了するとき)

## インストールと上書き更新

**信頼できる Windows アプリだけを実行してください。** Windows と同等のアクセス制御はありません。PadDesk に書き込みを許可したファイルは、Windows アプリからも変更できます。必要なファイルだけを共有してください。[権限と共有範囲](SECURITY.md)

**動作条件**　Android 10 以降の ARM64 端末、4 KB のメモリページ、約 14 GB の空き容量、Windows 11 のライセンスが必要です。16 KB ページの端末では Windows を起動できません。

1. [最新版のリリース](https://github.com/linerpanty/PadDesk/releases/latest)の案内に沿って **PadDesk.apk** をダウンロードします。
2. 初回は Windows の言語を選び、ライセンス条項を確認して「ダウンロードしてインストール」をタップします。Microsoft から Windows イメージ（約 6.4 GB）がダウンロードされます。APK に Windows は含まれません。
3. PadDesk を更新する場合は、作業を保存し、アプリを終了してから APK を開き、「更新」を選びます。**アンインストールすると、アプリ内のファイルと Windows 環境が削除されます。**

**PocketNT から乗り換える方へ**

PadDesk は PocketNT と同じ端末にインストールできます。Windows 環境や設定は自動で引き継がれません。必要なファイルを移し、PadDesk で開けることを確認するまで PocketNT を残してください。[乗り換え手順](docs/tablet.md#pocketnt-から乗り換える)

アプリ ID は `dev.linerpanty.paddesk` です。

## 使えるアプリと制限

ARM64 版を優先して選んでください。x64・x86 版の命令は Arm 版 Windows 11 の機能で変換されます。GPU の対応範囲は端末とドライバーによって異なります。Microsoft Store や Windows の「設定」など、動作しないアプリもあります。

[アプリ別の動作記録](docs/programs.md)　·　[既知の制限](docs/roadmap.md#既知の制限)　·　[不具合の報告](https://github.com/linerpanty/PadDesk/issues/new/choose)

## 開発とライセンス

[ビルドと署名](docs/tablet.md#開発用ビルド)　·　[開発方針](docs/roadmap.md)　·　[内部の仕組み](docs/architecture.md)　·　[描画の仕組み](docs/vulkan.md)

PadDesk は [PocketNT](https://github.com/everettjf/PocketNT) を独自に改変したアプリです。

[GNU GPL v3](LICENSE) と [名称・アイコンの追加条件](ADDITIONAL-TERMS.md) が適用されます。[日本語の参考訳](docs/license.md)もあります。Windows と各アプリにはそれぞれのライセンスが適用されます。

Windows は Microsoft、Android は Google の商標です。
