# Windows プログラム向け Vulkan

ARM64・x64・x86 のアプリで、端末の GPU が対応する Vulkan 1.3 までの機能を使えます。端末の GPU が有効で必要なファイルがそろっていれば、ドライバーは Windows に自動で登録されます。

## 描画経路

```text
Direct3D  アプリ → d3d11.dll    → pntd3d.dll → pntgpu → 端末の Vulkan
Vulkan    アプリ → vulkan-1.dll → pntvk.dll  → pntvk  → 端末の Vulkan
```

Direct3D には PadDesk の小さな画像の一括転送、部分更新、GPU の上限確認が引き続き適用されます。Vulkan を直接呼び出すアプリごとに専用プロセスが起動されます。

| 構成要素 | 役割 |
| --- | --- |
| [Windows 側](../driver/vulkan/guest.cpp) | Windows のローダーが読み込むドライバーです。コマンドバッファーの記録が完了した時点でまとめて送ります。 |
| [共有メモリ](../driver/vulkan/protocol.hpp) | 16 本の通信経路を用意し、別スレッドからの要求を並行して処理します。 |
| [カーネル](../kernel/src/win32k/vulkan.cpp) | 専用プロセスの起動、メモリの共有、スレッドの待機と通知、ウィンドウへの表示を担当します。 |
| [ホスト側](../driver/vulkan/host.cpp) | 端末のドライバーを呼び出します。Android では `libpntvk.so` として APK に含まれます。 |

Windows のローダー `vulkan-1.dll` は Windows またはアプリが提供します。`System32` には ARM64 用の `pntvk.dll` と x64 用の `pntvk64.dll` が配置されます。32 ビット環境がある場合は、`SysWOW64` に x86 用のドライバーと `pntvk.json` も配置されます。

## メモリと互換性

- GPU が公開したファイルと Vulkan が割り当てたメモリの対応を調べます。ドライバー固有の管理情報を壊さないよう、[複数箇所の一致](../driver/vulkan/mapped_memory.hpp)を確認してからファイル側に書き込みます。
- Mali などで GPU 側から共有できない場合は、Linux 側で確保したバッファーがドライバーに対応した形式で渡されます。それでも共有できない場合は変更箇所だけがコピーされます。
- 利用できる拡張機能は GPU とドライバーによって変わります。別プロセスや Direct3D とのメモリ共有、動画処理、レイトレーシングには対応していません。

## 検査と開発

`pntvk --probe` でホストの GPU 名と Vulkan バージョンを確認できます。アプリ側のテストは [検出](../tests/guest/vk_smoke.cmd)、[オブジェクト管理と待機](../tests/guest/vk_objects.cmd)、[描画と画素の比較](../tests/guest/vk_draw.cmd) です。実機での検査方法は[開発ガイド](development.md)を参照してください。

[型と呼び出しの定義](../driver/vulkan/gen)は Khronos の [vk.xml 1.4.329](https://github.com/KhronosGroup/Vulkan-Headers/blob/v1.4.329/registry/vk.xml) から生成済みです。通常のビルドでは再生成する必要はありません。対象の拡張機能を変更するときは [generate.py](../driver/vulkan/generate.py) を編集し、リポジトリのルートから `python3 driver/vulkan/generate.py /path/to/vk.xml` を実行します。
