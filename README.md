# LiuShang · 流觞

LiuShang is improvisation firmware for the M-VAVE FM-1. Choose one of 16 themes and let up to four instruments play together. Turn on **Call and response**, play two or three notes and pause for a beat. The ensemble answers.

[Improvise](https://sizhu.org/#loom) · [Simulator](https://sizhu.org/#sim-ls) · [Playing guide](https://sizhu.org/en/#guide-l) · [Handhelds · PortMaster / MiaUI / OnionOS / GarlicOS / Stock / MinUI / NextUI](https://sizhu.org/miaui/) · [简体中文](#简体中文)

![LiuShang switches from Listening to Reply alongside falling plum petals, flying geese and rain over the river](docs/liushang.gif)

## Play and share a take

- **PLAY** starts the introduction. **SCL** switches the response on or off.
- Tap **REC** for a new take of the same theme. Hold it to return to the previous take.
- Press **ARP** to show a QR code. Scan it and tap **Play** to hear that take from the beginning. In the browser, choose **Share** and then **Copy**.

The four parts share a menu of 22 instruments. Each part offers a selection suited to its role. LiuShang shares the [SiZhu Engine](https://github.com/du-song/sizhu) with [SiZhu Firmware](https://github.com/du-song/fm1-sizhu). Select **Explore the arrangement** on a shared link to change instruments, play along or export audio.

<details>
<summary>More controls</summary>

- **PRESETS** selects a theme. **SEQ** switches between new takes of the same theme, the next theme and looping the current take.
- Press **EDIT** once for levels and again for instruments. Turn **K1–K4** to adjust the parts. **GLO** returns to arrangement controls.
- Tap **LFO** to cycle through rain, spring water, bamboo and silence. Hold it for 0.7 seconds to switch between low, medium and high volume.
- Press **FX** to adjust reverb, room size, echo and shimmer. Hold **FX** to restore the recommended settings.
- The first five black keys choose a section for the next phrase. The last black key strums the strings.
- Press **HOME** to return to the landscape, then press it again for a quick reference. English is the default. Hold **HOME** for 0.7 seconds to switch languages, or hold **Esc** in the simulator.
- Press **SAVE**, choose one of eight slots with **OCT − / +**, then tap **SAVE** to store or hold it to recall. **ARP** shows a QR code for the selected take.

</details>

## Backup and installation

**Back up projects, settings, samples and saved takes before switching firmware.**

Open [Backup and install](https://sizhu.org/#install-l) or the [standalone installer](https://sizhu.org/fm1-liushang/Liushang-Install.bin) in desktop Chrome or Edge.

<details>
<summary>Backup and restore</summary>

The [web installer](https://sizhu.org/#install-l) backs up all eight slots together. Stop playback before restoring. Empty slots in the file leave the corresponding device slots intact. Language and playback mode stay on the device.

To play a take on the FM-1, stop playback, turn down the volume and choose **Send to device** on the [improvisation page](https://sizhu.org/#loom). Use **SAVE** to keep the take.

</details>

## Development

<details>
<summary>Build and test</summary>

Use Git with SHA-256 support, Python 3.12, Node.js 24, Zig 0.13.0, a C compiler, Make, FriBidi and Noto CJK fonts. The pinned FM-1 host includes the matching SiZhu engine as a nested submodule. The [source archive](https://sizhu.org/Liushang-source.zip) contains the same build inputs.

```sh
git clone --recurse-submodules https://github.com/du-song/liushang.git
cd liushang
python3 -m pip install -r fm1-host/src/requirements.txt
make test
```

LiuShang builds the firmware, simulator and generator with the 24-instrument SiZhu Core bank by default. Run `make package` for Core or `make BANK=full package` for a comparison build with all 54 instruments. Both builds use the same 22 menu instruments and [saved voice IDs](docs/storage.md). Switching banks does not change the menu or the save format.

For `make package` and `make test-install`, also set `JIELI_TOOLCHAIN` and `AC79_SDK` as described in the [firmware build guide](https://github.com/du-song/fm1-sizhu/blob/main/src/BUILDING.md#prerequisites).

</details>

<details>
<summary>Publishing</summary>

CI tests the firmware, RemoteFM1 package and WebAssembly simulator. It publishes verified files to `web-assets` and requests a Pages build with `SIZHU_WEB_DISPATCH_TOKEN`. The [website repository](https://github.com/du-song/sizhu-web) builds and tests the panel and installer. Stable releases include firmware and RemoteFM1 packages.

</details>

[Handheld controls and build](miaui/README.md) · [Arrangement notes](docs/arrangement.md) · [Storage and QR format](docs/storage.md) · [Generator](generator/README.md) · [AGPL-3.0-only](LICENSE) · [Third-party licenses](docs/sources.md)

Copyright (C) 2026 Song Du

## 简体中文

流觞是 M-VAVE FM-1 的即兴合奏固件。选《曲水流觞》或十五首借古曲目中的一首，让一至四件乐器合奏。打开「即兴应答」，弹两三个音，停一拍，听它接下一句。

[在线即兴](https://sizhu.org/#loom) · [模拟器](https://sizhu.org/#sim-ls) · [演奏手册](docs/firmware.md) · [掌机版 · PortMaster / MiaUI / OnionOS / GarlicOS / Stock / MinUI / NextUI](https://sizhu.org/miaui/) · [掌机按键与构建](miaui/README.md) · [源码包](https://sizhu.org/Liushang-source.zip)

按 **PLAY** 起奏，短按 **REC** 重新演绎，长按回到上一版。按 **ARP** 显示二维码，扫码后点「播放」从引子听起。网页版点「分享」即可复制链接。

点「深入演绎」可以调整配器、跟弹或导出音频。四个声部合计可选 22 种音色，各声部按配器需要提供不同的选择。流觞与[丝竹固件](https://github.com/du-song/fm1-sizhu)共用[丝竹声音引擎](https://github.com/du-song/sizhu)。要逐音编辑乐句，请用[四轨编曲](https://sizhu.org/#studio)。

<details>
<summary>更多按键</summary>

开机时朱印先亮，山水随一声拂弦淡入。随时按 **PLAY** 从引子开始。首次开机为英文界面，选中《曲水流觞》，默认主题漫游。下次恢复选曲、织体、播放方式和种子。按 **SEQ** 切换主题漫游、下一主题和单曲循环。播放方式只保存在本机，读取收藏或扫码时沿用本机的选择。

- 转动 **PRESETS** 换曲，短按 **REC** 重新演绎，长按回到上一版。
- **EDIT** 按一次调音量，再按换乐器。转 **K1–K4** 调整高亮行。按 **GLO** 回到编曲控制。
- 短按 **LFO** 切换雨声、泉水、竹林或关闭。长按 0.7 秒，环境音量在低、中、高三档间切换。
- 按 **FX** 后用 **K1–K4** 调混响、大小、回声和泛音，长按 **FX** 恢复推荐。收藏和二维码会记住调整。
- 按 **HOME** 回到全画，在全画中再按查看一屏速查。长按 **HOME** 0.7 秒切换中英文。模拟器也可长按 **Esc**。
- 点左边五颗黑键选段，下一句转入。最右黑键轻点拂弦，按住延展。
- 用白键弹两三个音，松手一拍听回应。电脑上也能用 **A S D F**。
- 按 **SAVE** 打开八个槽位，用 **OCT − / +** 选择，再短按存入，长按读取。关机后保留。
- 按 **ARP** 显示当前演绎或所选收藏的二维码，再按返回。扫码后点播放，从引子听起。

</details>

流觞固件、模拟器和生成器默认使用 Core 的 24 个音色。运行 `make package` 编译 Core，运行 `make BANK=full package` 可用全部 54 个音色编译对照版。两版的配器菜单和[存档编号](docs/storage.md)相同。

**切换固件前请备份工程、设置、采样和收藏。**

[备份与安装](https://sizhu.org/#install-l) · [编曲与试听](docs/arrangement.md) · [存储与扫码格式](docs/storage.md) · [生成器](generator/README.md) · [AGPL-3.0-only](LICENSE) · [第三方许可](docs/sources.md)

Copyright (C) 2026 Song Du

<details>
<summary>备份、恢复与发送到设备</summary>

[下载 FM-1 安装页](https://sizhu.org/fm1-liushang/Liushang-Install.bin)　用桌面 Chrome 或 Edge 打开，先备份重要演绎，再安装。如果设备已安装相同的固件，可选「重新安装」。

LS10 已在 M-VAVE FM-1 实机上与丝竹 SZ53、原厂 V15 分别往返刷写，每次重启后均核对了 USB 标识。切换前请备份工程、设置、采样和收藏。

停止设备播放，调低音量。在[演绎页](https://sizhu.org/#loom)选择「发送到设备」，可让 FM-1 从引子演奏当前这一版。发送不会写入收藏，想保留时请用 SAVE 选位保存。

在[网站安装页](https://sizhu.org/#install-l)连接支持批量备份的 FM-1，可将 8 个收藏位一起备份成一个文件。恢复时先停止播放，再选择备份文件。网站会列出将被覆盖的位置，备份中的空位不会清除设备上的收藏。播放方式和语言保持不变。

</details>
