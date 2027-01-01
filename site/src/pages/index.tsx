import React from 'react';
import Link from '@docusaurus/Link';
import Layout from '@theme/Layout';
import styles from './index.module.css';

const github = 'https://github.com/linerpanty/PadDesk';

export default function Home() {
  return (
    <Layout title="Android スマホ・タブレットで Windows アプリを使う" description="PadDesk のインストール、タッチ操作、通知領域、日本語入力、外部モニターの設定を紹介します。">
      <main className={styles.wrap}>
        <header>
          <h1>PadDesk</h1>
          <p className={styles.lead}>Android スマホ・タブレットで Windows アプリを使うための実行環境です。</p>
          <div className={styles.go}>
            <Link className={styles.main} to={`${github}/releases/latest`}>最新版を入手</Link>
            <Link to="/docs/install">インストール手順</Link>
          </div>
          <p className={styles.note}>PocketNT と併用できます。PocketNT の Windows 環境や設定は PadDesk に自動では引き継がれません。</p>
        </header>

        <section>
          <h2>0.3.18 の変更点</h2>
          <p>Android でコピーした文字や画像を Windows で使うには、「☰ → その他 → クリップボード → 今回だけ送る」を選び、Windows 側で貼り付けます。</p>
          <p>自動送信は初期設定でオフです。オンにしても、コピー元のアプリが機密と指定した内容は自動送信されません。</p>
          <p>「プログラムを入手」で Chrome を選ぶと、インストーラーの SHA-256 が確認済みの値と照合されます。値が一致しない場合はインストールが中止されます。</p>
        </section>
        <section>
          <h2>タブレットの使い方に合わせる</h2>
          <div className={styles.uses}>
            <div>
              <h3>指で操作する</h3>
              <p>通知領域のアイコンを長押しすると、メニューが表示されます。通知を確認するには時計をタップします。</p>
              <Link to="/docs/tablet#タスクバーと通知領域">タスクバーと通知領域</Link>
            </div>
            <div>
              <h3>文書を読む、書く</h3>
              <p>縦向きと横向きで別々の解像度を選べます。入力時の高さを自動調整する設定では、キーボードの上にデスクトップが表示されます。</p>
              <Link to="/docs/tablet#画面の向きと日本語入力">画面と日本語入力</Link>
            </div>
            <div>
              <h3>外部モニターを使う</h3>
              <p>モニターに作業画面を映し、手元の端末をタッチパッドやテンキーとして使えます。</p>
              <Link to="/docs/use#大きな画面でマウスやキーボードを使う">外部画面と入力の設定</Link>
            </div>
          </div>
        </section>
        <section>
          <h2>始める前に</h2>
          <p>Android 10 以降を搭載し、メモリのページサイズが 4 KB の ARM64 端末を使ってください。約 14 GB の空き容量と Windows 11 のライセンスが必要です。初回セットアップ時に Microsoft から Windows がダウンロードされます。</p>
          <p>更新する前に作業を保存し、PadDesk を終了してください。アンインストールせずに新しい APK を開くと、上書きして更新できます。</p>
          <div className={styles.go}>
            <Link to="/docs/tablet#ダウンロードと上書き更新">更新方法</Link>
            <Link to="/software">アプリの動作記録</Link>
            <Link to="/docs/roadmap#既知の制限">既知の制限</Link>
          </div>
        </section>
      </main>
    </Layout>
  );
}
