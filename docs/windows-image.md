# Windows イメージ

PadDesk は独自のカーネルを搭載しています。Windows 本体のプログラムや DLL は Microsoft のもので、アプリにもこのリポジトリにも含まれていません。初回セットアップ時に、これらを含む ARM64 版 Windows 11 のイメージが Microsoft からダウンロードされます。イメージには Microsoft のライセンス条項が適用されます。

## 対応バージョンとファイル形式

PadDesk のセットアップは **Windows 11 Pro 26H2（ビルド 26300.10251）** を対象にしています。ほかのバージョンはサポート対象外です。

PadDesk を上書き更新しても、インストール済みの Windows のバージョンは変わりません。現在は 24H2 でテストしていません。26H2 に移行するには「Windows を再インストール」を選びます。ユーザーのファイルは残りますが、インストールしたプログラムと設定は削除されます。

イメージはインストール済みの Windows を圧縮した `.esd`（Electronic Software Download）ファイルです。Microsoft のメディア作成ツールも、インストールメディアの作成時に同じファイルをダウンロードします。

| 言語 | ファイル | SHA-256 |
| --- | --- | --- |
| 英語（米国） | [6.44 GB](http://dl.delivery.mp.microsoft.com/filestreamingservice/files/a59019b7-e04b-4a43-8182-4b30dbd9e1f2/26300.10251.261209-2346.26h2_ge_release_svc_refresh_CLIENTCONSUMER_RET_A64FRE_en-us.esd) | `72a1aa95966f4b077f97a048dcdbdc09166a9bb0b8a43effd384f3976783c77a` |
| 中国語（簡体字） | [6.66 GB](http://dl.delivery.mp.microsoft.com/filestreamingservice/files/46ffa33a-ee7f-4ca7-83c8-1505e8816c76/26300.10251.261209-2346.26h2_ge_release_svc_refresh_CLIENTCONSUMER_RET_A64FRE_zh-cn.esd) | `b67c917daca0104ec1c01e35048f569026539d7f4ed082997d9200b7b055a795` |
| チェコ語 | [6.34 GB](http://dl.delivery.mp.microsoft.com/filestreamingservice/files/d92b1ee1-4bbe-4281-b9b6-004e64028c81/26300.10251.261209-2346.26h2_ge_release_svc_refresh_CLIENTCONSUMER_RET_A64FRE_cs-cz.esd) | `e974ab13e42a1ede215644d3866fb3496e52dc906269337e0bc3b2af6393d08e` |
| ドイツ語 | [6.47 GB](http://dl.delivery.mp.microsoft.com/filestreamingservice/files/a5341bd8-e05a-461c-931a-7191a97b8cff/26300.10251.261209-2346.26h2_ge_release_svc_refresh_CLIENTCONSUMER_RET_A64FRE_de-de.esd) | `f3edbd771e9999ba9ad546b6f67d8064c3f1275866fad9bdcbcd770a0b09d082` |
| スペイン語（スペイン） | [6.47 GB](http://dl.delivery.mp.microsoft.com/filestreamingservice/files/c28d1a93-6df8-48e5-b904-a8d0d7d6aa4f/26300.10251.261209-2346.26h2_ge_release_svc_refresh_CLIENTCONSUMER_RET_A64FRE_es-es.esd) | `ac16534403a3ffd83823090d0eed03b4f7db6ee8ea6d0fe9c90bb344603a97ac` |
| フランス語 | [6.49 GB](http://dl.delivery.mp.microsoft.com/filestreamingservice/files/5957d0b6-ace4-4fb7-91d8-030be41ec3dc/26300.10251.261209-2346.26h2_ge_release_svc_refresh_CLIENTCONSUMER_RET_A64FRE_fr-fr.esd) | `a5df3a17177b51e7448dd14daa98b5a2e471bd10355f49e9c50106ebb4e72323` |
| イタリア語 | [6.37 GB](http://dl.delivery.mp.microsoft.com/filestreamingservice/files/b493fa05-4ff4-48d3-8b3c-c64d9caabaf0/26300.10251.261209-2346.26h2_ge_release_svc_refresh_CLIENTCONSUMER_RET_A64FRE_it-it.esd) | `5ec780825ed3d7b1380c446d849beb4ace7f30486cdb645ff1c678322e99c582` |
| オランダ語 | [6.34 GB](http://dl.delivery.mp.microsoft.com/filestreamingservice/files/221af3d8-60f4-4b57-ab72-0d2ac96f2302/26300.10251.261209-2346.26h2_ge_release_svc_refresh_CLIENTCONSUMER_RET_A64FRE_nl-nl.esd) | `cfc6595e4ca10a4e924056151dc30236b07361fc2a5505eb24ec4515656740b8` |
| ポーランド語 | [6.37 GB](http://dl.delivery.mp.microsoft.com/filestreamingservice/files/1cfacdf1-461a-46dc-85e5-3525163417a0/26300.10251.261209-2346.26h2_ge_release_svc_refresh_CLIENTCONSUMER_RET_A64FRE_pl-pl.esd) | `65fbe204df1e8ae1a985dc5d989757803cbfbac5c073ada3e1bf1a1a7d8c23c4` |
| ポルトガル語（ブラジル） | [6.42 GB](http://dl.delivery.mp.microsoft.com/filestreamingservice/files/a88db6c5-2f70-4f5e-8d0f-ac2d045622e4/26300.10251.261209-2346.26h2_ge_release_svc_refresh_CLIENTCONSUMER_RET_A64FRE_pt-br.esd) | `703d180e7926c5f8925437f409908ed5168343c4369187a2a384d568e7796f4b` |
| ルーマニア語 | [6.29 GB](http://dl.delivery.mp.microsoft.com/filestreamingservice/files/bad3e093-79e6-4e07-bb73-f28bc27b1e5f/26300.10251.261209-2346.26h2_ge_release_svc_refresh_CLIENTCONSUMER_RET_A64FRE_ro-ro.esd) | `33364f7b034f7ea403fd6fd42314ff755196d8c352dfa008063e2d08ce4857be` |
| トルコ語 | [6.35 GB](http://dl.delivery.mp.microsoft.com/filestreamingservice/files/79dc69d6-8580-4965-b023-f091077d6696/26300.10251.261209-2346.26h2_ge_release_svc_refresh_CLIENTCONSUMER_RET_A64FRE_tr-tr.esd) | `a89b36e5f53dbf3a81fa53f565be3b677870065ec876894d2a651bdb7cfe4896` |
| ロシア語 | [6.40 GB](http://dl.delivery.mp.microsoft.com/filestreamingservice/files/be2c279f-ab4e-424e-8e25-4267630d575b/26300.10251.261209-2346.26h2_ge_release_svc_refresh_CLIENTCONSUMER_RET_A64FRE_ru-ru.esd) | `d9d61be7bc21bfd3150a61bbbaf0207acd4320783191d7ae966bb611f0c8cee4` |
| ウクライナ語 | [6.34 GB](http://dl.delivery.mp.microsoft.com/filestreamingservice/files/9d89dfaf-70d5-461e-b036-18877d0acb77/26300.10251.261209-2346.26h2_ge_release_svc_refresh_CLIENTCONSUMER_RET_A64FRE_uk-ua.esd) | `eaa6eeb71b622603cbf01f8aa12fe6e94c74a848b26137a08ce9ca955300adb3` |
| タイ語 | [6.35 GB](http://dl.delivery.mp.microsoft.com/filestreamingservice/files/2a1acf89-fc64-4fcf-a79d-6752d9fc0dd5/26300.10251.261209-2346.26h2_ge_release_svc_refresh_CLIENTCONSUMER_RET_A64FRE_th-th.esd) | `f66209077f76c5a3bc8bffffb0e2a4bf5f677ef52e0ff93580c6ebbe1fd63bd0` |
| アラビア語 | [6.40 GB](http://dl.delivery.mp.microsoft.com/filestreamingservice/files/de43fd8e-d02d-4b22-be2e-6fa35c8bc643/26300.10251.261209-2346.26h2_ge_release_svc_refresh_CLIENTCONSUMER_RET_A64FRE_ar-sa.esd) | `718d317583ab6503a5bb588c8a299886cc4dc0e3358687e8f08dc6d822d994b6` |
| 日本語 | [6.56 GB](http://dl.delivery.mp.microsoft.com/filestreamingservice/files/bafa0a96-ff13-47cd-bc61-bae4222b259c/26300.10251.261209-2346.26h2_ge_release_svc_refresh_CLIENTCONSUMER_RET_A64FRE_ja-jp.esd) | `03da463568f6b75b148de76ea78956222dcb8ad4bffd6c3e7d9118537a699f95` |
| 韓国語 | [6.38 GB](http://dl.delivery.mp.microsoft.com/filestreamingservice/files/9c068c8a-3956-42f8-a3cd-fdcab3b80e42/26300.10251.261209-2346.26h2_ge_release_svc_refresh_CLIENTCONSUMER_RET_A64FRE_ko-kr.esd) | `23a47a31e87698c77409a1d4f1fa5d564be7099dc898ad6e6e3cd630301ae62c` |
| 中国語（繁体字） | [6.56 GB](http://dl.delivery.mp.microsoft.com/filestreamingservice/files/b5ffe614-0f60-46e5-9374-e6ebfe4873c2/26300.10251.261209-2346.26h2_ge_release_svc_refresh_CLIENTCONSUMER_RET_A64FRE_zh-tw.esd) | `982b22a43059c6800b8026e8b1ca1942b3a97663843d2fab0ee23151b690e757` |

セットアップに使えるのは表のファイルだけです。ダウンロード先のサーバーとの通信は暗号化されていないため、インストール前にファイル全体の SHA-256 が表の値と照合されます。Windows のインストールに ISO ファイルは使えません。

将来 Microsoft が配布を終了しても、保存しておいたファイルを指定すれば使えます。元のプロジェクトでは週に 1 回、ファイルの配布が続いているかを確認しています。

### ダウンロード先の調べ方

Microsoft のカタログにはファイルごとの URL とチェックサムが載っています。メディア作成ツールは、次のリクエストでサーバーにカタログの場所を問い合わせます。

```
POST https://fe3.delivery.mp.microsoft.com/UpdateMetadataService/updates/search/v1/bydeviceinfo/
{"Products":"PN=Windows.Products.Cab.amd64&V=0.0.0.0","DeviceAttributes":"DUScan=1;OSVersion=10.0.26100.1"}
```

応答には `products.cab` の URL が含まれています。その中の `products.xml` には ARM64 版のファイルも記載されています。サーバーの証明書は Microsoft 独自の 2011 年のルート証明書に由来するため、Windows 以外のパソコンではそのルート証明書を追加する必要がある場合があります。

## 保存場所

イメージは端末の `Download/PocketNT` フォルダーに保存されます。Windows の再インストールに使う場合は残しておきます。別の端末にもコピーできます。不要ならセットアップの最終画面かファイルマネージャーで削除します。

ファイルはアプリをアンインストールしても残ります。再インストール直後のアプリにはファイルへのアクセスが許可されていないため、「ファイルを選択」で改めて指定してください。

パソコンでもダウンロードできます。端末への転送には USB ケーブルなど、4 GB を超えるファイルを扱える方法を使ってください。

## 必要な空き容量

イメージの保存に約 6.4 GB、そこから展開するファイルに Microsoft Edge を含めて約 5 GB を使います。プログラムを使ううちに、実行用に準備した DLL のコピーが最大で数百 MB、端末のプロセッサ向けにコンパイルした .NET ライブラリが 220 MB 追加されます。

## 言語

Windows の表示言語はイメージで決まります。変更するには Windows を再インストールします。英語版の Windows でも、中国語、日本語、韓国語のテキストを表示したり、ファイルを開いたり、文字を入力したりできます。英語になるのは Windows 自身のメニューやダイアログです。ただし、Unicode に対応していない古いプログラムには、その言語の Windows が必要です。

Microsoft は各バージョンを 38 言語で提供しており、言語ごとにファイルが分かれています。PadDesk のカーネルは全言語のコードページとフォントに対応しています。アプリの選択肢に言語を追加するには、`WindowsImage.java` に 1 行追加し、少なくとも `scripts/test_language.sh` の簡易テストを実行します。

アプリ自体は 25 言語に対応し、端末の言語またはアプリで選んだ言語に従います。表示文言は `app/res/values/strings.xml` にあります。翻訳を追加するにはこのファイルをコピーして訳し、`app/res/xml/locales_config.xml` に 1 行追加します。

## 開発時に別のイメージを使う

`pntsetup` と `scripts/make_rootfs.py` はアプリよりも幅広いイメージを受け付けます。`pntsetup` は ARM64 版であればどのエディションでも、`.iso`、`.wim`、`.esd` ファイルを読み込めます。新しい Windows を試すときは、たとえば次のように実行します。

```bash
adb shell "cd /data/local/tmp/pnt && ./pntsetup list image.esd && ./pntsetup install image.esd 6 rootfs --edge"
```

`6` は一覧に表示されるエディションの番号です。その後、シェル、グラフィックスドライバー、オーディオライブラリを `rootfs/Windows/System32` に配置します。
