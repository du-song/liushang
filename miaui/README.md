# 流觞 · 掌机版

[按机型和系统查找下载](https://sizhu.org/miaui/)。所有版本均待实机验证。升级前请备份收藏，无需刷机。

| 安装包 | 机型与系统 | 安装和存档 |
| --- | --- | --- |
| liushang.zip | 已安装 PortMaster 的 Linux 掌机，如 R36S + ArkOS / ArkOS4Clone / dArkOS4Clone、RG35XX Plus / H / SP / 2024 + muOS、KNULLI 或 ROCKNIX | 把整个 ZIP 放在 ports/autoinstall 目录，启动 PortMaster。收藏在 `ports/liushang/conf/profile.bin`。卸载前请复制出来 |
| LiuShang-MiaUI.zip | 原版 RG35XX（ATM7039S）运行 MiaUI | WebADB 或解压至用户分区，打开 Ports → LiuShang。收藏在 `Profile/LiuShang/profile.bin` |
| LiuShang-Onion.zip | Miyoo Mini 和 Mini+（OnionOS 4.x） | 将包里的 App 合并到卡根目录，打开 Apps → LiuShang。收藏在 `Saves/CurrentProfile/saves/LiuShang/profile.bin` |
| LiuShang-Garlic.zip | 原版 RG35XX（ATM7039S）运行 GarlicOS 1.4.9 | 解压至游戏卡根目录，打开 PORTS → LiuShang。收藏在 `ROMS/PORTS/LiuShang/profile.bin` |
| LiuShang-Stock.zip | Anbernic H700 原厂 Stock OS 或 cbepx-me Stock Mod，需 SDL2 和 APPS | 合并 Roms 到游戏卡根目录，从 App Center → APPS 打开。收藏在 `Roms/APPS/LiuShang/profile.bin` |
| LiuShang-Garlic2.zip | RG35XX Plus、H、SP、RG28XX 上的 GarlicOS 2.x armhf | 合并 Library 到系统库所在卡根目录，从 Apps 打开。收藏在 `Library/Apps/LiuShang/profile.bin` |
| LiuShang-Miyoo.zip | Miyoo Mini / Mini Plus 原厂系统 | 合并 App 到卡根目录，在应用里打开。收藏在 `App/LiuShang/profile.bin`。与 OnionOS 版共用程序目录，请按系统二选一 |
| LiuShang-MinUI.zip | MinUI 的 rg35xxplus、tg5040、miyoomini，NextUI 的 h700、tg5040、tg5050 | 合并 Tools 到卡根目录，从 Tools 打开，不需要 PortMaster。收藏在系统的 `$USERDATA_PATH/LiuShang/profile.bin`，未设置时保存在 PAK 内的 LiuShang 目录 |

PortMaster 包按系统选择 AArch64、ARMv7 hard-float 或 x86-64 程序，使用系统 SDL2 手柄映射。
Miyoo Mini 使用系统 SDL 1.2。除 MiaUI 和 GarlicOS 1.4.9 外，均可**长按 Select** 打开菜单。默认画面比例为 4:3。
MiaUI 和 GarlicOS 1.4.9 按 Menu 打开菜单。首次启动默认英文，已有存档沿用上次的语言。在菜单第四项按 A 切换中英文，立即保存。菜单中选最后一项「退出到系统」并按 A 返回系统。

MiaUI 短按 Power 暂停播放、保存设置与收藏并熄屏待机。再次短按唤醒，按 Start 继续播放。待机期间应用仍在运行。其他系统由固件管理电源。

| 按键 | 操作 |
| --- | --- |
| A 或 Start | 播放、暂停。跟弹和编辑时用 Start |
| 左右、上下 | 选曲、速度。播放时选曲到下一句切换，选回原曲取消 |
| L1 / R1 | 切换织体并恢复推荐配器 |
| L2 / R2 | 短按 L2 换环境，长按调环境音量。R2 拂弦，按住延展 |
| X | 重新演绎，长按 0.7 秒切回上一版 |
| B | 进入跟弹，依次用 ← ↓ ↑ → Y X A R2 弹八个音。L1/R1 移八度，L2 拂弦，Select 开关应答。再按 B 返回 |
| Y | 编曲。L1/R1 切换编曲、音量、乐器、空间。上下选项，左右调整。A 切换相应声部静音，X 恢复合奏 |
| Select | 打开收藏。左右选位，短按 A 存入，再按确认覆盖，长按 A 读取。已有收藏按 Y 显示二维码 |
| Menu | 上下选择，A 改播放方式、声部数、应答或语言，显示当前演绎二维码或退出到系统。B 返回。Menu 加音量保留系统亮度操作 |

切换语言、存入收藏或正常退出时写入对应系统的存档。看到「仅本次有效」时，请用二维码保存演绎，检查存储空间并备份原文件。

## Build

Clone [liushang](https://github.com/du-song/liushang) with recursive submodules.
Use the Linux simulator dependencies from the main README plus zip, qemu-user and curl.
Run `make miaui` for a verified RG35XX SDK download, ARM tests and `dist/LiuShang-MiaUI.zip`.
Run `make handhelds` to build all eight archives, including the SDL2
[PortMaster](https://portmaster.games/installation/installing-ports/) port and the
[OnionOS](https://github.com/OnionUI/Onion/blob/main/src/common/system/keymap_sw.h)
application. The static GarlicOS build uses the original [RG35XX Linux interfaces](https://github.com/alex-13021991/RG35XX-Development/tree/main/TechnicalProfile) for RGB565, ALSA PCM and evdev. Additional dependencies are dpkg-deb, file and binutils. Only ABI
headers and link inputs are downloaded. SDL is provided by the target OS.
Set SDK to an absolute path for an already relocated SDK. For desktop SDL2 use
`make sim && bash miaui/build.sh desktop` and run `.build/liushang` in a writable folder.
Space/Esc/X/Y map to A/B/X/Y, Q/E/Z/C to the shoulders, Tab/Enter/M to Select/Start/Menu.

流觞原创代码采用 AGPL-3.0-only，丝竹声音引擎及适配器采用 MPL-2.0，Felucca 采用 GPL-3.0-only。[源码与第三方许可](https://github.com/du-song/liushang/blob/main/docs/sources.md)。


The native layouts follow [MinUI](https://github.com/shauninman/MinUI/tree/main/workspace),
[NextUI](https://github.com/LoveRetro/NextUI/tree/main/workspace) and
[GarlicUI](https://github.com/GarlicOS/buildroot/tree/main/package/garlicui/src).
[GarlicOS 2.x on H700](https://github.com/GarlicOS/bootloader_anbernic_rg35xxplus)
uses the armhf build with SDL 1.2 fbcon and direct ALSA PCM.
For [Stock Mod](https://github.com/cbepx-me/Anbernic-H700-RG-xx-StockOS-Modification)
the launcher selects the SDL2 executable by userspace bitness.
[ArkOS4Clone](https://github.com/lcdyk0517/arkos4clone) requires working PortMaster
and the correct firmware for the device's panel.
