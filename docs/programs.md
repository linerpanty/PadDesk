# Windows アプリの動作記録

## PadDesk 0.3.21 の実機確認

Xiaomi Pad Mini で Steam 版 LIMBO を全画面で起動しました。修正前は、エクスプローラーを一度開くと、その後に起動した LIMBO の画面が真っ白になりました。0.3.21 では、エクスプローラーを開く前に 1 回、開いた後に 8 回起動し、白くなることはありませんでした。タイトル画面は 8 回確認しました。残りの 1 回は、読み込み中に終了したため確認していません。この版では、移動やジャンプなどのゲーム操作は確認していません。ほかのゲームや端末では動作が異なる場合があります。

配布用 APK と端末にインストールした APK の SHA-256 は一致しました。標準アプリ 7 本の起動、スタートメニューの表示、エクスプローラーでのフォルダー移動、メモ帳での入力・保存・再読み込みの計 10 項目を、USB で接続した PC から端末を操作して確認しました。画面を直接触る操作では確認していません。

## PadDesk 0.3.20 の実機確認

Xiaomi Pad Mini で Steam 版 LIMBO を全画面で起動しました。0.3.19 では 3 回とも起動中にゲームが終了しました。0.3.20 では 2 回続けて起動できました。移動、ジャンプ、メニュー操作、終了後のデスクトップ復帰を確認しました。ほかのゲームや端末では動作が異なる場合があります。

配布用 APK と端末にインストールした APK の SHA-256 は一致しました。標準アプリ 7 本の起動、スタートメニューの表示、エクスプローラーでのフォルダー移動、メモ帳での入力・保存・再読み込みの計 10 項目を確認しました。

## PadDesk 0.3.15 の USB 実機検証

Android API 37 のタブレット 1 台を USB で接続し、動作を確認しました。GPU は Arm Mali-G925、内蔵画面は 3008 × 1880（120 Hz）、Windows は 2256 × 1410（拡大率 150%）です。ほかの GPU や端末では結果が異なる場合があります。

### 署名済み APK の操作確認

[実機確認手順](../scripts/test_app.sh)の `--signed-basics` で、配布用 APK と端末上の APK の SHA-256 を照合しました。両者は一致し、操作テストも全 10 項目に合格しました。標準アプリ 7 本（エクスプローラー、コマンドプロンプト、PowerShell、タスクマネージャー、レジストリエディター、コントロールパネル、文字コード表）を起動しました。スタートメニューを開き、エクスプローラーで別のフォルダーに移動しました。メモ帳では日本語と改行を保存し、ファイルを開き直して内容を確認しました。

| 対象 | 実機で確認した内容 |
| --- | --- |
| Windows PowerShell 5.1 | スタートから起動し、対話モードで計算しました。[追加テスト](../tests/android/PowerShellCheck.cmd)は通常起動、プロファイルなし、通常起動の順に 3 回実行しました。毎回、1 から 100 の合計は 5050 になり、日本語を含む UTF-8 ファイルの読み書きにも成功しました。 |
| 通知領域 | [テストアプリ](../tests/android/tray_probe.cpp)の ARM64・x64・x86 版で、4 個のアイコンすべてで操作がアプリに通知されました。128 個を登録した場合も、最後のページにある 128 番目のアイコンをタップしたり長押ししたりできました。最小化中も通知のクリックがアプリに伝わりました。 |
| Notepad++ | ARM64・x64・x86 版で日本語を入力し、同じ UTF-8 ファイルを保存して別の実行形式で開き直しました。 |
| EXE と MSI | ユーザー別の検証用アプリを 2 本追加し、元のインストーラーを移動してから、「プログラムと機能」で削除しました。本体、ショートカット、登録が消えることを確認しました。EXE では、テスト用の削除コマンドの引数末尾から空白を取り除いて再試験しました。 |
| Everything | 「プログラムを入手」で追加と再インストールを試し、削除を一度取り消してから確定しました。追加した文書の内容が残り、アプリ本体とショートカットが消えました。既存の Chrome は残り、7-Zip のアプリは追加されませんでした。 |

### 0.3.15 最終版の Direct3D 性能

