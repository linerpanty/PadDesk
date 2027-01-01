# Apple シリコン搭載の Mac で使う

**PocketNT 0.5.0 以降で利用できるベータ版です。** アプリ版とコマンドライン版で同じ Windows 環境を使えます。

- [アプリ版](#アプリ版)では、ウィンドウ内に Windows のデスクトップが表示されます。
- [コマンドライン版](#コマンドライン版)では、Mac のターミナルから `cmd.exe`、PowerShell などのコンソールプログラムを実行できます。出力と終了コードは呼び出し元に渡されるので、スクリプトからも利用できます。

両方で音声が使えます。アプリ版では Mac の GPU を利用できます。[上流のダウンロード](https://github.com/everettjf/PocketNT/releases/tag/v0.5.7)で `PocketNT-0.5.7-macos-arm64.zip` を選びます。

PocketNT の動作には Linux が必要です。Mac 版には小さな仮想マシンで動く 8 MB の Linux が含まれています。最初のコマンドを実行すると、約 0.2 秒で仮想マシンが起動します。1 分間使わないと自動で終了します。追加のインストールや設定は不要で、パスワードも求められません。

## 必要なもの

- **Apple シリコン搭載の Mac** と macOS 14 以降。元のプロジェクトで動作を確認したのは M6 搭載の Mac と macOS 27 の組み合わせのみです。
- Windows のインストール時に**約 16 GB の空き容量**。このうち約 6.4 GB はダウンロード用です。ダウンロードしたファイルはインストール後に削除されます。
- **Windows 11 のライセンス**。

アーカイブに Windows は含まれていません。インストール時に Microsoft から Windows がダウンロードされます。予定している用途が Microsoft のライセンス条項で許可されているか確認してください。特に、**自分が所有していないコンピューターでの CI 利用が許可されるかは明確ではありません**。

## アプリ版

![Mac でエクスプローラーとタスク マネージャーを開いた画面](../site/static/images/mac.jpg)

アーカイブを展開し、`PocketNT.app` を「アプリケーション」に移動して開きます。初回は Windows の言語を選び、Microsoft のライセンス条項に同意します。その後、Windows がインストールされます。中断したダウンロードは再開できます。保存先は `~/Library/Application Support/PocketNT/windows.img` です。

- Command と Control は Windows の Ctrl に、Option は Alt に、右 Command は Windows キーに対応します。⌘Q、⌘H、⌘M、⌃⌘F は Mac の操作です。Mac の入力メソッドやテキストのコピーと貼り付けも使えます。
- 初めて録音するときは macOS がマイクの使用許可を求めます。Direct3D 10・11 と OpenGL 3.3 は Metal を介して GPU で描画されます。
- Finder から `.exe`、`.msi`、`.bat`、`.cmd` を開けます。⌘Q で Windows を終了します。未保存の作業があれば確認が出ます。
- `~/Library/Logs/PocketNT/` の `kernel.log` に現在のログ、`kernel.last.log` に前回のログ、`setup.log` にインストール失敗時のログが残ります。

## コマンドライン版

アプリに同梱されています。アプリでインストールした Windows は、アプリの実行中でもコマンドから使えます。コマンドは次のフォルダーで実行します。

```bash
cd /Applications/PocketNT.app/Contents/Resources/pocketnt
```

ウィンドウを開かずにインストールする場合は、このフォルダーの `./setup.sh` を実行します。配布版は Apple の公証を受けています。自分でビルドしたアプリを別の Mac にダウンロードすると、公証がないため実行を拒否される場合があります。

| オプション | 用途 |
| --- | --- |
| `--accept-license` | スクリプト用に確認を省略します。Windows のライセンスを持ち、Microsoft のライセンス条項に同意したことを示します |
| `--language de` | Windows の言語を変更します。選べる言語は `./setup.sh --help` で確認できます |
| `--image FILE` | すでに手元にある [Windows イメージ](windows-image.md)を使います |
| `--keep-image` | ダウンロードしたファイルを削除せずに残します |
| `--disk FILE` | Windows の保存先を変更します。以降は `pocketnt --disk FILE` または環境変数 `POCKETNT_DISK` で場所を指定します |

`windows.img` の表示上の容量は 256 GB ですが、実際には中身に応じた容量だけを使い、初期状態では約 6 GB です。すべて削除するには、`./pocketnt --stop` を実行してからフォルダーを削除します。

### プログラムの実行

```bash
./pocketnt cmd.exe /c ver
./pocketnt powershell.exe -NoProfile -Command "Get-Date"
./pocketnt cmd.exe
./pocketnt ~/build/test.exe --verbose
```

プログラムは、Windows の `PATH` から検索できる名前、Windows のパス（`C:\Tools\a.exe` など）、Mac 上のファイルのいずれかで指定します。`pocketnt` のオプションはプログラム名の前に置きます。後ろの引数はすべてプログラムに渡されます。

- **ファイル**。`/Users`、`/Volumes`、`/private`（`/tmp` を含む）は、`Z:` ドライブ上の同じパスにあります。たとえば `~/build` は `Z:\Users\me\build` です。Windows がそこに書き込んだファイルの所有者は Mac のユーザーです。`windows.img` 内の `C:` ドライブは、特に小さなファイルを多数扱う場合に大幅に高速です。起動時の作業ディレクトリは `C:\Users\user` です。`--cwd 'Z:\Users\me\build'` で変更できます。「書類」などのフォルダーにターミナルがアクセスしてよいか、macOS から尋ねられることがあります。
- **終了コード**。macOS は 8 ビット、Windows は 32 ビットです。通常は下位 8 ビットが返されます。失敗を成功と区別するため、元の値が 0 以外で下位 8 ビットが 0 になる場合は 1 が返されます。
- **Ctrl+C** は Windows と同様に、ターミナルで実行中のすべてのプログラムに届きます。Ctrl+C を処理しないプログラムは、対応する Windows の終了コードの下位 8 ビットにあたる 58 で終了します。
- **ターミナル**。起動時のターミナルのサイズがプログラムに渡されます。その後にサイズを変えても反映されません。
- **環境変数**。Mac の環境変数は Windows に引き継がれません。必要な変数は `./pocketnt cmd.exe /c "set CI=1&& test.exe"` のようにコマンド内で設定します。
- **x64 版と 32 ビット版**のプログラムは、Windows 標準の変換機能 Prism で実行されます。
- **ネットワーク**。プログラムは Mac を経由してインターネットやローカルネットワークに接続できます。Mac 側からは、プログラムが起動したサーバーに接続できません。

タイムゾーン、`/etc/hosts`、信頼する認証局には Mac の設定が使われます。ただし、キーチェーンアクセスでユーザーが追加した証明書は含まれません。

### 仮想マシン

同じディスクを指定したコマンドは、同じ仮想マシンで実行されます。複数のターミナルやスクリプトから Windows を同時に使えます。

| コマンドまたは環境変数 | 動作 |
| --- | --- |
| `./pocketnt --stop` | 同じディスクを使うアプリのデスクトップを含め、仮想マシンを直ちに終了します |
| `POCKETNT_IDLE` | 次のプログラムの起動を待つ秒数です。既定は 60 秒、`0` は無期限です |
| `POCKETNT_CPUS` | 仮想マシンに割り当てるプロセッサ数です。既定では Mac の全プロセッサを使います |
| `POCKETNT_MEMORY` | 使用できるメモリの上限を GB 単位で指定します。既定は Mac のメモリの 4 分の 1 で、最小 2 GB、最大 8 GB です |

環境変数は仮想マシンの起動時に反映されます。プログラムが解放したメモリは、数秒後に Mac で再び使えるようになります。Linux が読み込んだファイルのキャッシュは残りますが、仮想マシンが終了するとすべて解放されます。

Mac の電源が突然切れたり、仮想マシンが強制終了したりすると、直前の数秒間に書き込んだファイルが失われる場合があります。`windows.img` のコピーは必ず `./pocketnt --stop` を実行した後に行ってください。`cp -c` を使うと、作成時に追加の容量を使わずにコピーできます。Time Machine では変更のたびにファイル全体が保存されるので、必要に応じて `tmutil addexclusion windows.img` でバックアップの対象から外せます。

仮想マシンが起動しないときは、`pocketnt` のログが表示されます。プログラム名の前に `--log 'k.log' -v` を指定すると、カーネルの動作も記録できます。[問題を報告](https://github.com/everettjf/PocketNT/issues/new/choose)するときは、両方のログを添付し、Mac の機種と macOS のバージョンを記載してください。

### アップデート

アプリ版では 1 日に 1 回、GitHub で更新の有無が確認されます。「PocketNT」→「Check Once a Day」で自動確認を無効にできます。新しいアプリに置き換えて起動すると、Windows 用ドライバーも更新されます。コマンドラインだけで使っている場合は `./setup.sh --update` を実行します。

## 現時点での制限

- Direct3D 12 とコマンドライン版から起動したプログラムは CPU で描画されます。Windows 用 Vulkan が必須のプログラムは使えません。
- Metal でテクスチャの境界色に指定できるのは黒、白、透明に限られます。
- Mac のスリープと復帰に伴う動作は十分に確認されていません。
- ドライバーと、ドライバーを必要とする機能は使えません。
- Intel プロセッサ搭載の Mac や、多くの CI サービスのように Mac 自体が仮想マシンである環境には対応していません。

すべての環境に共通する PocketNT の制限は[ロードマップ](roadmap.md)をご覧ください。

## アーカイブに含まれる外部ソフトウェア

- `lib/linux` は GPL バージョン 2（`licenses/linux.txt`）で配布される Linux 6.12.121 です。[kernel.org のソースコード](https://cdn.kernel.org/pub/linux/kernel/v6.x/linux-6.12.121.tar.xz)を変更せずに使います。設定は `licenses/linux.config` にあり、PocketNT リポジトリの `macos/build_linux.sh` でビルドします。
- `lib/libkrun.dylib` は Mac 標準のハイパーバイザーを使って仮想マシンを作成する [libkrun](https://github.com/containers/libkrun) 2.0.0 です。`lib/gvproxy` は仮想マシンのネットワークを提供する [gvproxy](https://github.com/containers/gvisor-tap-vsock) 0.9.1 です。どちらも Apache ライセンス バージョン 2 で配布されます。gvproxy は変更せず、libkrun には [`macos/libkrun.patch`](../macos/libkrun.patch) を適用しています。
- `lib/libMoltenVK.dylib` は [MoltenVK](https://github.com/KhronosGroup/MoltenVK) です。Vulkan の処理を Metal に変換します。Apache License 2.0（`licenses/moltenvk.txt`）で配布されています。
