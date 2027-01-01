import type {SidebarsConfig} from '@docusaurus/plugin-content-docs';

const sidebars: SidebarsConfig = {
  docs: [
    {type: 'category', label: 'PadDesk の使い方', collapsible: false, items: ['install', 'tablet', 'use', 'programs', 'windows-image']},
    {type: 'category', label: '開発と検証', collapsible: false, items: ['roadmap', 'architecture', 'development', 'license']},
    {type: 'category', label: '技術資料', collapsed: true, items: ['hardware', 'user-boot', 'vulkan', 'usb-optical']},
    {type: 'category', label: '上流の参考資料', collapsed: true, items: ['upstream-changelog', 'upstream-roadmap', 'linux', 'macos']},
  ],
};

export default sidebars;
