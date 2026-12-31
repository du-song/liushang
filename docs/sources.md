# 源码与许可

流觞原创部分采用 [AGPL-3.0-only](../LICENSE)。[FM-1 主机代码](../fm1-host)提供板级支持、Felucca、构建工具和模拟器接口。它的 `src/sizhu-engine` 子模块提供[丝竹声音合成引擎](https://github.com/du-song/sizhu)与适配器。流觞使用这两份锁定版本的源码，构建时生成设备所需的表。

Felucca 保留 GPL-3.0-only，组合使用依照两种许可证的第 13 条。第三方库、字体和板级支持包各自保留原许可。详见源码包中的 `fm1-host/src/LICENSE`、`LICENSING.md`、`CREDITS.md`、`LICENSES` 及 `sizhu-engine/LICENSE`。

屏幕使用 Noto Sans CJK 和 Noto Serif CJK 的简体中文字形，© 2014–2024 Adobe，采用 SIL Open Font License 1.1。固件构建从 JieLi AC79 SDK d179b4484759423312073f5fbb232501aa491047 读取并核对 uboot.boot、cfg_tool.bin 和 cfg/eq_cfg_hw.bin，按 Apache-2.0 分发。详见 `UPSTREAM.lock` 与 `firmware/bsp/NOTICE`。

[离线安装器](https://github.com/du-song/sizhu-web/tree/main/web/installer)和[网站](https://github.com/du-song/sizhu-web)共用 GPL-3.0-only 的 [FM-1 USB 驱动](https://github.com/du-song/sizhu-web/tree/main/web/vendor)。网站的 MP3 导出使用 lamejs 1.2.1，源码和许可随网站源码分发。
