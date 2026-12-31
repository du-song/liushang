# 流觞 LiuShang

流觞是为 M-VAVE FM-1 打造的即兴合奏固件。它与[丝竹固件](https://github.com/du-song/fm1-sizhu)共用[丝竹声音合成引擎](https://github.com/du-song/sizhu)。当前版本的配器菜单提供 22 种音色，每个声部都可以单独换乐器。

从《曲水流觞》和十五首借古曲目中选一首，让一至四件乐器即兴合奏。你弹一句，它会接着答。喜欢这一版，就按 **ARP** 显示二维码，用手机扫码后点播放。想逐音编辑四轨乐句，可以去[四轨编曲](https://sizhu.org/s)。

LiuShang is improvisation firmware for the M-VAVE FM-1. It shares the [SiZhu Sound Synthesis Engine](https://github.com/du-song/sizhu) with [SiZhu firmware](https://github.com/du-song/fm1-sizhu). Choose one of 16 themes and let up to four instruments improvise. The current version offers 22 instrument sounds to choose from across the four parts. Play a phrase and listen for an answer. Press **ARP** and scan the QR code to replay that take on your phone.

[在线即兴](https://sizhu.org/l) · [在线模拟器](https://sizhu.org/#sim-l) · [RG35XX OG · MiaUI](https://sizhu.org/miaui/) · [掌机按键与构建](miaui/README.md) · [源码包](https://sizhu.org/Liushang-source.zip)

![《曲水流觞》面板与《梅花三弄》《平沙落雁》《广陵散》的全屏画面](docs/screens.png)

开机时朱印先亮，山水随一声拂弦淡入。随时按 **PLAY** 从引子开始。首次开机为英文界面，选中《曲水流觞》，默认主题漫游。下次恢复选曲、织体、播放方式和种子。按 **SEQ** 切换主题漫游、下一主题和单曲循环。播放方式只保存在本机，读取收藏或扫码时沿用本机的选择。

- 转动 **PRESETS** 换曲，短按 **REC** 重新演绎，长按回到上一版。
- **EDIT** 按一次调音量，再按换乐器。转 **K1–K4** 调整高亮行。按 **GLO** 回到编曲控制。
- 短按 **LFO** 切换雨声、泉水、竹林或关闭。长按 0.7 秒，环境音量在低、中、高三档间切换。按 **FX** 后用 **K1–K4** 调混响、大小、回声和泛音，长按 **FX** 恢复推荐。收藏和二维码会记住调整。
- 按 **HOME** 回到全画，在全画中再按查看一屏速查。长按 **HOME** 0.7 秒切换中英文。模拟器也可长按 **Esc**。
  English is the default. Hold **HOME** for 0.7 seconds to switch between English and Chinese. In the simulator, hold **Esc**.
- 点左边五颗黑键选段，下一句转入。最右黑键轻点拂弦，按住延展。
- 用白键弹两三个音，松手一拍听回应。电脑上也能用 **A S D F**。
- 按 **SAVE** 打开八个槽位，用 **OCT − / +** 选择，再短按存入，长按读取。关机后保留。
- 按 **ARP** 显示当前演绎或所选收藏的二维码，再按返回。扫码后点播放，从引子听起。

[下载 FM-1 安装页](https://sizhu.org/fm1-liushang/Liushang-Install.bin)　用桌面 Chrome 或 Edge 打开，先备份重要演绎，再安装。如果设备已安装相同的固件，可选「重新安装」。

LS10 已在 M-VAVE FM-1 实机上与丝竹 SZ53、原厂 V15 分别往返刷写，每次重启后均核对了 USB 标识。切换前请备份工程、设置、采样和收藏。

停止设备播放，调低音量。在[演绎页](https://sizhu.org/#listen)选择「发送到设备」，可让 FM-1 从引子演奏当前这一版。发送不会写入收藏，想保留时请用 SAVE 选位保存。

在[网站安装页](https://sizhu.org/#install-l)连接支持批量备份的 FM-1，可将 8 个收藏位一起备份成一个文件。恢复时先停止播放，再选择备份文件。网站会列出将被覆盖的位置，备份中的空位不会清除设备上的收藏。播放方式和语言保持不变。

安装页支持中文和英文。扫码后可直接播放这版演绎。点「打开完整播放器」进入「即兴」，可调整配器、跟弹、收藏或导出音频。

[编曲与试听要点](docs/arrangement.md) · [演奏手册](docs/firmware.md) · [存储与扫码格式](docs/storage.md) · [生成器](generator/README.md) · [AGPL-3.0-only](LICENSE) · [第三方许可](docs/sources.md)

## 构建 Build

Use Git with SHA-256 support, Python 3.12, Node.js 24, Zig 0.13.0, a C compiler, Make, FriBidi and Noto CJK fonts. The pinned FM-1 host includes the matching SiZhu engine as a nested submodule. The source ZIP contains the same build inputs for offline use.

```sh
git clone --recurse-submodules https://github.com/du-song/liushang.git
cd liushang
python3 -m pip install -r fm1-host/src/requirements.txt
make test
```

For `make test-install`, also set `JIELI_TOOLCHAIN` and `AC79_SDK` as described in the [firmware build guide](https://github.com/du-song/fm1-sizhu/blob/main/src/BUILDING.md#prerequisites).

### Publishing

After the firmware, RemoteFM1 and simulator pass their tests, CI publishes verified files on the web-assets branch and requests a Pages build with `SIZHU_WEB_DISPATCH_TOKEN`. The firmware build produces the headless WebAssembly simulator and tests audio, controls, storage and QR playback against the device code. The website builds and tests the browser panel and installer, then packages the offline kit and matching sources. Stable releases provide firmware and RemoteFM1 packages. Download the matching installer on [sizhu.org](https://sizhu.org/#install-l). Extract the offline ZIP before opening l.html, Liushang-FM1.html or Liushang-Install.html.
