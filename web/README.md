# 流觞 LiuShang

在[聆听](https://sizhu.org/l)选曲，或用手机扫描 FM-1 屏幕上的二维码。按播放从引子听起。调整配器后点「扫码播放」，再选择「分享」或「复制」，就能把这次演绎分享给朋友。

在演奏设置中选择「主题漫游」可用同一主题不断即兴，选「下一主题」按顺序换曲，选「单曲循环」重复当前演绎。播放方式只保存在本机，打开收藏或分享链接时沿用自己的选择。

网页和面板模拟器使用同一份固件演奏代码，两者都可从 22 种音色中选择。请查看[演奏手册](../docs/firmware.md)和[分曲试听示例](../docs/arrangement.md)。

## Build

The web directory supplies the build-time melody templates for the device. The playable website and offline player are built from the same panel WASM by the site build. See [the site builder](https://github.com/du-song/fm1-sizhu/tree/main/web/experience). The command `make test` covers the panel, QR payloads, language controls, book and the music engine.

Liushang, the SiZhu engine and its adapter use AGPL-3.0-only. Felucca retains GPL-3.0-only. See upstream/src/LICENSE, LICENSING.md, CREDITS.md and LICENSES for the GPL, credits and component terms. Keep the corresponding source archive with the app. See [third-party notices](../vendor/README.md).
