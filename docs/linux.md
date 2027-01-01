# Linux で使う

**PocketNT 0.5.0 以降で利用できるベータ版です。** ARM64 と x64 の Linux に対応しています。デスクトップでの利用と、ターミナルからのプログラム実行には、同じ Windows 環境を使えます。root 権限や仮想マシンは不要です。

[上流のダウンロード](https://github.com/everettjf/PocketNT/releases/tag/v0.5.7) から Intel・AMD 搭載機には `PocketNT-0.5.7-linux-x64.tar.gz`、ARM64 搭載機には `PocketNT-0.5.7-linux-arm64.tar.gz` を選びます。[ソースコードからのビルド](development.md#パソコン向けのビルド)もできます。

## 必要なもの

- ARM64 か x64 の CPU と、メモリのページサイズが 4 KB の Linux。`getconf PAGESIZE` で `4096` と表示されることを確認します。
- x64 で 32 ビットプログラムを使う場合は Linux 5.9 以降と、`/proc/cpuinfo` に `fsgsbase` が表示される CPU が必要です。
- デスクトップには glibc 2.35 以降と X11 または Wayland が必要です。GPU を使うにはシステムの Vulkan ドライバーが必要です。
- Windows のインストール時に**約 14 GB の空き容量**。このうち約 6.4 GB はダウンロード用です。ダウンロードしたファイルはインストール後に削除されます。
- 多くのシステムに標準で入っている `curl`、`awk`、`tar`、`sha256sum`。
- **Windows 11 のライセンス**。

アーカイブに Windows は含まれていません。インストール時に Microsoft から Windows がダウンロードされます。予定している用途が Microsoft のライセンス条項で許可されているか確認してください。特に、**自分が所有していないコンピューターでの CI 利用が許可されるかは明確ではありません**。

Mac には[専用のアーカイブ](macos.md)があります。Apple シリコン搭載の Mac であれば、Linux コンテナーや仮想マシンの中でこの Linux 版も使えます。ただし、Windows のコードがプロセッサのサイクルカウンターを読み取ると、仮想マシンによっては実行中のプログラムごと仮想マシンが終了します。PocketNT は読み込むすべてのプログラムと DLL で該当する命令を置き換えます。実行中にプログラム自身が生成または展開するコードまでは置き換えられませんが、これまでに試したプログラムでこの問題は起きていません。

## インストール

アーカイブを展開して、そのフォルダーを開きます。x64 の場合は次のようにします。

```bash
tar -xzf PocketNT-0.5.7-linux-x64.tar.gz
cd PocketNT-linux-x64
```

### デスクトップ

![Ubuntu 上でエクスプローラーを開いた画面](../site/static/images/linux.jpg)

`./pocketnt-desktop` を起動します。初回は Windows の言語と Microsoft のライセンス条項を確認します。条項に同意すると Windows と Microsoft Edge がインストールされます。`./pocketnt-desktop setup.exe` のように、起動時にファイルも指定できます。

- ウィンドウに合わせて表示サイズが変わります。Ctrl+Alt+Enter で全画面に切り替えます。
- テキストは双方向にコピーでき、入力メソッドも使えます。音声の再生と録音には PipeWire、PulseAudio または ALSA を使います。
- GPU が使えない場合は CPU で描画されます。`POCKETNT_GPU=0` で CPU 描画を指定できます。
- ウィンドウを閉じると Windows が終了します。未保存の作業がある場合は、終了前に確認画面が表示されます。ログは `~/.local/state/pocketnt/kernel.log` にあります。

### コマンドライン

```bash
./setup.sh
```

`setup.sh` を実行すると、必要なものがそろっているか確認され、Microsoft のライセンス条項が表示されます。同意すると Windows がダウンロードされ、ファイル全体の検証後に必要なファイルが `rootfs` に展開されます。ダウンロードが中断しても、続きから再開できます。

| オプション | 用途 |
| --- | --- |
| `--accept-license` | スクリプト用に確認を省略します。Windows のライセンスを持ち、Microsoft のライセンス条項に同意したことを示します |
| `--language de` | Windows の言語を変更します。選べる言語は `./setup.sh --help` で確認できます |
| `--image FILE` | すでに手元にある [Windows イメージ](windows-image.md)を使います |
| `--keep-image` | ダウンロードしたファイルを削除せずに残します |
| `--root DIR` | Windows のインストール先を変更します。以降は `pocketnt --root DIR` または環境変数 `POCKETNT_ROOT` で場所を指定します |

既定ではアーカイブを展開したディレクトリに Windows が保存されます。デスクトップ版のログと、`--menu` を指定した場合のメニュー項目は別の場所に保存されます。

## プログラムの実行

```bash
./pocketnt cmd.exe /c ver
./pocketnt powershell.exe -NoProfile -Command "Get-Date"
./pocketnt cmd.exe
./pocketnt /home/me/build/test.exe --verbose
```

プログラムは、Windows の `PATH` から検索できる名前、Windows のパス（`C:\Tools\a.exe` など）、Linux 上のファイルのいずれかで指定します。`pocketnt` のオプションはプログラム名の前に置きます。後ろの引数はすべてプログラムに渡されます。初回は Windows のアカウントが作成されるため、起動に時間がかかります。

- **ファイル**。`C:` は `rootfs`、`Z:` は Linux のファイルシステム全体（`/`）です。起動時の作業ディレクトリは `C:\Users\user` です。`--cwd 'Z:\home\me\build'` で変更できます。`--drive D=/home/me` でフォルダーをドライブに割り当てられます。
- **終了コード**。Linux は 8 ビット、Windows は 32 ビットです。通常は下位 8 ビットが返されます。失敗を成功と区別するため、元の値が 0 以外で下位 8 ビットが 0 になる場合は 1 が返されます。
- **Ctrl+C** は Windows と同様に、端末で実行中のすべてのプログラムに届きます。`ping.exe` は統計情報を表示して終了し、`cmd.exe` はそのまま動作を続けます。Ctrl+C を処理しないプログラムは、対応する Windows の終了コードの下位 8 ビットにあたる 58 で終了します。
- **環境変数**。Linux の環境変数は Windows に引き継がれません。必要な変数は `./pocketnt cmd.exe /c "set CI=1&& test.exe"` のようにコマンド内で設定します。
- **CPU の違い**。ARM64 では x64 と 32 ビットのプログラムが Windows 標準の Prism で実行されます。x64 では 32 ビットプログラムも CPU で直接実行でき、ARM64 プログラムは実行できません。
- **画面**。画面に表示されなくても内部にはデスクトップがあります。`rootfs` と同じ階層にある `screen.bmp` でその画像を確認できます。プログラムがメッセージボックスを開いて入力を待っているときなどに役立ちます。
- **ログ**。`--log k.log -v` を指定するとカーネルの動作が記録されます。[問題を報告](https://github.com/everettjf/PocketNT/issues/new/choose)するときはログを添付し、ディストリビューションとプロセッサの種類を記載してください。

タイムゾーン、ネームサーバー、`/etc/hosts`、信頼する認証局には、実行元のコンピューターの設定を使います。

## アップデート

デスクトップ版では 1 日に 1 回、GitHub で更新の有無が確認されます。`./pocketnt-desktop --no-updates` で無効にできます。コマンドライン版では更新の有無は自動で確認されません。

新しいアーカイブを古いものに上書き展開し、次のコマンドで Windows に新しいドライバーを適用します。

```bash
./setup.sh --update
```

## システム側で必要な許可

通常の Debian、Ubuntu、Fedora では、以下の設定を変更する必要はありません。

- `kernel.yama.ptrace_scope` は 0 または 1 にする必要があります。2 または 3 では Windows に必要なプロセス間の連携ができず、`pocketnt` にエラーが表示されます。変更できるのは管理者だけです。変更する場合は `sudo sysctl kernel.yama.ptrace_scope=1` を実行します。
- プログラムがいったん優先度を下げると、ユーザーに優先度を上げる権限がなければ低いままになります。権限は `ulimit -e` で確認でき、`/etc/security/limits.conf` で設定します。
- ユーザーに ping の送信が許可されていない場合、`ping.exe` に「No resources.」と表示されます。管理者は `sudo sysctl net.ipv4.ping_group_range="0 2147483647"` で許可できます。

## 現時点での制限

- Direct3D 12 は CPU で描画されます。
- ドライバーと、ドライバーを必要とする機能は使えません。
- 上流での GPU テストは Mesa のソフトウェアドライバーで行われました。AMD、Intel、NVIDIA の実機での動作は未確認です。

すべての環境に共通する PocketNT の制限は[ロードマップ](roadmap.md)をご覧ください。
