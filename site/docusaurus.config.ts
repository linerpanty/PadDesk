import {themes as prismThemes} from 'prism-react-renderer';
import type {Config} from '@docusaurus/types';
import type * as Preset from '@docusaurus/preset-classic';
import repoLinks from './plugins/repo-links';
import software from './plugins/software';

const github = 'https://github.com/linerpanty/PadDesk';

const config: Config = {
  title: 'PadDesk',
  tagline: 'Android スマホ・タブレットで Windows アプリを使う',
  favicon: 'paddesk.svg',
  url: process.env.PADDESK_SITE_URL || 'http://localhost:3000',
  baseUrl: '/',
  trailingSlash: false,
  future: {v4: true},
  onBrokenLinks: 'throw',
  onBrokenAnchors: 'throw',
  markdown: {format: 'detect', hooks: {onBrokenMarkdownLinks: 'throw', onBrokenMarkdownImages: 'throw'}},
  i18n: {defaultLocale: 'ja', locales: ['ja']},

  presets: [
    [
      'classic',
      {
        docs: {
          path: '../docs',
          sidebarPath: './sidebars.ts',
          editUrl: ({docPath}) => `${github}/edit/main/docs/${docPath}`,
          beforeDefaultRemarkPlugins: [repoLinks],
        },
        // The original project's posts are archived under site/blog.
        blog: false,
        theme: {customCss: './src/css/custom.css'},
      } satisfies Preset.Options,
    ],
  ],

  plugins: [software],

  themeConfig: {
    colorMode: {respectPrefersColorScheme: true},
    navbar: {
      title: 'PadDesk',
      logo: {alt: '', src: 'paddesk.svg', width: 32, height: 32},
      items: [
        {type: 'docSidebar', sidebarId: 'docs', label: '使い方', position: 'left'},
        {to: '/software', label: 'アプリを探す', position: 'left'},
        {href: `${github}/blob/main/CHANGELOG.md`, label: '変更履歴', position: 'left'},
        {href: `${github}/releases/latest`, label: 'ダウンロード', position: 'right'},
        {href: github, label: 'GitHub', position: 'right'},
      ],
    },
    footer: {
      links: [
        {
          title: 'タブレットで使う',
          items: [
            {label: 'インストール', to: '/docs/install'},
            {label: '画面と入力の設定', to: '/docs/tablet'},
            {label: 'アプリの動作記録', to: '/docs/programs'},
          ],
        },
        {
          title: '動作確認',
          items: [
            {label: '既知の制限', to: '/docs/roadmap#既知の制限'},
            {label: '不具合を報告', href: `${github}/issues/new/choose`},
            {label: 'リリース一覧', href: `${github}/releases`},
          ],
        },
        {
          title: '開発資料',
          items: [
            {label: 'ソースコード', href: github},
            {label: '内部の仕組み', to: '/docs/architecture'},
            {label: 'ライセンスと追加条件', to: '/docs/license'},
          ],
        },
      ],
      copyright: `<p>PadDesk は <a href="https://github.com/everettjf/PocketNT">PocketNT</a> をもとにした独立した改変版です。元のプロジェクトの着想となった <a href="https://github.com/tiann/iDroid">iDroid</a> に感謝します。</p>
        <p>Windows は Microsoft、Android は Google の商標です。</p>`,
    },
    prism: {theme: prismThemes.github, darkTheme: prismThemes.vsDark, additionalLanguages: ['bash']},
  } satisfies Preset.ThemeConfig,
};

export default config;
