# Windows に伝えるハードウェア情報

Windows プログラムには、PocketNT の実行時に Android 端末から読み取ったハードウェア情報が Windows 標準のインターフェイスを通じて提供されます。情報は機種によって異なります。

## プロセッサとシステム

`kernel/src/hardware.cpp` は Android のシステムプロパティ（`ro.soc.*`、`ro.hardware.chipname`、`ro.product.*`、`ro.board.platform`、`ro.build.*`）、`/proc/cpuinfo`、`/proc/device-tree/model`、Linux の sysfs を読み取ります。取得した情報は次のレジストリや API から参照できます。

- `HKLM\HARDWARE\DESCRIPTION\System\CentralProcessor\<n>` には、`ProcessorNameString`（SoC のメーカー名と型番）、`Identifier`、`VendorIdentifier`、`~MHz`、ARM64 の ID レジスタ `CP <hex>` を設定します。`HKLM\HARDWARE\DESCRIPTION\System\BIOS`、`HKLM\SYSTEM\CurrentControlSet\Control\SystemInformation`、環境変数 `PROCESSOR_*` にも同じ情報が反映されます。
- `GetLogicalProcessorInformation` と `GetLogicalProcessorInformationEx` は、物理コア（sysfs の `thread_siblings_list` から取得）、SMT フラグ、コアの性能差を表す `EfficiencyClass`（`cpu_capacity` が使えなければ最大クロックから算出）、共有キャッシュ（`/sys/devices/system/cpu/cpu*/cache` から取得）、プロセッサグループを返します。Android がアプリにキャッシュ情報を公開していない場合は、一般的な端末の構成が使われます。キャッシュ情報がまったくないと Java が起動できないためです。
- `GetSystemCpuSetInformation` は論理プロセッサのインデックス、物理コアのインデックス、最終レベルキャッシュのグループ、NUMA ノード、効率クラスを返します。
- `NtQuerySystemInformation` では `SystemProcessorBrandString`、`SystemProcessorPerformanceInformation`、`SystemLogicalProcessorAndGroupInformation`、`SystemCpuSetInformation` を取得できます。
- `NtPowerInformation(ProcessorInformation)` と PDH の `Processor Information` カウンターは、CPU ごと、またはポリシーごとの cpufreq の sysfs（`scaling_cur_freq`、`cpuinfo_max_freq`、`time_in_state`）から現在と最大のクロック周波数を取得します。周波数を除数に使うプログラムがあるため、Android から周波数を取得できない場合は 2000 MHz が使われます。
- `KUSER_SHARED_DATA.ProcessorFeatures` に `AT_HWCAP` と `AT_HWCAP2` から取得した ARM64 の機能フラグを反映します。これにより、`IsProcessorFeaturePresent` やブラウザー、JIT コンパイラーなどが実際の命令セットを認識できます。プログラムが取得・設定するスレッドコンテキストには SVE と SME のレジスタが収まらないため、この 2 つは含めません。
- `GetSystemFirmwareTable('RSMB', 0)` は、同じ情報から組み立てた生の SMBIOS テーブルを返します。BIOS、システム、基板、筐体、プロセッサ、メモリアレイとメモリデバイス、起動情報を含みます。ACPI テーブルはありません。

Windows が報告する物理メモリ容量とタスク マネージャーのメモリカウンターには、`/proc/meminfo` の `MemTotal` と `MemAvailable` を使います。ゲストのルートはホストのファイルシステム上にあるディレクトリなので、C: ドライブにはそのファイルシステムの容量が表示されます。

## グラフィックス

`pntgpu --info`（`driver/gpu/server.cpp`）は Vulkan インスタンスだけを作成し、`vkGetPhysicalDeviceProperties`、`vkGetPhysicalDeviceProperties2`、`vkGetPhysicalDeviceMemoryProperties2` で物理デバイスを照会します。ドライバーが対応していれば `VK_EXT_memory_budget` の情報も取得します。結果はソケットを通じてカーネル（`kernel/src/hostgpu.cpp`）に送られます。

