# 流觞 · RG35XX OG

仅用于搭载 MiaUI 的原版 RG35XX（ARMv7），不适用于 Plus、H、2024。尚待实机测试。
[下载或 WebADB 安装](https://sizhu.org/miaui/)。手动安装请把压缩包解到用户分区根目录，
确认文件为 `Ports/LiuShang.pak/launch.sh`，再从 Ports 打开 LiuShang。无需刷机。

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

存入收藏时和正常退出时写入 `Profile/LiuShang/profile.bin`。看到「仅本次有效」时，请用二维码保存演绎，检查存储空间并备份原文件。

## Build

Clone [liushang](https://github.com/du-song/liushang) with recursive submodules.
Use the Linux simulator dependencies from the main README plus zip, qemu-user and curl.
Run `make miaui` for a verified RG35XX SDK download, ARM tests and `dist/LiuShang-MiaUI.zip`.
Set SDK to an absolute path for an already relocated SDK. For desktop SDL2 use
`make sim && bash miaui/build.sh desktop` and run `.build/liushang` in a writable folder.
Space/Esc/X/Y map to A/B/X/Y, Q/E/Z/C to the shoulders, Tab/Enter/M to Select/Start/Menu.
