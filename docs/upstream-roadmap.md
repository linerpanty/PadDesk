# PocketNT の開発ロードマップ（上流版）

このページは、上流プロジェクト PocketNT の開発経緯と計画を日本語に訳したものです。対応状況、テスト結果、今後の予定は上流での記載当時のものです。[PadDesk の開発方針](roadmap.md)も参照してください。

目標は、Android 上で本物の Windows ソフトウェアを快適に使えるようにし、バージョンを重ねるたびに対応するソフトウェアを増やすことです。

開発には 2 つの基本方針があります。

- **独自の命令変換器は開発しません。** ARM64 プログラムはネイティブで実行します。要望の多かった x64 プログラムは、Arm 版 Windows 11 に付属する命令変換器 Prism で実行します。0.2.5 からは 32 ビットプログラム（x86）にも対応しました。
- **英語版での動作を優先します。** PocketNT 本体、ドキュメント、テストは、まず英語版 Windows で使えるようにします。中国語版のサポートも継続し、ほかの言語版の Windows にも順次対応します。アプリ自体は 25 言語に対応しています。

## 0.1.0（完了）

最初の公開版です。スマートフォンだけで Windows デスクトップを起動し、プログラムを実行できます。

| 分野 | 実装した機能 |
| --- | --- |
| カーネル | ローダー、メモリ、ファイル、レジストリ、プロセス、ローカル RPC、COM、サービス、ソケット、ログオン可能なユーザーアカウント |
| デスクトップ | アイコン、フォルダーウィンドウ、ごみ箱、PocketNT 独自のスタートメニュー、タスクバー、ウィンドウ切り替え |
| グラフィックス | 端末の GPU で動作する Direct3D 11、Direct2D、DirectWrite、CPU で動作する Direct3D 9 と 12 |
| 実行環境など | .NET Framework、PowerShell、MSI インストーラー、音声、Microsoft Edge |
| 端末との連携 | Windows をダウンロードするセットアップ、タッチとキーボード、Android のウィンドウでのプログラム表示、端末のファイルをドライブとして利用する機能 |
| 言語 | Windows は 19 言語、アプリは 25 言語に対応。英語、中国語、日本語、ドイツ語、アラビア語の各 Windows で全テストに合格 |

## 0.1.1（完了）

ほかの端末で起きた不具合の修正に必要な情報を、利用者が端末だけで報告できるようにしました。

- 端末、GPU とドライバー、Android のバージョン、Windows の起動状況、ログを含むレポートをアプリからコピー・共有できます。利用者のファイル名は含めません。
- Windows やデスクトップが起動しないときに、アプリが原因を表示します。
- GPU やドライバーが対応していない場合は、自動で CPU 描画に切り替わります。
- アプリが新しいバージョンの公開を知らせます。
- アプリがダウンロードする Windows イメージを Microsoft が引き続き配信しているか、毎週確認します。

## 0.1.2（完了）

幅広い端末でアプリをインストールできるようにし、Windows が動作しない場合は理由を案内します。利用者が実際に目にする画面もテストで確認します。

- Android 12 より前の端末では、「パッケージの解析中に問題が発生しました」と表示される代わりに、アプリが動作要件を説明します。
- 端末上でアプリ自体をテストし、Edge が起動したまま動作し続けることも確認します。
- 2 つ目の Android テスト環境として、CPU 描画の Android 15 エミュレーターを追加しました。

## 0.1.3（完了）

当時の最新の Windows に対応し、動作するプログラムを増やしました。文字を鮮明に表示し、待ち時間も短縮しました。

- アプリがインストールする Windows を、Microsoft が当時提供していた 26H2 に変更しました。テストの対象も 26H2 に限定し、インストール済みの 24H2 は引き続き使えるようにしました。
- [プログラム一覧](programs.md)を作成し、まず ARM64 ネイティブの 19 本に端末上での基本動作テストを用意しました。Electron アプリ、当時の最新の .NET を使うプログラム、Windows 標準以外のブラウザーも含みます。
- GPU を利用できる場合は、96 DPI の画像を拡大する方式から、画面の DPI に合わせてプログラムが描画する方式に変更しました。
- Edge のように、文字の入力位置を示すキャレットを独自に描画するプログラムでも、キーボードが自動で開きます。
- シェルが Windows に .NET ライブラリを一度だけコンパイルさせるようにし、Pixel での PowerShell の起動時間を 9 秒から 2 秒以内に短縮しました。
- アイドル時の消費電力を減らし、最後のウィンドウを閉じたあとで Edge がメモリに残る問題を修正しました。
- 古い Linux カーネルを搭載する端末を含め、Android 12 に対応しました。ビルド時に Android 12 に存在しない API の呼び出しを検出します。3 つ目のテスト環境には Android 12 エミュレーターを追加しました。

## 0.1.4（完了）

より多くの端末で GPU を使えるようにしました。

- Adreno、Samsung の Xclipse、Mali に加え、ドライバーが Vulkan 1.1 のみに対応する端末でも Direct3D 11 で描画できます。実装と検証の多くを利用者が担当しました。
- 1 台の端末でほかの端末の条件を再現する専用テストを用意しました。各ドライバー固有の動作は、そのドライバーを搭載した実機で確認する必要があります。
- GPU で描画が乱れる場合に、利用者が GPU の使用を無効にできるようにしました。

## 0.1.5（完了）

