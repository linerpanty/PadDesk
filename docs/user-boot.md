# Windows のユーザーモード起動

[現在の起動処理](architecture.md#起動)では、`LdrInitializeThunk` で Windows のローダーに制御が渡されます。Microsoft のサービス コントロール マネージャー（SCM）は必要になった時点で起動されます。1 つの PocketNT ホスト内で、Windows のセッション 0（サービス）とセッション 1（対話型プログラム）がカーネルの状態を共有します。ホストがランダムに決めるプロセス間通信（IPC）の識別子は、どちらのセッション ID とも独立しています。

## セッションの回帰テスト

ARM64 用の Visual Studio 開発者シェルで Windows SDK と clang に PATH を通し、[session.cpp](../tests/guest/src/session.cpp) をビルドします。

```bat
clang-cl --target=aarch64-pc-windows-msvc /O1 /GS- /MD /D__prefetch=msvc_prefetch /Fobuild/session.obj /Febuild/session.exe tests/guest/src/session.cpp /link /nodefaultlib /entry:entry /subsystem:console kernel32.lib advapi32.lib ntdll.lib ucrt.lib
```

実機にテスト用の一時ディレクトリを作成し、対応するカーネルを配置します。開発用コンピューターの POSIX シェルから次のコマンドを実行します。

```sh
adb push build/session.exe /data/local/tmp/pnt/rootfs/t/session.exe
adb shell 'cd /data/local/tmp/pnt && timeout 45 ./pocketnt --root rootfs -v --log user.log cmd.exe /c C:\\t\\session.exe user'
adb shell 'cd /data/local/tmp/pnt && timeout 45 ./pocketnt --root rootfs --system -v --log system.log cmd.exe /c C:\\t\\session.exe system'
adb shell 'cd /data/local/tmp/pnt && timeout 45 ./pocketnt --root rootfs sc.exe query RpcSs'
adb shell 'cd /data/local/tmp/pnt && timeout 45 ./pocketnt --root rootfs sc.exe query RpcEptMapper'
```

両方のテストで `PASS` と表示されることを確認します。最初のテストでは、自身のセッション ID が 1、smss と RpcSs をホストするプロセスのセッション ID が 0 になります。2 番目のテストはシステムのコマンド プロンプトからセッション 0 を引き継ぎます。両方のサービスの状態は `RUNNING` になるはずです。起動ログで行頭のホスト PID と、ゲストの PID およびセッション ID を照合してください。

## 名前付きオブジェクトの分離

既定のスコープは CSR が渡すディレクトリハンドルで決まります。カーネルはディレクトリのリンクを解決した後、共有オブジェクトテーブルで名前を検索したり登録したりします。ディレクトリハンドルからの相対パスで開く場合も同じです。

| Win32 の名前 | セッション 0 | セッション 1 |
| --- | --- | --- |
| `X` または `Local\X` | `\BaseNamedObjects\X` | `\Sessions\1\BaseNamedObjects\X` |
| `Global\X` | `\BaseNamedObjects\X` | `\BaseNamedObjects\X` |

セッション 0 の名前とグローバル名は、意図的に同じ場所を指します。ネイティブの別名 `\Sessions\0\BaseNamedObjects` も同じ場所を指します。どちらのディレクトリの下でも、`Session\0` と `Session\1` は `\Sessions\BNOLINKS` を介して解決します。ネイティブパスを明示すれば別のディレクトリを選択できます。名前を分離するだけでは、ACL の適用、転送したハンドルの制限、ネイティブコードの隔離はできません。

セッションのテストと同じ開発者シェルで [bno.cpp](../tests/guest/src/bno.cpp) をビルドします。

```bat
clang-cl --target=aarch64-pc-windows-msvc /O1 /GS- /MD /D__prefetch=msvc_prefetch /Fobuild/bno.obj /Febuild/bno.exe tests/guest/src/bno.cpp /link /nodefaultlib /entry:entry /subsystem:console kernel32.lib ntdll.lib ucrt.lib
```

両方のプロセスがカーネルのオブジェクトテーブルを共有できるように、**同じホスト上**で両方の役割を起動してください。個別にホストを起動すると、それぞれに空のテーブルが割り当てられます。使い捨てのテスト用ディレクトリで、システム側の起動に新しい入力ファイルを使います。

```sh
adb push build/bno.exe /data/local/tmp/pnt/rootfs/t/bno.exe
adb shell 'cd /data/local/tmp/pnt && printf "r\t--system\tC:/t/bno.exe\n" > bno.input && POCKETNT_INPUT=bno.input timeout 32 ./pocketnt --root rootfs --log bno.log -v cmd.exe /c C:/t/bno.exe'
```

期待する出力は `PASS sessions 0/1: Section Event Mutant Semaphore` です。各プロセスはまず、自分の既定ディレクトリに相手のセッション専用の名前が存在しないことを確認します。続いて、セクションを通じた値の交換、イベントのシグナルとリセット、ミューテックスの所有権の移動、セマフォのカウントの消費をテストします。ネイティブの別名、無効なセッションパス、異なる型の間での名前の衝突も確認します。ユーザー側のプロセスが相手のチェックポイントを負の値で出力した場合、その絶対値がシステム側のプロセスで失敗したチェックの行番号です。

## 比較用のログを取得する

実機と、[開発手順](development.md#ルートファイルシステム)に従って用意したテスト専用の Windows ルートを使用します。カーネルはログに追記するため、実行のたびに別のログファイル名を使ってください。作成直後のルートと初期化済みのルートで、それぞれ実行します。

```sh
adb shell 'cd /data/local/tmp/pnt && POCKETNT_NTTRACE=errors POCKETNT_LOG_LIMIT=8388608 timeout 60 ./pocketnt --root rootfs --log scm-01.log -v sc.exe query RpcSs'
adb pull /data/local/tmp/pnt/scm-01.log
python3 scripts/nttrace.py scm-01.log
adb shell 'cd /data/local/tmp/pnt && POCKETNT_NTTRACE=all POCKETNT_LOGTIME=1 POCKETNT_LOG_LIMIT=8388608 timeout 60 ./pocketnt --root rootfs --log cmd-01.log -v cmd.exe /c echo PNT_ALL_OK'
adb pull /data/local/tmp/pnt/cmd-01.log
python3 scripts/nttrace.py cmd-01.log --replay
```

レポートを特定のホスト PID とゲスト TID に絞るには、`--thread PID:TID` を使います。プロセスごとに、入れ子になった呼び出しの開始と終了をシーケンス番号で対応付けます。リプレイではファイルに記録された順にイベントを出力します。呼び出しの実行や、メモリ、ハンドル、スケジューリングの復元は行いません。実行可能な再現テストを作るには、コマンドを最小限に絞り、入力と期待結果を明示したゲストテストとして `tests/guest` に追加してください。

- トレースは既定で無効です。ログの容量制限を有効にするには `-v` を指定します。このトレースの記録では引数を省いていますが、同じログのほかの行にパス、アドレス、ユーザーデータが含まれる場合があります。ログはローカルに保管し、共有前に内容を確認してください。
- `errors` は、ハンドラーがない呼び出しと、戻り値の下位 32 ビットで重大度ビットが `11` になっている呼び出しを記録します。スカラー値を返す NT 呼び出しもあるため、戻り値を NTSTATUS と解釈する前に関数のシグネチャを確認してください。解析ツールは `kernel/src/nt.hpp` で名前を調べます。
- `all` は呼び出し開始、復帰、コンテキストの置き換えを記録します。Win32k は対象外です。サービス番号が同じ Nt と Zw の別名には、バインドされた Nt 名を共通で使います。開始に対応する復帰がない場合は、プロセスの終了、ログの途中切れ、待機の継続が考えられます。前後のログを確認し、トレースを無効にして再実行し、タイミングへの影響を調べてください。

上流の BKQ-N49 で初期化済みのテスト用ルート（`win26300`）を使った例では、`NtOpenSection` による名前検索が 112 回失敗しても、コマンド プロンプトは正常終了しました。SCM への照会は `RUNNING` を返し、起動ログには lsass、services、svchost が記録されました。svchost からの `NtSerializeBoot` 呼び出し 1 件に、対応するハンドラーがありませんでした。この呼び出しを変更した際は、同じ照会で確認できます。ここで挙げた件数は観測例であり、合否の判定には使いません。

## 実装の順序と完了条件

1. **セッションの識別**

   プライマリトークンが、BootSpec、zygote 経由の転送、複製、プロセステーブルを通じて所属セッションの情報を保持します。プロセスは CSR の初期化前に自分のセッション ID を記録します。WOW64 はネイティブ側 PEB のフィールドをコピーします。ALPC は偽装中であっても接続ポートの作成者のセッションを返します。作成後にトークンのセッションを変更する操作には対応していません。ARM64 のテストは両方の起動モードをカバーしています。WOW64 のフィールドを直接確認するテストは今後追加します。
2. **オブジェクトとアクセスの境界**

   2 つのセッションを使ったテストで、名前付きセクションと同期オブジェクトを確認します。残る項目はセッションごとのウィンドウステーションとデスクトップ、グローバルセクションへのアクセス許可と拒否、継承ハンドルのアクセスマスク、所有者が放棄したミューテックス（mutant）、セマフォの上限、ポート切断とタイムアウトです。偽装中の SID、整合性レベル、特権のチェックもテストします。Android アプリのアドレス空間で動作するネイティブコードを、ゲストのトークンだけで隔離することはできません。
3. **サービスの起動**

   明示的に有効化できる起動管理機能を追加し、SYSTEM ハイブと選択した ControlSet、LSA ポリシー、SCM エンドポイント、RpcSs、ユーザーハイブ、シェルの準備状況を段階ごとに確認できるようにします。初回のアカウント作成は独立した処理にします。すべての待機に期限を設け、エンドポイント、所有者、最後の状態を報告します。パイプの欠落、ALPC の通信相手の異常終了、再起動、HKCU の永続化をテストします。依存先が実際に不足していると確認できた場合に限り、対象を絞った互換処理を追加し、本来の提供元を使うテストも用意します。
4. **ローダーとデバイスの検証範囲**

   最初のスレッドと新規スレッドの TLS コールバック、SxS マニフェストの選択、遅延インポート、DLL の欠落について、ゲスト側のテストを実行します。コールバックの順序と失敗時のコードを検証します。ストレージ、ネットワーク、入力用の NT デバイスパスは、Android 側で操作が許可される場合と拒否される場合の両方で確認します。
5. **対話型シェル**

   サービス起動後に cmd、PowerShell、エクスプローラーのフォルダーウィンドウが開くことを必須とします。Vulkan と CPU による代替描画の両方で、メッセージキュー、入力、GDI、D3D の画面表示を確認します。サービスのウィンドウが対話型デスクトップに現れず、ログオフ後もサービスが動作を続けることを確認します。Windows シェルの置き換えと DWM については、それぞれ別に進捗を管理します。
