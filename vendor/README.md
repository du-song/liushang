# 源码与许可

流觞项目原创部分按 [AGPL-3.0-only](../LICENSE) 提供。[SiZhu 合成引擎与适配器](https://github.com/du-song/sizhu/commit/47bfafd49aa7f637833567590e101ad1fd42474cb0a42371534038a218b8f25a)采用 AGPL-3.0-only。Felucca 保留 GPL-3.0-only，组合使用依照两种许可证的第 13 条。已有 GPL 版本的许可不变。第三方库、字体和板级支持包各自保留原许可。

运行 `make prepare` 解开以下两个离线源码包，从 `sizhu-engine` 子模块生成适配器并核对上游版本和文件。源码 ZIP 随附构建所需的引擎源码，可离线解包构建。打包脚本会在分发目录生成 Liushang-source.zip。分发或托管时将它和所有 HTML 放在一起，供使用者从「关于」或「演奏指南」下载对应源码。镜像与源码应一同分发。

| 归档 | 包含的内容与许可文件 |
| --- | --- |
| sizhu-fa561bc.tar.xz | [du-song/fm1-sizhu fa561bc](https://github.com/du-song/fm1-sizhu/commit/fa561bc46938aae497bd9b990175ddd044c36f53a44ab3e9f2090800df878ac5) 的构建源码、Felucca、BSP、已生成的表、构建工具和 hostsim。见解包后的 upstream/src/LICENSE、LICENSING.md、CREDITS.md 与 LICENSES 目录 |
| web-assets.tar.xz | Web 版使用的 Ma Shan Zheng、Inter Tight 字体子集与未修改的 [lamejs 1.2.1](https://www.npmjs.com/package/lamejs/v/1.2.1) 源码及库。见 upstream/src/LICENSES/OFL-*、web/lamejs/LICENSE、COPYING.LESSER 与库内说明 |

屏幕按需栅格化 [Noto CJK](https://github.com/notofonts/noto-cjk) 的简体中文字形。Noto Sans CJK © 2014–2021 Adobe，Noto Serif CJK © 2017–2024 Adobe，使用 SIL Open Font License 1.1，全文见 upstream/src/LICENSES/OFL-NotoSansSC.txt。

安装页的 [USB-MIDI、备份与包读取代码](../installer/vendor) 来自 [SiZhu web/vendor](https://github.com/du-song/fm1-sizhu/tree/bccd19ed2dda517adee1818afbab6907506a03724c6a491e71ef0b1d40ea476e/web/vendor)，保留 GPL-3.0-only。fm1pkg-reader.js 仅摘取标识、逻辑镜像与校验和函数。板端定制由 tools/device.py 在编译副本中完成，保留上游原始版权和许可。

固件包使用 JieLi AC79 SDK d179b4484759423312073f5fbb232501aa491047 的 uboot.boot、cfg_tool.bin、cfg/eq_cfg_hw.bin，按 Apache-2.0 分发。见 upstream/src/LICENSES/Apache-2.0.txt、UPSTREAM.lock 与 firmware/bsp/NOTICE。构建时从本地 SDK 读取并验证三份文件。