- ARMv8.0 プロセッサーに対応しました。搭載されていないアトミック命令の処理をカーネルが代行します。
- ストレージの空き容量がなくなっても、レジストリが破損しないようにしました。
- 利用者からの貢献により、Chrome と動画再生、Direct3D 11.1、Qt プログラムでの文字表示、3 本指と 4 本指のジェスチャーに対応し、レポートも改善しました。

## 0.1.6（完了）

- Windows の直近 3 回の起動ログを、Issue に添付できるファイルにまとめました。
- プルリクエストごとに GitHub がゲスト環境のテストを実行します。

## 0.1.7（完了）

- プログラムがプロファイルを読み込んでも Windows がユーザーフォルダーを保持し、見失っていた場合は復元するようにしました。
- 透過ウィンドウの合成を高速化しました。

## 0.1.8（完了）

- 複数のサービスでプロセスを共有し、プロセス数を Android の上限未満に抑えました。これにより、Android が Windows を終了させる頻度が減りました。
- ARM64 向け以外のプログラムに対する Windows のメッセージで、本文が表示されるようになりました。
- ソケット、ジョブ、プロセス、ウィンドウクラスに対するプログラムからの問い合わせに、より幅広く対応しました。

## 0.1.9（完了）

- ファイル、画像、Web ページを開けるようにし、画像ビューアーを追加しました。動画再生中は画面が消えません。
- Windows の表示倍率を変更できるようにし、ピクセルをくっきり表示します。
- 多数のスレッドが同時に起動したり、複数のプログラムが同時に終了したりしても、Edge や RPCSS が終了しないようにしました。
- Intel・AMD 向けのプログラムに対して、分かりやすいメッセージを表示します。

## 0.2.0（完了）

- **x64 プログラムを実行できるようになりました。** Windows 標準の命令変換器を使い、ウィンドウ、GPU 上の Direct3D、音声、スレッド、例外、.NET、JIT コンパイラーに対応しました。専用プログラムを使うテストはすべて、x64 向けのビルドでも合格しました。
- 各プロセッサー向けに 10 本ずつ、計 20 本のプログラムを追加で試し、動作に必要な機能を実装しました。LibreOffice は両方のバージョンで文書、表計算シート、スライド、図面を作成・保存し、再度開くテストを追加しました。

## 0.2.1（完了）

- Edge での動画再生時のプロセス数を 29 から 20 に減らし、余裕があるときだけ .NET ライブラリをコンパイルするようにしました。Windows が終了しにくくなります。
- 利用者からの貢献により、仮想マウス、ワンタップでのプログラム起動、Android のアプリ一覧からのスタートメニュー起動、クリップボードでの画像共有、32 ビットインストーラーからのプログラム抽出、縦向きデスクトップ、アラビア語、スペイン語に対応し、メモリ使用量も減らしました。
- 物理キーボードとトラックパッド、アイコンの配置の保持、Edge での PDF 表示に対応しました。

## 0.2.2（完了）

- アプリ内で変更点を確認し、ボタン 1 つで新版をダウンロードして Android のインストーラーを開けるようになりました。
- Firefox や Helium など、より多くのインストーラーからプログラムを抽出できます。
- 仮想マウスのボタンを折りたたんだり移動したりできます。マウスやトラックパッドを Windows 専用にし、カメラ部分を避けてデスクトップを表示することもできます。
- 描画に使用している GPU をアプリに表示します。「システムのプロパティ」も開けるようになりました。

## 0.2.3（完了）

