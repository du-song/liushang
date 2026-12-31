# 流觞 LiuShang

流觞是为 M-VAVE FM-1 打造的即兴合奏固件。它与[丝竹固件](https://github.com/du-song/fm1-sizhu)共用[丝竹声音合成引擎](https://github.com/du-song/sizhu)。当前版本的配器菜单提供 22 种音色，每个声部都可以单独换乐器。

从《曲水流觞》和十三首借古曲目中选一首，让一至四件乐器即兴合奏。你弹一句，它会接着答。喜欢这一版，就按 **ARP** 显示二维码，用手机扫码后点播放。想逐音编辑四轨乐句，可以去[四轨编曲](https://sizhu.org/s)。

LiuShang is improvisation firmware for the M-VAVE FM-1. It shares the [SiZhu Sound Synthesis Engine](https://github.com/du-song/sizhu) with [SiZhu firmware](https://github.com/du-song/fm1-sizhu). Choose one of 14 themes and let up to four instruments improvise. The current version offers 22 instrument sounds to choose from across the four parts. Play a phrase and listen for an answer. Press **ARP** and scan the QR code to replay that take on your phone.

[在线即兴](https://sizhu.org/l) · [下载 FM-1 面板模拟器](https://github.com/du-song/liushang/raw/refs/heads/main/dist/Liushang-FM1.html) · [下载离线 Web 版](https://github.com/du-song/liushang/raw/refs/heads/main/dist/Liushang.html)

![《曲水流觞》面板与《梅花三弄》《平沙落雁》《广陵散》的全屏画面](docs/screens.png)

开机时朱印先亮，山水随一声拂弦淡入。随时按 **PLAY** 从引子开始。首次开机选中《曲水流觞》，默认主题漫游。下次恢复选曲、织体、播放方式和种子。按 **SEQ** 切换主题漫游、下一主题和单曲循环。播放方式只保存在本机，读取收藏或扫码时沿用本机的选择。

- 转动 **PRESETS** 换曲，短按 **REC** 重新演绎，长按回到上一版。
- **EDIT** 按一次调音量，再按换乐器。转 **K1–K4** 调整高亮行。按 **GLO** 回到编曲控制。
- 按 **HOME** 回到全画，在全画中再按查看一屏速查。长按 **HOME** 0.7 秒切换中英文。模拟器也可长按 **Esc**。
  Hold **HOME** for 0.7 seconds to switch to English. In the simulator, hold **Esc**.
- 点左边五颗黑键选段，下一句转入。最右黑键轻点拂弦，按住延展。按住 **LFO**，让伴奏暂时退场。
- 用白键弹两三个音，松手一拍听回应。电脑上也能用 **A S D F**。
- 按 **SAVE** 打开八个槽位，用 **OCT − / +** 选择，再短按存入，长按读取。关机后保留。
- 按 **ARP** 显示当前演绎或所选收藏的二维码，再按返回。扫码后点播放，从引子听起。

[下载 FM-1 安装页 · LS10](https://github.com/du-song/liushang/raw/refs/heads/main/dist/Liushang-Install.html)　用桌面 Chrome 或 Edge 打开，先备份再安装。已有 LS10 可选「重新安装」。重装前请先备份重要演绎。**开发版，尚未实机验证。**

停止设备播放，调低音量。在[演绎页](https://sizhu.org/#listen)选择「发送到设备」，可让 FM-1 从引子演奏当前这一版。发送不会写入收藏，想保留时请用 SAVE 选位保存。

在[网站安装页](https://sizhu.org/#install-l)连接运行 LS10 的 FM-1，可将 8 个收藏位一起备份成一个文件。恢复时先停止播放，再选择备份文件。网站会列出将被覆盖的位置，备份中的空位不会清除设备上的收藏。播放方式和语言保持不变。首次从不支持批量备份的固件升级前，请按 ARP 逐一保存重要演绎的二维码。

安装页支持中文和英文。扫码后可直接播放这版演绎。点「打开完整播放器」进入「即兴」，可调整配器、跟弹、收藏或导出音频。

[编曲与试听要点](docs/arrangement.md) · [演奏手册](docs/firmware.md) · [Web 版说明](web/README.md) · [AGPL-3.0-only](LICENSE) · [第三方许可](vendor/README.md)

## 构建 Build

用 Git 2.30 或更高版本递归克隆，更新后运行 `git submodule update --init --recursive`。下载的源码 ZIP 已包含引擎源码。

Use Git 2.30 or newer. The source ZIP includes the engine for offline builds. On Linux, install Python 3.12 with Pillow, Node.js 24, Zig 0.13.0, a C compiler, Make and `fonts-noto-cjk`.

```sh
git clone --recurse-submodules https://github.com/du-song/liushang.git
cd liushang
make test
```

For `make test-install`, also set `JIELI_TOOLCHAIN` and `AC79_SDK` as described in the [firmware build guide](https://github.com/du-song/fm1-sizhu/blob/main/src/BUILDING.md#prerequisites). To refresh the host, run `python3 tools/vendor_sizhu.py ../fm1-sizhu` from a clean build, update the archive name and checksum in `tools/prepare.py`, and use the same engine commit as the host.

### Website builds

The website and Pages deployment live in [sizhu-web](https://github.com/du-song/sizhu-web). After the main or stable release build passes the player and installer checks, CI triggers a site rebuild using the Actions-only secret `SIZHU_WEB_DISPATCH_TOKEN`. Stable releases include the verified firmware and matching installer. Cloudflare credentials stay in the website repository.
