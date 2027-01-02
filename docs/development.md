# 開発者向けガイド

ここでは上流の PocketNT をビルドして検証する手順を説明します。**このリポジトリの PadDesk を開発する場合は、先に [Android タブレット向けの開発用ビルド](tablet.md#開発用ビルド) を参照してください。** 取得済みのリポジトリでは、ルートディレクトリで作業してください。下記の `git clone` は上流のソースを別途取得する場合に使います。

## ビルド

macOS または Linux のコンピューターに Android NDK、SDK Build Tools、CMake、Ninja、[Zig](https://ziglang.org)、Python 3、JDK を用意します。

```bash
git clone https://github.com/everettjf/PocketNT.git && cd PocketNT
```

| スクリプト | ビルドするもの |
| --- | --- |
| `./scripts/build_kernel.sh` | カーネルと、描画・音声・セットアップを担当する Android プログラム |
| `./scripts/build_driver.sh` | Direct3D、OpenGL、Vulkan、音声などの Windows DLL |
| `./scripts/build_shell.sh` | デスクトップのシェルを提供する Windows プログラム |
| `./scripts/build_apk.sh` | 上記をすべて含む Android アプリ。最後に実行します |

ARM64 版 Windows 上で動く x64 プログラムの描画・音声ドライバーには [llvm-mingw](https://github.com/mstorsjo/llvm-mingw/releases/tag/20261215) を使います。更新用ビルドでは ARM64EC のコンパイラーとリソースコンパイラーが必須です。通常の開発用ビルドでは、見つからない場合に x64 版のドライバーを使います。[PadDesk の署名と版番号](tablet.md#更新用-apk-の作成)は上流と独立しています。

接続した実機にインストールします。

```bash
adb install -r build-apk/PocketNT.apk
```

APK を更新すると、付属のシェル、グラフィックスドライバー、オーディオライブラリも更新されます。Windows のファイルはそのまま残ります。

`POCKETNT_RELEASE=1` を指定すると、デバッグできないリリース用 APK を生成します。上流ではその後 `scripts/sign_apk.sh` を使い、メンテナーだけが持つリリース用の鍵で署名します。`POCKETNT_APP_ID=com.pocketnt.app.test` を指定すると、通常版と併用できる独立した Windows 環境を持つアプリをビルドできます。PadDesk のアプリ ID は `dev.linerpanty.paddesk` です。

### パソコン向けのビルド

Linux では `CPU=x64 ./scripts/build_kernel.sh` で x64 版をビルドできます。ARM64 版は通常の `./scripts/build_kernel.sh` です。ゲストのシェルとドライバーをビルドした後、対象の CPU に合わせて `./linux/build_desktop.sh x64` と `./scripts/pack_linux.sh x64` を実行します。ARM64 版の場合は引数を `arm64` にします。デスクトップのビルドには Docker が必要です。

[Linux 版](linux.md) と [Mac 版](macos.md) の配布物には Windows 本体が含まれません。

## ルートファイルシステム

PocketNT 本体の開発では、シェルから直接実行するとアプリを経由する手間を省けます。この場合、開発用コンピューターで C: ドライブを作成します。`wimlib-imagex` と [入手手順](windows-image.md) に従って用意した `.esd` または `.wim` ファイルが必要です。ISO を使う場合は `sources/install.wim` を取り出してください。`--lang` にはイメージの言語、`--index` にはエディションを指定します。前節でビルドしたドライバーとシェルも組み込まれます。

```bash
python3 scripts/make_rootfs.py --image win11_arm64.esd --lang en-US --out rootfs
```

通常は約 4 GB の容量を使います。`--small` を指定するとコンソールプログラムだけの構成になり、約 600 MB に収まります。`--edge` を指定するとイメージ内の Microsoft Edge も組み込まれ、さらに 750 MB 必要になります。

```bash
adb shell mkdir -p /data/local/tmp/pnt && adb push build/android/pocketnt build/android/pntgpu build/android/pntsound rootfs /data/local/tmp/pnt/
```

```bash
adb shell "cd /data/local/tmp/pnt && ./pocketnt --root rootfs cmd.exe /c ver"
```

## 実機での開発

実機の `/data/local/tmp/pnt` に、実行ファイル `pocketnt`、`pntgpu`、`pntsound` と、`scripts/make_rootfs.py` で作成した `rootfs` ディレクトリを配置します。すべてのプログラムをここから実行します。

```bash
./scripts/build_kernel.sh && adb push build/android/pocketnt build/android/pntgpu build/android/pntsound /data/local/tmp/pnt/
```

Direct3D ドライバーとオーディオライブラリは Zig でビルドする Windows DLL です。ビルド済みなら `make_rootfs.py` がルートに組み込みます。後から差し替えるには次のコマンドを使います。

```bash
./scripts/build_driver.sh
adb push build/guest/pnt{d3d,audio,sxs,ui,gl,vk}{,64}.dll driver/vulkan/pntvk.json /data/local/tmp/pnt/rootfs/Windows/System32/
```

デスクトップ、スタート、タスクバーを表示するシェル `pntshell.exe` も同様にビルドして転送します。

```bash
./scripts/build_shell.sh && adb push build/guest/pntshell.exe /data/local/tmp/pnt/rootfs/Windows/System32/
```

メモ帳を起動する例です。

```bash
adb shell "cd /data/local/tmp/pnt && ./pocketnt --root rootfs --log k.log -v notepad.exe"
```

デスクトップ全体を起動するには、`notepad.exe` の代わりに `pntshell.exe` を指定します。新しいルートでの初回起動時はユーザーアカウントを作成するため、通常より数秒長くかかります。アプリを使う場合は、DLL とシェルのビルド後に作成した APK に両方が含まれるため、上記 2 回の転送は不要です。

GUI プログラムは、`POCKETNT_SCREEN` で別の場所を指定しない限り、`rootfs` と同じ階層に `screen.bmp` を書き出します。次は macOS の `sips` で PNG に変換する例です。

```bash
adb pull /data/local/tmp/pnt/screen.bmp && sips -s format png screen.bmp --out screen.png
```

シェルから GUI プログラムを操作するには、`POCKETNT_INPUT` にファイルのパスを指定し、プログラムの実行中に行を追記します。各行の左側が入力例、右側がその意味です。

```text
m 500 400 1        ポインターを (500, 400) に移動して左ボタンを押す
m 500 400 0        左ボタンを離す
t Hello            文字列を入力する
k 13 1             Enter キーを押す（Windows の仮想キーコード）
k 13 0             Enter キーを離す
w -120             ホイールを手前に 1 目盛り回す
p some text        テキストをクリップボードに入れる
h 120              ホイールを右に回す
z 1600 900         画面をこのサイズに変更する
B 2387             バッテリー残量 83%。搭載時は 256、外部電源接続時は 512、充電中は 1024、放電中は 2048 を加算する
d 0                ウィンドウの一覧をログに出力する
r<TAB>explorer.exe<TAB>C:\   引数をタブで区切ってプログラムを起動する
```

`--drive D=/sdcard=Phone` でドライブを追加し、`--iso FILE` でディスクイメージを E: ドライブに挿入できます。デバッグビルドのアプリでは、デスクトップ上でも専用のウィンドウでもプログラムを起動できます。

> 以下の例の `com.pocketnt.app/.MainActivity` は上流の通常版用です。PadDesk では `dev.linerpanty.paddesk/com.pocketnt.app.MainActivity` を指定し、ファイルの転送先も `/sdcard/Android/data/dev.linerpanty.paddesk/files/` に読み替えてください。

```bash
adb shell am start -n com.pocketnt.app/.MainActivity --es run notepad.exe
```

上流のデバッグビルドで GPU 非対応端末の動作を確認するには `--es gpu "no test"`、新バージョン提供時の動作を確認するには `--es latest 9.9` を指定して起動します。

```bash
adb shell "am start -n com.pocketnt.app/.MainActivity --es own 'C:\\Windows\\regedit.exe'"
```

開発用コンピューターで作成したルートをアプリに取り込むこともできます。アーカイブにまとめて転送し、アプリでインポートします。

```bash
COPYFILE_DISABLE=1 tar -C rootfs -cf rootfs.tar . && adb push rootfs.tar /sdcard/Android/data/com.pocketnt.app/files/
```

```bash
adb shell am start -S -n com.pocketnt.app/.MainActivity --ez import true
```

上流の検証では、デスクトップの起動から約 14 秒でキー入力を受け付けるようになります。

## ログ

`--log FILE` でカーネルログの保存先を指定します。`-v` を指定すると詳細が、`-vv` を指定するとすべてのシステムコールとその引数、戻り値が記録されます。調査時は次の文字列に注目してください。

- `is not implemented` は、ハンドラーのないシステムコールとその先頭 4 個の引数を示します。win32k の呼び出しは 0、それ以外は `STATUS_NOT_IMPLEMENTED` を返します。
- `[exception]` は Windows コードで発生した例外を示します。レジスタの内容と、フレームポインターをたどったバックトレースが付いています。
- `[process] terminating with` は、エラーステータスで終了するプロセスを示します。`NtTerminateProcess` の呼び出し時のバックトレースが付いており、ヒープ破損もここに報告されます。

デバッグに使用する環境変数を以下に示します。

| 変数 | 動作 |
| --- | --- |
| `POCKETNT_LOGTIME=1` | すべてのプロセスで共通の時計を使い、各行の先頭に時刻を付けます |
| `POCKETNT_NTTRACE=errors` または `all` | `-v` と併用し、NT エラーまたは呼び出し開始と終了を[オフライン解析](user-boot.md#比較用のログを取得する)用に記録します |
| `POCKETNT_STACK=NtService` | 指定したサービスの呼び出し元を記録します。`-vv` が必要です |
| `POCKETNT_SLOW=300` | 指定したミリ秒数以上を要したシステムコールとその呼び出し元を記録します |
| `POCKETNT_COUNT=10` | 指定した秒数ごとに、各プロセスが頻繁に呼び出したサービス、所要時間、処理した例外数を記録します |
| `POCKETNT_VERBOSE=2` | `-v` が表す詳細度を変更します。`-v` しか指定しないアプリでも使えます |
| `POCKETNT_HRTRACE=a.dll,b.dll` | 指定モジュールのステータスチェックで検出した失敗の戻り値をすべて記録します |
| `POCKETNT_BREAK=a.dll+rva,...` | 指定したコードに到達するたびにレジスタを記録します |
| `POCKETNT_BREAKMEM=1` | `POCKETNT_BREAK` と併用して、`x2` が指す場所の周辺メモリも記録します |
| `POCKETNT_NO_COUNTER=1` | Linux 上で、カーネルが置き換えていない CPU サイクルカウンターの読み取り命令に到達するとプログラムを終了します。一部の仮想マシンで同じ命令を実行すると仮想マシン自体が終了するためです |
| `POCKETNT_WATCH=x,y` | 指定した画面上の座標に描画している処理を特定します |
| `POCKETNT_SCREEN_SIZE=1600x1000` | 画面サイズを指定します |
| `POCKETNT_DPI=168` | セッションの DPI を 96～480 の範囲で指定します。既定値は 96 です |
| `POCKETNT_GFLAGS=0x70` | `NtGlobalFlag` を設定します。0x70 でヒープの検査が有効になります |
| `POCKETNT_D3D9=warp` | Direct3D 9 の描画を WARP に切り替えます |
| `POCKETNT_GPU=0` | GPU アダプターを無効にし、Direct3D プログラムに WARP を使わせます |
| `POCKETNT_LOG_LIMIT=2000000` | `-v` でログが指定バイト数に達すると、それ以降の詳細出力を止めます。アプリがこの値を設定します |
| `POCKETNT_SHARED_IMAGES=0` | 各プロセスが専用のメモリに DLL を読み込みます |
| `POCKETNT_SOUND=file.wav` | プログラムの再生音をスピーカーで再生せず、ファイルに保存します |
| `POCKETNT_VULKAN=0` | Windows のローダーに Vulkan ドライバーを案内しません。Direct3D の描画設定は変わりません |
| `POCKETNT_VK_DIAG=1` | Windows 向け Vulkan のメモリ共有方式や失敗した呼び出しを記録します |
| `POCKETNT_VK_LACKS=VK_KHR_external_memory_fd,VK_EXT_external_memory_host` | 指定した Vulkan 拡張がない場合の動作を検査します |
| `POCKETNT_GPU_LOG=1` | `pntgpu` が受け取ったすべてのコマンドを記録します |
| `POCKETNT_GPU_OLD=1` | `pntgpu` で Vulkan 1.1 にない機能を使わないようにします |
| `POCKETNT_SERVICES=Themes=4,WerSvc=3` | サービスの起動条件を指定します。2 は Windows 起動時、3 はプログラムからの要求時、4 は無効です |
| `POCKETNT_GPU_MEMORY=imported` | GPU とのメモリ共有を指定した方法に限定します。`exported`、`plain`、`dmabuf`、`imported`、`android` を選べます |
| `POCKETNT_GPU_CACHE=FILE` | GPU ドライバーが生成したパイプラインの保存先を指定します。既定はルートと同じ階層の `rootfs.pipelines` です |
| `POCKETNT_GPU_SPIRV=DIR` | すべてのシェーダーの SPIR-V を指定ディレクトリに保存します。NDK の `spirv-dis` と `spirv-val` で解析できます |
| `POCKETNT_GPU_LACKS=null,d24` | GPU に指定の機能がない場合の動作を確認します。複数指定するときはカンマで区切ります。指定できる値は下表のとおりです |

| `POCKETNT_GPU_LACKS` の値 | 再現する制約・動作 |
| --- | --- |
| `null` | null ディスクリプターが使えません |
| `divisor` | インスタンスごとの頂点属性の更新間隔を設定できません |
| `demote` | フラグメント処理をヘルパー呼び出しに切り替える命令が使えません |
| `d24` | 24 ビット深度バッファが使えません |
| `a8` | アルファ成分のみのテクセルが使えません |
| `bc`、`rgtc`、`bptc` | それぞれ BC1～3、BC4～5、BC6～7 のブロック圧縮形式が使えません |
| `align` | 型付きバッファの開始位置が 16 バイト境界から 64 バイト境界に制限されます |
| `compression` | 画像の圧縮が使えません |
| `strides` | 古い Mali ドライバーのように、複数の頂点バッファのストライドが入れ替わります |
| `texels` | PowerVR と同様に、型付きバッファの 1 ビューあたりの上限が 65,536 テクセルになります |
| `streamed` | 一部の Mali と同様に、ストリーム出力した頂点数を使った描画ができません |
| `clip` | 一部の Mali と同様に、クリップ距離が使えません |
| `zero` | 新規画像をマゼンタで初期化し、ゼロ初期化を前提にする処理を見つけやすくします |

`--system` を指定すると、サービスと同じシステムアカウントでプログラムを実行します。

## テスト

PadDesk の画面設定、フレーム転送、GPU の一時バッファ・キャッシュなどは `./scripts/test_pad_host.sh` で確認できます。Android や Windows は不要です。プログラムの追加・削除のテストでは、メニューで選んだ項目とコマンドの対応、旧版の記録、破損した記録、リンク先の取り違え、展開ツールの照合も検査します。

### メニューと Windows の導入記録の照合

必要に応じてホストテストの実行後に、導入済みの検証用ドライブを読み取り専用で検査できます。引数には検証対象の ID だけを指定してください。次の例では6本すべてを照合します。ファイルの変更やアプリの起動・削除は行いません。

```bash
java -ea -cp build/pad-host com.pocketnt.app.MenuInstallTest /path/to/rootfs chrome vlc notepadpp 7zip everything openssh
```

展開処理そのものの検査にはホスト用の `pntsetup` と、公式の `7z2607-arm64.exe` を使います。ダウンロードと各ファイルの SHA-256 は `SevenZip.java` と `ProgramTools.java` を参照してください。テスト用の一時フォルダーで展開し、不完全な配布物を受け取っても正常な展開ツールを置き換えないことを確認します。

```bash
cmake -S kernel -B build/host-tools -G Ninja -DPNT_7Z_TOOLS=ON
cmake --build build/host-tools --target pntsetup
java -ea -cp build/pad-host com.pocketnt.app.ProgramToolsTest "$PWD/build/host-tools/pntsetup" /path/to/7z2607-arm64.exe
```

Windows 側の `tests/guest/msi.cmd` はテスト専用の MSI を作成します。元ファイルを移動してから製品 ID でアンインストールし、本体、ショートカット、レジストリと「プログラムと機能」の登録が消えるかを検査します。

### 実機とゲストのテスト

```bash
./scripts/test_device.sh
```

スクリプトを実行すると、必要なファイルがビルドされて実機に転送されます。端末の `cmd.exe` で各 `tests/guest/*.cmd` が実行され、出力が同じディレクトリの対応する `.expected` ファイルと比較されます。`--update` を指定すると現在の出力が期待値として保存されるため、先に内容を確認してください。`REPEAT=5` で各テストを 5 回ずつ実行すると競合状態を見つけやすくなります。引数にテスト名を指定して実行対象を絞れます。大半はスクリプトですが、テスト用プログラムのソースは `tests/guest/src` にあります。

| テスト | 確認項目 |
| --- | --- |
| `graphics` | Direct3D（両方の表示モデル、フレーム全体と部分更新）、Direct2D、DirectWrite、DirectComposition、Windows.UI.Composition を使うウィンドウの画素を WARP と GPU の両方で確認します |
| `vk_smoke`、`vk_objects`、`vk_draw` | [Windows 向け Vulkan](vulkan.md) の検出、オブジェクト管理、並列処理、描画結果と部分転送を確認します |
| `gl_43`、`gl_new` | OpenGL の計算シェーダー、バッファー、画像操作、ピクセル形式を確認します |
| `barscale`、`startscale`、`fullmode`、`monitorof` | 拡大率変更時のタスクバーとスタート、全画面表示、メニューの表示位置を確認します |
| `dying`、`unmasked`、`sameserial`、`newconsole` | プロセス終了時の参照、浮動小数点の初期状態、ボリューム番号、子プロセスのコンソールを確認します |
| `gpu` | 53 シーンを WARP と GPU で描画して比較します。`gpu.exe SCENE -v` で 1 シーンを実行し、`gpu.exe -b` でフレーム時間を測定します |
| `direct3d` | WARP で Direct3D 12 の 30 フレームを描画し、Direct3D 9 のウィンドウ表示も確認します |
| `display` | `QueryDisplayConfig` と DXGI が返すディスプレイ情報と、`WaitForVBlank` の周期を確認します |
| `pace`、`pace_gpu` | 同期間隔を指定してウィンドウと DirectComposition に描画するプログラムが、画面の更新頻度に合わせてフレームを表示できるか確認します。処理が遅い場合も、そのプログラムが出せるフレーム数を下回らないか WARP と GPU の両方で確認します |
| `signed` | Windows 標準ファイルの署名、署名カタログ、対応するカタログを検索するデータベースを確認します |
| `layouts` | 15 種類のキーボード配列で、Shift、AltGr、Caps Lock、アクセント記号を含む入力結果を確認します |
| `modes` | 画面サイズの一覧を取得し、GDI、DirectDraw、Direct3D 9（32 ビットと 16 ビット）、DXGI で別のサイズに切り替えて元に戻します |
| `clock` | パフォーマンスカウンターと高精度時刻を相互に比較し、スレッド間でも照合します。`clock.exe x` では取得処理の負荷も測定します |
| `sound` | WASAPI、waveOut、DirectSound、Media Foundation による再生と実際の出力を確認します |
| `forms` | 端末でコンパイルした WinForms と WPF のウィンドウで、コントロールの動作と描画結果を確認します |
| `msi` | 32 ビットプログラム用の部分を含むパッケージを端末上で作成し、インストールしてから削除します。プログラムからパッケージを開いた場合も確認します |
| `changes` | ディレクトリの変更通知、ファイル属性、タイムスタンプを確認します |
| `devices`、`devquery` | デバイス マネージャーが読むデバイス一覧、アンインストール、スキャンを確認します。`pnputil` と同じクエリでも一覧とクラスを取得します |
| `sharing` | 共有モードと、開いたままのファイルをマッピング、実行、削除する場合の動作を確認します |
| `profile` | `LoadUserProfile` がユーザー本人のプロファイルを維持するか確認します |
| `answers` | ソケット、ジョブ、プロセス、メモリ、ウィンドウクラスについてプログラムに返す情報、タスク マネージャーのカウンター、プロセスを共有するサービスを確認します |
| `hardware` | Windows の標準インターフェイスから CPU の識別情報、トポロジー、キャッシュ、周波数、SMBIOS、システムの識別情報、DXGI の情報を取得します |
| `serviceorder` | セッションマネージャーを必要とするプログラムの自動起動サービスが Windows 標準サービスの後に起動し、互いに待ち続ける状態にならないか確認します |
| `clients` | 多数のクライアントが終了し、一部が呼び出し中に終了してもサービスが動き続けるか確認します。終了するプロセスにハンドルを複製するプログラムでも確認します |
| `unanswered` | リモートプロシージャコールの一方が途中で終了したとき、相手側の呼び出しが失敗を返すか確認します |
| `pipenowait` | 未接続、読み取るデータがない、空き容量がないという各状態で `PIPE_NOWAIT` のパイプが直ちに応答するか確認します |
| `drivers` | ドライバーストアが未署名パッケージを署名不備の理由で拒否するか確認します。サービスがすでに終了している場合や無効な場合の即時拒否、Windows の管理データベースも対象です |
| `textures` | 1 プログラム内の 2 つのデバイスが、ハンドル、番号、キー付きミューテックス、フェンスを使ってテクスチャを共有できるか WARP と GPU で確認します |
| `rows` | CPU がマッピングするテクスチャの行間隔が 64 バイトの倍数になり、各バイトが正しい場所にあるか確認します |
| `video` | 動画用 Direct3D デバイスと、11.1 で追加されたビューの部分クリア、オフセットを指定した定数の使用を確認します |
| `textscale` | Qt が行うように、拡大するワールド変換を適用して文字を描画します |
| `owners` | Windows フォルダーの所有者と、ユーザーに許可されている操作を確認します |
| `folders` | Windows 標準の共有フォルダー、パブリックフォルダー、ユーザーフォルダーの存在を確認します |
| `packet` | キーに割り当てられていない文字を入力します |
| `typing` | リモート デスクトップのように低レベルキーボードフックを使うプログラムに、Android キーボードの入力がスキャンコード付きのキーとして届くか確認します |
| `scrolling` | ウィンドウのスクロールバーがプログラムに返す情報と、ウィンドウのプロパティ一覧を確認します |
| `repaint` | 次のフレームを要求するプログラム向けに、描画領域が空の場合の `WM_PAINT` を確認します |
| `scrollpaint` | スクロールで新たに見える領域をプログラムが描画するまでウィンドウを表示せず、移動部分も正しく描画されるか確認します |
| `placement` | 作業領域が画面より小さい場合の `GetWindowPlacement` と、ウィンドウの最小サイズを確認します |
| `turned` | スタートやタスクバーのほかのポップアップを開いたまま画面を回転したとき、新しい画面の正しい位置に移動するか確認します |
| `taskbar` | 別のプログラムのタスクバーに切り替えて元に戻したとき、作業領域と最大化したウィンドウが正しいか確認します |
| `iconplaces` | 再起動後も、シェルが移動したものを含めデスクトップアイコンの位置が維持され、互いに重ならないか確認します |
| `bartip` | 画面を回転してタスクバーが静止したポインターの下に来ても、ポインターを動かすまでツールチップが表示されないか確認します |
| `dragged` | タイトルバーを独自描画するプログラムが、位置を指定せず Windows にウィンドウの移動やサイズ変更を任せる場合を確認します |
| `captured` | ウィンドウがマウスキャプチャを失ったときに通知を受け取るか確認します。ウィンドウ移動、メニュー、スクロールバー、枠のボタンのために Windows がキャプチャを取得した場合も対象です |
| `pictures` | クリップボードに入れた画像を別の形式で取得します |
| `awake` | ディスプレイに対するプログラムの要求と、スレッドの終了、ハンドルのクローズ、プロセスの終了に伴う要求の解除を確認します |
| `powersettings` | 電源、バッテリー、ディスプレイの監視側に、登録直後と値の変更時に通知が届くか確認します |
| `bits` | ダウンロードジョブでファイルを取得し、User Manager がユーザーを認識し、サービスからそのユーザーのプログラムを呼べるか確認します |
| `opening` | ファイルとリンクがインストール済みプログラムで開き、壁紙が保持され、壁紙を変更するとウィンドウに通知が届くか確認します |
| `cases` | a～z 以外の文字も含め、ファイル、レジストリキー、値を大文字・小文字の区別なく検索し、重複して作成しないことを確認します。大文字・小文字だけを変えるファイル名変更、文字の大小変換、名前比較も Windows と照合します |
| `addresses` | 32 ビットプログラムも含め、プログラムが利用できる 4 GB 未満のすべてのアドレスでコードを実行します |
| `resources` | 別のプロセッサ向けのファイルも含め、リソースの取得だけを目的にファイルを開きます。32 ビットプログラムでも確認します |
| `threads` | スレッドの中断、状態の確認、実行先の変更、終了を確認します |
| `newapc` | 作成したばかりのスレッドで、スレッド自身のルーチンより先に APC が実行されるか確認します |
| `threadends` | どの終了経路でもスレッドのメモリが解放され、32 ビットプログラムが新しいスレッド用の領域を使い果たさないか確認します |
| `firsthand` | Java のように例外を最初に受け取るプログラムへ、Windows 標準ライブラリ内の例外が届かないか確認します |
| `layered` | `UpdateLayeredWindow` で画像を設定したウィンドウに何を描いても、設定した画像が表示されるか確認します |
| `memorydc` | メモリ DC が自身の種類を正しく返し、GDI+ が画面サイズを超える範囲も含めてビットマップ全体を正しい上下方向と色で描画するか確認します |
| `messages` | スレッド間とプロセス間のメッセージ、タイムアウト、応答しないプログラム、`DispatcherQueue` の処理を確認します |
| `winhooks` | 別プロセスのスレッドを対象にしたものを含むウィンドウフックと、メッセージループのフックを確認します |
| `automation` | UI Automation で別のプログラムのウィンドウを読み取ります |
| `focus` | WebView2 のページのように、別スレッドに属する子ウィンドウにフォーカスとキー入力が届くか確認します |
| `hotkeys` | ホットキーとシェルフックを確認します |
| `hung` | 応答を停止したプログラムが、タスクバーや、待機せずにウィンドウ情報を問い合わせる側の動作を妨げないか確認します |
| `tray` | 通知領域のアイコンとメッセージ、タスクバーが返す位置情報、矢印の内側に隠れたアイコンを確認します |
| `idle` | ユーザーの最終操作からの経過時間に、すべての種類の入力が反映されるか確認します |
| `clip` | プログラムが画面の一部にマウスを制限し、制限を解除するか別のプログラムが前面に来るまで維持できるか確認します |
| `guards` | 複数のスレッドが同じガードページに同時にアクセスしたときに、1 つだけが例外を受け、ほかは処理を続けるか確認します |
| `resting` | マウスを静止させたまま直下のウィンドウが変わったときも、マウス移動時と同様にそのウィンドウに通知が届くか確認します |
| `times` | 終了済みのものも含め、プロセス、スレッド、ジョブの CPU 時間を確認します |
| `maximize` | 最大化スタイルの有無それぞれについて、非表示ウィンドウに `SC_MAXIMIZE` を送信します |
| `style` | ビジュアルスタイルの読み込みより先にユーザーがログオンしても、スタイルが適用されるか確認します |
| `protect` | セッション開始直後、`lsass.exe` がまだ起動中の段階でデータを保護します |
| `dpi` | 192 DPI の画面でプログラムに返す情報を確認します。user32 を解放して再度読み込むプログラムも対象です |
| `look` | ウィンドウとコントロールの外観、画像の拡大縮小とスクロール、多角形の領域を確認します |

```bash
./scripts/test_gpu.sh
```

`gpu` のシーンを、Xclipse、Adreno、Mali、または Vulkan 1.1 だけに対応する端末と同じ制約の下で再描画します。前述の `POCKETNT_GPU_OLD`、`POCKETNT_GPU_MEMORY`、`POCKETNT_GPU_LACKS` を組み合わせて制約を再現します。これで確認できるのは PocketNT 側の処理までです。各メーカーのドライバーの動作は実機で確認してください。

```bash
./scripts/test_apps.sh
```

実際のプログラムを起動してウィンドウを探します。対象はデスクトップ、スタートから開いたプログラムとコマンド プロンプト、エクスプローラー、メモ帳、レジストリ エディター、文字コード表、タスク マネージャー、[動作確認済みプログラム一覧](programs.md) にあるプログラムです。一覧のコンソールプログラムにも作業を実行させ、出力を比較します。ルートの `Program Files` にインストールされていないものはテストから除外されます。関連プロセスのどれかで例外が発生した場合も失敗と判定されます。`test_apps.sh git firefox` のように名前を指定すると、そのプログラムだけが実行されます。

```bash
./scripts/test_app.sh
```

Android アプリをテストします。Windows の起動、エクスプローラーなど基本プログラムの起動とその後の動作、デスクトップ内と個別ウィンドウでの実行、Edge が終了せずに動作すること、GPU を使わない起動、Windows を強制終了したときの挙動を確認します。既定では通常版と併用できるテスト専用のデバッグビルドをインストールします。初回のみ、そのアプリ内で手動で Windows をインストールしてください。PadDesk でテストする際は、[実機テストの手順と注意点](tablet.md#開発用ビルド) も確認してください。

```bash
./scripts/bench.sh
```

同じ処理を ARM64、x64、x86 向けにビルドし、実行速度を測定します。

### テスト環境ごとの注意点

**このリポジトリでは [AGENTS.md](../AGENTS.md) に従い、Android のテストには `adb` で接続した実機を使います。Android エミュレーターは使用しません。** 以下の 2 点は上流の過去の検証記録です。Apple シリコン搭載 Mac で 4 KB ページのイメージを使った Android エミュレーターでは、`test_gpu.sh` 以外のスクリプトを実行できましたが、次の制約がありました。

- PocketNT はエミュレーターの GPU を使えないため、`gpu` と `graphics` は失敗します。時計とネットワークの挙動によっては `sound` と `network` も失敗します。
- Windows が CPU のサイクルカウンターを読み取る命令（`mrs x, pmccntr_el0`）を実行すると、エミュレーター自体が終了します。実機では例外が発生し、カーネルが処理します。上流ではエミュレーター専用ルートのすべての DLL とプログラムについて、この命令（`0xD53B9D00`、下位 5 ビットにレジスタ番号）を `mrs x, cntvct_el0`（`0xD53BE040`）に置き換えていました。

実機が手元になくても、ARM64 Linux コンピューターなら `PNT_DIR=… ./scripts/test_local.sh` で GPU、音声、ネットワーク以外のゲストテストを実行できます。上流の GitHub Actions ではプルリクエストごとに `scripts/get_windows.py` と `pntsetup` を使って Microsoft から Windows を取得し、テスト用にインストールします。実行後は Windows のファイルを保持しません。手順は [build.yml](../.github/workflows/build.yml) にあります。

`./scripts/pack_linux.sh` は、ビルド済みのカーネル、ドライバー、シェルから [ARM64 Linux 向けアーカイブ](linux.md) を作成します。上流の GitHub Actions では、各アーカイブについて同文書の手順を実行します。

Apple シリコン搭載 Mac では、PocketNT は[専用の仮想マシン](macos.md)で動作します。`macos/protocol.h` はホストとゲストの通信規約、`macos/host` は実行コマンド、`macos/guest` はゲスト側で常駐する唯一のプログラムです。カーネル、ドライバー、シェルのビルド後、以下の手順でアーカイブを作成します。

```bash
./macos/build_linux.sh   # Linux をビルド。Mac では Docker が必要
./macos/build_guest.sh   # ゲストの起動環境を作成。mke2fs が必要
./macos/build_host.sh    # 実行コマンド、libkrun、gvproxy をビルド。Rust と Go が必要
./scripts/pack_macos.sh
```

同時に、デスクトップを 1 つのウィンドウに表示する `build/PocketNT.app`（`macos/app`）も作成します。`./scripts/test_macos_app.sh WINDOWS.IMG` は Windows がインストールされたディスクのコピーを使ってこのアプリをテストします。テスト中はウィンドウをほかのウィンドウの背面に置きます。`POCKETNT_DISK` で別のディスクを指定できます。`POCKETNT_VERBOSE=1` を指定すると、すべてのシステムコールを `~/Library/Logs/PocketNT/kernel.log` に記録するため、Windows の動作が数倍遅くなります。

GitHub の Mac ランナーは仮想マシンに対応していないため、これらの処理は手元の Mac でビルドしてテストします。実行コマンドのテストには `./scripts/test_macos.sh DIR`、ゲストのテストには `BUSYBOX=FILE ./scripts/test_macos.sh DIR guest` を使います。DIR はアーカイブを展開して `setup.sh` を実行したディレクトリです。

### 互換性を確認するテスト

- `OLD_LINUX=1 ./scripts/test_device.sh` は、Android 10～12 搭載端末の多くと同様に、Linux 4.14 より後に追加された機能を使わずにテストします（`kernel/src/oldlinux.hpp`）。
- `UNTRAPPED=1 ./scripts/test_device.sh` は、HarmonyOS の Android 環境で見られるように、すべてのシステムコールが seccomp フィルターに渡されるとは限らない Linux の動作を再現します。この場合、Windows DLL 内の `svc` は別の命令に置き換えられます（`kernel/src/image.cpp` の `replace_calls`）。
- `OLD_CPU=1 ./scripts/test_device.sh` は、Snapdragon 680 世代までの廉価端末の多くで採用された ARMv8.0 プロセッサの動作を再現します。Windows とプログラム内の ARMv8.1 のアトミック命令を置き換え、残る一部は不正命令に変えてカーネルに処理させます（`kernel/src/oldcpu.hpp`）。専用ライブラリ用に `rootfs.images-old-cpu` に数百 MB の領域を使います。
- `X64=1 ./scripts/test_device.sh` はテスト用プログラムを x64 向けにビルドし、Windows のコード変換機能を通した場合も同じ項目を確認します。期待する出力は同じです。

### 配布元とチェックサムの確認

```bash
./scripts/check_images.py
```

アプリがダウンロードする Windows イメージを Microsoft が引き続き提供しているか確認します。`--x86` を付けると、アプリが 32 ビット部分を識別するための番号も確認します。`setup/main.cpp` でこの部分の取得対象を変更したときは、毎回このオプション付きで実行してください。`scripts/check_programs.py` では「プログラムを入手」に掲載する各プログラムの配布状況とチェックサムを確認します。どちらのスクリプトも GitHub Actions で週 1 回実行されます。

<a id="how-fast-it-is"></a>

## 処理速度

上流の PocketNT 0.2.6 で、Pixel 10 Pro 上の `scripts/bench.sh` を 2 回実行し、良い方の結果を採用したものです。同じソースを各アーキテクチャ向けにビルドしています。x64 と x86 は Prism を経由します。**Android タブレットでの測定値ではありません。**

| 1 秒あたりの処理量 | ARM64 | x64 | x86 |
| --- | --- | --- | --- |
| チェックサム計算（整数演算） | 513 MB | 360 MB | 327 MB |
| クイーン問題（分岐と関数呼び出し）の盤面数 | 3,850 万 | 1,920 万 | 1,920 万 |
| ソートした数値の個数 | 1,380 万 | 820 万 | 500 万 |
| 行列計算（浮動小数点演算、Mflop） | 12,056 | 13,789 | 11,763 |
| 正弦の計算回数 | 1 億 6,200 万 | 1 億 400 万 | 6,400 万 |
| メモリコピー | 19.1 GB | 18.2 GB | 18.3 GB |
| システムコールの回数 | 166 万 | 159 万 | 117 万 |
| 作成・書き込み・削除したファイル数 | 10,090 | 9,910 | 9,660 |
| 起動したプログラム数 | 2.3 | 2.3 | 2.0 |

ARM64 コードはそのまま実行されるため、プロセッサの性能が直接結果に表れます。x64 プログラムでは分岐が多い処理で ARM64 の約半分、ループ内や Windows 側の処理が中心ならほぼ同等の速度に達します。最も負荷が大きいのはプログラムの起動です。

## コードベースのルール

- クリーンルーム方式で開発します。公開ドキュメント、公開された構造体レイアウト、観察した挙動に基づいて実装し、Microsoft のコードをコピーしないでください。逆アセンブルはデバッグ中にインターフェイスを理解するために使い、コードの書き写しには使いません。
- Windows のファイルをコミットしないでください。ルートはユーザー自身のインストールイメージから構築します。
- 独自のコード変換器は用意しません。ARM64 コードはそのまま実行し、x64 コードの実行にはユーザーの Windows に含まれる未改変の Prism を使います。
