import React, {useState} from 'react';
import Link from '@docusaurus/Link';
import Layout from '@theme/Layout';
import type {Build, Program, Software as List} from '../../plugins/software';
import styles from './Software.module.css';

const github = 'https://github.com/linerpanty/PadDesk';
const KINDS = {all: 'すべて', arm64: 'ARM64', x64: 'x64', x86: 'x86'} as const;
type Kind = keyof typeof KINDS;

/** The form for a program, with what is known already filled in. */
function report(program = '') {
  const q = new URLSearchParams({template: 'program.yml'});
  if (program) {
    q.set('title', `${program}: `);
    q.set('program', program);
  }
  return `${github}/issues/new?${q}`;
}

function Tested({kind, build, name}: {kind: Exclude<Kind, 'all'>; build: Build; name: string}) {
  return (
    <div className={styles.build}>
      <p className={styles.head}>
        <span className={styles[kind]}>{KINDS[kind]}</span> {build.version}
        {build.limited && <span className={styles.limited}>制限あり</span>}
      </p>
      <p><b>入手方法</b> {build.get}</p>
      {build.help && <p><Link to={`/docs/programs#${build.help}`}>インストール手順</Link></p>}
      <p><b>確認内容</b> {build.tried}</p>
      <Link to={report(`${name} ${build.version}, ${KINDS[kind]}`)} aria-label={`${name} の ${KINDS[kind]} 版の不具合を報告`}>不具合を報告</Link>
    </div>
  );
}

export default function Software({software}: {software: List}) {
  const [text, setText] = useState('');
  const [kind, setKind] = useState<Kind>('all');
  const count = (k: Kind) => software.programs.filter((p) => k === 'all' || p[k]).length;
  const wanted = (name: string) => name.toLowerCase().includes(text.trim().toLowerCase());
  const reported = software.reported.filter((p) => wanted(p.name));
  const shown = software.programs.filter((p: Program) => (kind === 'all' || p[kind]) && wanted(p.name));
  return (
    <Layout title="Windows アプリの動作記録" description="ARM64・x64・x86 別に、Windows アプリの入手方法と確認した操作、制限を検索できます。">
      <main className={styles.wrap}>
        <h1>Windows アプリの動作記録</h1>
        <p className={styles.lead}>
          PocketNT の開発元が {software.tested} で確認した結果を検索できます。
          <Link to="/docs/programs">PadDesk で確認した操作と結果</Link>もご覧ください。
          複数の版がある場合は、まず ARM64 版を選んでください。
        </p>
        <div className={styles.bar}>
          <input type="search" value={text} onChange={(e) => setText(e.target.value)} placeholder="アプリ名で検索" aria-label="アプリ名で検索" />
          <div role="group" aria-label="CPU の種類">
            {(Object.keys(KINDS) as Kind[]).map((k) => (
              <button key={k} type="button" aria-pressed={kind === k} onClick={() => setKind(k)}>{KINDS[k]} <span>{count(k)}</span></button>
            ))}
          </div>
        </div>
        <p className={styles.none} role="status">
          {shown.length === 0 && (kind !== 'all' || reported.length === 0) && <>該当する記録がありません。<Link to={report(text.trim())}>動作を報告する</Link></>}
        </p>
        <ul className={styles.list}>
          {shown.map((p) => (
            <li key={p.name}>
              <h2><Link to={p.url}>{p.name}</Link></h2>
              {p.arm64 && (kind === 'all' || kind === 'arm64') && <Tested kind="arm64" build={p.arm64} name={p.name} />}
              {p.x64 && (kind === 'all' || kind === 'x64') && <Tested kind="x64" build={p.x64} name={p.name} />}
              {p.x86 && (kind === 'all' || kind === 'x86') && <Tested kind="x86" build={p.x86} name={p.name} />}
            </li>
          ))}
        </ul>
        {kind === 'all' && reported.length > 0 && (
          <section aria-labelledby="reported">
            <h2 id="reported" className={styles.reported}>利用者からの報告</h2>
            <p>PocketNT の利用者から届いた報告です。PadDesk での動作は確認していません。</p>
            <ul className={styles.list}>
              {reported.map((p) => (
                <li key={p.name}>
                  <h2><Link to={p.url}>{p.name}</Link></h2>
                  <div className={styles.build}>
                    <p className={styles.head}>
                      {p.kind.toLowerCase() in KINDS && <span className={styles[p.kind.toLowerCase()]}>{p.kind}</span>}
                      {p.limited && <span className={styles.limited}>制限あり</span>}
                    </p>
                    <p><b>報告内容</b> {p.what}</p>
                    {p.issue && <Link to={p.issue}>報告を読む</Link>}
                  </div>
                </li>
              ))}
            </ul>
          </section>
        )}
        <section className={styles.notes}>
          <h2>動作を報告する</h2>
          <p>
            PadDesk の「ヘルプとフィードバック」→「問題を報告」でログを確認し、個人情報を除いてから
            <Link to={report()}>GitHub で報告</Link>してください。一覧にないアプリも報告できます。
          </p>
          <h2>利用上の制限</h2>
          <p>
            PadDesk は Microsoft Store のアプリや専用ドライバーが必要なプログラムに対応していません。OpenGL にも使えない機能があります。
            <Link to="/docs/programs#インストール時の注意点">インストール時の注意点</Link>と
            <Link to="/docs/programs#動作しないプログラム">動作しないアプリとその理由</Link>を確認してください。
          </p>
        </section>
      </main>
    </Layout>
  );
}
