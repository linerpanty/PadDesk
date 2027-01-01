# USB 光学ドライブのパススルー設計

[Issue #124](https://github.com/everettjf/PocketNT/issues/124) の提案に基づき、Android 端末から外付け USB CD/DVD ドライブを使う仕組みを説明します。Android の `UsbManager` API を使うため、root 権限は必要ありません。

## 実装の段階

### 1. Android の USB ホスト機能で機器を検出し、ファイル記述子を取得する

対象ファイルは `app/src/com/pocketnt/app/UsbOptical.java` です。

- 接続中の USB マスストレージ機器（`class 0x08`）のうち、Bulk-Only Transport（BOT、`protocol 0x50`）に対応し、光学ドライブまたは SCSI のサブクラスに該当するものを探します。対象は `0x02`（ATAPI/MMC）、`0x05`（SFF-8070i）、`0x06`（SCSI）です。
- `termux-usb` と同様に、`UsbManager.requestPermission()` によって使用許可を求める画面が表示されます。
- BOT インターフェースを確保し、`UsbDeviceConnection` のファイル記述子をそのまま利用できるようにします。終了時は `close()` で安全に解放します。

### 2. ユーザー空間で BOT と SCSI MMC の転送を実装する

対象ファイルは `kernel/src/nt/usb_optical.hpp` と `kernel/src/nt/usb_optical.cpp` です。

- Linux の `USBDEVFS_BULK` 上に USB マスストレージの BOT を実装します。31 バイトの CBW と 13 バイトの CSW を使い、両者のタグが一致することを確認します。
- MMC の基本コマンドである `TEST UNIT READY`、`REQUEST SENSE`、`INQUIRY`、`READ CAPACITY (10)`、`READ (10)`、`READ (12)` を実装します。
- テスト可能な `BlockDevice` インターフェースと、Windows の光学ドライブ関連の IOCTL などの定数（`IOCTL_CDROM_CHECK_VERIFY`、`IOCTL_CDROM_GET_DRIVE_GEOMETRY`、`IOCTL_STORAGE_QUERY_PROPERTY`、`DRIVE_CDROM`）を提供します。

### 3. 読み取り専用の ISO9660・UDF リーダーを実装する

対象ファイルは `kernel/src/nt/iso9660.*` と `kernel/src/nt/udf.*` です。

- **ISO9660** では、セクター 16 の基本ボリューム記述子（`"CD001"`）を解析し、ファイル名末尾のバージョン番号 `;1` を取り除きます。大文字と小文字を区別しないパス検索、ディレクトリ一覧の取得、任意の `BlockDevice` からのファイル読み取りに対応します。セクター境界にそろっていない位置からでも、複数セクターにまたがる範囲を読み取れます。
- **UDF（ECMA-167 / OSTA UDF 1.02 以降）** では、AVDP（セクター 256 と代替位置）、メイン VDS（`PVD`、`PD`、`LVD`）、`FSD`、`FE`/`EFE`、`FID` を解析します。OSTA CS0 の 8 ビット・16 ビットのファイル名、インラインデータ、`short_ad`/`long_ad` で記述されたエクステントを扱い、市販のビデオ DVD（`VIDEO_TS`）と ISO9660/UDF ブリッジディスクに対応します。
- **ディスクイメージへの対応は実装済みです。** `OpticalVolume` が `UdfReader`、`Iso9660Reader` の順で読み込みを試み、`nt/disc.cpp` が読み取り専用の `DRIVE_CDROM` としてドライブ文字を割り当てます。
- **実機の USB ドライブとの接続には root 権限が不要です。** ドライブを接続し、メニューの「その他」で「USB optical drive」（USB 光学ドライブ）をタップします。`UsbOpticalBridge` が Android 12～17 に対応する公開 API `UsbDeviceConnection.bulkTransfer()` を使って USB マスストレージの BOT インターフェースを確保します。抽象名前空間の `LocalServerSocket` を通じて、すべての Windows 子プロセスからの SCSI/MMC 転送（CBW、DATA、CSW）を直列化し、`pocketnt` に `--usb-drive E=<socket>` を渡します。
- **残っている作業**は、`optical_find()` が検出した USB ボリュームを `nt/disc.cpp` から直接 `DRIVE_CDROM` として公開することです。実際のドライブではまだ試していません。
