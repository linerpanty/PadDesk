# PocketNT の変更履歴（上流版）

このページは、上流プロジェクト PocketNT の変更履歴を日本語でまとめたものです。対応状況や動作確認の記述は、各バージョンの開発当時のものです。PadDesk 独自の変更点は [PadDesk の変更履歴](../CHANGELOG.md)をご覧ください。

[上流の変更履歴と各修正の出典](https://github.com/everettjf/PocketNT/blob/v0.6.1/CHANGELOG.md)

## 0.6.1

- 複数のウィンドウで GPU 描画を続けたときに、表示用の画像が増え続ける問題を修正しました。
- x64・x86 アプリが壊れた変換キャッシュを読み込んで起動に失敗したとき、次回は変換し直せるようにしました。
- macOS 版で同時に開けるファイル数の上限を引き上げました。

## 0.6.0

- Windows 向け Vulkan ドライバーを刷新し、ARM64・x64・x86 のアプリで Vulkan 1.3 に対応しました。OpenGL 4.3 の計算シェーダーや画像操作などを追加しました。
- 全画面表示の位置、16 ビット画像への文字描画、フレーム統計の取得、画面回転時のタスクバー、エクスプローラーのメニューを修正しました。
- 物理キーボードでの日本語・中国語入力、音切れ、音声データの異常値、暗い配色での表示を改善しました。
- レジストリと大きな画像のメモリ使用量、x64 ゲームの浮動小数点例外、32 ビットアプリのコンソール、終了中のプロセス参照などを修正しました。
- スタートアップフォルダー、DISM、新しいエラー記録などにも変更があります。

## 0.5.7

- Direct3D 8 の全画面で白や黒の画面になる問題と、Direct3D 9 のフレームごとの余計な待ち時間を修正しました。256 色の DirectDraw や、GPU の名前やメモリ量を参照するゲームへの対応を改善しました。
- 他のウィンドウに隠れていない描画面などで、GPU のバッファを直接表示できるようにしました。転送用メモリを再利用し、対応する Mali などで BC1 テクスチャを ASTC に変換します。
- 古いアプリの日本語・中国語・韓国語表示、ダークモードのメニュー、半透明ウィンドウ、スタートを閉じる操作を修正しました。
- x64 版 OpenGL、Blender 3.6、Sublime Text、Firefox、OpenSSH、名前付きパイプ、ゲームパッドの互換性を改善し、音声の遅延を抑えました。

## 0.5.6

- Mac での起動、LibreOffice のダーク表示、セットアップ、ゲームパッドを修正しました。
- マイクの音量・ミュートと音声のサンプリング周波数変換を改善しました。Excel の最大化、スタートからの起動時の環境変数、UDP のエラー処理も修正しました。

## 0.5.5

- 高い拡大率で消えるデスクトップのアイコン、一部の Huawei 端末での起動、異なる CPU 用の DLL が同梱されたアプリを修正しました。
- OLE DB と ADO に対応し、Direct3D 9、画面キーボード、ディスクイメージ、セットアップ時の診断を改善しました。

## 0.5.3

- 画面共有、音声合成、32 ビットアプリ、保存中に終了すると次回に壁紙だけになる問題を修正しました。
- 画面外に隠れるダイアログ、エクスプローラーのダーク表示、タスク マネージャーのメニューを改善し、画面上のゲームパッドを追加しました。

## 0.5.2

- Direct3D 9 の GPU 描画、Windows 向け Vulkan、Vulkan ドライバーの選択、画面のリフレッシュレートへの追従に対応しました。Direct3D 11、OpenGL、x64 プログラムの処理を改善しました。
- Huawei 端末、タッチ入力、仮想マウス、.NET Framework、リモートデスクトップの互換性を改善しました。

## 0.5.1

- ファイルの切り詰め、HTTPS 通信、Edge のメニュー、デスクトップのアイコン配置、スクロールバー、再起動を修正しました。
- 複数のキーボード配列に対応し、外部ディスプレイを使うときは端末をキーボードとタッチパッドとして使えるようにしました。

## 0.5.0

- [Linux 版](linux.md) と [Apple シリコン搭載 Mac 版](macos.md) のベータ版を提供しました。
- ジオメトリシェーダーとストリーム出力、OpenGL、ファイル数の多いフォルダー、起動直後のエクスプローラー、まとめて入力された文字列の処理を改善しました。
- コンソールの終了、レジストリの変更通知、ファイル名のワイルドカード、メッセージボックスの拡大率を修正しました。モニター情報、署名付きドライバーのインストール、非同期パイプへの対応を改善しました。

## 0.3.3

- **エクスプローラーが再び開くようになりました。** 0.3.2 では、バッテリー状態の問い合わせに対して解放済みの応答データを参照していたため、ほとんどの場合、起動直後に終了していました（[#691](https://github.com/everettjf/PocketNT/issues/691)）。

## 0.3.2

- **各言語の大文字と小文字** を Windows と同じように扱うようになりました。たとえば `żółć.txt` と `ŻÓŁĆ.txt` は同じファイルを指します。レジストリなどの名前も同様です。VdanielVPL が実装し（[#567](https://github.com/everettjf/PocketNT/pull/567)）、BaranBey1331 が高速化しました（[#560](https://github.com/everettjf/PocketNT/pull/560)）。
- **スリープ** で、別の作業中に Windows 全体を一時停止できます。メニューや通知から操作でき、指定した時間が過ぎると自動でスリープにすることもできます。自動スリープは初期設定ではオフです。felix021 による変更（[#565](https://github.com/everettjf/PocketNT/pull/565)）。
- **拡大率と解像度** の変更が、Windows を再起動しなくてもすぐに反映されるようになりました。felix021 による変更（[#554](https://github.com/everettjf/PocketNT/pull/554)）。
- **コマンドプロンプト** などのコンソールをタップするとキーボードが開きます（[#612](https://github.com/everettjf/PocketNT/issues/612)）。
- **マウスで視点を動かすゲーム** で、画面の端に達しても視点が動くようになりました。ゲームがマウスをキャプチャしている間は PocketNT がマウス入力を受け取り、終了時に Android に戻します。プログラムがポインターを隠したときにもその指定に従い、二重に表示されないようにしました（[#621](https://github.com/everettjf/PocketNT/issues/621)）。
- **マウス操作を監視するツール** が低レベルマウスフックを使って、移動、ボタン、ホイールの操作を検出し、他のプログラムへの伝達を止められるようになりました（[#625](https://github.com/everettjf/PocketNT/issues/625)）。
- **マウスのキャプチャを失ったことをウィンドウに通知** するようにしました。Windows がメニュー操作やウィンドウ移動のためにキャプチャを引き継ぐ場合も対象です。以前は Edge のページがクリックに反応しなくなることがありました。sinyuryuu による変更（[#638](https://github.com/everettjf/PocketNT/pull/638)）。
- **CPU 負荷を軽減しました。** Edge などが DirectComposition で描画するウィンドウは、変更部分だけを再描画します。画面のリフレッシュレートに同期するよう要求したプログラムでは、表示されないフレームを何百枚も描く無駄を省きました。BIANper による変更（[#643](https://github.com/everettjf/PocketNT/pull/643)）。Android のホーム画面の背後に隠れた独立ウィンドウも描画しなくなりました（[#642](https://github.com/everettjf/PocketNT/pull/642)）。
- **ウィンドウを最大化したとき**、Electron 製アプリの多くのように自前で枠を描くプログラムでも、タスクバーの上端に収まるようになりました。デスクトップアイコンもタスクバーに重なりません（[#624](https://github.com/everettjf/PocketNT/issues/624)）。
- **ネットワークの切り替え後も、起動中のプログラムが通信を続けられます。** Wi-Fi の切り替え、モバイルデータ通信への移行、VPN の接続や切断が通知され、名前解決と接続をやり直します。以前は PocketNT を再起動するまでブラウザーが通信できないことがありました（[#546](https://github.com/everettjf/PocketNT/issues/546)）。
- **ウィンドウ内に子ウィンドウを開く処理** を修正しました。Visual Basic 6 製などの古いプログラムで「Out of memory」と表示されて止まる問題が解消されました（[#598](https://github.com/everettjf/PocketNT/issues/598)）。
- **Direct3D 機能レベル 11.1** に対応しました。Unity 2022.3 以降で作られたゲームが必要とする論理演算と、レンダーターゲットを指定せずに複数サンプルで動作するピクセルシェーダーをサポートします（[#609](https://github.com/everettjf/PocketNT/issues/609)）。頂点シェーダーからバッファーに書き込めない Mali GPU では、その書き込みを省略します。
- **タスクバーのアイコンを中央に配置** できるようになりました。スタートメニューも中央に開きます。タスクバーを右クリックまたは長押しして「アイコンを中央に表示」を選びます（[#606](https://github.com/everettjf/PocketNT/issues/606)）。
- **システムの保護** がエラーなしで開き、無効になっていることを確認できます（[#525](https://github.com/everettjf/PocketNT/issues/525)）。
- **小さな画像を画面全体に拡大** できるようになりました。640 × 480 などのゲーム向けに「ディスプレイ」→「画像を画面全体に引き伸ばす」を追加しました。初期設定ではオフです（[#622](https://github.com/everettjf/PocketNT/issues/622)）。
- **画面上のマウス** にキーボードを開くボタンを追加しました（[#629](https://github.com/everettjf/PocketNT/issues/629)）。
- **Flutter 製プログラムが約 15 秒で終了する問題** を修正しました。FlClash などが対象です（[#631](https://github.com/everettjf/PocketNT/issues/631)）。
- **x64 および 32 ビットのプログラムの 2 回目以降の起動が高速化しました。** 終了時に変換済みコードを保存する Windows の機能が動作するようになりました。Pixel 6 の動画プレーヤーでは、最初の映像が表示されるまでの時間が 2.7 秒から 1.1 秒に短縮されました。各プログラムにつき `C:\Windows\XtaCache` に数 MB の空き容量が必要です。
- **ARMv8.4 より前の CPU で 32 ビットプログラムを高速化しました。** Pixel 6 などで、特定のメモリアクセスによって毎秒最大 430,000 回発生していた処理の中断を解消しました。Douyin もこの影響を受けていました（[#627](https://github.com/everettjf/PocketNT/issues/627)）。
- **他のプログラムのウィンドウを読み取る処理** を修正しました。スクリーンリーダーなどが UI Automation 経由で各ウィンドウの情報を取得できます。以前は約 3 回に 1 回失敗し、Soda Music など問い合わせ元のプログラムまで終了することがありました（[#627](https://github.com/everettjf/PocketNT/issues/627)）。
- **x64 プログラムが起動時にまれに終了する問題** を修正しました。スレッドの開始タイミングによって、x64 の状態を保存する領域が確保されないことがありました。
- **スレッドの多いプログラム** で、スレッド同士の待ち時間を短縮しました。
- **動く壁紙** が Lume などで使えるようになりました。デスクトップアイコンの背後にウィンドウを置いても、デスクトップが黒くなりません（[#508](https://github.com/everettjf/PocketNT/issues/508)）。
- **ウィンドウが自分自身を子ウィンドウに設定しようとした場合** はエラーを返すようにしました。以前は Windows 全体が巻き込まれ、PocketNT が終了していました（[#636](https://github.com/everettjf/PocketNT/issues/636)、[#639](https://github.com/everettjf/PocketNT/issues/639)）。
- **画面キーボードからの文字入力** を、キーを監視するプログラムにはキーボード配列に対応するキー操作としても伝えるようにしました。
- **キーボードの Esc キー** が Android の「戻る」として扱われないようにしました（[#620](https://github.com/everettjf/PocketNT/issues/620)）。
- **コンピューター名** を変更できるようになりました。PowerShell の `Rename-Computer` などで変更すると、次回の起動から反映されます（[#618](https://github.com/everettjf/PocketNT/issues/618)）。
- **問題報告フォーム** をブラウザーで開くようにしました。GitHub アプリでは質問項目が表示されないためです（[#566](https://github.com/everettjf/PocketNT/issues/566)）。
- **多数のスレッドを作成する 32 ビットプログラム** で、約 1,800 個のスレッドを作成したところでメモリが不足する問題を修正しました。asidko による変更（[#579](https://github.com/everettjf/PocketNT/pull/579)）。
- **ソケットを閉じる処理** が、別のスレッドがそのソケットで待機していても完了するようになりました。asidko による変更（[#588](https://github.com/everettjf/PocketNT/pull/588)）。
- **スクロールとウィンドウ移動時の描画** を修正しました。端に古い文字が帯状に残る、ドラッグ中に画面がずれる、画面より大きいウィンドウの背景が欠ける、といった問題を解消しました（[#440](https://github.com/everettjf/PocketNT/issues/440)）。asidko による変更（[#589](https://github.com/everettjf/PocketNT/pull/589)、[#553](https://github.com/everettjf/PocketNT/pull/553)、[#550](https://github.com/everettjf/PocketNT/pull/550)）。
- **メニュー** がダークテーマに対応し、項目の横に大きな画像も収まるようになりました。メニューを開いている間もタイマーが動作します。asidko による変更（[#586](https://github.com/everettjf/PocketNT/pull/586)、[#558](https://github.com/everettjf/PocketNT/pull/558)）。
- **タスクマネージャーに GPU 情報** を追加しました。GPU メモリと推定使用率のほか、端末のメモリの使用内訳も確認できます。プログラム起動時の処理も軽くしました。BunnHack による変更（[#655](https://github.com/everettjf/PocketNT/pull/655)）。
- **PC と同じキーを備えたキーボード** をメニューの「PC キーボード」から開けます。Ctrl、Alt、Win、F1～F12、ショートカット、クリップボード履歴を使えます。自動で開くキーボードは従来どおり Android のものです。felix021 による変更（[#531](https://github.com/everettjf/PocketNT/pull/531)）。
- **縦向きと横向きで別々に表示設定を保存** します。「ディスプレイ」→「入力時のデスクトップの高さ」で、入力中にデスクトップの下端をキーボードの上に合わせられます。felix021 による変更（[#530](https://github.com/everettjf/PocketNT/pull/530)）。
- **横向き表示で左右に余白** を設けられます。画面の端にカメラや丸い角がある端末向けの設定で、「ディスプレイ」から有効にできます。初期設定ではオフです。felix021 による変更（[#527](https://github.com/everettjf/PocketNT/pull/527)）。
- **USB 接続の CD・DVD ドライブ** を、接続中にメニューから E: ドライブとして利用できます。BaranBey1331 による変更（[#125](https://github.com/everettjf/PocketNT/pull/125)）。上流の開発チームは該当ドライブを所有しておらず、この時点では未検証です。動作報告を募集しています（[#124](https://github.com/everettjf/PocketNT/issues/124)）。
- **リモートデスクトップ** で、Android のキーボードから中国語を含む文字を入力できるようになりました。BIANper による変更（[#665](https://github.com/everettjf/PocketNT/pull/665)、[#670](https://github.com/everettjf/PocketNT/pull/670)）。
- **デスクトップアイコンの位置** を画面サイズごとに保存し、再起動後も復元します。アイコン同士が重ならないようにもしました（[#651](https://github.com/everettjf/PocketNT/issues/651)）。henryz78 による変更（[#671](https://github.com/everettjf/PocketNT/pull/671)）。
- **時計の横に収まらないアイコン** は Windows 11 と同様に矢印の中にまとめました。henryz78 による変更（[#669](https://github.com/everettjf/PocketNT/pull/669)）。
- **Direct3D プログラムで文字が欠ける問題** を、特定のテクスチャ形式に対応していない GPU で修正しました。asidko による変更（[#672](https://github.com/everettjf/PocketNT/pull/672)）。
- **Citrix Workspace** などの動作を改善しました。Windows 標準のフォルダーをそろえ、プログラムのサービスが起動を 2 分間妨げる問題を修正し、2 種類の問い合わせに対応しました。sinyuryuu による変更（[#674](https://github.com/everettjf/PocketNT/pull/674)、[#675](https://github.com/everettjf/PocketNT/pull/675)、[#676](https://github.com/everettjf/PocketNT/pull/676)、[#677](https://github.com/everettjf/PocketNT/pull/677)）。
- **OpenGL** のシェーダー内の無名構造体、符号付き 16 ビットのテクスチャ、ピクセル形式の総数の取得に対応しました（[#661](https://github.com/everettjf/PocketNT/issues/661)）。
- **32 ビットプログラム** がタスクバーの位置を毎回正しく取得できるようになりました。
- **ウィンドウ枠やタイトルを再描画する 2 種類の呼び出し** に対応しました（[#656](https://github.com/everettjf/PocketNT/issues/656)）。
- **開発者向け** に Vulkan ドライバーの実装が進みました。BaranBey1331 による変更（[#663](https://github.com/everettjf/PocketNT/pull/663)、[#374](https://github.com/everettjf/PocketNT/pull/374)）。まだウィンドウに画像を表示できないため、プログラムからは検出できません。
- **インストーラー** の最初と最後のページに余分な線が表示される問題を修正しました。asidko による変更（[#615](https://github.com/everettjf/PocketNT/pull/615)）。
- **ログオン中のユーザーを問い合わせるプログラム** にエラー 0x80070520 が返る問題を修正しました。asidko による変更（[#593](https://github.com/everettjf/PocketNT/pull/593)）。
- **プログラムのサービスがクラッシュした場合** に、プログラムが無期限に待ち続けないようエラーを返します。asidko による変更（[#616](https://github.com/everettjf/PocketNT/pull/616)）。
- **デバイスマネージャー** にデバイス一覧が再び表示されるようになりました（[#568](https://github.com/everettjf/PocketNT/issues/568)）。`pnputil` やデバイスを検索するプログラムからも同じ一覧を取得できます。asidko による変更（[#551](https://github.com/everettjf/PocketNT/pull/551)、[#599](https://github.com/everettjf/PocketNT/pull/599)）。
- **終了したプログラムの実行時間情報** を保持し、PowerShell などから取得できるようにしました。asidko による変更（[#596](https://github.com/everettjf/PocketNT/pull/596)）。
- **起動直後のスレッドに呼び出しをキュー登録するとクラッシュする問題** を修正しました。asidko による変更（[#603](https://github.com/everettjf/PocketNT/pull/603)）。
- **半透明のウィンドウ** の処理時間が省電力コアで半分になりました（[#557](https://github.com/everettjf/PocketNT/pull/557)）。また、プログラムからの複数の問い合わせに正しい応答を返すようにしました（[#561](https://github.com/everettjf/PocketNT/pull/561)、[#562](https://github.com/everettjf/PocketNT/pull/562)、[#563](https://github.com/everettjf/PocketNT/pull/563)、[#569](https://github.com/everettjf/PocketNT/pull/569)、[#570](https://github.com/everettjf/PocketNT/pull/570)、[#571](https://github.com/everettjf/PocketNT/pull/571)、[#572](https://github.com/everettjf/PocketNT/pull/572)）。BaranBey1331 による変更です。
- **コードを生成する 32 ビットプログラム** がメモリ保護属性 0x60000080 を指定しても、要求が拒否されなくなりました（[#610](https://github.com/everettjf/PocketNT/issues/610)）。

## 0.3.1

- **Direct3D 11 で描画するプログラムの画面の乱れ** を修正しました。OpenTTD などで、ウィンドウの幅が 8 の倍数でないときに画像がずれる問題が、すべての端末で発生していました（[#611](https://github.com/everettjf/PocketNT/issues/611)）。

## 0.3.0

- **OpenGL 3.3 までの描画** を、ARM64、x64、32 ビットの各プログラムで端末の GPU を使って行えるようになりました。Windows 標準の OpenGL は 1.1 までですが、多くのゲームや 3D プログラムがそれより新しいバージョンを必要とします。SuperTuxKart、Luanti、Teeworlds、mGBA が動作します（[#310](https://github.com/everettjf/PocketNT/issues/310)、[#311](https://github.com/everettjf/PocketNT/issues/311)、[#332](https://github.com/everettjf/PocketNT/issues/332)、[#303](https://github.com/everettjf/PocketNT/issues/303)）。
- **ゲームコントローラー** に対応しました（[#353](https://github.com/everettjf/PocketNT/issues/353)）。端末に Bluetooth または USB で接続したコントローラーを、Windows では Xbox 360 コントローラーとして認識します。XInput、DirectInput、Raw Input を使うゲームで最大 4 台を接続でき、振動機能やプレイ中の接続・取り外しにも対応します。
- **Mali GPU での Direct3D 11** を修正しました。ジオメトリシェーダーを使った画像が正しく描画され、プログラムが独自に指定した平面でのクリッピング（クリップ距離）も機能します。
- **起動時にネットワークの有無を確認するプログラム** に対して、Windows 起動直後の 1 秒間に誤って「接続なし」と応答する問題を修正しました。
- **更新後にデスクトップが黒いままになる、またはタスクバーが表示されない問題** を修正しました。以前はアプリをいったん離れて戻るまで復旧しないことがありました。
- **回転した文字** が左から右へ横書きされる問題を修正しました。グラフの軸や MetaTrader 5 の 90 度回転したラベルなどが対象です。
- **表示前に最大化されたウィンドウ** が、画面の隅に細い帯状に表示される問題を修正しました（[#512](https://github.com/everettjf/PocketNT/issues/512)）。VEGAS Pro などで発生し、最大化を解除しても元のサイズに戻りませんでした。
- **プログラムが応答しなくなってもタスクバーは動作を続けます。** asidko による変更（[#534](https://github.com/everettjf/PocketNT/pull/534)）。
- **インストーラーが削除したサービスを再インストール** する際に、Windows の再起動が不要になりました。asidko による変更（[#545](https://github.com/everettjf/PocketNT/pull/545)）。
- **タスクマネージャーが毎回開くようになりました。** 以前はウィンドウが表示される前に終了することが多く、一度発生すると Windows を再起動するまで起動できませんでした。asidko による変更（[#585](https://github.com/everettjf/PocketNT/pull/585)、[#591](https://github.com/everettjf/PocketNT/pull/591)）。
- **Steam** の起動時に MSVCR120.dll などのファイルが見つからないと表示される問題を修正しました（[#449](https://github.com/everettjf/PocketNT/issues/449)）。高 DPI の画面でもサインイン画面全体を表示でき（[#451](https://github.com/everettjf/PocketNT/issues/451)）、その画面を閉じると Steam が終了して再起動できるようになりました。asidko による変更（[#576](https://github.com/everettjf/PocketNT/pull/576)、[#578](https://github.com/everettjf/PocketNT/pull/578)、[#580](https://github.com/everettjf/PocketNT/pull/580)）。
- **Office 2016 をインストールし、Word 2016 を開けるようになりました。** 他のバージョンと同じく編集にはライセンス認証が必要で、PocketNT では認証できません。asidko による変更（[#556](https://github.com/everettjf/PocketNT/pull/556)、[#573](https://github.com/everettjf/PocketNT/pull/573)、[#584](https://github.com/everettjf/PocketNT/pull/584)）。
- **デスクトップアイコン** がファイルの追加や削除に合わせて更新され、F5 キーを押す必要がなくなりました。asidko による変更（[#595](https://github.com/everettjf/PocketNT/pull/595)）。
- **メッセージが表示されるとメニューが閉じる** ようになり、メッセージが隠れなくなりました。asidko による変更（[#590](https://github.com/everettjf/PocketNT/pull/590)）。
- **Windows の RPC サービス** が、呼び出しの途中でプログラムを閉じても終了しなくなりました。asidko による変更（[#587](https://github.com/everettjf/PocketNT/pull/587)）。

## 0.2.13

- **タスクマネージャーに CPU 使用率** がシステム全体とプログラムごとに表示されるようになりました。以前は実行中のプログラムによって 0% と表示されることがよくありました（[#238](https://github.com/everettjf/PocketNT/issues/238)）。
- **メモリ使用量を削減しました**（[#517](https://github.com/everettjf/PocketNT/issues/517)）。従来は各プロセスがレジストリ全体の一覧を保持し、起動のたびに Windows のインストール以降の変更をすべて読み込んでいました。多数のプログラムをインストールした環境で、小さなプロセスが専有するメモリは 35 MB から 8 MB に、起動時間は半分になりました。
- **Mali GPU での Direct3D 11** で、GPU が出力した頂点データを再利用する描画（ストリーム出力）が欠ける問題を修正しました。
- **TongdaXin（通达信）** のサインイン画面が表示されるようになりました（[#518](https://github.com/everettjf/PocketNT/issues/518)）。Windows の表示を拡大すると各部の位置がずれるため、このプログラムを使う際はディスプレイ設定の「拡大率」を 100% にしてください。
- **ウィンドウ、画像、文字の描画** を高速化しました。特に画面への転送が速くなりました。BaranBey1331 による変更（[#522](https://github.com/everettjf/PocketNT/pull/522)、[#524](https://github.com/everettjf/PocketNT/pull/524)、[#526](https://github.com/everettjf/PocketNT/pull/526)）。
- **別のプログラムを一時停止状態で起動し、後から実行を再開するプログラム** が無期限に待ち続ける問題を修正しました。ランチャーなどが対象です。Azer-Tea による変更（[#528](https://github.com/everettjf/PocketNT/pull/528)）。
- **システムにデバッガーが接続されているかどうか** をプログラムから問い合わせられるようになりました。BaranBey1331 による変更（[#523](https://github.com/everettjf/PocketNT/pull/523)）。

## 0.2.12

- **Word、Excel、PowerPoint で文書を開いて閲覧・印刷** できるようになりました。Microsoft 365 Apps for enterprise の、ライセンス不要のビューアーモードを利用します。PocketNT では Windows のライセンスサービスが動作しないため、編集はできません。[インストール方法](https://github.com/everettjf/PocketNT/blob/main/docs/programs.md#microsoft-office)を参照してください。asidko による変更（[#480](https://github.com/everettjf/PocketNT/pull/480)）。
- **Windows の新しいウィンドウ機能を使うプログラム** でも、描画やスクロールができるものが増えました。`Windows.UI.Composition` の大半が動作し、`DispatcherQueue` を利用するプログラムがフリーズしなくなりました。上記と同じプルリクエストで asidko が対応しました。
- **外部画面** に PocketNT を全画面表示し、端末をタッチパッドとして使えるようになりました。縦横比が異なる画面に合わせて画像を拡大することもできます。KhanhNguyen9872 による変更（[#500](https://github.com/everettjf/PocketNT/pull/500)）。上流の開発チームには検証用の外部画面がなく、この時点では未検証です。
- **PowerShell が拡張子付きで入力したコマンド**（`cmd.exe` や `script.ps1` など）を見つけられるようになりました。`*.` などの検索パターンでも Windows と同じ名前が見つかります（[#514](https://github.com/everettjf/PocketNT/issues/514)）。
- **タスクの作成、一覧表示、削除** が `schtasks` や Office 2016 などのインストーラーから可能になりました。プログラムからの要求でタスクスケジューラが起動します（[#302](https://github.com/everettjf/PocketNT/issues/302)）。**指定時刻にタスクを実行する機能は未対応です。**
- **x64 および 32 ビットプログラムが応答しなくなる問題** を修正しました。アラインメントを満たさないアドレスで、一部のロック付き命令が正しく動作していませんでした。voersumohaymon-rgb による変更（[#516](https://github.com/everettjf/PocketNT/pull/516)）。
- **`whoami /groups` で管理者権限を確認するスクリプト** が、権限を正しく検出できるようになりました（[#442](https://github.com/everettjf/PocketNT/issues/442)）。
- **タスクバーに進捗を表示するインストーラー** が「Runtime error 229」で終了する問題を修正しました（[#511](https://github.com/everettjf/PocketNT/issues/511)）。
- **Weixin と Ren'Py が起動するようになりました。** 同じロックの二重取得と、プログラムのマニフェストで指定されるコードページに対応しました。BunnHack による変更（[#497](https://github.com/everettjf/PocketNT/pull/497)）。
- **開いた直後のウィンドウへの最初のクリック** が反映されるようになりました。また、2 つのスレッドが同じメモリを変更してもプログラムが終了しなくなりました。asidko による変更（[#487](https://github.com/everettjf/PocketNT/pull/487)）。
- **Direct3D** で、画像の一部をクリアすると、その後に描いた内容まで消える問題を修正しました。Adreno ドライバー 512.615 の 2 件の不具合にも回避策を加えました。asidko による変更（[#486](https://github.com/everettjf/PocketNT/pull/486)）。
- **ShareX のキャプチャ画面** を開く際に白くちらつく問題を修正しました。独自の画像を表示する他のウィンドウも同様です。
- **Google のアップデーター** など、子プロセスにパイプを渡すプログラムが接続を無期限に繰り返す問題を修正しました。
- **半透明の画像の描画** を高速化しました。BaranBey1331 による変更（[#513](https://github.com/everettjf/PocketNT/pull/513)）。
- **HarmonyOS 搭載タブレット** でデスクトップが表示されるまでの処理をさらに修正しました（[#471](https://github.com/everettjf/PocketNT/issues/471)）。BaranBey1331 による変更（[#490](https://github.com/everettjf/PocketNT/pull/490)）。同氏により、システム、優先度、ファイルに関するプログラムからの問い合わせにも、より多く対応しました（[#492](https://github.com/everettjf/PocketNT/pull/492)、[#493](https://github.com/everettjf/PocketNT/pull/493)、[#494](https://github.com/everettjf/PocketNT/pull/494)）。
- **未解決の問題** として、タスクマネージャーの CPU 使用率は引き続き 0% と表示されます（[#238](https://github.com/everettjf/PocketNT/issues/238)）。システムから正しい値を取得できていますが、表示に反映されない原因はまだ分かっていません。

## 0.2.11

- **x64 および 32 ビットプログラムがアクセス違反（0xC0000005）で不規則に終了する問題** を修正しました。実行中にコードを生成するプログラムなどで、変換済みコードを含むメモリに複数のスレッドが同時に書き込むと、いずれかの書き込みが拒否されていました（[#416](https://github.com/everettjf/PocketNT/issues/416)）。
- **32 ビットプログラム用のコンポーネントを後から追加** できるようになりました。0.2.6 以降、英語版、中国語版、スペイン語版では「ダウンロードが完了しませんでした」というエラーが必ず発生していました（[#438](https://github.com/everettjf/PocketNT/issues/438)）。
- **Windows の更新サービスが起動と失敗を繰り返す端末で、起動時間を短縮しました。** 該当サービスは以後も無効のままになります。ringnow による変更（[#424](https://github.com/everettjf/PocketNT/pull/424)）。
- **Edge が新しいタブを開いた後に応答しなくなる問題** を修正しました。終了したばかりのプロセスにデータを渡す他のプログラムも対象です。sinyuryuu による変更（[#444](https://github.com/everettjf/PocketNT/pull/444)）。
- **ネットワーク接続の有無** がプログラムに正しく伝わるようになりました。以前は「接続なし」と通知され、通信を試みないプログラムがありました。ネットワークカードのハードウェアアドレスにも対応しました。sinyuryuu による変更（[#439](https://github.com/everettjf/PocketNT/pull/439)、[#419](https://github.com/everettjf/PocketNT/pull/419)）。
- **独自のタイトルバーを描画するウィンドウ** で、ドラッグ中に位置が飛ぶ問題と、バーをタップしただけでマウスをキャプチャしてしまう問題を修正しました。sinyuryuu による変更（[#420](https://github.com/everettjf/PocketNT/pull/420)）。
- **LINE でメッセージを送受信** できるようになりました。ユーザーの最終操作時刻や、ファイルがプロセスの実行ファイルかどうかをプログラムから確認できます。sinyuryuu による変更（[#415](https://github.com/everettjf/PocketNT/pull/415)、[#418](https://github.com/everettjf/PocketNT/pull/418)）。
- **すべてのキーを監視するプログラム**（`WH_KEYBOARD_LL`）が、自分のウィンドウに届いたキー入力を受け取れるようになりました。Android のキーボードからの入力も含み、リモートデスクトップやショートカットに必要な機能です。ringnow による変更（[#423](https://github.com/everettjf/PocketNT/pull/423)）。
- **アイドル時の負荷を軽減しました。** シグナルを待っているスレッドだけを起こすようにしました。ringnow による変更（[#425](https://github.com/everettjf/PocketNT/pull/425)）。
- **Windows 標準ドライバーに依存するサービス** が起動できるようになりました。ウィンドウのポインターを不正な方法で設定しようとすると、Windows と同様に拒否します。ringnow による変更（[#422](https://github.com/everettjf/PocketNT/pull/422)、[#421](https://github.com/everettjf/PocketNT/pull/421)）。
- **スタートメニューの検索結果からプログラムを開けるようになりました。** インストール直後のプログラムが一覧にあるのに、Enter キーを押すと Windows が見つけられないと表示することがありました。
- **PotPlayer の映像が緑色になる問題** を修正しました。デコーダーが出力する NV12 形式の画像をそのまま GPU に渡す他のプレーヤーも対象です（[#429](https://github.com/everettjf/PocketNT/issues/429)）。ウィンドウに合わせて引き伸ばさず、元のサイズで表示する指定も反映されます。
- **デバイスマネージャーとコンピューターの管理** がエラー 0xC015000F で終了せず、開くようになりました。一部のウィンドウに独自のスタイルを使う他のプログラムも同様です。デバイス一覧はまだ空のままです（[#450](https://github.com/everettjf/PocketNT/issues/450)）。
- **未解決の問題** として、タスクマネージャーの CPU 使用率はほとんどの場合 0% と表示されます（[#238](https://github.com/everettjf/PocketNT/issues/238)）。カウンターの値は修正され、他のプログラムは正しい値を読み取れます。タスクマネージャーの表示に反映されない原因はまだ不明です。
- **WordCraft などフレーム単位で描画するプログラム** が、最初のフレームを表示した後にフリーズする問題を修正しました（[#447](https://github.com/everettjf/PocketNT/issues/447)）。Android のキーボードからの入力も受け付けます。
- **ShareX で画面の一部をキャプチャ** できるようになりました。独自の画像を持たないウィンドウのタイトルバーが透明になる問題も修正しました（[#367](https://github.com/everettjf/PocketNT/issues/367)）。
- **ウェブページを開けるプログラムが増えました。** ブラウザーを選択していないときに、Windows に「open」という操作名でリンクを開くよう要求するとエラーになっていました。Geekbench 7 が結果を表示できなかった原因です（[#411](https://github.com/everettjf/PocketNT/issues/411)）。
- **Windows とプログラムのフォルダーの所有者** をシステムとして扱うようにしました。サービスのインストール前に所有者を調べるプログラムに対応し、Argus の特権サービスが動作します（[#435](https://github.com/everettjf/PocketNT/issues/435)）。
- **リストとテキストのスクロールバー** が表示されるようになりました。Windows の現行スタイルではスクロールバーの場所が空白になり、位置の問い合わせにも応答していなかったため、MetaTrader 5 などで正しくスクロールできませんでした（[#242](https://github.com/everettjf/PocketNT/issues/242)）。ダークテーマのプログラムではスクロールバーも暗くなります。
- **他のタスクバーで PocketNT のタスクバーを置き換える** 際のちらつきを解消しました（[#408](https://github.com/everettjf/PocketNT/issues/408)、[#452](https://github.com/everettjf/PocketNT/issues/452)）。置き換えたプログラムが終了すると元のタスクバーに戻ります。
- **ウィンドウを最小化したとき** に、画面下部に小さなタイトルバーが残らないようにしました（[#396](https://github.com/everettjf/PocketNT/issues/396)）。縦向きでもダイアログが画面内に収まるようにしました。
- **管理者として実行されているかどうか** を、スクリプトが一般的な方法（`fltmc`、`fsutil dirty query`、`reg query HKU\S-1-5-19`）で正しく判定できるようになりました。管理者権限なしで開始した場合も正しく判定できます（[#442](https://github.com/everettjf/PocketNT/issues/442)）。
- **スタートメニューから管理者権限なしで実行** できるようになりました。プログラムを長押しするか右クリックします（[#412](https://github.com/everettjf/PocketNT/issues/412)）。
- **Laragon で Apache と PHP が動作** し、ページを Edge で開けるようになりました（[#452](https://github.com/everettjf/PocketNT/issues/452)）。以前は処理待ちの通知が一度しか届かず、他の Lazarus 製プログラムと同様に起動後に停止することがありました。**Windows 版 Apache** が最初の要求にしか応答しない問題や、先に接続を確立したブラウザーを待ち続ける問題も修正しました。
- **x64 および 32 ビットプログラムが不規則に終了する問題** をさらに修正しました。Snapdragon 8+ Gen 1 や Dimensity 8000 などを搭載する Linux 5.10 の端末と、全端末での Telegram などの 32 ビットプログラムが対象です。asidko による変更（[#467](https://github.com/everettjf/PocketNT/pull/467)、[#465](https://github.com/everettjf/PocketNT/pull/465)）。
- **時計の横のアイコン** を再び表示できるようにしました。以前は KeePassXC や Steam など、ウィンドウを閉じた後も常駐するプログラムを操作できず、通知も表示されませんでした（[#457](https://github.com/everettjf/PocketNT/issues/457)）。asidko による変更（[#460](https://github.com/everettjf/PocketNT/pull/460)）で、長時間の監視でも CPU カウンターが正しい値を保つようになりました。
- **Telegram のインストーラー** など、新しい Inno Setup で作成したインストーラーが開くようになりました。asidko による変更（[#462](https://github.com/everettjf/PocketNT/pull/462)）。
- **C: と D: の間でファイルを移動** できるようになり、**32 ビットプログラムから `.msi` ファイルを開ける** ようになりました。asidko による変更（[#459](https://github.com/everettjf/PocketNT/pull/459)、[#470](https://github.com/everettjf/PocketNT/pull/470)）。
- **独自のタスクバーを表示するプログラムが終了すると、PocketNT のタスクバーが領域を再確保** するようになりました（[#408](https://github.com/everettjf/PocketNT/issues/408)）。asidko による変更（[#466](https://github.com/everettjf/PocketNT/pull/466)）。
- **「マウスとトラックパッドを Windows 専用にする」設定でのポインターのちらつき** を修正しました。一部の端末でマウスのキャプチャと解除を繰り返していました（[#468](https://github.com/everettjf/PocketNT/issues/468)）。
- **終了した Windows サービスのためにデスクトップが 1 分間待たされる問題** を修正しました。Exynos 850 搭載端末では、起動するたびにアカウントサービスが終了していました（[#461](https://github.com/everettjf/PocketNT/issues/461)）。サービスが終了する原因はまだ分かっていません。
- **HarmonyOS 搭載タブレット** で、デスクトップが表示される前に Windows が終了する問題に対処しました。Android 側が Windows のシステムコールに直接応答しているとみられるため、PocketNT で別の経路を使います（[#471](https://github.com/everettjf/PocketNT/issues/471)）。上流の開発チームには実機がないため、どこまで動作するかの報告を募集しています。
- **アイコンをフルカラー表示** するようにしました。Everything や Huorong などが同じアイコンを 16 色、256 色、フルカラーで用意している場合に、輪郭の粗い 16 色版が選ばれていました（[#440](https://github.com/everettjf/PocketNT/issues/440)）。
- **ポインターのサイズ** を変更できるようになりました。マウスを有効にした状態でメニューの「その他」→「ポインターのサイズ」を開くと、50～150% の範囲で設定できます（[#308](https://github.com/everettjf/PocketNT/issues/308)）。
- **レポートの作成時間を短縮しました。** 長いログを解析する速度が約 20 倍になりました（[#430](https://github.com/everettjf/PocketNT/issues/430)）。
- **Windows 標準の転送サービス（BITS）を使用するインストーラー** は、2 分間待たずにすぐに応答を受け取り、自力で処理を続行できるようになりました。BITS へのダウンロードの追加は未対応です。Office のクイック実行（Click-to-Run）では Office 全体をダウンロードして展開できますが、ライセンスサービスが動作し続けないため、インストールを完了できません（[#280](https://github.com/everettjf/PocketNT/issues/280)、[#414](https://github.com/everettjf/PocketNT/issues/414)）。
- **タイ語訳** を改善しました。Thakonkert による変更（[#426](https://github.com/everettjf/PocketNT/pull/426)）。

## 0.2.10

- **「PocketNT について」** をメニューの「その他」の末尾と「ヘルプとフィードバック」に追加しました。バージョン、ウェブサイト、ソースコード、ライセンスを確認できます。
- **新しいバージョンの案内** が、更新するまでメニューに残るようになりました。以前は「後で」や「このバージョンをスキップ」を選ぶと表示されなくなっていました。「その他」→「新しいバージョンを確認」からすぐに確認できます。
- **GitHub のスターをお願いする案内** が、デスクトップを 3 回起動するとメニューに表示されます。閉じると「その他」の末尾の 1 行だけになり、スターを付けると以降は表示されません。
- **問題報告を改善しました。** 「問題を報告」で、GitHub のタイトルに使う短い説明を入力できます。バージョンと端末名に加え、Windows の言語も自動入力します。
- **Linux 4.7 より前の端末**（Moto G5S Plus など、[#287](https://github.com/everettjf/PocketNT/issues/287)）で、0.2.9 により「Illegal instruction」を解消した後も「sigaltstack: Invalid argument」で Windows が停止する問題に対処しました。該当する Linux 機能を無効にした環境でウィンドウのテストに合格しました。上流の開発チームには実機がないため、どこまで起動するかの報告を募集しています。
- **古い Delphi 製プログラム** など、Unicode 以外の文字列を使って Windows 標準のコントロールを拡張するプログラムで、文字化けやクラッシュが発生する問題を修正しました。**Dev-C++** が開くようになりました（[#396](https://github.com/everettjf/PocketNT/issues/396)）。
- **DDE を使うプログラム** が起動時にクラッシュする問題を修正しました。Dev-C++ も対象です。
- **32 ビットの .NET Framework プログラムがインターネットに接続** できるようになりました。以前は HTTPS 接続がすべて失敗し、ダウンロードが必要なインストーラーやプログラムが先に進めませんでした。
- **Windows の新しい暗号化基盤 CNG での鍵と署名** に対応しました。以前は鍵の作成や読み込み時にエラー 0x800706d9 が発生していました。
- **Visual Studio 2026 を C++ ツールと MFC を含めてインストールし、使用** できるようになりました。新しい MFC プログラムの作成、ビルド、起動を確認しました。デバッガーは未対応のため、現時点では「デバッグなしで開始」（Ctrl+F5）を使います。Visual Studio に対応するため、プログラム専用のレジストリファイル、文字列や画像だけを含む別アーキテクチャのライブラリの読み込み、名前付きパイプの列挙に対応しました。
- **「32 ビットを優先」を指定した .NET Framework プログラム** が起動するようになりました。Visual Studio で新規作成する際によく使われる既定の設定で、これまでは何も表示されずにすぐ終了していました。
- **Discord** の ARM64 版と x64 版で、インストールからサインイン画面の表示まで動作を確認しました（[#342](https://github.com/everettjf/PocketNT/issues/342)）。同じ Squirrel インストーラーを使う他のプログラムや、クラッシュレポーターが終了しなかった Electron 製プログラムにも有効な修正です。
- **インストーラーが途中で停止する問題** を修正しました。パイプを通る長いメッセージが一部しか届かないことがあり、Windows SDK のインストーラーで発生していました。WiX 製の他のインストーラーにも影響していた可能性があります。
- **Direct2D で描画した文字が欠ける問題** を修正しました。複数のサイズで大量の文字を描画すると、Pixel 10 など PowerVR GPU 搭載端末で一部の文字が表示されませんでした。他の端末でも起きていた可能性があります。
- **COM コンポーネントを登録せずに同梱するプログラム** が、マニフェストを使ってそのコンポーネントを見つけられるようになりました。
- **独自のタイトルバーを備えたプログラム** を最大化しても、タスクバーの下に隠れなくなりました。MFC 独自の外観を使ったボタンも描画されます。
- **枠がなく一部が透明なウィンドウ** で、何も描かれていない領域が白い四角にならず、背景が透けるようになりました。ドックやツールヒントなどが対象です。
- **2 本指でのズーム** を「ディスプレイ」で無効にすると、トラックパッドモードでもズームしなくなりました（[#396](https://github.com/everettjf/PocketNT/issues/396)）。

## 0.2.9

0.2.5 以降に寄せられた報告をもとに、多くの不具合を修正しました。

- **スタートメニューの操作が軽快になりました**（[#380](https://github.com/everettjf/PocketNT/issues/380)）。指を離した後もリストが慣性でスクロールし、タップが確実に反映されます。新しいプログラムは「最近追加されたもの」にまとまり（[#67](https://github.com/everettjf/PocketNT/issues/67)）、長押しでデスクトップに追加できます（[#388](https://github.com/everettjf/PocketNT/issues/388)）。エクスプローラーではファイルやプログラムのメニューに「スタートにピン留めする」を追加しました。
- **メモリ使用量を削減しました。** これまで、プログラムが作成するアイコン 1 個につき最大 768 KB がプログラムの終了まで解放されませんでした。デスクトップ自体のメモリ使用量は約 30 MB 減り、エクスプローラーなどアイコンの多いプログラムでもメモリ使用量が増え続けなくなりました。Android が Windows を強制終了する問題の軽減が見込まれます（[#6](https://github.com/everettjf/PocketNT/issues/6)、[#79](https://github.com/everettjf/PocketNT/issues/79)、[#94](https://github.com/everettjf/PocketNT/issues/94)、[#99](https://github.com/everettjf/PocketNT/issues/99)、[#150](https://github.com/everettjf/PocketNT/issues/150)、[#343](https://github.com/everettjf/PocketNT/issues/343)、[#365](https://github.com/everettjf/PocketNT/issues/365)）。
- **セットアップが停止した手順と理由** を表示し、レポートにも記録します。Android がセットアップを終了させた場合も対象です（[#276](https://github.com/everettjf/PocketNT/issues/276)、[#314](https://github.com/everettjf/PocketNT/issues/314)、[#331](https://github.com/everettjf/PocketNT/issues/331)、[#386](https://github.com/everettjf/PocketNT/issues/386)）。
- **古い Linux を使う端末** で、Windows 起動時に「Illegal instruction」で停止する問題に対処しました。Android 10 や 11 の端末の多くが対象で、0.2.6 では解消できていませんでした（[#330](https://github.com/everettjf/PocketNT/issues/330)、[#393](https://github.com/everettjf/PocketNT/issues/393)、[#287](https://github.com/everettjf/PocketNT/issues/287)、[#331](https://github.com/everettjf/PocketNT/issues/331)）。上流の開発チームには実機がないため、デスクトップが表示されるかの報告を募集しています。
- **横向き、縦向き、端末の向きに合わせる** の 3 通りから「ディスプレイ」で選択できるようになりました（[#378](https://github.com/everettjf/PocketNT/issues/378)）。
- **最大化したウィンドウが画面全体を覆うようになりました。** 画面の角が丸い端末でも、端にデスクトップが帯状に見えず、ウィンドウの色で塗りつぶされます（[#366](https://github.com/everettjf/PocketNT/issues/366)）。**サイズ変更時のウィンドウのちらつき** も解消しました（[#262](https://github.com/everettjf/PocketNT/issues/262)、[#245](https://github.com/everettjf/PocketNT/issues/245)）。
- **マウスホイールで行単位のスクロール** ができるようになりました。以前は画面単位で移動していました。プログラムが指定した行数も反映されます（[#67](https://github.com/everettjf/PocketNT/issues/67)）。
- **指での描画** は、ペイントソフトなどでポインターが十字、ペン、ブラシのときにすぐ始まります。それ以外ではスクロールします。
- **ゲーム向けの画面キー** を追加しました。キーを 1 つずつ選び、サイズと配置を調整できます。[@voersumohaymon-rgb](https://github.com/voersumohaymon-rgb) による変更（[#383](https://github.com/everettjf/PocketNT/pull/383)）。
- **Android のアプリ一覧に「スタート」を表示** する設定を追加しました。[@juliogiraldo](https://github.com/juliogiraldo) による変更（[#387](https://github.com/everettjf/PocketNT/pull/387)）。有効にしない限り、アイコンは 1 つのままです。
- **ビデオメモリの容量** を端末のメモリに応じて 512 MB～1 GB の専用メモリとしてゲームに通知します。以前は専用メモリなしと通知し、DirectDraw では 32 MB と報告していました（[#250](https://github.com/everettjf/PocketNT/issues/250)）。
- **ブラウザーを内蔵した 32 ビットプログラム** が、「応答なし」と表示しないよう Windows に要求したところで停止する問題を修正しました（[#381](https://github.com/everettjf/PocketNT/issues/381)）。[@voersumohaymon-rgb](https://github.com/voersumohaymon-rgb) による変更（[#384](https://github.com/everettjf/PocketNT/pull/384)）。
- **誤ったメモリアドレスを Windows に渡したプログラム** が終了せず、PC と同じくエラーを受け取るようになりました。[@voersumohaymon-rgb](https://github.com/voersumohaymon-rgb) による変更（[#391](https://github.com/everettjf/PocketNT/pull/391)）。また、Windows が最初に読み込むライブラリを既知の名前で要求したときに取得できるようになりました。こちらも [@voersumohaymon-rgb](https://github.com/voersumohaymon-rgb) による変更です（[#389](https://github.com/everettjf/PocketNT/pull/389)）。
- **ユーザー単位で AppData にインストールしたプログラム** の 2 回目以降の起動が速くなりました。[@BunnHack](https://github.com/BunnHack) による変更（[#395](https://github.com/everettjf/PocketNT/pull/395)）。
- **ONLYOFFICE と ShareX** の x64 版がテストで動作しました。ShareX はインストーラーも含みます（[#361](https://github.com/everettjf/PocketNT/issues/361)、[#367](https://github.com/everettjf/PocketNT/issues/367)）。
- **GPU を利用できる端末を増やしました。** 上流の開発チームは以下の端末を所有していないため、動作報告を募集しています。
  - Huawei の Maleoon や一部の Mali など、従来の方式でドライバーがメモリを共有できない場合に、PocketNT が Android 標準のバッファーを試すようになりました（[#146](https://github.com/everettjf/PocketNT/issues/146)、[#111](https://github.com/everettjf/PocketNT/issues/111)、[#294](https://github.com/everettjf/PocketNT/issues/294)、[#300](https://github.com/everettjf/PocketNT/issues/300)）。
  - 新しいドライバーを使う Adreno 610 に対応しました。[@voersumohaymon-rgb](https://github.com/voersumohaymon-rgb) による変更（[#385](https://github.com/everettjf/PocketNT/pull/385)、[#382](https://github.com/everettjf/PocketNT/issues/382)）。Adreno 619 などの近い機種でも改善する可能性があります（[#108](https://github.com/everettjf/PocketNT/issues/108)）。
  - Mali でページが白くなる原因の候補に、もう 1 つ対処しました（[#148](https://github.com/everettjf/PocketNT/issues/148)）。
- **未解決の問題** として、タスクマネージャーの CPU 使用率がほとんどの場合 0% と表示されます（[#13](https://github.com/everettjf/PocketNT/issues/13)、[#89](https://github.com/everettjf/PocketNT/issues/89)、[#238](https://github.com/everettjf/PocketNT/issues/238)）。カウンターは Windows 11 26H2 が期待する応答を返すようになりましたが、他にも原因が残っています。

## 0.2.8

- **不安定な回線での Windows のダウンロード** を改善しました。速度を表示し、インターネット未接続、サーバー無応答、回線の不安定さを区別して案内します。再試行を続ける時間を 3 分から 30 分に延ばし、回線が復旧するとすぐに再開します。「再試行」から手動ですぐにやり直すこともできます。Wi-Fi が切断された場合は、料金が発生する可能性のある回線で続ける前に確認します。
- **「プログラムを入手」** にも同じ案内を加え、初回の失敗時には自動でやり直すほか、「再試行」も選べるようにしました。32 ビットプログラム用コンポーネントのダウンロード時も回線の復旧を長く待ち、「Stream closed」で終了しなくなりました。
- **Android のアプリ一覧のアイコンを 1 つにしました。** 2 つ目の「スタート」は自動で追加されません。PocketNT のアイコンを長押しするか、メニューで「スタートをホーム画面に追加」を選びます。
- **「Windows を再インストール」** を選ぶと数秒後にアプリが終了する、0.2.7 で発生した問題を修正しました。
- **画面左端のハンドル** は Windows の起動中に表示されなくなりました。メニューボタンのあるタスクバーが表示されない場合だけ現れます。

## 0.2.7

- **Android が Windows を終了させた場合** に、PocketNT がその理由を表示します。「対処方法」から、その端末で役立つ設定を開けます（[#6](https://github.com/everettjf/PocketNT/issues/6)、[#94](https://github.com/everettjf/PocketNT/issues/94)、[#99](https://github.com/everettjf/PocketNT/issues/99)、[#343](https://github.com/everettjf/PocketNT/issues/343)）。「ヘルプとフィードバック」からも開けます。
- **「cannot map the session」で Windows が起動しなかったタブレット**（[#259](https://github.com/everettjf/PocketNT/issues/259)、[#340](https://github.com/everettjf/PocketNT/issues/340)）向けに、PocketNT がメモリの空き領域を探すようになりました。上流の開発チームには該当するタブレットがないため、動作報告を募集しています。
- **Google Play プロテクト** が一部の端末でアプリをブロックしていたため、アプリをインストールする権限を削除しました。「更新」を選ぶとブラウザーでダウンロードページを開きます。対応方法と確認事項は[ドキュメント](https://pocketnt.com/docs/use#when-google-play-protect-warns)に記載しています。
- **メニューを整理し**、よく使う 6 項目をタイルで、残りをその下に表示します。画面上にキーボード用ボタンを配置でき、「Android の『戻る』でキーボードを開く」を使えばボタンなしでも開けます。「プログラムを入手」では最新版をインストールします。[@Alihkhawaher](https://github.com/Alihkhawaher) による変更（[#356](https://github.com/everettjf/PocketNT/pull/356)）。
- **PowerShell などの .NET 製プログラム使用時の発熱** を抑えました。待機中でも起動から 10 秒後に CPU コアを 1 つ使い続ける問題を、[@Alihkhawaher](https://github.com/Alihkhawaher) が発見し修正しました（[#369](https://github.com/everettjf/PocketNT/pull/369)）。
- **多数のプログラムがインストールされた環境での起動を高速化しました。** LibreOffice と .NET の導入後、各プログラムは起動のたびに 86,000 件のレジストリ変更を読み込んでいました。必要な変更だけを読むようにしました。
- **端末の CPU と GPU の名称** を、タスクマネージャー、デバイスマネージャー、ハードウェア情報を表示するプログラムで確認できます。[@gradenGnostic](https://github.com/gradenGnostic) による変更（[#335](https://github.com/everettjf/PocketNT/pull/335)）。
- **LINE が起動** してサインイン画面まで進みます（[#252](https://github.com/everettjf/PocketNT/issues/252)）。x64 プログラムで奇数アドレスのメモリ読み書きが本来の何倍も遅くなる問題や、自身またはシステムのコードを変更すると終了することがある問題を修正しました。LINE 以外にも効果があります。
- **プログラムとタイトルバー** が Android のダークテーマ設定に従うようになりました（[#277](https://github.com/everettjf/PocketNT/issues/277)）。
- **ウィンドウが画面内に収まるようになりました。** 縦向きの画面より大きなウィンドウや、端末の回転後に一部が画面外に出たウィンドウのサイズと位置を調整します。
- **タイトルバーを独自に描画する 32 ビットプログラム**（SumatraPDF など）で、黒くなっていたタイトルバーが表示されます。
- **`msedge`** で「ファイル名を指定して実行」やスクリプトから Edge を起動できます。
- **2 本指のスクロールで意図せずズームする問題** を修正し、「ディスプレイ」からズームを無効にできるようにしました（[#358](https://github.com/everettjf/PocketNT/issues/358)）。仮想マウスのホイールの回転方向も修正しました（[#348](https://github.com/everettjf/PocketNT/issues/348)）。[@voersumohaymon-rgb](https://github.com/voersumohaymon-rgb) による変更（[#360](https://github.com/everettjf/PocketNT/pull/360)）。
- **Esc や Ctrl の並ぶキー列** が、Android の 3 ボタンナビゲーションを使用する端末でも、縦向きでキーボードの上に表示されるようになりました（[#357](https://github.com/everettjf/PocketNT/issues/357)）。
- メニューに **「空き容量を増やす」** を追加しました（[#320](https://github.com/everettjf/PocketNT/issues/320)）。
- **Visual C++ 2005 または 2008 を同梱するセットアップ** で必要な共有アセンブリに対応しました。[@voersumohaymon-rgb](https://github.com/voersumohaymon-rgb) による変更（[#359](https://github.com/everettjf/PocketNT/pull/359)）。
- **「プログラムを入手」のダウンロード** が回線の切断で中断しても、途中から再開できます。
- Vulkan 対応に向けて、端末の GPU でメモリ内に描画し、画像を読み戻せるようになりました。この時点ではプログラムから Vulkan で画像を表示することはできません。[@BaranBey1331](https://github.com/BaranBey1331) による変更（[#208](https://github.com/everettjf/PocketNT/pull/208)、[#316](https://github.com/everettjf/PocketNT/pull/316)、[#317](https://github.com/everettjf/PocketNT/pull/317)）。

## 0.2.6

- **Windows の対応言語に 17 言語を追加しました**（[#130](https://github.com/everettjf/PocketNT/issues/130)、[#204](https://github.com/everettjf/PocketNT/issues/204)）。アラビア語、中国語（繁体字）、チェコ語、オランダ語、フランス語、ドイツ語、イタリア語、日本語、韓国語、ポーランド語、ポルトガル語（ブラジル）、ルーマニア語、ロシア語、スペイン語、タイ語、トルコ語、ウクライナ語です。セットアップでは端末の言語を提案し、キーボード配列もその言語に合わせます。アラビア語ではウィンドウを右から左にレイアウトします。ドイツ語、日本語、アラビア語は詳しく、その他は簡易的に検証しました。問題があればご報告ください。スペイン語の追加は [@juliogiraldo](https://github.com/juliogiraldo) によるものです（[#270](https://github.com/everettjf/PocketNT/pull/270)）。
- **Claude Code、Codex、Grok Build、OpenCode、Visual Studio Code** をそれぞれのインストーラーで導入でき、アカウントなしで利用可能な範囲まで動作を確認しました。Zed も動作します（[#271](https://github.com/everettjf/PocketNT/issues/271)、[#286](https://github.com/everettjf/PocketNT/issues/286)）。
- **Steam** をインストールし、自動更新を経てサインイン画面まで進めるようになりました（[#141](https://github.com/everettjf/PocketNT/issues/141)、[#86](https://github.com/everettjf/PocketNT/issues/86)）。[@BaranBey1331](https://github.com/BaranBey1331) が `AcceptEx` のアドレスに同じ領域が使われていることを突き止めました（[#339](https://github.com/everettjf/PocketNT/issues/339)、[#344](https://github.com/everettjf/PocketNT/pull/344)）。サインインしていないため、ゲームは **未検証** です。**Google Chrome 公式インストーラー** も動作します。
- **途中で停止していたインストーラー** の動作を改善しました。.NET 10 SDK（[#253](https://github.com/everettjf/PocketNT/issues/253)、[#257](https://github.com/everettjf/PocketNT/issues/257)）、Codex、ディスクのシリアル番号を確認するもの（[#256](https://github.com/everettjf/PocketNT/issues/256)）、Office 2016 のようにレジストリの空き容量を問い合わせるもの（[#302](https://github.com/everettjf/PocketNT/issues/302)）が対象です。LINE（[#252](https://github.com/everettjf/PocketNT/issues/252)）などが署名を検証できるよう、Windows ファイルに署名が付くようになりました。この時点で PocketNT 上で Office 自体の起動は確認されていません。
- **x64 および x86 の .NET Framework プログラム** に必要なファイルをそろえました（[#256](https://github.com/everettjf/PocketNT/issues/256)）。
- **Telegram Desktop が起動** するようになりました（[#200](https://github.com/everettjf/PocketNT/issues/200)）。[@asidko](https://github.com/asidko) による変更（[#306](https://github.com/everettjf/PocketNT/pull/306)）。また、**MetaTrader 5** など保護機能のあるプログラムのインストールと実行にも対応しました（[#242](https://github.com/everettjf/PocketNT/issues/242)、[#288](https://github.com/everettjf/PocketNT/issues/288)）。こちらも [@asidko](https://github.com/asidko) による変更です（[#290](https://github.com/everettjf/PocketNT/pull/290)）。
- **Anki などブラウザーを内蔵するプログラム** が GPU で描画するようになりました（[#236](https://github.com/everettjf/PocketNT/issues/236)）。Direct3D 11 プログラムでデバイス間のテクスチャ共有と同期用フェンスを利用できます。
- **Mali GPU でページが白くなる問題**（[#148](https://github.com/everettjf/PocketNT/issues/148)、[#67](https://github.com/everettjf/PocketNT/issues/67)、[#182](https://github.com/everettjf/PocketNT/issues/182)）に対処しました。古いドライバーには簡易な方法で描画内容を渡し、起動時のチェックでは実際に画像を描画して結果を確認します。**起動時にドライバーがメッセージを出力する場合にも GPU を使用** できるようになりました（[#291](https://github.com/everettjf/PocketNT/issues/291)、[#234](https://github.com/everettjf/PocketNT/issues/234)、[#273](https://github.com/everettjf/PocketNT/issues/273)）。[@voersumohaymon-rgb](https://github.com/voersumohaymon-rgb) による変更（[#322](https://github.com/everettjf/PocketNT/pull/322)）。上流の開発チームには Mali 搭載端末がないため、動作報告を募集しています。
- **Adreno 610 で Windows の画面がタイル状に乱れる問題** を修正しました。該当タブレットで原因を究明した [@BunnHack](https://github.com/BunnHack) による変更です（[#338](https://github.com/everettjf/PocketNT/pull/338)）。
- **Linux 4.11 より前の端末でも PocketNT が起動** するようになりました（[#287](https://github.com/everettjf/PocketNT/issues/287)）。[@voersumohaymon-rgb](https://github.com/voersumohaymon-rgb) による変更（[#325](https://github.com/everettjf/PocketNT/pull/325)）。
- **プログラム内のリンクからブラウザーを開ける** ようになりました（[#230](https://github.com/everettjf/PocketNT/issues/230)、[#262](https://github.com/everettjf/PocketNT/issues/262)）。多くのプログラムのログインに必要な機能です。[@voersumohaymon-rgb](https://github.com/voersumohaymon-rgb) による変更（[#327](https://github.com/everettjf/PocketNT/pull/327)）。
- **Android のファイルマネージャーで Windows のファイルを開ける** ようになりました（[#244](https://github.com/everettjf/PocketNT/issues/244)）。Windows が起動していないときでも、ユーザーフォルダーと C: ドライブにアクセスできます。
- **古いゲーム** が、DirectDraw や Direct3D 9 でも画面を一般的な低解像度の 16 ビット色または 32 ビット色に切り替えられるようになりました（[#250](https://github.com/everettjf/PocketNT/issues/250)）。[@voersumohaymon-rgb](https://github.com/voersumohaymon-rgb) による変更（[#328](https://github.com/everettjf/PocketNT/pull/328)）。
- **「ディスプレイ」** に、処理性能が低い端末やゲーム向けの低解像度設定を追加しました。[@delusional-png](https://github.com/delusional-png) による変更（[#255](https://github.com/everettjf/PocketNT/pull/255)）。
- **ウィンドウの「×」ボタン** で Visual Studio Code など独自の枠を描画するプログラムを閉じられるようになりました（[#183](https://github.com/everettjf/PocketNT/issues/183)）。フローティングウィンドウの太い白枠も取り除きました。[@JamieJiami](https://github.com/JamieJiami) による変更（[#254](https://github.com/everettjf/PocketNT/pull/254)）。
- **「常にこのプログラムを使う」の選択** がテキストファイルでも保存されるようになりました（[#161](https://github.com/everettjf/PocketNT/issues/161)）。
- **ゲームでポインターが画面の左端や上端から中央に飛ぶ問題** を修正しました（[#263](https://github.com/everettjf/PocketNT/issues/263)）。[@voersumohaymon-rgb](https://github.com/voersumohaymon-rgb) による変更（[#323](https://github.com/everettjf/PocketNT/pull/323)）。
- **仮想マウス** で、静止したポインターから離れた位置をダブルタップすると、指の下にある項目が開きます。
- **ウェブページを内蔵するプログラム（WebView2）での文字入力** と、**Android のキーボードから入力した文字が画面の隅に残る問題** を [@juliogiraldo](https://github.com/juliogiraldo) が修正しました（[#265](https://github.com/everettjf/PocketNT/pull/265)、[#267](https://github.com/everettjf/PocketNT/pull/267)）。同氏が Samsung 端末でセットアップのボタンが画面内に収まるよう調整し（[#269](https://github.com/everettjf/PocketNT/pull/269)）、セットアップ直後にメニューを開けるようにし（[#266](https://github.com/everettjf/PocketNT/pull/266)）、共有メモリの安全性も向上させました（[#268](https://github.com/everettjf/PocketNT/pull/268)）。
- **Windows 起動直後にスタートメニューを開いても、閉じなくなりました。** 少し遅れて表示されるデスクトップアイコンが原因でした。
- **スタートメニューの検索** が地域設定に関係なく動作し、Android のキーボードが単語の後に空白を加えた場合にもプログラムを見つけられます。
- **ファイルの検索を高速化しました。** ファイルを開いて閉じるまでの時間が 5 分の 1～3 分の 1 短縮されました。[@felix021](https://github.com/felix021) による変更（[#279](https://github.com/everettjf/PocketNT/pull/279)）。
- **自身のコードを変更する x64 プログラム** が本来の速度で動作するようになりました。コンパイラーを内蔵するプログラムの多くが該当します。
- **プログラムが不要と指定したメモリ** は、Android 側でメモリが不足したときに返却されるようになりました。[@BaranBey1331](https://github.com/BaranBey1331) による変更（[#334](https://github.com/everettjf/PocketNT/pull/334)）。Windows の動作に不可欠なプロセスに関するログも分かりやすくしました（[#318](https://github.com/everettjf/PocketNT/pull/318)）。
- **サービス専用のセッション** を Windows と同様に設けました。[@JamieJiami](https://github.com/JamieJiami) による変更（[#249](https://github.com/everettjf/PocketNT/pull/249)）。プログラムがインストールしたサービスも自動で起動します。
- **32 ビットプログラム** が、開いているファイルを起動先のプログラムに引き渡せるようになりました。Windows の 32 ビット用コンポーネントは、どのウィンドウからでも追加できます（[#251](https://github.com/everettjf/PocketNT/issues/251)）。
- デバイスの列挙、通信相手の照会、ネットワークの変更待ち、接続の有無の確認に、Windows と同じ応答を返すようにしました。`netstat -o` も動作します。以前は問い合わせを繰り返し、CPU を使い続けるプログラムがありました。
- GPU からバッファーに書き込むゲームで映像の乱れを軽減しました。[@voersumohaymon-rgb](https://github.com/voersumohaymon-rgb) による変更（[#329](https://github.com/everettjf/PocketNT/pull/329)）。マニフェストに接頭辞付きで Windows 10 を指定したプログラムがその指定を認識できるようになりました。[@akhandagrwl-29](https://github.com/akhandagrwl-29) による変更（[#336](https://github.com/everettjf/PocketNT/pull/336)）。[@voersumohaymon-rgb](https://github.com/voersumohaymon-rgb) がディスクのテスト（[#326](https://github.com/everettjf/PocketNT/pull/326)）とプログラムのカウンターのテスト（[#324](https://github.com/everettjf/PocketNT/pull/324)）も追加しました。
- OpenGL 対応に向け、OpenGL 3.2 のシェーダーを変換できるようになり、`pntgl --gl32` でそのシェーダーを使って描画できます。プログラムからの利用はまだできません。[@BaranBey1331](https://github.com/BaranBey1331) による変更（[#333](https://github.com/everettjf/PocketNT/pull/333)）。
- **初のベンチマーク** として、ARM64、x64、32 ビットプログラムの実行速度を[ドキュメント](development.md#処理速度)に掲載しました。

インストール済みの Windows はそのまま使えます。「Windows を再インストール」を実行すると、署名、x64 版 .NET Framework、.NET 10 のインストーラーに必要なコンポーネントが追加されます。

## 0.2.5

- **32 ビットプログラム（x86）が動作** するようになりました。Windows 付属の変換機能を使い、32 ビットで作られた多くのインストーラーにも対応します。Firefox、7-Zip、Notepad++、WinMerge、VLC、SumatraPDF、PuTTY、MPC-HC、Python、Microsoft の Visual C++ ライブラリで検証しました（[#151](https://github.com/everettjf/PocketNT/issues/151)、[#177](https://github.com/everettjf/PocketNT/issues/177)）。端末の GPU を使った Direct3D、サウンド、ネットワークも利用できます。
- **Windows のインストール時に 32 ビット用コンポーネントも導入** されます。必要な容量は 1.1 GB です。インストール済みの Windows にはアプリの更新後に追加します。端末に Windows イメージが残っていれば自動で追加し、ない場合は約 3.5 GB のダウンロードが必要なため、PocketNT が先に確認します。
- **Android 10 と 11** に対応し、PocketNT の実行に Android 12 が必須ではなくなりました。上流の開発チームには該当バージョンの端末がないため、動作報告を募集しています。古い GPU ドライバーを搭載する端末が多く、GPU で処理できない描画は CPU が担当します。
- **ディスクイメージ（.iso）** を開くと、Windows と同様に E: ドライブにマウントされ、「取り出し」で解除できます。ファイルはイメージから直接読み取り、実行するプログラムだけを先にコピーするため、追加の空き容量はほとんど必要ありません。[@BaranBey1331](https://github.com/BaranBey1331) のコードを使用しています（[#124](https://github.com/everettjf/PocketNT/issues/124)、[#125](https://github.com/everettjf/PocketNT/pull/125)）。USB 接続の CD・DVD ドライブにはまだ対応していません。
- **Unity 製ゲームが数フレームでフリーズする問題** を修正しました（[#202](https://github.com/everettjf/PocketNT/issues/202)）。Direct3D が次のフレームを受け取るのを待つ他のプログラムも対象です。Daggerfall Unity で検証しました。
- **マウスで視点を動かすゲーム** に、Raw Input でマウスの移動量を伝えられるようになりました。
- **ゲームがマウスポインターをウィンドウ内に制限** できるようになりました。仮想マウスと「マウスとトラックパッドを Windows 専用にする」設定で機能します。[@voersumohaymon-rgb](https://github.com/voersumohaymon-rgb) による変更（[#233](https://github.com/everettjf/PocketNT/pull/233)）。
- **画像をウィンドウとして表示するランチャー** が白い長方形になる問題を修正しました（[#229](https://github.com/everettjf/PocketNT/issues/229)）。[@voersumohaymon-rgb](https://github.com/voersumohaymon-rgb) による変更（[#232](https://github.com/everettjf/PocketNT/pull/232)）。
- **MoreLogin が起動** するようになりました。プロセスの信頼レベルを取得できるようになり、Chromium の古いサンドボックスを使う他のプログラムも起動できる可能性があります（[#197](https://github.com/everettjf/PocketNT/issues/197)）。
- **コンソールをスクロールすると文字が重複したり化けたりする問題** を、メモリ内の画像をスクロールするプログラムで修正しました（[#220](https://github.com/everettjf/PocketNT/issues/220)）。[@voersumohaymon-rgb](https://github.com/voersumohaymon-rgb) のコードを使用しています（[#222](https://github.com/everettjf/PocketNT/pull/222)）。
- **HMCL などの Java プログラムが起動直後に終了する問題** を修正しました（[#223](https://github.com/everettjf/PocketNT/issues/223)）。Windows 標準ライブラリから CPU への問い合わせを Android が拒否する場合に、Windows と同じ応答を返します。Java から CPU のキャッシュ情報を取得でき、ウィンドウも閉じられるようになりました。OpenJDK 25 で検証しました。[@voersumohaymon-rgb](https://github.com/voersumohaymon-rgb) による変更（[#225](https://github.com/everettjf/PocketNT/pull/225)）。
- **デスクトップを PC 画面と同じ縦横比に設定** できます。「ディスプレイ」→「デスクトップの縦横比」から 16:9、16:10、4:3 を選択できます（[#224](https://github.com/everettjf/PocketNT/issues/224)）。[@voersumohaymon-rgb](https://github.com/voersumohaymon-rgb) による変更（[#226](https://github.com/everettjf/PocketNT/pull/226)）。
- **タスクマネージャーに CPU 使用率** を全体とプログラムごとに表示し（[#13](https://github.com/everettjf/PocketNT/issues/13)）、CPU のキャッシュ容量も表示するようになりました。
- **ウェブページを内蔵するプログラム（WebView2）** が動作します。ログインにウェブページを使うものなどが対象です。**Roblox Studio** はインストールと起動に成功し、ログイン画面まで確認しました。それ以降はアカウントが必要なため未検証です。x64 の実行可否を問い合わせるプログラムには、実行可能と応答します。
- **Windows と同時に起動するプログラム** が、レジストリ（`Run`）の指定どおりに起動するようになりました。タスクマネージャーで無効にされておらず、Android 側のプロセス数に余裕がある場合に限ります。
- **独自のデスクトップ環境 WinRust をインストールして実行** できるようになりました。タスクバー、スタートメニュー、ファイルマネージャーが動作します。ファイル検索に必要なタスクスケジューラには、この時点で PocketNT は未対応です。
- **画面の拡大率にどう対応するか** をプログラムの実行中に選択できるようになりました。多くのプログラムが行う操作ですが、従来は拡大率が 100% を超えると拒否されていました。
- **「管理者権限なしで実行」** を各プログラムのメニューに追加しました。ここでのアカウントは管理者ですが、管理者としての実行を拒否するプログラムがあるためです。プログラムから別のプログラムを権限なしで起動することもできます。
- **タスクバーがある間は左端のハンドルを隠す** ようになりました。タスクバーの三本線のボタンから同じメニューを開けます。全画面表示のプログラムや別のタスクバーを使うときは、カメラを避けた画面の端に薄い色でハンドルが再表示されます。
- **仮想マウスのポインターを大きく** しました。タブレットで見えにくかったためです。
- **文字をすばやくタップ** しても、タスクマネージャーやコントロールパネルなどで操作が無視されなくなりました（[#228](https://github.com/everettjf/PocketNT/issues/228)）。[@voersumohaymon-rgb](https://github.com/voersumohaymon-rgb) による変更（[#231](https://github.com/everettjf/PocketNT/pull/231)）。
- **ドライブ全体を開く操作** に対応しました。高速検索ツールやディスク使用量の内訳を表示するプログラムが利用する、全ファイルの一覧と変更ジャーナルを取得できます。
- Windows にディスプレイ情報を問い合わせるプログラム（`QueryDisplayConfig`）が、26H2 でも応答を受け取れるようになりました。
- **どのアーキテクチャ向けの .NET プログラムでもネットワークを利用** できるようになりました。32 ビット用コンポーネントの追加後に暗号化接続が失敗していました。
- フォルダーの一覧では `.` と `..` を最初に表示します。この順番を前提にするインストーラーが誤った場所にファイルをコピーしていました。
- **ライトテーマ** をアプリ、スタートメニュー、タスクバーに追加しました。「ディスプレイ」→「テーマ」から選択できます。指定しなければ Android の設定に従います。[@asidko](https://github.com/asidko) による変更（[#217](https://github.com/everettjf/PocketNT/pull/217)）。
- **アプリの対応言語に 20 言語を追加しました**（[#130](https://github.com/everettjf/PocketNT/issues/130)）。ベンガル語、チェコ語、オランダ語、フィリピノ語、フランス語、ドイツ語、ヒンディー語、インドネシア語、イタリア語、日本語、韓国語、マレー語、ポーランド語、ポルトガル語、ルーマニア語、ロシア語、タイ語、中国語（繁体字）、ウクライナ語、ベトナム語です。開発チームがすべての言語に堪能なわけではないため、不自然な表現があればご報告ください。
- **アプリをトルコ語に対応** させました（[#204](https://github.com/everettjf/PocketNT/issues/204)）。[@BaranBey1331](https://github.com/BaranBey1331) による変更（[#205](https://github.com/everettjf/PocketNT/pull/205)）。
- **プログラムの起動を高速化しました。** レジストリ内の名前をコピーせずに比較するようにしました。[@voersumohaymon-rgb](https://github.com/voersumohaymon-rgb) による変更（[#211](https://github.com/everettjf/PocketNT/pull/211)）。
- **「プログラムを取り出す」** で、`bin` フォルダーと同じ階層にあるファイルも含めてプログラム全体を取り出せるようになりました。Squirrel 製のインストーラーも開けます。Inno Setup 製の場合は、取り出せない理由を表示します。[@voersumohaymon-rgb](https://github.com/voersumohaymon-rgb) による変更（[#212](https://github.com/everettjf/PocketNT/pull/212)、[#201](https://github.com/everettjf/PocketNT/pull/201)）。
- **32 ビットプログラム用のコンポーネントを含むインストーラー（.msi）** が処理を続行できるようになりました。Node.js などが対象です。[@voersumohaymon-rgb](https://github.com/voersumohaymon-rgb) による変更（[#218](https://github.com/everettjf/PocketNT/pull/218)）。
- **DLL が見つからないときにその名前を表示** するようになりました。[@voersumohaymon-rgb](https://github.com/voersumohaymon-rgb) による変更（[#213](https://github.com/everettjf/PocketNT/pull/213)）。ログにも DLL 名と例外の発生箇所を記録します。[@BaranBey1331](https://github.com/BaranBey1331) による変更（[#210](https://github.com/everettjf/PocketNT/pull/210)）。
- 大量のクエリを発行する Direct3D 11 プログラムや、終了処理を行わないクエリを含むプログラムがフリーズしなくなりました。[@voersumohaymon-rgb](https://github.com/voersumohaymon-rgb) による変更（[#203](https://github.com/everettjf/PocketNT/pull/203)）。
- GPU プロセスが作成したパイプラインを次回の起動に備えて保存します。Samsung の Xclipse ではメモリの選択も高速化しました。[@BaranBey1331](https://github.com/BaranBey1331) による変更（[#216](https://github.com/everettjf/PocketNT/pull/216)）。
- Vulkan と OpenGL 対応に向けた初期実装を追加しました。Windows のテストプログラムが Vulkan で三角形を描き、バッファー、画像、フェンスを作成できます。`pntgl` では OpenGL ES で三角形を描画します。一般のプログラムからはまだ利用できません。[@BaranBey1331](https://github.com/BaranBey1331) による変更（[#206](https://github.com/everettjf/PocketNT/pull/206)、[#207](https://github.com/everettjf/PocketNT/pull/207)、[#185](https://github.com/everettjf/PocketNT/pull/185)）。

## 0.2.3

- **ARMv8.1 のアトミック命令に対応しない端末で高速化しました。** Snapdragon 680 や 685 搭載端末などが対象です。Windows が多用するこれらの命令を毎回カーネル経由で処理していましたが、PocketNT が独自のコードに置き換えるようにしました。Pixel で当該命令を利用できないようにして測定したところ、Windows のロック取得が約 40 倍高速になりました（[#154](https://github.com/everettjf/PocketNT/issues/154)）。更新後の初回起動には従来より時間がかかります。
- **「Installation directory must be on a local hard drive」と表示されるインストーラー（.msi）** で処理を続行できるようになりました（[#189](https://github.com/everettjf/PocketNT/issues/189)）。x64 版や ARM64 版のパッケージでも、この確認は内蔵の 32 ビットライブラリが行っていました。
- **スタートメニューのアイコン** が、拡大率 125% などの画面で透明部分まで黒く表示される問題を修正しました。
- **「サービス」などの Windows 管理コンソール** で、項目のプロパティを閉じたときにプログラムが終了する問題を修正しました。
- **Mali GPU 搭載端末で Edge のページが白くなる、または乱れる問題**（[#148](https://github.com/everettjf/PocketNT/issues/148)、[#182](https://github.com/everettjf/PocketNT/issues/182)）に対処しました。古いドライバー（r44 より前）の画像圧縮が原因と考え、圧縮せずに画像を保持するようにしました。上流の開発チームは該当する端末で検証できていないため、動作報告を募集しています。
- **Edge のウィンドウのサイズ変更後に太い黒枠が残る問題** を修正しました（[#43](https://github.com/everettjf/PocketNT/issues/43)）。
- **デスクトップアイコンがウィンドウの手前に重なり、クリックを奪う問題** を修正しました。デスクトップが二重に起動したときにまれに発生していました。
- Windows と同様に、x64 プログラムにはプロセッサーが x64 であると通知します。以前は 32 ビットと誤認するインストーラーがありました。[@voersumohaymon-rgb](https://github.com/voersumohaymon-rgb) による変更（[#198](https://github.com/everettjf/PocketNT/pull/198)）。
- [@voersumohaymon-rgb](https://github.com/voersumohaymon-rgb) が Windows イメージとディスクの読み取り処理を修正し（[#193](https://github.com/everettjf/PocketNT/pull/193)）、[@Alihkhawaher](https://github.com/Alihkhawaher) がアラビア語訳を修正しました（[#192](https://github.com/everettjf/PocketNT/pull/192)）。誤ったファイルを選んだときに、アラビア語の文言の一つが原因でアプリが終了していました。
- **仮想マウスのボタンを簡単に折りたためる** ようにしました。小さな点の代わりに、矢印付きの丸いボタンを表示します。ジェスチャーだけを使う場合は、メニューの「マウスボタン」で完全に非表示にできます。
- メニューのハンドルを、画面左端のカメラに重ならない位置に配置します。[@felix021](https://github.com/felix021) による変更（[#186](https://github.com/everettjf/PocketNT/pull/186)）。
- バッファーの途中からデータを読み取る Direct3D 11 プログラムが、Adreno 750 などの GPU で正しく描画されるようになりました。[@felix021](https://github.com/felix021) による変更（[#188](https://github.com/everettjf/PocketNT/pull/188)）。
- プログラムのプロセスが何も通知せず消えた場合に、エラーコードに加えてその状況もログに記録します。[@felix021](https://github.com/felix021) による変更（[#187](https://github.com/everettjf/PocketNT/pull/187)）。
- プログラムがクラッシュした箇所をログに記録するようにし、同じ行が繰り返し記録されてログが埋まる問題を修正しました。
- `pntvk --triangle` で、Vulkan の初期テストとして三角形を描画できます。[@BaranBey1331](https://github.com/BaranBey1331) による変更（[#164](https://github.com/everettjf/PocketNT/pull/164)）。

## 0.2.2

- **アプリ内更新** に対応しました。新しいバージョンがあると、その版と途中の各バージョンの変更点を PocketNT が表示します。「更新」でダウンロードして Android のインストーラーを開き、確認後にインストールします。従来どおり「後で」「このバージョンをスキップ」も選べます。先に Google Play プロテクトがスキャンを提案する場合があります。
- **「プログラムを取り出す」が利用できるインストーラーを増やしました。** ARM64 版 Firefox、Helium、Notepad++ のインストーラーで検証しました。32 ビットプログラムを実行できないというメッセージからも選択でき、複数のプログラムが含まれている場合は主要なものを一覧の先頭に表示します。スタートメニューではプログラム自身の名前を使うため、Helium が「chrome」と表示されなくなりました。[@BaranBey1331](https://github.com/BaranBey1331) による変更（[#171](https://github.com/everettjf/PocketNT/pull/171)）。
- **仮想マウスの表示をコンパクトにしました。** ボタンを小さくし、移動したり、小さなボタン 1 つに折りたたんだりできるようにしました。ボタンがなくても、2 本指でタップすると右クリック、2 本指で動かすとスクロールになります（[#173](https://github.com/everettjf/PocketNT/issues/173)）。
- **「マウスとトラックパッドを Windows 専用にする」** を、該当機器の接続時にメニューから選択できます。Android がジェスチャーや画面の端を専有しなくなります。[@xuzhunzhi](https://github.com/xuzhunzhi) のアイデアとコードに基づいています（[#155](https://github.com/everettjf/PocketNT/pull/155)）。マウスとトラックパッドを模擬した環境で検証しました。実際のトラックパッドでの動作報告を募集しています。
- **カメラとジェスチャーバーを避ける設定** を「ディスプレイ」に追加しました。デスクトップの一部が隠れる端末向けです（[#176](https://github.com/everettjf/PocketNT/issues/176)）。
- **描画に使用する GPU** を「ディスプレイ」に表示します。この時点では GPU で Windows を描画していても、タスクマネージャーには GPU が表示されません（[#75](https://github.com/everettjf/PocketNT/issues/75)）。
- **システムのプロパティ** がエラーなしで開き、プログラムからワークグループ名を取得できるようになりました（[#176](https://github.com/everettjf/PocketNT/issues/176)）。
- **スペイン語訳** を改善しました。[@juliogiraldo](https://github.com/juliogiraldo) による変更（[#175](https://github.com/everettjf/PocketNT/pull/175)）。
- **Windows プログラム向け Vulkan 対応の第一歩** として、[@BaranBey1331](https://github.com/BaranBey1331) が初期実装を追加しました（[#135](https://github.com/everettjf/PocketNT/pull/135)）。プログラムからはまだ利用できません。

## 0.2.1

**Windows が終了しにくくなり、ユーザーの皆さんから届いた PocketNT への多くの変更を取り込みました。**

PocketNT が利用する種類のプロセスについて、Android は全アプリ合計で 32 個までしか許可せず、上限を超えると Windows を終了させます。「クラッシュ」として寄せられた報告の大半はこれが原因でした。

- **プロセス数を削減しました。** Pixel 10 Pro で Edge を使って動画を再生したときのプロセス数が 29 個から 20 個に減りました。複数の Windows サービスが同じプロセスを共有するようにし、Edge と Chrome はメモリの少ない端末向けの構成で起動します。サービスをブラウザー内で動かし、待機中のページを用意せず、タブ間でプロセスを共有します。異なるサイトのページは従来どおり分離されます。
- **.NET ライブラリのコンパイルはプロセス数に余裕があるときだけ** 行います。以前は起動直後の数分間にこの処理と他のプログラムの起動が競合していました。今後は空きができるまで待ち、再起動後も途中から再開します。
- **メモリ使用量を削減しました。** [@BaranBey1331](https://github.com/BaranBey1331) がセッション内のメモリリークを修正しました。

**新機能**

- **仮想マウス** を追加しました。[@yuzi0915](https://github.com/yuzi0915) による変更です。メニューの「マウス」を選ぶと、画面をポインターとボタン付きのトラックパッドとして使えます。
- **「プログラムを入手」** を [@Alihkhawaher](https://github.com/Alihkhawaher) が追加しました。Google Chrome、VLC、Notepad++、7-Zip をそれぞれの公式サイトから 1 タップで入手できます。**「Windows の機能」** ではプログラムの実行以外に Windows が行う処理を確認できます。オフにした機能のサービスは起動しません。
- **アラビア語表示** に対応しました。[@Alihkhawaher](https://github.com/Alihkhawaher) による変更です。訳に誤りがあればご報告ください。
- **「スタート」** を Android のアプリ一覧の 2 つ目のアイコンとして追加しました。[@juliogiraldo](https://github.com/juliogiraldo) による変更です。Windows プログラムの一覧が表示され、デスクトップを開かずに各プログラムを独立したウィンドウで起動できます。
- **クリップボードで画像を共有** できるようになりました。[@villager1314](https://github.com/villager1314) による変更です。Android でコピーした画像を Windows に貼り付けたり、その逆を行ったりできます。大きな画像は 300 万画素まで縮小します。コピー時の形式にかかわらず、プログラムが要求した形式で画像を渡します。
- **32 ビットインストーラー内のプログラム** を取り出せるようになりました。[@BaranBey1331](https://github.com/BaranBey1331) による変更です。インストーラーを開いて「プログラムを取り出す」を選ぶと、中の ARM64 または x64 プログラムを展開し、スタートメニューに追加します。7-Zip がなければ取得します。
- **物理キーボード** の入力は、アプリのボタンをタップした後も Windows に届きます。ショートカットが先に Android のキーボードに渡らなくなり、Android 17 では Windows キーや Alt+Tab なども Windows に届きます。テンキーも動作します（[#129](https://github.com/everettjf/PocketNT/issues/129)）。
- **トラックパッド** で 2 本指を動かすとスクロールし、指を広げたり閉じたりすると Ctrl キーとホイールを併用したときと同じようにズームできます（[#110](https://github.com/everettjf/PocketNT/issues/110)）。
- **デスクトップアイコン** をドラッグした位置が次回も復元されます。アイコンの画像が消えた場合も再表示されます。
- **スペイン語表示** と **アプリ内での言語選択**（Android 13 以降）に対応しました。[@juliogiraldo](https://github.com/juliogiraldo) による変更です。
- **縦向きのデスクトップ** に対応しました。[@BaranBey1331](https://github.com/BaranBey1331) による変更です。「ディスプレイ」→「端末に合わせてデスクトップを回転」から設定できます。

**修正点**

- **Edge で PDF ファイルを表示** できるようになりました（[#112](https://github.com/everettjf/PocketNT/issues/112)）。ビューアーは実メモリを消費せずに 64 GB 単位でアドレス空間を予約します。多くの端末のアドレス空間は 512 GB で、ページのサンドボックスと PocketNT 自体が予約すると、必要な空き領域が残りませんでした。
- CPU のサイクルカウンターが、スレッドやプロセスのサイクル数の算出に使う速度で進むようになりました。
- ウィンドウをプログラムが許容する最小サイズより小さくできないようにしました。以前はタスクマネージャーがタスクバーに残ったまま、ウィンドウのサイズがゼロになることがありました。また、独立したウィンドウ内のプログラムが背後のデスクトップのサイズを変更しないようにしました。いずれも [@juliogiraldo](https://github.com/juliogiraldo) による変更です。
- アンチエイリアス（MSAA）を使う Direct3D プログラムがフレームごとに新しい画像を作らないようにしました。トレースセッションを開始から終了まで保持し、IPv6 ソケットが IPv4 アドレスを受け付け、ファイルやプロセスに関する問い合わせにもより多く対応するようになりました。[@BaranBey1331](https://github.com/BaranBey1331) による変更です。
- Huawei のタブレットなどで、Windows の共有ページ用アドレスをシステムが予約しているだけの場合に、PocketNT がその領域を使用するようにしました。すでに使用中の場合は何があるかをログに記録します（[#111](https://github.com/everettjf/PocketNT/issues/111)）。該当するタブレットでは未検証です。

**開発者向け** に、USB 接続の CD・DVD ドライブ対応の第一段階として ISO 9660 と UDF のディスク読み取り機能（[#124](https://github.com/everettjf/PocketNT/issues/124)）、および Vulkan 対応の基盤を追加しました。どちらも [@BaranBey1331](https://github.com/BaranBey1331) によるもので、この時点ではまだ使われていません。

## 0.2.0

**Intel および AMD のプロセッサー向けプログラム（x64）が動作するようになりました。**

これまで PocketNT で実行できたのは ARM64 プログラムだけでした。Windows 11 for Arm に付属する x64 プログラム用の変換機能 Prism が、PocketNT でも動作するようになりました。Prism はインストール済みの Windows に含まれているため、アプリを更新すれば、他のプログラムと同じように x64 プログラムを起動できます。

- **動作を確認した x64 版プログラム** は、LibreOffice、Audacity 4、Obsidian、qBittorrent、XnView MP、RetroArch、ScummVM、Chocolate Doom、MPC-HC、FFmpeg、7-Zip、Notepad++、PuTTY、Node.js、Python、Git、.NET を使う PowerShell 7 です。7-Zip のベンチマークでは、同じ端末で実行した ARM64 版の 80% の性能が出ました。
- **端末の GPU を使った Direct3D 11 とサウンド** は x64 プログラムでも動作します。
- **Windows 標準の DLL は ARM64 コードのまま** 実行されます。変換するのはプログラム自身のコードだけです。
- ARM64 プログラムから x64 プログラムを起動することも、その逆も可能です。
- ARM64 版がある場合は、起動が速い ARM64 版を引き続き推奨します。

**32 ビットプログラム（x86）にはまだ対応していません。** 64 ビットプログラムの多くが 32 ビットのインストーラーで提供されています。該当するインストーラーを開くと PocketNT がその旨を案内します。その場合は ZIP 版、ポータブル版、MSI 版を入手してください。

**新たに動作を確認したプログラム**

ARM64 版の Everything、KeePassXC、DB Browser for SQLite、gVim、mpv、OpenTTD、DOSBox-X、Godot、PicView、Zen の 10 本を追加で検証しました。[プログラム一覧](programs.md)に入手するファイルと動作しない機能を記載しています。これらや x64 プログラムのために追加した次の機能は、他のプログラムにも役立ちます。

- **LibreOffice の ARM64 版と x64 版を詳細に検証しました。** 文書、数式やグラフを含む表計算シート、スライド、図面を OpenDocument、Microsoft Office、PDF 形式で保存し、再度読み込みました。
- **ゲームでキーが正しく認識されるようになりました。** 実際のスキャンコードがプログラムに渡り、メニューにもキー名が表示されます。
- プログラムが同梱フォントを認識するようになりました。一部のプログラムで中国語の文字が極端に細く表示される問題も修正しました。
- 文字の輪郭を使って描画するプログラムが、輪郭データを取得できるようになりました。
- 他のプログラムから起動したコンソールプログラムの出力が表示されるようになりました。
- 各色が 8 ビットを超える動画や画像も表示できるようになりました。
- メモリ上で再配置できないプログラムも起動できるようになりました。
- デスクトップやプログラムからバッチファイル（.cmd、.bat）を開けるようになりました。
- **タイマーの期限と同時にウィンドウを閉じたり、最小化したり、スクロールしたりしても画面がフリーズしなくなりました。** タスクマネージャーなどで発生していました（[#105](https://github.com/everettjf/PocketNT/issues/105)）。
- Windows 起動直後に最初にエクスプローラーを開く場合も、正しく起動するようになりました。
- **端末との連携** を [@villager1314](https://github.com/villager1314) が改善しました。Android がクリップボードを消去した後も同じテキストを再びコピーできます。プログラムにはバッテリー状態の変化を即座に通知し、どの CPU コアが高速かも伝えます。低遅延の音声経路を利用できない端末でも音を再生でき、入力中の単語を修正しても残りの文字が消えなくなりました。
- LibreOffice が起動時に行うように、プログラムが設定変更をすべてのウィンドウに通知してもデスクトップが再起動しなくなりました。
- WPF のウィンドウを使うプログラムを閉じたとき、まれにエラーで終了する問題を修正しました。
- Windows の H.264 デコーダーが使えないことをプログラムに通知し、無駄な試行を防ぎます。独自デコーダーを備えるプログラムはそちらを使います。

この機能は導入したばかりで、上流の開発チームが所有する端末は Pixel 10 Pro の 1 台だけです。他の機種で動作したプログラムやゲーム、動作しなかったものがあれば、[ご報告ください](https://github.com/everettjf/PocketNT/issues/new/choose)。

## 0.1.9

ファイルの開き方を改善し、Windows の安定性を高めました。

**ファイル、画像、動画**（[@Alihkhawaher](https://github.com/Alihkhawaher)）

- **ダブルタップでファイルを開けるようになりました。** 動画、音楽、画像、ウェブページ、PDF を、インストール済みの VLC、Chrome、Notepad++ などで開きます。対応するプログラムがなければ Android アプリで開きます。以前は動画でエラーが表示され、画像は存在しないプリンターに送られていました。ウェブアドレスは Edge で開きます。
- **画像ビューアー** を追加しました。スワイプ、矢印ボタン、キー操作でフォルダー内の画像を順に表示し、ダブルタップで拡大できます。
- **「プログラムから開く」** が使えるようになり、ファイルの種類ごとにプログラムを記憶できます。
- **動画の再生中は画面がオンのまま** になります。PocketNT を前面に表示している間に限ります。メニューの「画面をオンのままにする」を使えば、必要な間ずっと画面を点灯できます。
- **メニューを見つけやすくしました。** タスクバーにメニューを開くボタンを追加し、画面左端のハンドルを大きくしました。
- 「デスクトップの背景として設定」と「個人用設定」からデスクトップの背景画像を変更できます。
- ファイルの種類など、プログラムがユーザー単位で登録した情報を認識するようになりました。デスクトップのプロセスが終了した場合は自動で再起動します。
- スタートメニューでは検索ボックスをタップしたときだけ端末のキーボードが開きます。以前はキーボードが電源ボタンのメニューを隠していました。

**ディスプレイ**（[@delusional-png](https://github.com/delusional-png)）

- メニューの **「ディスプレイ」** で、Windows 全体の表示倍率を 100～350% の範囲で設定できます。
- Windows の 1 ピクセルと端末の 1 ピクセルが一致するときは画像を鮮明に表示し、スクロールも指の動きにきめ細かく追従するようになりました。

**修正点**

- **Edge などの大規模なプログラムが不規則に終了する原因の一つを解消しました。** 複数のスレッドが同時に起動すると、すべてのプログラムが共有するテーブルが破損することがありました。
- **「リモート プロシージャ コールに失敗しました」（0x800706BF）を修正しました。** 呼び出し中にプログラムが終了すると Windows の中核サービス RPCSS がクラッシュし、以後これに依存する機能すべてが動作しなくなることがありました。プログラムを強制終了すると Windows 全体が停止する場合もありました。
- **Intel および AMD のプロセッサー向けプログラム** を開いたとき、「有効なアプリケーションではありません」に代わり、理由と対処方法を明示します。名前に ARM64 と入っていても、インストーラー自体は Intel や AMD 向けのことが多いためです。
- **日本語の文字が四角形で表示される問題** を [@motookofuji-beep](https://github.com/motookofuji-beep) が修正しました。ファイル名の大文字と小文字の違いに関係なく、フォントを見つけられるようになりました。
- パフォーマンスカウンターを読み取るプログラムが、クラッシュしたり何も表示しなかったりせず、値を取得できるようになりました。タスクマネージャーには CPU 速度とすべてのプロセスが表示されます。CPU 使用率はまだ 0% のままです。
- プロセスのリソース使用量を取得する負荷を軽減しました。[@BaranBey1331](https://github.com/BaranBey1331) による変更です。

## 0.1.8

Windows が終了しにくくなりました。

**修正点**

- **Android が Windows を終了させる頻度を減らしました。** PocketNT が利用する種類のプロセスは、Android では全アプリ合計で 32 個までに制限され、それを超えると最も古いプロセスが終了します。これが Windows 自体だったため、空きメモリが十分にあっても Edge を開いた直後に終了することがよくありました。Windows サービスがプロセスを共有するように変更し、Edge 起動時のプロセス数が 36 個から 24 個に減りました。多数のプログラムやタブを同時に開くと今でも上限に達することがあり、その場合は対処方法を表示します。
- **文字のない青いボックスにメッセージが表示されるようになりました。** ARM64 向けでないプログラムに Windows が表示する「このアプリはお使いの PC では実行できません」というメッセージです。他のプログラムが同じ方法で描画する文字も表示されます。
- ごみ箱内のファイルを Windows イメージとして選択しても、アプリがクラッシュしなくなりました。

**プログラムに返す情報**（[@BaranBey1331](https://github.com/BaranBey1331)）

- ソケットのタイムアウト、切断時の待機（linger）、エラーコードを Windows に合わせました。ジョブから配下のプロセスの CPU 時間とデータ使用量を確認できます。プロセス、スレッド、メモリ、ウィンドウクラスに関する問い合わせにも、より多く対応しました。
- レポートでは、未実装のシステムコールが何度呼び出されても 1 回分だけを記録します。同じ呼び出しの記録が重複しないため、ほかの処理の記録をより多く残せます。

## 0.1.7

- **Windows がユーザー本来のフォルダーを維持** するようになりました。[@Alihkhawaher](https://github.com/Alihkhawaher) による変更です。以前は Edge などがプロファイルを読み込むと Windows が一時プロファイルを使い続け、エクスプローラーに `C:\Users\TEMP\Desktop` を利用できないと表示され、プログラムが保存したデータを失うおそれがありました。すでにこの状態になった Windows は、次回起動時に一時フォルダーに保存されたデータも含めて修復します。
- **ウィンドウの表示が滑らかになりました。** [@BaranBey1331](https://github.com/BaranBey1331) の変更により、透明なウィンドウの合成が約 3 倍速くなりました。合成にかかった時間も次のフレームまでの時間に含め、表示が遅れないようにしました。

## 0.1.6

- **ログをファイルに保存** できるようになりました。「ヘルプとフィードバック」→「問題を報告」で `Download/PocketNT` に保存し、Issue への添付や共有ができます。直近 3 回の Windows 起動時のログが各行の時刻付きですべて記録され、Windows を再起動した後もクラッシュの記録が残ります。
- **開発者向け** に、プルリクエストごとに GitHub 上で Windows をインストールしてゲストテストを実行するようにしました。

## 0.1.5

デスクトップを表示できる端末が増え、PocketNT ユーザーから寄せられた変更も取り込みました。

**修正点**

- **古い CPU の端末でもデスクトップが表示されるようになりました。** Snapdragon 680（SM6225）など、Cortex-A53、A57、A72、A73 を搭載した ARMv8.0 端末が対象です。Windows 11 が ARMv8.1 で追加された命令を使うと、以前は何も表示せずに停止していました。現在は PocketNT が処理を代行するため、新しい端末より遅くなります。上流の開発チームには該当機種がなく、対象の命令を使えないようにした Pixel で検証しました。
- **端末のストレージが一度でも満杯になると、以後のレジストリ変更が保存されなくなる問題** を修正しました。空き容量を確保した後も設定やインストール済みプログラムが残らない状態になっていました。すでに影響を受けたレジストリは次回の起動時に修復します。

**Google Chrome と動画**（[@Alihkhawaher](https://github.com/Alihkhawaher)）

- Google Chrome が最大化した状態で起動し、ARMv8.3 より前の CPU で JavaScript がクラッシュしなくなりました。GPU を使わない場合は 2 秒に 1 フレームしか描画できませんでしたが、合成済みのフレームがキューの枠を解放するようにしました。
- 動画がより滑らかになりました。プログラムは DXGI 経由でディスプレイを検出し、次のフレームが始まるタイミングの通知を受け取ります。ウィンドウの合成はプログラムの描画処理と並行して行います。
- VLC が映像を順次表示するようになりました。GPU ドライバーが Direct3D 11.1 に対応し、動画プレーヤーが要求するビデオインターフェイスを備えました。動画のデコードにはまだ対応しておらず、デコードは CPU が行います。VLC のウィンドウは動画のサイズに合わせて開きます。
- 動画の全画面再生など、プログラムが画面全体を使用している間はタスクバーを隠します。
- VLC を含む Qt 製プログラムで、文字が半分の大きさになり、文字間隔が広くなる問題を修正しました。
- プログラムがシステムコールを介さず、CPU からパフォーマンスカウンターを直接読み取るようになりました。
- 処理に時間のかかる端末に合わせ、テキスト欄をタップした後にキーボードが自動表示されるのを待つ時間を延ばしました。
- 印刷サービスとネットワーク上のデバイスを検索するサービスが起動します。Windows のプリンターにはまだ対応していません。

**タッチ操作**（[@delusional-png](https://github.com/delusional-png)）

- Windows のタッチパッドと同様の 3 本指・4 本指ジェスチャーで、全ウィンドウの表示、デスクトップの表示、次のウィンドウへの切り替え、ウィンドウの左右への配置ができます（[操作一覧](use.md)）。使用するには Android 側の 3 本指ジェスチャーを無効にする必要があります。

**プログラムとレポート**（[@BaranBey1331](https://github.com/BaranBey1331)）

- スレッド名を保持するようにし、.NET、Electron、計測ツールなどから Windows や CPU への問い合わせに、より多く対応しました。
- 長いログの途中にあるエラー行もレポートに残すようになりました。

## 0.1.4

GPU を使用できる端末を増やしました。以前は Pixel 10 などの PowerVR 搭載端末でしか GPU による Direct3D 11 描画ができず、他の端末ではすべて CPU が描画していました。

- **Adreno**（Snapdragon）に対応しました。[@yuzi0915](https://github.com/yuzi0915) が Adreno 840 で検証しました。
- **Xclipse**（Exynos 2200 以降）に対応しました。[@BaranBey1331](https://github.com/BaranBey1331) と [@zmxnpquryet-gif](https://github.com/zmxnpquryet-gif) が Xclipse 940 でドライバーの要件を特定しました。
- **Mali** は新旧の端末に対応しました。
- **ドライバーが Vulkan 1.1 までにしか対応しない端末** にも対応しました。[@Alihkhawaher](https://github.com/Alihkhawaher) が Mali-G76 で検証しました。
- GPU を使える環境では Windows が端末の画面の DPI に合わせて描画するため、これらの端末でも文字が鮮明になります。
- GPU 使用時に画像が乱れる場合は、「ヘルプとフィードバック」→「表示がおかしい場合: GPU を使わずに描画」を選んでください。同じ画面から問題の報告もお願いします。

上流の開発チームはこれらの端末を所有していません。それぞれで不足する機能を使わない設定にした Pixel では、41 種類すべてのテストシーンが正しく描画されました。各端末の実際のドライバーでの動作は、利用者の皆さんによる確認が必要です。アプリは GPU の使用前に動作を検査し、検査に失敗すれば従来どおり CPU で描画します。

## 0.1.3

新しい Windows とより多くのプログラムに対応し、文字を鮮明に表示して、待ち時間を短縮しました。

**プログラム**

- **[動作確認済みプログラムの一覧](programs.md)** を作成し、それぞれの入手先とインストール方法を掲載しました。今後はバージョンごとに、このうち 19 本について起動または操作を確認します。今回追加したのは Firefox、Visual Studio Code、LibreOffice、Paint.NET、HandBrake、VLC、SumatraPDF、WinMerge、Git、npm を含む Node.js、Python、PowerShell 7、Neovim、Edit、ImageMagick です。
- これらを動かすため、以下の機能や修正を追加しました。
  - 他のプログラムから起動されたプログラムにも、Windows 10 であることや、マニフェストで対応を表明している Windows バージョンに応じた情報を伝えます。
  - Firefox など、Windows のコアメッセージングライブラリの新しいバージョンを同梱するプログラムが起動します。
  - インストーラーがレジストリで CPU を確認すると `ARM64` が見つかり、正しいファイルを選択できます。
  - Git などが行う、終了したばかりの別プロセスを開く操作に対応しました。
  - ソケットがアドレスを並べ替え、使用可能なアドレスを返すようにしました。これで Windows 標準の HTTP 処理と証明書検証が動作します。
  - プログラム専用のウィンドウステーションとデスクトップに対応しました。
  - Windows のカラープロファイルをインストールします。インストール済みの Windows には「Windows を再インストール」で追加できます。これがないと Paint.NET は起動しません。
  - ファイルに別名を付けるハードリンクに対応しました。Android ではアプリによるハードリンクの作成が許可されていないため、コピーを作成します。
- 数千個のファイルがあるフォルダーでのインストーラーの処理時間を短縮しました。

**Windows**

- アプリがインストールする Windows を **Windows 11 26H2**（ビルド 26300.10251）の英語版または中国語（簡体字）版に変更しました。24H2 の提供と検証は終了しました。インストール済みの 24H2 はそのまま使えます。「Windows を再インストール」で 26H2 に置き換えると、ドキュメント、デスクトップなどのユーザーフォルダー内のファイルは残りますが、プログラムは再インストールが必要です。Download/PocketNT に 24H2 のファイルが残っている場合は削除できます。
- プログラムにインストール済みの Windows のバージョンを通知するようになりました。

**端末での操作と性能**

- **文字を鮮明に表示します。** Windows 標準の拡大率の段階から画面の DPI に合わせた値（Pixel 10 Pro では 175%）を使い、Windows の 1 ピクセルと画面の 1 ピクセルを一致させます。従来は 96 DPI で描画した画像をアプリが拡大していました。DPI に対応していないプログラムでも Windows が描画を代行できる範囲で同じ DPI を使いますが、独自の画像や間隔は小さいままです。適合する GPU がない場合は、全ピクセルを CPU が描画するため 96 DPI のままです。
- **Edge などでキーボードが自動で開くようになりました。** 文字入力カーソルを独自に描画するプログラムでは、タップ後に PocketNT が画面の画像からカーソルを探します。カーソルが消えるとキーボードも閉じます。
- **PowerShell の起動時間が Pixel 10 Pro で 9 秒から 2 秒に短縮** され、他の .NET プログラムの起動も速くなりました。Windows がセットアップ後に一度だけ .NET ライブラリを端末の CPU 向けにコンパイルする処理に、PocketNT が対応しました。最初にデスクトップが表示されてから数分後に、他の処理を優先しながらバックグラウンドで実行します。220 MB の容量を使います。
- **待機中の消費電力** を削減しました。デスクトップを画面に表示していないときは特に大きく削減しました。
- **最後のウィンドウを閉じると Edge が終了** し、約 40 個のプロセスがメモリに残らなくなりました。
- アイドルや通常以下の優先度での実行を要求したプログラムが、指定どおり他のプログラムより低い優先度で動作します。

**修正点**

- **Android 12** で Windows を起動しようとするとアプリが終了する問題を修正しました。Android 12 にない機能を呼び出していないか、ビルド時に確認するようになりました。
- **Linux 4.14～4.16** を使う端末（Android 12 搭載機の多く）で、PocketNT のログに `status 0xc0000145, parameters ffffffffc0000017` と記録され、どのプログラムも起動できない問題を修正しました。
- デスクトップが表示された瞬間に指が画面に触れているとアプリが終了することがある問題を修正しました。
- プロセスが終了するタイミングによって、一部またはすべてのプログラムが停止する問題を修正しました。プロセス間で共有するロックの取得と保持者の記録が 2 段階に分かれていて、その間にプロセスが終了すると、保持者のいないロックが残っていました。
- 2 つのスレッドが同じ共有オブジェクトを閉じると、プログラムがまれに応答しなくなり、他のプログラムも停止する問題を修正しました。
- 読み取り中のパイプやソケットをプログラムが閉じたとき、処理完了時に、すでに別の用途に使われているメモリへ書き込むことがある問題を修正しました。
- 新しい .NET を使用するプログラムがメモリ回収中にまれにクラッシュする問題を修正しました。
- DirectComposition でアニメーションを表示するプログラムが停止したままになる問題を修正しました。
- Edge のウィンドウの両端が黒くなる問題と、半透明のウィンドウが黄色みを帯びる問題を修正しました。

**テスト**

- 古い Linux を搭載した端末に相当する条件での実行（`OLD_LINUX=1 scripts/test_device.sh`）、拡大率 200% でのプログラムの実行、プログラムが独自に入力カーソルを描画する欄へのタップ、プログラム自体のクラッシュの検出に対応しました。
- 上流の開発チームは 3 つ目の Android 環境として、Android 12 のエミュレーターでインストールと動作を検証しました。

## 0.1.2

インストールできなかった端末への対応と、動作していた機能の不具合を防ぐための変更です。

- **Android 11 以前** では「パッケージの解析中に問題が発生しました」としか表示されませんでした。アプリをインストールしたうえで、Android 12 が必要と案内できるようにしました。この時点では Windows の実行に引き続き Android 12 以降が必要です。
- 上流の開発チームは 2 つ目の Android 環境として、PocketNT が利用できる GPU のない Android 15 のエミュレーターでインストールと動作を検証しました。Windows のインストールと起動に成功し、CPU 描画で Edge が動作しました。
- アプリ自体のテストとして、Windows の起動、独立したウィンドウでのプログラム実行、Edge が開いたまま動作すること、GPU なしでの起動、Windows 強制終了後の再起動を確認するようにしました。どのプログラムであってもカーネルに障害が起きるとテストは失敗します。
- GPU が利用できない理由をレポートで分かりやすく説明するようにしました。

## 0.1.1

PocketNT の開発に使った端末以外でも、問題の原因を説明し、報告しやすくするための変更です。

- **GPU が対応していなくても使えるようになりました。** アプリは Windows の起動前に端末の GPU を検査します。ドライバーの機能が不足している場合や、クラッシュまたは応答停止が発生した場合は、CPU 描画に切り替えて一度だけ案内します。デスクトップや一般的なプログラムは従来どおり動作しますが、Direct3D を使うプログラムは遅くなります。
- **端末についてのレポート** を「問題を報告」から確認できます。端末、GPU、Windows の起動と終了の状況、ログが含まれ、ユーザーのファイル名は含まれません。コピーまたは共有するまで外部には送信されません。
- **画面が空白になる場合に原因を表示** するようになりました。Windows が起動しない、停止する、または非常に時間がかかる場合に、アプリが分かる範囲で理由を案内します。メモリページが 16 KB で Windows を実行できない端末では、ダウンロードの前に通知します。
- **新しいバージョンの確認** を 1 日 1 回 GitHub に対して行い、ダウンロード先を案内します。「ヘルプとフィードバック」で無効にできます。
- タスクバーとデスクトップの表示が、画面の丸い角に隠れないようにしました。
- 起動アニメーションの大きさを半分にし、タスクバーが表示されるまで残すようにしました。セットアップ画面は青色に変更しました。
- Microsoft Edge が起動の数秒後に終了することがある問題と、スタートメニューに表示されない問題を修正しました。
- 「Windows を再インストール」から戻るとデスクトップが黒いままになる問題を修正しました。

## 0.1.0

初の一般公開版です。

- **Windows プログラムを Android 上でネイティブ実行** します。ユーザーモードの NT カーネルが、無改変の ARM64 プログラムと Microsoft 純正の DLL を通常の Android プロセス内で実行します。仮想マシン、コード変換、JIT コンパイルは使用しません。
- **端末だけでセットアップ** できます。アプリが Microsoft から Windows 11 Pro 24H2 for Arm の英語版または中国語（簡体字）版をダウンロードし、検証してインストールします。中断したダウンロードは途中から再開でき、ユーザーのファイルを失わずに Windows を再インストールできます。
- **デスクトップ** では、エクスプローラーのアイコンやフォルダーウィンドウと、PocketNT 独自のスタートメニュー、タスクバー、ウィンドウ切り替え、通知を利用できます。
- **対応プログラム** は、メモ帳、レジストリエディター、タスクマネージャー、7-Zip、Notepad++、PuTTY、Microsoft Edge、PowerShell、.NET Framework プログラム、MSI パッケージです。
- **グラフィックスとサウンド** は、Vulkan 経由で端末の GPU を使う Direct3D 11、Direct2D、DirectWrite、Direct3D 9 と 12、音声の入出力に対応します。
- **スマートフォン向けの機能** として、タッチ操作、画面キーボード、Android 上の独立したウィンドウでのプログラム実行、端末内のファイルを D: ドライブとして利用する機能を備えています。
- アプリの表示言語は英語と中国語（簡体字）です。ヘルプメニューから Discord、Telegram、Issue 一覧を開けます。

[既知の制限](roadmap.md#既知の制限)
