# 源码与许可

Copyright (C) 2026 Song Du

流觞原创部分采用 [AGPL-3.0-only](../LICENSE)。[FM-1 主机代码](../fm1-host)提供板级支持、Felucca、构建工具和模拟器接口。它的 `src/sizhu-engine` 子模块提供[丝竹声音合成引擎](https://github.com/du-song/sizhu)与适配器，两者采用 [MPL-2.0](../fm1-host/src/LICENSES/MPL-2.0.txt)。构建时从锁定的引擎速查表按永久乐器 ID 提取 22 个中文名称，生成设备与模拟器共用的显示表。

Felucca 保留 GPL-3.0-only，与流觞原创代码的组合使用依照 GPLv3 和 AGPLv3 的第 13 条。第三方库、字体和板级支持包各自保留原许可。详见源码包中的 `fm1-host/src/LICENSE`、`LICENSING.md`、`CREDITS.md`、`LICENSES` 及 `sizhu-engine/LICENSE`。

屏幕使用 Noto Sans CJK 和 Noto Serif CJK 的简体中文字形，© 2014–2024 Adobe，采用 SIL Open Font License 1.1。固件构建从 JieLi AC79 SDK d179b4484759423312073f5fbb232501aa491047 读取并核对 uboot.boot、cfg_tool.bin 和 cfg/eq_cfg_hw.bin，按 Apache-2.0 分发。详见 `UPSTREAM.lock` 与 `firmware/bsp/NOTICE`。

[离线安装器](https://sizhu.org/fm1-liushang/Liushang-Install.bin)和[网站](https://sizhu.org)共用 GPL-3.0-only 的 FM-1 USB 驱动。网站的 MP3 导出使用 lamejs 1.2.1，源码和许可见 [lamejs](https://www.npmjs.com/package/lamejs/v/1.2.1)。
