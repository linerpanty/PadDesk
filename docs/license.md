# ライセンスと名称・アイコンの追加条件

PadDesk は PocketNT のソースコードをもとにした改変版です。コードには [GNU 一般公衆ライセンス バージョン 3（GPL v3）](../LICENSE)と、[名称とアイコンに関する追加条件](../ADDITIONAL-TERMS.md)が適用されます。以下は追加条件の参考訳です。正式な条件はリンク先の原文をご確認ください。

PadDesk の改変日は 2027 年 1 月 2 日です。各版の変更内容は[変更履歴](../CHANGELOG.md)で確認できます。配布 APK に対応するソースは、[リリース一覧](https://github.com/linerpanty/PadDesk/releases)で該当バージョンの「Source code」を選んで取得してください。展開したフォルダーの `LICENSE`、`ADDITIONAL-TERMS.md`、`third-party-notices/` にライセンスと著作権表示があります。

## 展開用のライブラリ

Android 版のセットアップ補助プログラムは、[7-Zip の LZMA SDK](https://www.7-zip.org/sdk.html) に含まれるパブリックドメインの C デコーダーを使用します。[ビルド対象の一覧](../app/native/7zip.cmake)と[入手元・ビルド手順](tablet.md#開発用ビルド)を確認できます。

APK に Windows 用の 7-Zip は含まれません。必要なときに公式配布物がダウンロードされ、展開に使う `7z.exe` と `7z.dll` が専用フォルダーに保存されます。この2ファイルには [7-Zip のライセンス](https://www.7-zip.org/license.txt)が適用されます。

APK に Google Chrome は含まれません。「プログラムを入手」で Google Chrome を選ぶと、Google から ARM64 版がダウンロードされ、ファイルのハッシュが[確認済みの SHA-256](https://github.com/microsoft/winget-pkgs/blob/df97e682554f536f23a8bd4f07499a85902bbe72/manifests/g/Google/Chrome/159.0.8154.113/Google.Chrome.installer.yaml) と照合されます。Google がファイルを更新した後は、新しいハッシュが PadDesk に反映されるまで、この方法ではインストールできません。

## キーボードと描画処理

PC キーボードは Oh My Term からの移植です。[作者による許諾の記録](https://github.com/everettjf/PocketNT/pull/531)に基づき、PocketNT のライセンスで提供しています。辞書は含みません。

Vulkan の生成コードには The Khronos Group Inc. の著作権表示があります。[Vulkan-Headers の MIT ライセンス](../third-party-notices/vulkan-headers-MIT.txt)を参照してください。

## ビルドに使用したツールとランタイム

[Android NDK r29](../third-party-notices/android-ndk-r29.txt)、[MinGW-w64](../third-party-notices/COPYING)、[Zig](../third-party-notices/zig.txt)、[LLVM](../third-party-notices/llvm-mingw.txt) などの著作権表示と利用条件は [third-party-notices](https://github.com/linerpanty/PadDesk/tree/main/third-party-notices) にまとめています。各配布元の表示には、APK に含まれないコンポーネントの記述もあります。

## 追加条件の参考訳

PocketNT は GNU 一般公衆ライセンス バージョン 3 のもとで提供されます。ここに記す条件は、同ライセンス第 7 条の (c)、(d)、(e) で認められた追加条件です。バージョン 0.2.9 以降、このリポジトリに含まれる著作物のうち、著作権者が本条件を追加したものに適用されます。

1. **名称とアイコンに関する権利**　本ライセンスは、商標法その他の同様の法律に基づく「PocketNT」という名称または PocketNT のアイコンに関する権利を許諾しません。
2. **改変版であることの明示**　改変版を配布する場合、それを PocketNT やその一種として紹介してはいけません。改変版の名称には「PocketNT」、その前後に別の語句を加えた名称、または混同しやすい名称を使用できません。アイコンにも PocketNT のアイコンや、それと混同しやすいものを使用できません。アプリ ID に `com.pocketnt.app` を使用することもできません。
3. **宣伝目的での使用の禁止**　PocketNT やその著者の名前を改変版の宣伝に使用したり、元の著者が改変版の制作、検証、サポートを行っているかのように示したりしてはいけません。

次の行為には、個別の許可は必要ありません。

- 「PocketNT をベースにしている」「PocketNT のフォークである」などと出所を正確に記載し、GPL の要件に従って著作権や著作者の表示を残すこと。
- 変更を加えていない PocketNT のコピーを、元の名前とアイコンで再配布すること。
- ファイル名、パッケージ名、変数名など、ソースコード内で名称を使うこと。
- 自分で利用するために改変版をビルドすることや、プルリクエストを送るために GitHub 上でフォークしてビルドすること。

これらの条件は、GPL に基づいてコードを使用、研究、改変、共有する権利を制限しません。元のアイコンの Android ロボットは Google の著作物であり、[クリエイティブ・コモンズ 表示 3.0](https://creativecommons.org/licenses/by/3.0/) のもとで提供されています。上記の条件は、同ライセンスで許諾された権利を制限しません。
