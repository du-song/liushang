# 在 FM-1 上演奏流觞

![流水、梅花三弄、秋塞吟和酒狂的面板及全屏画面](screens.png)

打开 [面板模拟器](../dist/Liushang-FM1.html) 下载后用浏览器运行。桌面上方与 FM-1 的物理面板同序，窄屏上旋钮和功能键会移到屏幕下方。中文功能名是模拟器的提示。机身上沿用英文丝印。第一次按键或转动旋钮时启动音频。

## 在 FM-1 上安装 LS04

**仅适用于 M-VAVE FM-1。** 这是基于 [SiZhu main · bccd19e](https://github.com/du-song/fm1-sizhu/commit/bccd19ed2dda517adee1818afbab6907506a03724c6a491e71ef0b1d40ea476e) 的流觞独立开发固件，未做实机验证。切换固件有丢失工程、设置或采样的风险。请先保存完整备份，单个工程文件不含用户采样。

1. 下载 [Liushang-Install.html](https://github.com/du-song/fm1-liushang/raw/refs/heads/main/dist/Liushang-Install.html)，在桌面版 Chrome 或 Edge 打开。安装页内置 [liushang-ls04.fwsc](../dist/liushang-ls04.fwsc) 并核对 [SHA-256](../dist/SHA256SUMS)。如果浏览器禁止访问本地文件，可在下载目录执行 `python3 -m http.server 3000 --bind 127.0.0.1` 后打开 [本机安装页](http://127.0.0.1:3000/Liushang-Install.html)。
2. 停止播放，关闭其他 MIDI 软件。通过 USB 数据线只接一台 FM-1，点「连接 FM-1」，允许访问 MIDI 设备。丝竹或支持备份的 Felucca 会先读取、校验并下载备份。确认 JSON 已保存。原厂 V15 或 V16 需事先自行保存数据。从流觞 LS01 至 LS03 升级前，请另行记录收藏的演绎。
3. 核对版本后点「安装流觞 LS04」。保持供电和 USB 连接，等待重启。安装页回读到 `FM-1_76830004` 后才会报告成功。先调低总音量，再按 PLAY。
4. 若写入中断且设备留在升级模式，重新连接并用**同一个包**继续。正常运行时同时按住两个 OCT 键五秒会进入 UBOOT 调试恢复模式。常规更新使用 USB-MIDI，无需进入 UBOOT。

切回丝竹时，在同一安装页展开「切回丝竹 SZ53」，选择它链接的官方发布包。页面会核对官方 SHA-256。安装完成再到[丝竹固件页](https://sizhu.rollingcode.org/zh-hans/firmware/)恢复兼容版本的工程备份。若原来使用其他版本，恢复数据可能需要先安装原来的版本。命令行用户可使用 SiZhu 的 `python3 upstream/src/tools/fm1_install.py --info` 检查版本，安装需要 Python 包 mido 和 python-rtmidi。

## 先听，再接一句

开机停在《流水》。按 PLAY，先听几句。五段下方的线标出段内进度。播放时静置五秒，山水铺满屏幕。转动旋钮或按键即可唤回界面，操作同时生效。环境声独立控制，开机关闭。

试试用第四颗黑键进入高潮。等乐句落定后，按住 LFO，听清主线，再松开。打开 ARP 留在同一句，用白键弹两三个音，松手一拍。应答会把刚才的音倒着接回去，最后一个音向下收一步。再弹就能打断它。

| 实体控件 | 动作 |
| --- | --- |
| MASTER / SELECT | 总音量 / 40–160 BPM。转动编码器即可，无需按下 |
| PRESETS | 自由与十首借古。播放时预选，当前句结束后按推荐配器和速度换曲。HOME 取消 |
| ALGORITHM | 丝竹、长音、脉冲，保留速度和表情，当前句重新起奏 |
| K1 / K2 / K3 / K4 | 守意、疏密、变化、技法。自由模式下守意决定原笛句的回访倾向 |
| FX / SCL / ENV | 环境声 / 应答开关 / 一至四声部 |
| LFO / EDIT / GLO | 按住留主线 / 交换当前与上一版 / 切换到四部音量 |
| HOME / SAVE | 退出或取消 / 进入收藏，SELECT 选择存入或取回，SAVE 确认。八个位置，存满后淘汰最早版本 |
| ARP / SEQ | 循环本句 / 整曲与漫游。漫游在曲终用新种子继续 |
| PLAY / REC | 播放或暂停 / 保留设置重新演绎。REC 不录音 |
| 左五颗黑键 | 引子、呈示、变奏、高潮、回归。再按同一颗撤销预选 |
| 其余六颗黑键 | 分别切换一至四声部静音、全开、触发一次上行飞瀑 |
| 16 颗白键 / OCT− 和 OCT+ | 按五声音阶跟弹，临时接管第一声部 / 移动八度。实机同时长按两个 OCT 键会进入上游的 UBOOT 恢复模式 |

模拟器可用空格播放，左右方向键换曲，R 重奏，Z 上一版，按住 Shift 留白。键盘 A 至分号对应前十颗白键。上下拖旋钮或用滚轮，也可以用 Tab 聚焦后按方向键。

## 生成与画面

[score.cjs](../tools/score.cjs) 调用 Web 生成器做全曲的母题展开与音区搜索。十一种起点各有三套三十句的旋律骨架。没有录制好的伴奏音频。设备在乐句边界依种子与守意取材，实时安排变奏、应答、力度、技法与声部进退。《酒狂》默认 108 BPM，重音按 3 + 3 + 2 错步。《广陵散》默认 92 BPM，鼓点走 2 + 2 + 3，遇到屏息和顿止撤去脉冲。

收藏页的七位编号是 32 位种子的三十六进制写法。收藏还记录速度、配器、静音与表情，取回时从头演奏。环境声、总音量和即兴输入不写入收藏。模拟器与设备使用同一份 C 代码，完整版 Web 另有自己的实时规划与分享链接，两版同号不保证同曲。模拟器和开发固件只保留本次会话的收藏。Web 完整版支持浏览器本地收藏和音频导出。

- [river.c](../firmware/river.c) 驱动 44.1 kHz 音频时钟、琴键与演奏状态。板端音频中断独占演奏状态，主循环交换控制事件并取屏幕快照。
- [screen.c](../firmware/screen.c) 以 RGB565 绘制 240 × 240 屏幕，每次输出 16 行。[scenery.c](../firmware/scenery.c) 按曲目、段落和种子生成山水。曲目、段落或种子改变时才重画底景。每 100 毫秒更新飞雁、落梅、积雪、竹叶、灯影和旗帜，按 8 × 8 像素保存并恢复局部底色。竖排「流觞」印固定在左下角，显示参数时整枚藏起。视觉随机数与乐曲独立。
- [board.c](../firmware/board.c) 接入 FM-1 的按键矩阵、灯、旋钮与 SPI 屏幕。模拟器通过 [entry.c](../sim/entry.c) 把相同的输入、画面与 SiZhu 合成接到浏览器。
- [device.py](../tools/device.py) 在临时副本里接入独立界面，保留音频、主音量、启动看门狗与双 OCT 恢复路径。保留 USB-MIDI 固件更新和回读，禁用工程编辑器、自动存盘、USB 主机及第二核。

## 从源码构建

在仓库根目录运行。已用 Linux x86_64、Python 3.12、Pillow、Node.js 24、Zig 0.13.0 和 GNU Make 验证。屏幕字形需要 Noto Sans CJK Bold 和 Noto Serif CJK Bold 的 TTC 字体，Debian 的 fonts-noto-cjk 包包含两者。依赖快照随仓库提供，解包前检查 SHA-256。

```sh
make all
make test
export JIELI_TOOLCHAIN=/path/to/jieli-linux-toolchains-20260730.1
export AC79_SDK=/path/to/fw-AC79_AIoT_SDK
make test-install
```

若 Zig 不在 PATH，可设置 ZIG 为绝对路径。工具链和 AC79 SDK 版本见 [SiZhu 构建说明](https://github.com/du-song/fm1-sizhu/blob/bccd19ed2dda517adee1818afbab6907506a03724c6a491e71ef0b1d40ea476e/src/BUILDING.md)。只编译应用可用 `make firmware`，不需要 SDK。不要把 `.build/liushang.bin` 当作升级包。`make package` 构建并校验 .fwsc。`make dist` 还生成安装页、模拟器、Web 版和对应源码包。

`make test-install` 用本机 C 编译器运行上游的 OTA 和加载器核心，使用内存模拟的 1 MiB 闪存与安装页的 USB-MIDI 代码传输更新包。测试不访问设备。用 `python3 tools/vendor_sizhu.py /path/to/fm1-sizhu` 可从干净的 SiZhu 源码重新生成依赖快照，需先安装上游的 Python 依赖。

### 验证边界

LS04 的单核应用占 419,264 字节，应用区剩余 162,300 字节。静态 RAM 占 53,736 / 73,728 字节，内存池占 343,132 / 368,640 字节。升级包包含加载器和填充，共 612,216 字节。

模拟器覆盖 44 次完整曲式、11 组开头的实际合成、55 幅分段画面和同种子重放。绘景测试遍历 8 个种子下的 440 景，每景连续检查 320 帧，验证印章位置、回到首帧时的底色及动画缓存用量。实机仍需验证冷启动、旋钮方向、键灯、屏幕、USB 重连和四声部实时负载，尤其是每 128 帧约 2.90 ms 的音频期限。
