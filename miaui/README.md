# 流觞 · 掌机版

[按机型和系统查找下载](https://sizhu.org/miaui/)。所有版本均待实机验证。升级前请备份收藏，无需刷机。

| 安装包 | 机型与系统 | 安装和存档 |
| --- | --- | --- |
| LiuShang-MiaUI.zip | 原版 RG35XX（ATM7039S）运行 MiaUI | WebADB 或解压至用户分区，打开 Ports → LiuShang。收藏在 `Profile/LiuShang/profile.bin` |
| liushang.zip | 已安装 PortMaster 的 Linux 掌机，如 R36S + ArkOS、RG35XX Plus / H / SP / 2024 + muOS、KNULLI 或 ROCKNIX | 把整个 ZIP 放在 ports/autoinstall 目录，启动 PortMaster。收藏在 `ports/liushang/conf/profile.bin`。卸载前请复制出来 |
| LiuShang-Onion.zip | Miyoo Mini 和 Mini+（OnionOS 4.x） | 将包里的 App 合并到卡根目录，打开 Apps → LiuShang。收藏在 `Saves/CurrentProfile/saves/LiuShang/profile.bin` |

PortMaster 包按系统选择 AArch64、ARMv7 hard-float 或 x86-64 程序，使用系统 SDL2 手柄映射。
Miyoo Mini 使用系统 SDL 1.2。两个版本均可**长按 Select** 打开菜单。默认画面比例为 4:3。
掌机界面使用简体中文。菜单中选最后一项并按 A 退出。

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
| Menu | 上下选择，A 改播放方式、声部数、应答，显示当前演绎二维码或退出。B 返回。Menu 加音量保留系统亮度操作 |

存入收藏时和正常退出时写入对应系统的存档。看到「仅本次有效」时，请用二维码保存演绎，检查存储空间并备份原文件。

## Build

Clone [liushang](https://github.com/du-song/liushang) with recursive submodules.
Use the Linux simulator dependencies from the main README plus zip, qemu-user and curl.
Run `make miaui` for a verified RG35XX SDK download, ARM tests and `dist/LiuShang-MiaUI.zip`.
Run `make handhelds` to build all three archives, including the SDL2
[PortMaster](https://portmaster.games/installation/installing-ports/) port and the
[OnionOS](https://github.com/OnionUI/Onion/blob/main/src/common/system/keymap_sw.h)
application. Additional dependencies are dpkg-deb, file and binutils. Only ABI
headers and link inputs are downloaded. SDL is provided by the target OS.
Set SDK to an absolute path for an already relocated SDK. For desktop SDL2 use
`make sim && bash miaui/build.sh desktop` and run `.build/liushang` in a writable folder.
Space/Esc/X/Y map to A/B/X/Y, Q/E/Z/C to the shoulders, Tab/Enter/M to Select/Start/Menu.