- Snapdragon 680 や 685 など、ARMv8.1 のアトミック命令を備えていないプロセッサーでの動作を高速化しました（[#154](https://github.com/everettjf/PocketNT/issues/154)）。
- Edge の黒い縁を解消しました（[#43](https://github.com/everettjf/PocketNT/issues/43)）。「サービス」が終了せずに動作するようになり、デスクトップは常に 1 つだけ、ウィンドウの背後に表示されます。
- MSI インストーラーがインストール先を受け付けるようになりました（[#189](https://github.com/everettjf/PocketNT/issues/189)）。スタートメニューのアイコンで、透過すべき部分が透過されます。
- 仮想マウスのボタンを折りたたみやすくし、非表示にもできるようにしました。
- Mali 搭載端末で Edge のページが真っ白になる問題（[#148](https://github.com/everettjf/PocketNT/issues/148)、[#182](https://github.com/everettjf/PocketNT/issues/182)）に暫定対応しました。この時点では該当端末で未検証です。

一部の端末で Edge が起動直後に終了する問題（[#184](https://github.com/everettjf/PocketNT/issues/184)）、Adreno 619 のメモリに関する問題（[#108](https://github.com/everettjf/PocketNT/issues/108)）、Huawei のタブレットでの問題（[#111](https://github.com/everettjf/PocketNT/issues/111)、[#146](https://github.com/everettjf/PocketNT/issues/146)）は未解決で、利用者の協力を必要としていました。

## 0.2.5　32 ビットプログラムへの対応と各種機能の拡充（完了）

0.2.4 はありません。アプリの多言語対応もこのバージョンに含まれます。

- **32 ビットプログラム**（[#151](https://github.com/everettjf/PocketNT/issues/151)、[#177](https://github.com/everettjf/PocketNT/issues/177)）とそのインストーラーを、Windows 標準の命令変換器で実行できるようになりました。Windows の 32 ビットコンポーネントは新規インストール時に同時に導入され、既存環境にはアップデート後に追加されます。Direct3D と音声にも x86 用ドライバーを用意しました。
- Windows を管理するプログラムが、管理者権限なしでほかのプログラムを起動したり、ドライブをボリュームとして読み取ったりできるようになりました。ボリューム、バッテリー、表示倍率、ネットワークの情報も取得できます。代替タスクバーとして初めて WinRust が動作しました。
- Roblox Studio のログイン画面など、WebView2 で Web ページを組み込むプログラムに対応しました。
- タスク マネージャーに CPU 使用率を表示します（[#13](https://github.com/everettjf/PocketNT/issues/13)）。GPU のページは今後の課題です。
- ディスクイメージ（ISO）に対応しました。USB 接続の CD・DVD ドライブ（[#124](https://github.com/everettjf/PocketNT/issues/124)、[#125](https://github.com/everettjf/PocketNT/pull/125)）は、機器をお持ちの方による検証が必要です。
- アプリが 25 言語（[#130](https://github.com/everettjf/PocketNT/issues/130)）と Android 10・11 に対応しました。Android 10・11 は当時未検証です。

## 0.2.6　利用者からの報告への対応と Windows の多言語化（完了）

- **Windows が 19 言語に対応しました**（[#130](https://github.com/everettjf/PocketNT/issues/130)、[#204](https://github.com/everettjf/PocketNT/issues/204)）。各言語のキーボード配列に加え、アラビア語では右から左に配置するウィンドウにも対応しました。英語、中国語、日本語、ドイツ語、アラビア語で全テストに合格し、ほかの言語でも基本動作を確認しました。インドネシア語、ベトナム語、ヒンディー語、ベンガル語、マレー語、フィリピン語は、Microsoft が該当するイメージを提供していないため、英語版を引き続き使用します。
- **インストーラーと .NET** では、.NET 10 SDK、x64 版 .NET Framework、署名付きファイル、ディスクのシリアル番号に対応しました。どのウィンドウからでも 32 ビットコンポーネントの「追加」を選べます。
- **端末上でのプログラミング** について、Claude Code、Codex、Grok Build、OpenCode、Visual Studio Code をサインイン画面まで確認しました。
- **画像とウィンドウ** では、古い Mali ドライバー向けに描画処理を簡略化しました。一般的な小さい画面サイズや低解像度の表示、独自のウィンドウ枠を使うプログラムの閉じるボタンにも対応しました。
- Steam クライアントのサインイン画面までの動作、Anki の GPU 描画、Prism Launcher、Telegram、MetaTrader 5 に対応しました。
- Android のファイルマネージャーから Windows のファイルを扱えるようにし、[最初のベンチマーク](development.md#処理速度)を公開しました。

## 0.2.7　対応端末の拡大と操作性の改善（完了）

- **Android が Windows を終了させた場合**、アプリが理由を説明し、その端末で役立つ設定画面へ案内します（[#6](https://github.com/everettjf/PocketNT/issues/6)、[#94](https://github.com/everettjf/PocketNT/issues/94)、[#99](https://github.com/everettjf/PocketNT/issues/99)、[#343](https://github.com/everettjf/PocketNT/issues/343)）。
- **PocketNT が必要とするメモリアドレスをシステムが使用しているタブレット**（[#259](https://github.com/everettjf/PocketNT/issues/259)、[#340](https://github.com/everettjf/PocketNT/issues/340)）では、別のアドレスを探します。上流の開発者は該当機種を所有しておらず、利用者からの報告を待っていました。
- **Google Play プロテクト** への対応として、ほかのアプリのインストールを要求する機能を削除し、警告が表示された場合の対処法をドキュメントに記載しました。警告を取り消せるのは Google だけです。
- **端末画面での操作** を改善しました。「プログラムの入手」のメニューを分かりやすくして最新版を掲載し（[#356](https://github.com/everettjf/PocketNT/pull/356)）、キーボード上部の追加キー（[#357](https://github.com/everettjf/PocketNT/issues/357)）、ズームせずにスクロールする操作（[#358](https://github.com/everettjf/PocketNT/issues/358)）、ホイールの方向設定（[#348](https://github.com/everettjf/PocketNT/issues/348)）、画面に収まるウィンドウ、プログラムのダークテーマ（[#277](https://github.com/everettjf/PocketNT/issues/277)）、「空き領域を増やす」機能（[#320](https://github.com/everettjf/PocketNT/issues/320)）を追加しました。
- **端末の CPU と GPU の名称** を表示します（[#335](https://github.com/everettjf/PocketNT/pull/335)）。
- 多数のプログラムがインストールされた環境での**起動を高速化**し、**LINE** のサインイン画面までの動作（[#252](https://github.com/everettjf/PocketNT/issues/252)）と 32 ビットプログラムのタイトルバーに対応しました。

## 0.2.8　通信が不安定な場合の対応（完了）

- Windows のダウンロード時に接続の問題を説明し、自動で再試行する期間を延ばしました。Android のアプリ一覧に 2 つあったアイコンも 1 つにまとめました。

## 0.2.9　多数の不具合修正（完了）

0.2.5 以降に利用者から報告された問題に対応しました。詳細は[変更履歴](upstream-changelog.md)をご覧ください。

- **デスクトップ** では、スタートメニューの表示を高速化し、新着項目の表示とデスクトップへのプログラムの追加に対応しました。最大化したウィンドウが画面いっぱいに広がり、サイズ変更時のちらつきも解消しました。横向き、縦向き、端末の向きに合わせた自動回転を選べます。
- **タッチ、マウス、キー操作** では、ホイールで行単位にスクロールでき、ペイント系のプログラムで指が触れた瞬間から描画できます。ゲーム用に個別のキーも追加しました。
- **Windows の安定性とセットアップ** を改善しました。大きなメモリリークを解消し、セットアップが停止した段階と原因を表示するようにしました。
- **プログラム** では ONLYOFFICE と ShareX が動作し、ゲームに十分なビデオメモリがあることを通知するようにしました。
- **より多くの端末の GPU** に対応するため、5 番目のメモリ共有方式として Android 標準のバッファーを追加し、新しいドライバーを搭載した Adreno 610 にも対応しました。該当端末の利用者による確認が必要です。

## 0.2.10　0.2.9 で残った問題への対応（完了）

ゲーム対応に着手する前の、小規模な修正版です。詳細は[変更履歴](upstream-changelog.md)をご覧ください。

- **プログラム** では、Visual Studio 2026 に C++ と MFC を導入し、プログラムをビルドして起動するところまで確認しました。Discord はサインイン画面まで動作します。32 ビット動作を優先する .NET プログラムや、Dev-C++ のように独自のコントロールを使う古いプログラムにも対応しました。
- **インストーラーが応答しなくなる問題** と Direct2D で一部の文字が欠ける問題を修正しました。
- **Linux 3.18 での起動** に対応しました（[#287](https://github.com/everettjf/PocketNT/issues/287)）。該当端末の利用者による確認が必要です。
- **アプリ** では、新しいバージョンの案内がメニューに残るようになりました。レポートのタイトルを改善し、PocketNT の紹介ページを追加しました。

## 0.2.11　プログラムが停止する問題（完了）

ゲーム対応に着手する前に、利用者の報告をもとに大規模な修正を行いました。詳細は[変更履歴](upstream-changelog.md)をご覧ください。

- **x64 や 32 ビットのプログラムが不規則に終了する問題** を修正しました。複数のスレッドが変換済みコードの隣に同時に書き込んだときに起きていました（[#416](https://github.com/everettjf/PocketNT/issues/416)）。OBS（[#352](https://github.com/everettjf/PocketNT/issues/352)）、ShareX（[#367](https://github.com/everettjf/PocketNT/issues/367)）、Unreal Engine 4 のゲーム（[#404](https://github.com/everettjf/PocketNT/issues/404)）、[#414](https://github.com/everettjf/PocketNT/issues/414) のログにも同じ障害が記録されています。
- **32 ビットプログラム用のコンポーネント** を再び追加できるようにしました（[#438](https://github.com/everettjf/PocketNT/issues/438)）。
- **12 件のプルリクエスト** で、起動の高速化、Edge の応答停止、ネットワークがないと誤認するプログラム、ドラッグ操作、LINE、キーボードフック、タイ語に対応しました。
- **上流で実際に試して修正したプログラム** は、Geekbench 7 の結果表示（[#411](https://github.com/everettjf/PocketNT/issues/411)）、PotPlayer で動画が緑色になる問題（[#429](https://github.com/everettjf/PocketNT/issues/429)）、ShareX のキャプチャー（[#367](https://github.com/everettjf/PocketNT/issues/367)）、MetaTrader 5 でのスクロール（[#242](https://github.com/everettjf/PocketNT/issues/242)）、Argus のサービス（[#435](https://github.com/everettjf/PocketNT/issues/435)）、WordCraft（[#447](https://github.com/everettjf/PocketNT/issues/447)）、Apache を使う Laragon（[#452](https://github.com/everettjf/PocketNT/issues/452)）、デバイス マネージャーとコンピューターの管理（[#450](https://github.com/everettjf/PocketNT/issues/450)）です。ArtCraft（[#436](https://github.com/everettjf/PocketNT/issues/436)）は変更なしで動作しました。
- **管理者権限** の有無を問い合わせるスクリプトに応答し（[#442](https://github.com/everettjf/PocketNT/issues/442)）、管理者権限なしでプログラムを起動できるようにしました（[#412](https://github.com/everettjf/PocketNT/issues/412)）。
- **アプリとデスクトップ** では、独自のタスクバーを持つプログラムの使用時の表示（[#408](https://github.com/everettjf/PocketNT/issues/408)、[#452](https://github.com/everettjf/PocketNT/issues/452)）、最小化後に残るタイトルバー（[#396](https://github.com/everettjf/PocketNT/issues/396)）、縦画面からはみ出すダイアログ、色数の少ないアイコン（[#440](https://github.com/everettjf/PocketNT/issues/440)）、ポインターのサイズ（[#308](https://github.com/everettjf/PocketNT/issues/308)）に対応し、レポート作成も高速化しました（[#430](https://github.com/everettjf/PocketNT/issues/430)）。

## 0.2.12　Office 文書と外部ディスプレイ（完了）

0.2.11 の直後に公開したバージョンです。変更の大半はコントリビューターによるものです。詳細は[変更履歴](upstream-changelog.md)をご覧ください。

- Microsoft のビューアーモードで **Word、Excel、PowerPoint の文書を開けるようになりました**（[#480](https://github.com/everettjf/PocketNT/pull/480)）。これに伴い、`Windows.UI.Composition` の大部分を実装しました。
- **外部ディスプレイ** に対応しました（[#500](https://github.com/everettjf/PocketNT/pull/500)）。
- **タスク スケジューラ** が起動し、タスクを作成・削除できるようになりました。タスクの実行については後述します。
- **利用者からの報告** をもとに、PowerShell で拡張子を付けて指定するコマンド（[#514](https://github.com/everettjf/PocketNT/issues/514)）、タスクバーに進捗状況を表示するインストーラー（[#511](https://github.com/everettjf/PocketNT/issues/511)）、ShareX で白い画面が一瞬表示される問題に対応しました。

## 0.2.13　メモリとタスク マネージャー（完了）

- **メモリ**（[#517](https://github.com/everettjf/PocketNT/issues/517)）については、各プロセスでレジストリが占める容量を大幅に削減しました。残りの大半はプログラム自体が使用している分です。
- **タスク マネージャーの CPU 列** に対応しました（[#238](https://github.com/everettjf/PocketNT/issues/238)）。
- **TongdaXin**（[#518](https://github.com/everettjf/PocketNT/issues/518)）は、表示倍率 100 % でサインイン画面まで動作しました。

## その後の課題

0.2.9 から 0.2.12 にかけて残った課題です。

- **これらのバージョンで利用者が見つけた問題** のうち、特に上流の開発者が持っていない端末での問題を優先します。古い Linux カーネルを搭載した端末（[#330](https://github.com/everettjf/PocketNT/issues/330)、[#393](https://github.com/everettjf/PocketNT/issues/393)、[#398](https://github.com/everettjf/PocketNT/issues/398)）や、Huawei 製 GPU、Mali、Adreno を搭載した端末が該当します。
- **毎回のリリース前に、あらかじめ選んだ定番プログラム 10 本を実機で手動確認します。** タスク マネージャーも対象です。自動テストだけでは画面の内容まで確認できず、0.2.11 では CPU 列が 0 % のままの状態でリリースを告知してしまいました。
- **失敗するインストーラー** と、0.2.10 で修正しきれなかった、起動直後に終了する .NET プログラム（[#392](https://github.com/everettjf/PocketNT/issues/392)）があります。
- **0.2.11 で検証できなかったプログラム** については、ログの提供、検証への協力、または作業時間の確保を待っています。Java 6（[#427](https://github.com/everettjf/PocketNT/issues/427)）、WorksLink（[#401](https://github.com/everettjf/PocketNT/issues/401)）、Douyin（[#448](https://github.com/everettjf/PocketNT/issues/448)）、Steam の補助プログラムに関するメッセージ（[#449](https://github.com/everettjf/PocketNT/issues/449)）、GP Bikes、STOVE クライアントが該当します。KaraFun（[#433](https://github.com/everettjf/PocketNT/issues/433)）は自己検査で実行を拒否するため、PocketNT 側では対処しません。Visual Studio の C3859 は再現しませんでした。
- **Microsoft アカウントでのサインイン**（[#246](https://github.com/everettjf/PocketNT/issues/246)、[#437](https://github.com/everettjf/PocketNT/issues/437)）と **BITS によるダウンロード** は、同じエラー 0x80070520 で停止します。*User Manager* サービスがユーザーを認識していないためです。Windows では winlogon がユーザーを通知しますが、PocketNT には winlogon がありません。
- **シャットダウンすると Huawei の端末自体が再起動する問題**（[#409](https://github.com/everettjf/PocketNT/issues/409)）は、素早く連続でタップした場合にも発生します。アプリより下の層で障害が発生していると考えられますが、上流には検証できる端末がありません。
- **デスクトップ** では、画面外から移動させるとウィンドウが透明になる問題（[#440](https://github.com/everettjf/PocketNT/issues/440)）、コピー画面のグラフがちらつく問題（[#417](https://github.com/everettjf/PocketNT/issues/417)）、デバイス マネージャーの一覧が空になる問題（[#450](https://github.com/everettjf/PocketNT/issues/450)）が残っています。この時点でタスク マネージャーに GPU のページがないのは、Android がアプリに GPU 使用率の取得を許可していないためです（[#238](https://github.com/everettjf/PocketNT/issues/238)）。
- **Microsoft Office** のクイック実行（Click-to-Run）形式のセットアップ（[#280](https://github.com/everettjf/PocketNT/issues/280)、[#414](https://github.com/everettjf/PocketNT/issues/414)）は、すべてのファイルを読み込んで展開したあと、ライセンスの処理で停止します。*Software Protection* サービスが起動後に自己検査を行い、「アクセスが拒否されました」と表示して終了します。信頼できない環境で動作を拒否する設計のため、この保護を回避する対応は行いません。MSI 形式には 2007、2010、2016（[#302](https://github.com/everettjf/PocketNT/issues/302)、[#280](https://github.com/everettjf/PocketNT/issues/280)、[#373](https://github.com/everettjf/PocketNT/issues/373)）がありますが、上流には検証用の製品がないため、ログが必要です。
- **利用者からの要望** として、Android がシステム用に予約している物理キーボードの Windows キーへの対応と、Windows の「設定」にある「既定のアプリ」ページへの対応（[#482](https://github.com/everettjf/PocketNT/issues/482)）があります。
- **実際の PC へのリモート デスクトップ接続**（[#289](https://github.com/everettjf/PocketNT/issues/289)）、MoreLogin へのログイン（[#307](https://github.com/everettjf/PocketNT/issues/307)）、画面が真っ黒なままになる Unity ゲーム（[#202](https://github.com/everettjf/PocketNT/issues/202)）も課題です。

以下は不具合の修正を遅らせかねない、大規模な作業です。

- **DPI 非対応のプログラムを Windows と同じように画像として拡大表示する機能** が必要です。現在は実際の DPI を通知しており、ほとんどのプログラムでは問題ありませんが、TongdaXin（[#518](https://github.com/everettjf/PocketNT/issues/518)）では画面上の部品の配置がずれます。マウスやメニューの座標、そのウィンドウについてほかのプログラムから見える情報も変換する必要があります。
- OBS のように、**画面とプログラムが再生する音声を記録する機能**（[#352](https://github.com/everettjf/PocketNT/issues/352)）が必要です。
- **タスクの実行** が課題です。0.2.12 以降、タスク スケジューラはタスクを保存できますが、起動できません。システムのタスクは「待機中」、ユーザーのタスクは「未実行」のままです。
- **Windows の機能構成** には、プログラムの個々の機能を切り替える設定が約 5000 個あります。カーネルがこの設定をまだ提供していないため、各プログラムは組み込みの既定値で動作します。初期実装は `feature-configuration` ブランチで動作しています。有効化する前に、多くのプログラムで検証する必要があります。
- **デバッグ** について、Visual Studio でプログラムをビルドして起動できますが、「デバッグの開始」（F5）は「ファンクションが間違っています」というエラーで失敗します。カーネルにデバッグオブジェクトが未実装のためです。
- **Windows.UI.Composition の未実装部分** が残っています。Smooth や [PixelPerch](https://github.com/Rover1218/PixelPerch) など、新しいプログラムやデスクトップがウィンドウの描画に使う機能です。PixelPerch は起動して文字を表示できますが、図形や背後のすりガラス効果は描画できません。
- **`InternetGetConnectedState`** はネットワークに接続中でも未接続と報告します。そのため警告を出すインストーラーもありますが、続行できます。
- **PocketNT 標準のデスクトップを WinRust などに置き換える** と、2 つのタスクバーが干渉します（[#408](https://github.com/everettjf/PocketNT/issues/408)）。[PuwBar](https://github.com/erikpuw/puwbar) のように Windows 標準のタスクバーを内部から変更するプログラムは、対象のタスクバーを見つけられません。
- **周辺機器** では、コントローラー以外の HID デバイスと MIDI（[#379](https://github.com/everettjf/PocketNT/issues/379)、[#372](https://github.com/everettjf/PocketNT/issues/372)）への対応が課題です。上流には検証用の MIDI 機器がありません。
- Nitro PDF（[#248](https://github.com/everettjf/PocketNT/issues/248)）と、Android が 2027 年に全地域で求める予定の[開発者の本人確認](https://developer.android.com/developer-verification)への対応も必要です。

対応バージョンが未定の項目に、タッチ操作をそのままタッチ入力としてプログラムに渡す機能（[#698](https://github.com/everettjf/PocketNT/issues/698)）と、複数のデスクトップ（[#696](https://github.com/everettjf/PocketNT/issues/696)）があります。リソース モニター（[#126](https://github.com/everettjf/PocketNT/issues/126)）には、PocketNT にないカーネルのトレースイベントが必要です。USB 機器、カメラ（[#282](https://github.com/everettjf/PocketNT/issues/282)）、端末の SD カードへの対応も要望されています。Linux 搭載 PC での PocketNT の動作（[#247](https://github.com/everettjf/PocketNT/issues/247)）は 0.5.0 で対応する予定です。

## 0.3.0　ゲーム（完了）

最も要望が多いのがゲームへの対応です。要望は [#132](https://github.com/everettjf/PocketNT/issues/132) にまとめられています。0.3.0 では以下の機能を実装しました。

- **OpenGL 3.3** に対応しました。Windows 標準の OpenGL は 1.1 までで、Minecraft（[#310](https://github.com/everettjf/PocketNT/issues/310)、[#311](https://github.com/everettjf/PocketNT/issues/311)）、エミュレーター（[#332](https://github.com/everettjf/PocketNT/issues/332)）、OrcaSlicer（[#303](https://github.com/everettjf/PocketNT/issues/303)）、Bitwig Studio で新しいバージョンが必要でした。独自のドライバーが Direct3D 11 経由で描画するため、Direct3D 11 の動作する環境で使用できます。共通部分の改善は両方に反映されます。
- **ゲームコントローラー**（[#353](https://github.com/everettjf/PocketNT/issues/353)）を Xbox コントローラーとして扱えるようにしました。

## 0.3.1　OpenTTD（完了）

Direct3D 11 を使うプログラムで映像が途中でずれるティアリング（[#611](https://github.com/everettjf/PocketNT/issues/611)）に対応した小規模な修正版です。

## 0.3.2　さまざまな細かい改善（完了）

利用者の報告と 40 件を超えるプルリクエストをもとに、多くの変更を加えました。詳細は[変更履歴](upstream-changelog.md)をご覧ください。ゲームでのマウス操作（[#621](https://github.com/everettjf/PocketNT/issues/621)）、最大化したウィンドウとタスクバーの重なり（[#624](https://github.com/everettjf/PocketNT/issues/624)）、ネットワークの切り替えを検知するプログラム（[#546](https://github.com/everettjf/PocketNT/issues/546)）、Direct3D の機能レベル 11.1（[#609](https://github.com/everettjf/PocketNT/issues/609)）、動く壁紙（[#508](https://github.com/everettjf/PocketNT/issues/508)）、Flutter 製プログラム（[#631](https://github.com/everettjf/PocketNT/issues/631)）、起動をまたいだ変換済みコードの再利用、スリープ、PC の全キーを備えたキーボード、タスク マネージャーの GPU 表示に対応しました。

## 0.3.3　エクスプローラー（完了）

0.3.2 でエクスプローラーが開かなくなった問題（[#691](https://github.com/everettjf/PocketNT/issues/691)）に対応した小規模な修正版です。

## 0.5.0　パソコン向けベータ版（完了）

[Linux](linux.md) と [Apple シリコン搭載の Mac](macos.md) で Windows のデスクトップとコマンドラインを使えるようになりました。

## 0.5.1 から 0.5.7 まで（完了）

| 版 | 主な変更 |
| --- | --- |
| 0.5.1 | ファイル・ネットワーク処理、デスクトップの配置、外部ディスプレイとキーボード |
| 0.5.2 | Direct3D 9 の GPU 描画、Windows 用 Vulkan の導入、描画速度の改善 |
| 0.5.3 | 32 ビットアプリの互換性、ダイアログの配置、画面上のゲームパッド |
| 0.5.5 | デスクトップのアイコン、一部端末の起動、アプリ互換性の修正 |
| 0.5.6 | Mac と LibreOffice の修正、音声入出力の改善 |
| 0.5.7 | 全画面ゲームと GPU 転送の改善、日本語の描画、OpenSSH 対応 |

## 0.6.0 と 0.6.1（完了）

Windows 向け Vulkan 1.3、OpenGL 4.3 の主要機能、タスクバーの再描画、物理キーボードでの入力に対応しました。複数ウィンドウを使うアプリのメモリ消費と、破損した変換キャッシュによる起動失敗を修正しました。[上流の変更履歴](upstream-changelog.md)を参照してください。

## 0.6.2 以降の計画

[上流の 0.6.1 時点の計画](https://github.com/everettjf/PocketNT/blob/v0.6.1/docs/roadmap.md)では、Microsoft 365、タッチ操作、外部ストレージ、Steam、異常終了への対応、Direct3D 12 などが挙げられています。PadDesk への導入時期は未定です。

## 0.5.x　ゲーム対応の拡充

1. ARM64 版と x64 版の無料ゲーム 10 本を選び、それぞれの性能を測定して、改善の度合いを比較できるようにします。0.2.5 から動作する Unity ゲーム（[#202](https://github.com/everettjf/PocketNT/issues/202)）も対象に含めます。Kerbal Space Program（[#243](https://github.com/everettjf/PocketNT/issues/243)）もあわせて調査します。
2. 起動をまたいでシェーダーを保存します。現在、OpenGL を使う x64・32 ビットプログラムは起動時に、命令変換を介して動作するコンパイラーの処理を待つ必要があります。
3. 全画面表示とフレーム間隔の安定化に取り組みます。描画と音声には ARM64EC 版のドライバーが加わり、x64 ゲームでの命令変換を減らせるようになりました。
4. Windows 向け Vulkan の対応範囲を広げます。Direct3D 9 は 0.5.2 で GPU 描画に対応し、Direct3D 12 の GPU 描画は今後の課題です。
5. OpenGL 4.3 の未対応機能とプログラムごとの互換性を改善します。

**完了条件** は、Pixel で 10 本のゲームをプレイでき、その一部について Adreno と Mali の搭載端末でも利用者による動作確認が取れることです。
アンチチート用ドライバーが必要なゲームは動作しません。32 ビットゲームへの対応は 64 ビットゲームのあとに進めます。

## 継続的な取り組み　対応端末の拡大

上流では、PowerVR GPU 搭載の Pixel 10 Pro と Mali 搭載の Pixel 6 の 2 台で PocketNT を開発しています。Adreno 搭載のテスト機はありません。
Adreno 搭載端末でもデスクトップが動作し、プログラムが GPU で描画できることは利用者から報告されています。ほかの端末への対応は特定のバージョンに限定せず、利用者からの報告をもとに進めます。

- ほかの端末からの不具合報告を優先して修正します。レポートはアプリの「ヘルプとフィードバック」→「問題を報告」から作成できます。
- GPU の動作チェックに失敗した場合は CPU 描画に切り替え、デスクトップや一般的なプログラムを使えるようにします。
- **Huawei の Maleoon**（[#146](https://github.com/everettjf/PocketNT/issues/146)、[#111](https://github.com/everettjf/PocketNT/issues/111)、[#237](https://github.com/everettjf/PocketNT/issues/237)）では、PocketNT が必要とする方法でドライバーがメモリを共有できません。Android 標準のバッファーを使う方法で解決できる可能性があります。
- **古いドライバーや古い Linux 環境の Adreno**（[#108](https://github.com/everettjf/PocketNT/issues/108)、[#149](https://github.com/everettjf/PocketNT/issues/149)、[#150](https://github.com/everettjf/PocketNT/issues/150)）では CPU 描画を使用します。Turnip（[#91](https://github.com/everettjf/PocketNT/issues/91)）など、別のドライバーの利用も選択肢です。
- マイク、マウスとキーボードを接続した外部ディスプレイ、Android の画面分割も、この時点では実機で未検証です。外部ディスプレイについては複数の要望が寄せられています。

## 1.0　日常利用

検証するプログラムを増やし、日常的に使える状態を目指します。

- 0.2.6 の時点で 62 本だった[互換性一覧](https://pocketnt.com/software)の掲載数を増やし、最初のウィンドウが開いたあとも操作を確認するプログラムを増やします。
- 各プログラムの起動時間、メモリ使用量、フレームレートをバージョンごとに測定して記録します。
- セキュリティ記述子、制限付きトークン、整合性レベルに基づくアクセス制御を実施し、プログラム間の分離を強化します。
- **完了条件** は、一覧のすべてのテストに 3 回連続で合格することです。

## 今後の予定

- **パッケージアプリ**（[#131](https://github.com/everettjf/PocketNT/issues/131)）への対応を計画しています。パッケージ管理基盤と XAML を実装し、`Windows.UI.Composition` を GPU で描画する必要があります。
  Windows の「設定」、ストアアプリ、`.msix` パッケージ（[#260](https://github.com/everettjf/PocketNT/issues/260)）はこれらの機能に依存しています。実現できるかどうかはまだ分かりません。
  Windows 標準のスタートメニューとタスクバーも、こうしたパッケージに含まれる XAML プログラムです。対応できるまでは、PocketNT 独自のものを使用します。
  XAML とコンポジターの通信プロトコルは公開されていません。パッケージには識別情報、状態リポジトリ、アクティブ化の仕組みも必要なため、これだけで独立した開発プロジェクトになる規模です。

## 既知の制限

次期バージョンで取り組むものに加え、以下の制限があります。

- ファイアウォールはプログラムが追加した規則を保存しますが、規則は適用されません。タスク スケジューラと印刷の管理は、必要なサービスが実行されないため機能せず、スタートメニューにも表示されません。「ローカル ユーザーとグループ」や `net user` に必要なサービスも起動しません。
- Windows のインストール直後の数分間は、.NET ライブラリのコンパイルが終わるまで、.NET プログラムの起動に時間がかかります。
- `C:\Windows\Fonts` フォルダーにフォントが表示されません。プログラムからはすべてのフォントを利用できます。
- 32 ビット版 PowerShell で `Get-CimInstance` などのコマンドを実行すると、終了時にエラーが表示されます。コマンドの結果は正常です。
- デバッガーは動作しません。デバッガーからプログラムを起動することも、実行中のプログラムに接続することもできません。
- リモート デスクトップ接続は、パスワードを求める XAML 製のウィンドウで停止します。
- AAC 音声は再生できません。Windows のデコーダーが要求するライセンス確認機能が PocketNT にないためです。
- キャレットを独自に描画するプログラムでは、タップ後に PocketNT が画面の画像からキャレットを探します。点滅しないものや徐々に薄くなるものは検出できないため、その場合はバーからキーボードを開く必要があります。
- Edge の Web ページは、ファイアウォールサービスを必要とするアプリコンテナーの外で動作し、初回起動時の案内ページは無効になっています。制限付きトークンと整合性レベルは保持されますが、アクセス制御には適用されません。そのため、サンドボックスの保護は Windows 上より弱くなります。
- Edge 内蔵の PDF ビューアーは何も表示しません（[#112](https://github.com/everettjf/PocketNT/issues/112)）。プロセスが連続した 64 GB のアドレス空間を要求しますが、Android の 1 プロセスが使えるアドレス空間は全体で 512 GB あり、すでに分割されています。別の PDF 閲覧プログラムは動作します。
- Direct3D 11 で GPU 描画に使うテクスチャを、複数のプログラム間で共有できません。同じプログラム内では共有できます。
- 32 ビットプログラムが計算中の自分のスレッドを強制終了すると（`TerminateThread`）、命令変換器のロックが解除されず、プログラムの終了時に応答しなくなることがあります。
- 32 ビット版 Firefox は、初回起動中に終了することがあります。上流でのテストでは約 10 回に 1 回の頻度でした。次の起動時には動作します。
- 認識されるデバイスは、コンピューター、プロセッサー、ディスプレイアダプター、ディスク、ネットワーク、オーディオ、ゲームコントローラーに限られます。プログラムが USB 機器やプリンターを探しても見つかりません。
- 全スレッドを対象とするフックでも、低レベルフックを除き、フックを設定したプログラムに届くイベントだけを取得できます。
- セキュリティ記述子はファイルとともに保存されますが、アクセス制御には適用されません。
- Windows 起動時に決定した 1 つの DPI が、セッション全体に適用されます。DPI 非対応のプログラムは自動で拡大縮小されず、DPI 対応として扱われます。
- パフォーマンス モニターには一部のカウンターがありません。`tasklist` に必要な WMI は動作せず、スクリーン キーボード、拡大鏡、ナレーターも起動しません。

## 測定結果

上流で Pixel 10 Pro を使って測定した結果です。アイドル状態のデスクトップはメモリを 255 MB 使用し、プロセス数は 13 です。起動してからアイコンが画面に表示されるまでの時間は 7.5 秒です。

Direct3D 11 の測定には `gpu.exe -b` を使用しました。解像度は 1280×720 で、ウィンドウを表示せずにフレームの描画が完了するまでの時間を測定しています。

| 描画内容 | WARP | GPU |
| --- | --- | --- |
| テクスチャ付きの三角形 1 個 | 16–19 ms | 1.4–2.2 ms |
| 立方体 100 個、それぞれの描画時に定数を更新 | 172–182 ms | 3.8–4.4 ms |
| 立方体 2000 個、共通の定数セットを使用 | 186–205 ms | 12–17 ms |
| 描画対象の全体を 1 ピクセルあたり 50 ステップで処理 | 141–145 ms | 17–19 ms |
