# 開発に参加する方へ

このリポジトリでは Android スマホ・タブレット向けに **PadDesk** を開発しています。元の [PocketNT](https://github.com/everettjf/PocketNT) での検証結果と、PadDesk での動作を区別して記録してください。

## 動作報告と提案

- [端末での動作報告](https://github.com/linerpanty/PadDesk/issues/new?template=device.yml)には、端末名、Android と PadDesk のバージョン、Windows の言語、どこまで動作したかを記入します。画面の表示に問題がある場合は、画面の向き、解像度、外部モニターの有無も記入してください。
- [プログラムの不具合](https://github.com/linerpanty/PadDesk/issues/new?template=program.yml)には、プログラム名、バージョン、入手先、再現手順を添えてください。
- 「ヘルプとフィードバック」→「問題を報告」からログを保存できます。ログを添付する前に、個人情報や認証情報を削除してください。脆弱性については[セキュリティ報告の手順](SECURITY.md)をご覧ください。
- [既知の制限](docs/roadmap.md#既知の制限)や既存の Issue を確認し、大きな変更は実装前に[機能の提案](https://github.com/linerpanty/PadDesk/issues/new?template=feature.yml)で相談してください。

## クリーンルーム開発

PocketNT は Microsoft のコードを含まず、PadDesk も同じ方針を守ります。実装の根拠として利用できるのは、公開ドキュメント、公開ヘッダー、公開シンボルから分かるデータ構造、実行時に外部から観察できるシステムコールとその引数・結果です。

流出したソースコード、Microsoft 製ソフトウェアを逆コンパイルしたコード、ライセンス上利用できない他プロジェクトのコードは使わないでください。Windows のソースコードを見たことがある方は、その範囲の実装への参加を控えてください。

**テスト目的でも Windows や他社製プログラムのファイルをコミットしないでください。** 署名鍵、パスワード、個人のログもリポジトリに含めないでください。

## 実装と翻訳の方針

変更前後の動作を比較し、テスト条件と結果、実機で未確認の項目を変更履歴やプルリクエストに記載してください。[現在の確認項目](docs/roadmap.md#次に実機で確認すること)

- ARM64 プログラムを直接実行し、x64 と x86（32 ビット）には Windows 付属の変換機能を使います。
- 一度に 1 つの [Windows バージョン](docs/windows-image.md)を対象に、全体を通してテストします。
- このリポジトリの利用者向けの説明は日本語で書いてください。識別子やコード内のコメントは、周囲の実装に合わせます。元の PocketNT へ変更を提案するときは、[上流の開発方針](https://github.com/everettjf/PocketNT/blob/main/CONTRIBUTING.md)もご確認ください。
- アプリは英語を含む 25 言語に対応しています。テキストを追加する場合は、英語と簡体字中国語のリソースを用意してください。未翻訳の言語には英語が表示されます。対応できなかった翻訳はプルリクエストに明記してください。

## ビルドとテスト

[PadDesk のビルド手順](docs/tablet.md#開発用ビルド)と[開発ガイド](docs/development.md)に沿って環境を用意します。Android 端末を使わない確認は、リポジトリのルートで実行できます。

```bash
./scripts/test_pad_host.sh
python3 scripts/check_tree.py
python3 scripts/issue_title.py --test
```

実機での確認には、変更内容に応じて次のスクリプトも使います。

```bash
./scripts/test_device.sh
./scripts/test_apps.sh
```

上流の公開リポジトリでは GitHub Actions が APK やゲスト環境の一部を検証します。PadDesk では公開時も正式な APK をリリースページから配布します。実施したテスト、確認できなかった項目、修正前後の動作をプルリクエストに記入してください。リリース前には [AGENTS.md](AGENTS.md) の実機確認が必要です。

不具合の修正には、可能な限り再現テストを添えてください。ゲスト側のテストは `tests/guest` に置き、期待値が Windows の表示言語に左右されないようにします。コメントには実装を選んだ理由を書いてください。

## ライセンスとコミュニケーション

提供された変更には [GPL バージョン 3](LICENSE) と[名称・アイコンに関する追加条件](docs/license.md)が適用されます。

相手に敬意を払い、具体的なコードや動作について話してください。嫌がらせの投稿は管理者が削除し、繰り返す人は参加を制限します。