- カーネルは DXGI アダプターの説明（名前、Vulkan のベンダー ID とデバイス ID）と、`D3DKMT_QUERYADAPTERINFO` の `ADAPTERREGISTRYINFO`、`DRIVER_DESCRIPTION`、`PHYSICALADAPTERDEVICEIDS` にこの情報を使います。
- セッションごとに 1 つのプロセスが 1 回だけ問い合わせ、ほかのプロセスはセッションの共有メモリから結果を読み取ります。

Vulkan の報告値にかかわらず、1 つのプログラムが画像用に使えるメモリの上限は端末のメモリの半分です。これを大幅に超えると Android が PocketNT を終了させるためです。`POCKETNT_GPU=0` を指定した場合、ドライバーがない場合、または GPU の動作確認に失敗した場合、端末の GPU には問い合わせません。プログラムには *Microsoft Basic Render Driver* だけが見えるので、CPU で描画していると判別できます。

## デバイス

デバイス マネージャー、SetupAPI、`cfgmgr32.dll` には、`kernel/src/nt/devices.cpp` が小さなデバイスツリーを提供します。コンピューター、名前付きの各プロセッサ、ディスプレイアダプター、ディスク、ネットワークインターフェイス、サウンドデバイス、接続中のゲームコントローラーを列挙します。`HKLM\SYSTEM\CurrentControlSet\Enum` と `Control\Class\{...}\0000` にも同じ情報を登録します。いずれにもドライバーファイルはありません。プログラムからインターフェイスを開けるのはコントローラーだけです。

デバイスをアンインストールすると、ハードウェア変更のスキャンを実行するか Windows を再起動するまで、すべてのプログラムの一覧からそのデバイスが消えます。デバイス自体は動作を続けます。デバイスの無効化には対応していません。後から追加したネットワークアダプターは、プログラムが一覧を再取得するかスキャンすると表示されます。

`DevGetObjects` と `DevCreateObjectQuery` でも、同じデバイスとセットアップクラスを列挙できます（`kernel/src/nt/devquery.cpp`）。`pnputil` もこれらの API を使います。ただし、クエリを開いたままにしても、その後の変更は通知されません。

## 制約

- Android アプリからは、GPU ドライバーの特権レジスタ、各種センサー（温度、消費電力、ファン、電圧）、カーネルモードのハードウェア監視ドライバーにアクセスできません。取得できない値は不明として扱われます。
- HWiNFO の x64 版と ARM64 版は、前述の SMBIOS、レジストリ、プロセッサのトポロジー、キャッシュ、周波数、DXGI、D3DKMT の情報を読み取れます。PocketNT では root 権限の取得や Windows のカーネルドライバーの読み込みには対応していません。そのため、MSR、PCI 構成空間、ACPI のセンサーテーブル、SMBus、EC へのアクセスを伴う照会はできません。SMBIOS のシリアル番号と UUID も、Android が常にアプリに公開するとは限らないため省略されます。
- 初期の実装には Windows の GPU エンジン用パフォーマンスカウンターがなく、タスク マネージャーに GPU のページがありませんでした。上流の [0.3.2](upstream-changelog.md#032) からは GPU メモリと推定使用率を表示できます。端末のセンサーから直接測定した使用率ではありません。
- Windows 側のディスプレイドライバーは PocketNT の Vulkan ドライバー（`pntd3d.dll`）です。GPU メーカーの Windows 用ドライバーは使われません。WDDM/UMD のバージョンとして PocketNT のビルド番号を返し、ホストの Vulkan ドライバーの名称とバージョンはアダプターのレジストリ情報文字列に含めます。
- `msinfo32.exe` は多くのページで WMI を使いますが、PocketNT は WMI を実行しません。レジストリとファームウェアテーブルを直接読む機能は、`msinfo32.exe` でもほかのプログラムでも利用できます。
- 実機テストのうちタスク マネージャー、dxdiag、msinfo32、HWiNFO の確認は、それぞれが Windows イメージにインストールされている場合に限ります。ゲスト側の自動テストは `tests/guest/hardware.cmd` にあります。