[AIO Graphics Test 2.5.1 公式版](https://github.com/The412Banner/AIO-Graphics-Test/releases/tag/2.5.1) をコマンドラインから `--bench 12` で各 3 回実行し、各指標の中央値を取りました。FPS は Windows 内で AIO が計測した描画速度です。120 FPS を超えても、内蔵画面の更新は毎秒最大 120 回です。

| x64 版 Direct3D 11 の City（`--scene city`） | 平均 FPS | 1% Low（FPS） |
| --- | ---: | ---: |
| 640 × 480 | 104.6 | 52.9 |
| 1280 × 720 | 72.0 | 43.1 |
| 1920 × 1080 | 37.9 | 26.7 |

既定のキューブ描画では、同じコマンドで 0.3.13 検証版と比較しました。

| 実行形式とオプション | 0.3.13 平均 FPS | 0.3.15 平均 FPS |
| --- | ---: | ---: |
| x64 `--cube dx9` | 354.9 | 362.9 |
| x64 `--cube dx10` | 330.6 | 337.7 |
| x64 `--cube dx11` | 323.9 | 339.0 |
| x86 `--cube dx9` | 350.2 | 352.9 |

### AIO の画面から API を選んだ場合

[上流の報告 #1274](https://github.com/everettjf/PocketNT/issues/1274) に合わせて、同じ AIO Graphics Test の x64 版を起動し、画面を最大化して描画方式を切り替えました。報告元の Mali-G57 と今回試した Mali-G925 は異なります。

描画領域は 1934 × 1165 で垂直同期を有効にしました。Android の SurfaceFlinger に記録された PadDesk の画面提示時刻を使いました。[計測用スクリプト](../scripts/measure_surface.py)（`--seconds 6`）で約 5〜6 秒間の更新回数を 1 秒あたりに換算しました。表の値は各測定の中央値です。マウスカーソルなどの更新も含むため、アプリ内部で描画したフレーム数とは差が出ます。

| 表示方式 | 0.3.13 の提示回数/秒 | 0.3.15 の提示回数/秒 | 測定回数（旧版・新版） |
| --- | ---: | ---: | --- |
| Direct3D 9 | 1.38 | 62.99 | 1 回・3 回 |
| Direct3D 10 | 104.82 | 100.34 | 各 4 回 |
| Direct3D 11 | 120.00 | 120.00 | 各 3 回 |

AIO の Direct3D 9 の画面は、[画像の色順を変換して Direct3D 11 のテクスチャに書き込む](https://github.com/The412Banner/AIO-Graphics-Test/blob/243615ee1a897298fea56c3781d526ed49c97797/src/shell_imgui.cpp#L1217-L1238)処理を含みます。x64・x86 の変換実行中に細かい書き込みが遅くなる条件を再現し、メモリの使い方を変更しました。AIO の画面上の瞬間 FPS も 1 から 69（3 回の中央値）に上がりました。この倍率は AIO のこの画面で測った値です。ほかのゲームや単体テストには当てはまりません。Direct3D 10 の大画面表示は約 4.3% 低下しました。

### 確認できた範囲と制限

- 0.3.13 では起動時にソフトウェアキーボードが表示され、大きなウィンドウの描画領域が指定した高さより小さくなりました。上の City 表には、指定した高さで測定できた 0.3.15 の結果だけを載せています。0.3.13 の画面画像から読み取った高さは約 600 ピクセルです。参考に 0.3.15 でも高さを 600 に指定して比べると、横 1280 で 65.5 → 87.9 FPS、横 1920 で 66.5 → 71.9 FPS でした。
- [Direct3D の実機テスト](../tests/android/tablet/README.md)で、直接表示での部分更新、スクロール、別のウィンドウへ切り替えた後の描画を比較しました。範囲選択で画面が白くなった原因は、Windows の不透明な合成画像で使っていないバイトが、Android 側で透明度として扱われたことです。転送時の透明度を修正したところ、端末上で GPU 合成後の色の不一致が 108 点中 45 点から 0 点になりました。
- BC1 を ASTC に変換する既定設定では一部の透明な画像に色の差が残ります。画質優先の設定とメモリ負荷は[タブレットの設定](tablet.md#0315-の描画と画質設定)を参照してください。
- 試した GPU では Direct3D 12 のハードウェアデバイスを作成できませんでした（`0x887A0004`）。一度に複数のビューポートを必要とする描画にも制限があります。Snapdragon 搭載機と外部モニターは今回の実測に含みません。

### 0.3.13 検証版で確認した Windows アプリ

7-Zip と SQLite は合わせて **18 項目すべてに合格**しました。

| アプリ | 実行形式 | 確認した操作 |
| --- | --- | --- |
| 7-Zip 26.07 | ARM64・x64・x86 | 圧縮、書庫のテスト、展開、元ファイルと展開後の全バイトの一致 |
| SQLite 3.55.0 | ARM64・x64 | 1 万件のデータ処理、ロールバック、整合性チェック |
| PuTTY 0.85 | ARM64・x64・x86 | 設定画面とバージョン情報の表示 |
| SumatraPDF 3.6.1 | ARM64・x64・x86 | 日本語 PDF の表示、ページ切り替え、拡大縮小、全画面表示 |

### デスクトップ描画の CPU 時間とメモリ使用量

[Windows の GDI 描画テスト](../tests/android/frame_probe.cpp)で、240 × 160 の領域を左右に 8 ピクセルずつ動かす場合、同じ領域を固定する場合、全面を更新する場合を調べました。各版、各条件で 3 回測った中央値です。[計測時間](../scripts/measure_tablet.py)は 15 秒間の描画と開始操作を含む約 16.2 秒です。CPU 時間は同じアプリ UID のプロセスの合計です。PSS は計測終了直後のメモリ使用量で、共有メモリは利用プロセス間で按分しています。

| 指標 | 0.3.11 | 0.3.12 | 0.3.13 | 0.3.15 |
| --- | ---: | ---: | ---: | ---: |
| CPU 時間（移動） | 10.19 秒 | 8.75 秒 | 8.71 秒 | 8.53 秒 |
| CPU 時間（固定） | 8.72 秒 | 8.62 秒 | 8.82 秒 | 8.56 秒 |
| CPU 時間（全面） | 16.30 秒 | 16.47 秒 | 16.91 秒 | 16.47 秒 |
| PSS 合計（移動） | 522.3 MiB | 488.7 MiB | 488.7 MiB | 554.9 MiB |
| 対象プロセス数（移動） | 13 | 13 | 13 | 15 |
| Android 描画時間の 95 パーセンタイル（移動） | 13 ms | 9 ms | 9 ms | 9 ms |

0.3.11 と比べて、0.3.15 では移動時の CPU 時間が 16.3% 減りました。固定時は約 1.8% 減り、全面更新時は約 1.0% 増えました。0.3.15 は他のアプリの動作確認後に Windows を再起動して測定しました。プロセス数が旧版より 2 つ多く、移動時の PSS は 0.3.11 より 32.6 MiB、0.3.13 より 66.2 MiB 多い結果でした。今回の比較ではメモリ使用量の減少を確認できませんでした。

0.3.12 で範囲選択時に画面が白くなったため、[ハードウェア描画テスト](../tests/android/FrameHwTest.java) で 75%・100%・150% の表示を比較しました。RGB のいずれかの値が期待値から 3 を超えてずれた点を色の不一致としました。

## PadDesk 0.3.11 の検証記録

[追加方法別の削除手順と旧版の注意点](use.md#windows-アプリを削除する)

クラウドの隔離用フォルダーで、PadDesk の x64 カーネルと Windows 11 のシステムファイルを使いました。ホストで使えない Linux のシステムコールに対応するため、子プロセス起動時の処理だけを検証用に調整しました。この調整は Android 版に含まれません。このクラウド検証の時点では Android 実機での起動やタップ操作は未確認でした。

| 検証内容 | 結果 |
| --- | --- |
| 通常の MSI | 7-Zip 26.07 と PuTTY 0.85 の x64 版をインストールし、元の MSI をドライブ外に移動してから「プログラムと機能」で削除しました。アプリ本体、一覧の登録、ショートカット、インストーラーのキャッシュが消えました。 |
| 通常の EXE | 7-Zip 26.07 と SumatraPDF 3.6.1 の x64 版で「プログラムと機能」から各社のアンインストーラーを開き、削除完了後に本体、一覧の登録、ショートカットが消えました。 |
| メニューでの追加 | Chrome、VLC、Notepad++、Everything、OpenSSH の ARM64 配布物を x64 版の展開ツールで展開し、登録と削除を確認しました。7-Zip は x64 版の公式インストーラーと削除画面を使用しました。ARM64 アプリの起動はこの環境では確認できません。 |
| 取り違えの防止 | Chrome だけを選んだ場合、7-Zip の本体とスタート項目は追加されません。別途入れた 7-Zip の削除を取り消してもアプリが残り、削除を確定しても Chrome は残りました。 |
| ファイルの保護 | VLC のフォルダー直下とサブフォルダーに追加した文書は、再インストール、削除、再追加のあとも SHA-256 が一致しました。アプリを使用中の場合や登録内容が一致しない場合には削除が止まりました。 |

インストーラーごとに必要な Windows のサービスや処理が異なります。表の結果は、試したアプリとバージョンに限ります。

## PadDesk 0.3.10 の確認範囲

[0.3.10 での変更](tablet.md#0310-のアイコン)はアイコンと配布案内です。Windows アプリの実行処理は 0.3.9 と共通です。この版の公開時点では実機動作は未確認でした。

## PadDesk 0.3.9 の確認範囲

Android 実機でのアプリ起動と操作は未確認です。クラウドでは描画・入力などの個別テストを実行し、Windows 用のテストプログラムを ARM64・x64・x86 向けにビルドしました。[確認項目](tablet.md#039-の検証記録)

以下では PadDesk の過去の実機検証と、元のプロジェクトで報告された結果を分けて掲載しています。

## PadDesk 0.3.7 の確認範囲

Windows 標準ツール 7 本、メモ帳の日本語入力・保存・再表示、ARM64・x64・x86 の常駐アイコンの操作を確認しました。SumatraPDF 3.6.1 の x64 版では日本語 PDF のページ移動、全画面と通常表示の往復、縦長と横長の切り替えを、ARM64 版では同じ文書の再表示と 200% 拡大を確認しました。[実機の性能比較と確認手順](tablet.md#037-の実機検証)

## PadDesk 0.3.6 の確認範囲

タブレット実機で Windows 標準ツール 7 本、メモ帳での日本語の保存と再表示、Edge の全画面切り替え、SumatraPDF 3.6.1 の ARM64・x64 版での日本語 PDF の表示とスクロール、PuTTY 0.85 の ARM64・x64・x86 版の設定画面とバージョン情報を確認しました。PuTTY の通信は試していません。[検証した端末・操作と制限](tablet.md#036-の実機検証)

## PocketNT 開発元の検証結果

以下は PocketNT の開発元が主に Pixel 10 Pro で確認した結果です。[Mac](macos.md) と [Linux](linux.md) のベータ版や PadDesk での動作は個別に確認してください。

表にあるほぼすべてのプログラムに、Pixel 10 Pro で実行する[基本動作テスト](../scripts/test_apps.sh)があります。GUI プログラムではウィンドウが開き、そのまま異常終了しないことを確認します。コンソールプログラムでは実際に機能を使い、正しい結果が出力されることを確認します。これは最初の動作確認で、すべての機能が使えることを保証するものではありません。動いた場合も動かなかった場合も、[開発元に結果をお知らせください](https://github.com/everettjf/PocketNT/issues/new/choose)。

前回の検証環境は PocketNT 0.2.6 と Windows 11 26H2 です。それより新しいバージョンを必要とするプログラムは、対応するバージョンで確認しています。元のプロジェクトのウェブサイトでは、同じ表から作成した[一覧を検索](https://pocketnt.com/software)できます。

## ワンタップでインストールする

メニューの「プログラムを入手」から、「基本のプログラム」として Google Chrome、VLC、Notepad++、7-Zip をインストールできます。「ふだん使うツール」には名前でファイルを検索できる Everything と、0.5.7 で加わった OpenSSH があります。OpenSSH を導入するとコマンド プロンプトで `ssh`、`scp`、`sftp` を使えます。

各プログラムは開発元の公式サイトからダウンロードされ、Windows 内で [`get.cmd`](../app/res/raw/get.cmd) によって展開されます。インストーラーが 32 ビットでも問題ありません。インストールしたプログラムはデスクトップとスタートに追加されます。

通常は最新版を入手できます。Google は常に同じ URL で最新版を提供しています。ほかのプログラムについては、Windows 用パッケージマネージャー [Scoop](https://scoop.sh) の一覧から ARM64 版の公式ファイルの URL と SHA-256 を取得します。情報を取得できない場合は、アプリに登録済みのバージョンを使います。この方法でインストールしたプログラムは自動更新されないので、更新するには再インストールしてください。

## ARM64 版の GUI プログラム

| プログラム | バージョン | 入手するファイルと注意点 |
| --- | --- | --- |
| [7-Zip](https://www.7-zip.org/) | 26.06 | ARM64 版インストーラー |
| [Notepad++](https://notepad-plus-plus.org/) | 8.9.9.1 | ARM64 版 ZIP |
| [PuTTY](https://www.chiark.greenend.org.uk/~sgtatham/putty/) | 0.85 | ARM64 版 `putty.exe` または MSI |
| [WinMerge](https://winmerge.org/) | 2.16.60.2 | ARM64 版 ZIP。インストーラー自体は x86 版です。 |
| [SumatraPDF](https://www.sumatrapdfreader.org/) | 3.6.1 | ARM64 版インストーラーまたは ZIP |
| [VLC](https://www.videolan.org/) | 3.0.24 | ARM64 版 7z を 7-Zip で展開します。インストーラー自体は x86 版です。 |
| [Visual Studio Code](https://code.visualstudio.com/) | 1.151.1 | ARM64 版インストーラーまたは ZIP。内蔵ターミナル、Git、拡張機能 1 件の動作も確認しました。 |
| [Visual Studio 2026](https://visualstudio.microsoft.com/) Community | 18.13 | PocketNT 0.2.10 以降で公式インストーラーを使い、「C++ によるデスクトップ開発」を選びます。約 11 GB が必要です。新規の MFC プログラムをビルドし、デバッグなしで起動（Ctrl+F5）できました。**デバッガーはまだ動作しません**。サインインはしていません。 |
| [Microsoft 365 Apps for enterprise](https://learn.microsoft.com/en-us/microsoft-365-apps/deploy/about-microsoft-365-apps) | 16.0.20729 | Word、Excel、PowerPoint で文書を開けます。**閲覧のみ**です。[インストール手順](#microsoft-office-の導入) |
| [Discord](https://discord.com/) | 1.0.67 | PocketNT 0.2.10 以降で ARM64 版インストーラーを使います。サインインしていないため、音声とビデオは**未確認**です。 |
| [Zed](https://zed.dev/) | 1.33.0 | ARM64 版インストーラー。GPU で描画します。 |
| [Anki](https://apps.ankiweb.net/) | 26.11 | ARM64 版 MSI |
| [Prism Launcher](https://prismlauncher.org/) | 12.0.0 | ARM64 版インストーラー。ウィンドウが開くことを確認しました。Minecraft にはアカウントが必要なため**未確認**です。 |
| [Paint.NET](https://www.getpaint.net/) | 5.2.1 | ARM64 用のポータブル版 ZIP には .NET が同梱されています。 |
| [HandBrake](https://handbrake.fr/) | 1.12.0 | ARM64 版 ZIP。[.NET 10](#net-の導入) が必要です。 |
| [Firefox](https://www.mozilla.org/firefox/) | 162.0.2 | ARM64 版インストーラー。PocketNT 0.2.5 より前は「プログラムを取り出す」を使います。Windows 標準の H.264 デコーダーは Firefox 内で動作しません。[インストール手順](#インストーラー) |
| [LibreOffice](https://www.libreoffice.org/) | 26.8.4 | ARM64 版 MSI。インストールに約 15 分かかります。文書、表計算シート、スライド、図面を作成し、OpenDocument、Microsoft Office、PDF 形式で保存して再び読み込むテストを行いました。 |
| [Bandizip](https://www.bandisoft.com/bandizip/) | 2026 年 12 月版 | ARM64 版のインストーラー自体は x86 版です。7-Zip で展開し、`Bandizip.a64.exe` を `Bandizip.exe` に変更します。 |
| [Everything](https://www.voidtools.com/) | 1.4.1.1032 | ARM64 版 ZIP |
| [KeePassXC](https://keepassxc.org/) | 2.8.0 | ARM64 版 ZIP |
| [DB Browser for SQLite](https://sqlitebrowser.org/) | 3.13.1 | ARM64 版 ZIP |
| [gVim](https://www.vim.org/) | 9.2.1584 | ARM64 版 ZIP。初回起動時に登録するかどうかを尋ねられます。 |
| [mpv](https://mpv.io/) | 0.42.0 | ARM64 版ビルド |
| [OpenTTD](https://www.openttd.org/) | 16.0 | ARM64 版 ZIP |
| [SuperTuxKart](https://supertuxkart.net/) | 1.5 | PocketNT 0.3.0 以降で ARM64 版 ZIP を使います。ウィンドウ表示で毎秒 100 フレームを超える速度でレースをプレイできました。 |
| [Luanti](https://www.luanti.org/) | 5.18.1 | PocketNT 0.3.0 以降で ZIP 版を使います。 |
| [Teeworlds](https://www.teeworlds.com/) | 0.7.5 | PocketNT 0.3.0 以降で ZIP 版を使います。 |
| [mGBA](https://mgba.io/) | 0.11.0 | PocketNT 0.3.0 以降で 64 ビット版アーカイブを使います。開発元が作成した小さなプログラムで確認しました。ゲームでは試していません。 |
| [DOSBox-X](https://dosbox-x.com/) | 2026.12.01 | ARM64 版 ZIP。最初にフォルダーの指定を求められます。 |
| [Godot](https://godotengine.org/) | 4.8 | ARM64 版 ZIP。プロジェクトマネージャーの動作を確認しました。 |
| [Zen](https://zen-browser.app/) | 1.28b | Firefox と同じく ARM64 版インストーラーを使います。[インストール手順](#インストーラー) |
| [PicView](https://picview.org/) | 5.3.1 | **制限あり** ARM64 版 ZIP。ウィンドウは開きますが、画像部分が灰色のままです。 |
| [Google Chrome](https://www.google.com/chrome/) | ARM64 | 「プログラムを入手」で取得したファイルの SHA-256 が確認済みの値と異なる場合、インストールを中止します。配布元が更新された場合は PadDesk の対応をお待ちください。 |
| [Helium](https://helium.computer/) | 0.23.4.1 | ARM64 版インストーラー。PocketNT 0.2.5 より前は「プログラムを取り出す」を使います。[インストール手順](#インストーラー) |
| [Microsoft Edge](https://www.microsoft.com/edge) | 158 | **制限あり** Windows に含まれます。内蔵の PDF ビューアーでは何も表示されないため、SumatraPDF を使ってください。 |

### Microsoft Office の導入

PocketNT では Windows のライセンスサービスが動作しません。Office はインストールできますが、文書を開けるのは Microsoft の[ビューアーモード](https://learn.microsoft.com/en-us/microsoft-365-apps/licensing-activation/overview-viewer-mode)に限られ、閲覧と印刷ができます。このモードを利用できるのは Microsoft 365 Apps for enterprise だけです。Office Home、Family、2024 にはありません。以下のファイルを使うと対応版をインストールできます。約 10 GB の空き容量が必要です。

1. Microsoft の [Office 展開ツール](https://www.microsoft.com/en-us/download/details.aspx?id=49117)を入手し、`C:\Office` などのフォルダーに展開します。
2. 同じフォルダーに以下の内容を `office.xml` として保存します。

   ```xml
   <Configuration>
     <Add OfficeClientEdition="64" Channel="Current">
       <Product ID="O365ProPlusRetail">
         <Language ID="en-us" />
         <ExcludeApp ID="Access" />
         <ExcludeApp ID="Groove" />
         <ExcludeApp ID="Lync" />
         <ExcludeApp ID="OneDrive" />
         <ExcludeApp ID="OneNote" />
         <ExcludeApp ID="Outlook" />
         <ExcludeApp ID="OutlookForWindows" />
         <ExcludeApp ID="Publisher" />
         <ExcludeApp ID="Teams" />
       </Product>
     </Add>
   </Configuration>
   ```

3. コマンド プロンプトで `cd C:\Office`、`setup.exe /configure office.xml` の順に実行します。Android がバックグラウンドのアプリのネットワーク接続を切ることがあるので、PocketNT を画面に表示したままにしてください。約 20 分後に **エラー 30015-11** が表示されます。これはライセンスに関するエラーで、プログラムはインストールされています。エラー画面を閉じてください。
4. ビューアーモードを有効にするため、次の 2 行を実行します。このモードで使う場合は両方の設定が必要です。設定が足りないと Word がエラーで終了します。

   ```bat
   reg add HKLM\SOFTWARE\Microsoft\Office\ClickToRun\Configuration /v SharedComputerLicensing /t REG_SZ /d 1 /f
   reg add HKLM\SOFTWARE\Policies\Microsoft\Office\16.0\Common\Licensing /v ViewerMode /t REG_DWORD /d 1 /f
   ```

アカウントをお持ちの場合は 2 行目を省略します。Word がサインインを求めますが、その先の動作は**未確認**です。

## ARM64 版のコンソールプログラム

| プログラム | 入手方法 | 確認した内容 |
| --- | --- | --- |
| [Claude Code](https://code.claude.com/docs) | 公式の PowerShell 用インストーラーまたは npm | 表示とキー入力をサインイン画面まで確認しました。その先はアカウントが必要なため**未確認**です。 |
| [Codex](https://developers.openai.com/codex) | 公式の PowerShell 用インストーラーまたは npm | 表示とキー入力をサインイン画面まで確認しました。その先は**未確認**です。PocketNT では Codex のサンドボックスが設定するアクセス制限は適用されません。 |
| [Grok Build](https://docs.x.ai/build/overview) | 公式の PowerShell 用インストーラー | 表示とキー入力をサインイン画面まで確認しました。その先は**未確認**です。 |
| [OpenCode](https://opencode.ai/) 2.6.7 | ARM64 版 ZIP | 画面表示とテキスト入力 |
| [Git](https://git-scm.com/) 2.56.1.2 | ARM64 版 MinGit の ZIP | リポジトリの作成とコミット、HTTPS 経由のクローン |
| [Node.js](https://nodejs.org/) 26.15.1 | ARM64 版 ZIP | 自分自身にリクエストを送るウェブサーバー、子プロセス、同梱の npm での `npm install` |
| [Python](https://www.python.org/) 3.15.3 | 組み込み用 ARM64 版 ZIP | SQLite と子プロセス |
| [PowerShell](https://github.com/PowerShell/PowerShell) 7.7.1 | ARM64 版 ZIP | 並列ループと JSON 処理を確認しました。ランタイムとして .NET が同梱されています。 |
| [Neovim](https://neovim.io/) 0.13.0 | ARM64 版 MSI | コマンドと Lua の両方でファイルを編集できました。[`vcruntime140.dll`](#visual-c-ライブラリ) が必要です。 |
| [OpenJDK](https://openjdk.org/) 25 | ARM64 版 ZIP | プログラムの起動、プロセッサのキャッシュの認識、ウィンドウの開閉 |
| [Edit](https://github.com/microsoft/edit) 2.1.0 | ARM64 版 ZIP | バージョン表示 |
| [ImageMagick](https://imagemagick.org/) 7.1.2-39 | ポータブル版の ARM64 用 7z を 7-Zip で展開 | 画像の作成と読み込み。[`vcomp140.dll`](#visual-c-ライブラリ) が必要です。 |
| [7-Zip](https://www.7-zip.org/) 26.06 | ARM64 版インストーラー | 圧縮と展開 |

## x64 版

PocketNT 0.2.0 以降では、Windows 11 の Arm 版に含まれる変換機能 Prism により、Intel・AMD プロセッサ向けのプログラムを実行できます。ARM64 版があればそちらを選んでください。起動が速く、メモリ使用量も少なくなります。

| プログラム | 入手方法 | 確認した内容 |
| --- | --- | --- |
| [LibreOffice](https://www.libreoffice.org/) 26.8.4 | x64 版 MSI。インストールに約 17 分かかります。 | ARM64 版と同じく、文書、表計算シート、スライド、図面のテストを実施 |
| [Blender](https://www.blender.org/) 3.6.23 LTS | x64 版 ZIP | 0.5.7 で Pixel 10 Pro の GPU を使ったシーンの表示、回転、編集を確認。レンダリングは未確認です。[報告](https://github.com/everettjf/PocketNT/issues/713) |
| [Audacity](https://www.audacityteam.org/) 4.0.2 | x64 版 ZIP | 音声ファイルの読み込みと再生 |
| [Obsidian](https://obsidian.md/) 1.16.2 | インストーラーを 7-Zip で開き、中の `app-64.7z` を展開 | 保管庫、ノート、グラフの表示 |
| [qBittorrent](https://www.qbittorrent.org/) 5.3.2 | x64 版インストーラーを 7-Zip で展開 | ウィンドウの表示 |
| [XnView MP](https://www.xnview.com/en/xnviewmp/) 1.12.4 | x64 版 ZIP | ウィンドウの表示 |
| [MPC-HC](https://github.com/clsid2/mpc-hc) 2.8.7 | x64 版 ZIP | ウィンドウの表示 |
| [FFmpeg](https://ffmpeg.org/) 9.1 | x64 版 ZIP | H.264 のエンコードとデコード |
| [Notepad++](https://notepad-plus-plus.org/) 8.9.9.1 | x64 版 ZIP | ウィンドウの表示 |
| [7-Zip](https://www.7-zip.org/) 26.06 | x64 版 MSI | ウィンドウの表示。ベンチマーク結果は ARM64 版の 80% に達しました。 |
| [PuTTY](https://www.chiark.greenend.org.uk/~sgtatham/putty/) 0.85 | x64 版 `putty.exe` | ウィンドウの表示 |
| [Node.js](https://nodejs.org/) 26.15.1 | x64 版 ZIP | スクリプトの実行 |
| [Python](https://www.python.org/) 3.15.3 | x64 版 ZIP | スクリプトの実行 |
| [PowerShell](https://github.com/PowerShell/PowerShell) 7.7.1 | x64 版 ZIP | スクリプトの実行 |
| [Git](https://git-scm.com/) 2.56.1.2 | x64 版 MinGit の ZIP | コミット |
| [Chocolate Doom](https://www.chocolate-doom.org/) 3.1.1 | win64 版 ZIP と [Freedoom](https://freedoom.github.io/) などのゲーム | 音声付きでプレイ |
| [RetroArch](https://www.retroarch.com/) 1.22.2 | x64 版 7z | メニューの表示 |
| [ScummVM](https://www.scummvm.org/) 2026.4.0 | x64 版 ZIP | ウィンドウの表示 |
| [Snes9x](https://www.snes9x.com/) 1.63 | x64 版 ZIP | **制限あり** ウィンドウは開きますが、XAudio2 が必要なため音が出ません。 |
| [Daggerfall Unity](https://www.dfworkshop.net/) | x64 版 ZIP | GPU で描画されたメニューまで表示 |
| [MoreLogin](https://www.morelogin.com/) 2.77.0 | 公式インストーラーを 7-Zip で展開 | ウィンドウの表示。ログインしていないため、その先は**未確認**です。 |
| [Steam](https://store.steampowered.com/about/) | 公式インストーラー | インストール、自動更新、サインイン画面の表示。サインインしていないため、ゲームは**未確認**です。 |
| [Discord](https://discord.com/) 1.0.9275 | 公式インストーラー | PocketNT 0.2.10 以降でインストールとサインイン画面の表示を確認しました。サインインはしていません。ARM64 版を推奨します。 |
| [LINE](https://line.me/) 26.7 | 公式インストーラー | PocketNT 0.2.7 以降でインストールと QR コード付きログイン画面の表示を確認しました。ログインしていないため、その先は**未確認**です。 |
| [Visual C++ ライブラリ](https://learn.microsoft.com/cpp/windows/latest-supported-vc-redist) | Microsoft の `vc_redist.x64.exe` | インストール |
| [Laragon](https://laragon.org/) 8.11.0 | ポータブル版 ZIP | PocketNT 0.2.11 以降でウィンドウとメニューを表示できました。PHP を組み込んだ Apache が起動し、Edge でページを確認できました。MySQL は**未確認**です。 |
| [MetaTrader 5](https://www.metatrader5.com/) | 公式インストーラー | インストールと、チャートや一覧の表示。PocketNT 0.2.11 以降ではスクロールバーも表示されます。開発元は未ログインです。[デモ口座での注文に関するユーザー報告](https://github.com/everettjf/PocketNT/issues/1033)があります。 |
| [PotPlayer](https://potplayer.daum.net/) | 64 ビット版インストーラー | PocketNT 0.2.11 以降で動画を正しい色で再生 |
| [ShareX](https://getsharex.com/) 22.5.0 | ポータブル版の x64 用 ZIP | PocketNT 0.2.11 以降で画面の一部をキャプチャ |
| [WinRust](https://github.com/HuhDept/WinRust) 0.9.0 | 公式インストーラー | 独自のデスクトップでタスクバー、スタート、ファイルマネージャーが動作します。ファイル検索機能はタスク スケジューラを必要とするため、**インストールされません**。 |

## x86 版

PocketNT 0.2.5 以降では、32 ビットのプログラムとそのインストーラーも Prism を使って実行できます。それより古いバージョンでインストールした Windows には、PocketNT の更新時に 32 ビット用の Windows コンポーネントが追加されます。

| プログラム | 入手方法 | 確認した内容 |
| --- | --- | --- |
| [Firefox](https://www.firefox.com/) 162.0.2 | 32 ビット版インストーラー | インストールとウェブページの表示 |
| [7-Zip](https://www.7-zip.org/) 26.06 | x86 版インストーラー | インストールとウィンドウの表示 |
| [Notepad++](https://notepad-plus-plus.org/) 8.9.9.1 | x86 版インストーラー | インストールとウィンドウの表示 |
| [WinMerge](https://winmerge.org/) 2.16.60.2 | x86 版インストーラー | インストールとウィンドウの表示 |
| [VLC](https://www.videolan.org/) 3.0.24 | win32 版インストーラー | インストールとウィンドウの表示 |
| [SumatraPDF](https://www.sumatrapdfreader.org/) 3.6.1 | 32 ビット版インストーラー | インストールとウィンドウの表示 |
| [PuTTY](https://www.chiark.greenend.org.uk/~sgtatham/putty/) 0.85 | 32 ビット版 `putty.exe` | ウィンドウの表示 |
| [MPC-HC](https://github.com/clsid2/mpc-hc) 2.8.7 | x86 版 ZIP | ウィンドウの表示 |
| [Python](https://www.python.org/) 3.15.3 | win32 版 ZIP | スクリプトの実行 |
| [Visual C++ ライブラリ](https://learn.microsoft.com/cpp/windows/latest-supported-vc-redist) | Microsoft の `vc_redist.x86.exe` | インストール |
| [Visual C++ 2005・2008 ライブラリ](https://learn.microsoft.com/cpp/windows/latest-supported-vc-redist) | Microsoft の `vcredist_x86.exe` に含まれる MSI | インストールと、プログラムからの DLL の認識。2005 版には数分かかります。 |
| [ZeroTier One](https://www.zerotier.com/download/) | 公式 MSI | **制限あり** インストールはできますが、ネットワーク機能はドライバーが必要なため使えません。 |

## ユーザーからの動作報告

以下は PocketNT のユーザーから GitHub や Discord に寄せられた報告です。PocketNT の開発元ではまだ検証していません。

| プログラム | 対象 | 報告内容 |
| --- | --- | --- |
| [PPSSPP](https://www.ppsspp.org/) | ARM64 | Adreno 610 上で Direct3D 11 を使い、ゲーム機の実機の数倍の速度でプレイできました ([#91](https://github.com/everettjf/PocketNT/issues/91))。Vulkan は**動作しません**。OpenGL は PocketNT 0.3.0 以降で再確認していません。 |
| [CPU-Z](https://www.cpuid.com/softwares/cpu-z.html) | ARM64 | 起動してベンチマークを実行できますが、**起動に時間がかかります** ([#49](https://github.com/everettjf/PocketNT/issues/49))。 |
| [Telegram Desktop](https://desktop.telegram.org/) | ARM64, x64, x86 | 修正を行った開発者がインストールと起動、ログイン画面までの動作を確認しました ([#306](https://github.com/everettjf/PocketNT/pull/306))。 |
| [AB Download Manager](https://abdownloadmanager.com/) | 記載なし | ファイルのダウンロード |

今後もプログラムやゲームを追加する予定です。試したものがあれば[開発元にお知らせください](https://github.com/everettjf/PocketNT/issues/new/choose)。

## インストール時の注意点

### インストーラー

64 ビットプログラムでも、インストーラー自体は 32 ビット版（x86）のことがよくあります。PocketNT 0.2.5 以降では、これらのインストーラーもパソコンと同じように動作します。途中で止まってしまう場合は、次の形式で配布されていないか探してください。

- **MSI**。LibreOffice、Neovim、PuTTY などが提供しています。通常どおりファイルを開いてください。
- **ZIP または 7z**。「ポータブル版」と呼ばれることが多い形式です。エクスプローラーまたは 7-Zip で `C:\Program Files` に展開します。

7-Zip では多くのインストーラーも開けます。展開しただけのプログラムはスタートに登録されません。`.exe` ファイルのメニューから「その他のオプションを確認」→「送る」→「デスクトップ（ショートカットを作成）」を選んでください。

Windows の 32 ビット用コンポーネントがまだ入っていない場合、PocketNT には「プログラムを取り出す」という選択肢が表示されます。これを選ぶと、インストーラー内の 64 ビットプログラムを展開してスタートに登録します。Firefox、Helium、Notepad++ で動作を確認しています。Telegram など、Inno Setup で作られたインストーラーからは取り出せないため、その旨が表示されます。

### .NET の導入

.NET を同梱していないプログラムでは、起動時に .NET を求められます。Microsoft のインストーラー自体は x86 版なので、ARM64 用のファイルを直接展開する場合は ZIP 版を使います。[Microsoft のダウンロードページ](https://dotnet.microsoft.com/download/dotnet)から、**.NET Desktop Runtime と .NET Runtime の両方**について「Binaries」の「Arm64」を入手し、どちらも `C:\Program Files\dotnet` に展開してください。なお、.NET Framework 4.8 は Windows に含まれています。

Harmony 2.4.2 を同梱するプログラムは、ARM 版 Windows で起動時に「The runtime’s Abi field is not set」と表示されることがあります。上流に [Harmony 2.4.3 を使った検証報告](https://github.com/everettjf/PocketNT/issues/1041)があります。

### Visual C++ ライブラリ

Microsoft の Visual C++ ライブラリも、ARM64 版のインストーラー自体は x86 版です。必要なファイルは多くのプログラムに同梱されています。**LibreOffice の MSI を使うと、すべてのプログラムから利用できるようにライブラリがインストールされます。** それでも `vcruntime140.dll` が見つからない場合は、Python の ZIP から、エラーを表示したプログラムのフォルダーにコピーしてください。

ImageMagick には新しい `vcomp140.dll` も必要です。バージョン 14.44 では動作しますが、WinMerge に付属する 14.16 では応答しなくなるか、クラッシュします。Arm 版 Windows のパソコンにこれらのライブラリをインストールしている場合は、`C:\Windows\System32` にあります。

## 動作しないプログラム

| プログラム | 理由 |
| --- | --- |
| [Smooth](https://github.com/fursonek/smooth) 0.6.0 | 起動しますが、正しく描画されません。Windows.UI.Composition のうち[今後対応する予定の機能](roadmap.md)を使っています。 |
| OpenGL のテッセレーションが必要なプログラム | PadDesk 0.3.9 は OpenGL 4.3 の計算シェーダーなどに対応しますが、テッセレーションは未対応です。 |
| [PuwBar](https://github.com/erikpuw/puwbar) 1.0.35 | インストールできますが、変更対象となる Windows 標準のタスクバーがありません。PocketNT は[独自のタスクバー](use.md#スタートとタスクバー)を使います。 |
| 設定、Microsoft Store などのパッケージアプリ | Windows のパッケージ管理基盤と XAML が必要です。[上流の開発計画](upstream-roadmap.md#今後の予定)に含まれますが、PadDesk での対応時期は未定です。 |
| リモート デスクトップ接続 | パスワード入力画面に XAML を使っています。 |
| 仮想マシンや一部の VPN など、ドライバーを必要とするプログラム | ドライバーの実行には Windows カーネルが必要ですが、PocketNT には含まれていません。署名済みドライバーを Windows のドライバーストアに追加できても、ドライバーの起動時に処理が止まります。 |
