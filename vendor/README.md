# 源码与许可

流觞项目原创部分按 [AGPL-3.0-only](../LICENSE) 提供。SiZhu 与 Felucca 保留 GPL-3.0-only，组合使用依照两种许可证的第 13 条。已有 GPL 版本的许可不变。第三方库、字体和板级支持包各自保留原许可。

运行 `python3 tools/prepare.py` 解开以下两个离线源码包。打包脚本会在分发目录生成 Liushang-source.zip。分发或托管时将它和所有 HTML 放在一起，供使用者从「关于」或「演奏指南」下载对应源码。镜像与源码应一同分发。

| 归档 | 包含的内容与许可文件 |
| --- | --- |
| sizhu-4a07fca.tar.xz | [du-song/fm1-sizhu 4a07fca](https://github.com/du-song/fm1-sizhu/commit/4a07fca474365b2c40683eb187c584018c9a072aff25c2efa153e66de4b3804e) 的构建源码、Felucca、BSP、引擎、已生成的表、构建工具和 hostsim。见解包后的 upstream/src/LICENSE、LICENSING.md、CREDITS.md 与 LICENSES 目录 |
| web-assets.tar.xz | Web 版使用的 Ma Shan Zheng、Inter Tight 字体子集与未修改的 [lamejs 1.2.1](https://www.npmjs.com/package/lamejs/v/1.2.1) 源码及库。见 upstream/src/LICENSES/OFL-*、web/lamejs/LICENSE、COPYING.LESSER 与库内说明 |

屏幕按需栅格化 [Noto CJK](https://github.com/notofonts/noto-cjk) 的简体中文字形。Noto Sans CJK © 2014–2021 Adobe，Noto Serif CJK © 2017–2024 Adobe，使用 SIL Open Font License 1.1，全文见 upstream/src/LICENSES/OFL-NotoSansSC.txt。

