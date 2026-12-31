# 流觞 Liushang · SiZhu ensemble

Open Liushang.html in a current desktop browser. Press Play or Space. The single HTML file includes the WebAssembly engine, input material and fonts. If a browser restricts local HTML, serve its directory with `python3 -m http.server 3000 --bind 127.0.0.1` and open http://127.0.0.1:3000/Liushang.html.

- First launch opens Drifting Cups in Flow. Returning to the base address recalls the last title, texture, play mode and seed. A shared link takes priority.
- The header switches between Chinese and English. The first visit follows the browser language. Changing language keeps playback and the current arrangement in place.
- Press Regenerate to start a new take with the current title, instruments, speed and mix. Previous version returns to the preceding take. The last ten are available in this tab, including across reloads when session storage works. Pause and Play resume the current arrangement. Piece ends on its own. Flow cycles continuously.
- The web menus offer 26 of SiZhu’s 54 instrument sounds. The FM-1 and its panel simulator offer 22. Each part has its own instrument, volume and mute controls. Choose the texture under Ensemble. Expression contains Density, Variation and Ornament. Double-click an expression slider to restore it. Reset restores the title defaults, including Fidelity, mix and tempo. Ambience starts off on every page load. Choose it in Space independently of reverb. Changing the title or ensemble, resetting the arrangement, and playing a favorite preserve your choice.
- Press the play button beside the numbered notes to hear the theme on its own. Playback resumes when the theme ends. Tap individual notes to try them yourself.
- Under Play along, choose an instrument. In Answer mode with playback running, play two or more notes on the on-screen keyboard or type A S D F G H J K L and semicolon. Pause for a beat. The player remembers the last 16 notes on a sixteenth-note grid, fitting longer takes into two bars. A new key interrupts the answer.
- Loop phrase repeats the current backing. Answer stays active in a loop. Memory appears after a phrase is recognized and sets its time in rotation to about 45, 90 or 150 seconds at 0, 50 or 100 percent. Keep my phrase carries the take across regeneration. Forget clears it. Free play reserves your instrument and pauses listening, replies and the timer.
- The seven-character version seed is a 32-bit number written in base 36. It controls the opening fragment and planner decisions. Tap it to enter a seed or copy a link. A bare title link generates a fresh take. A link like [Hidden Blade](https://liushang-sizhu.netlify.app/#guangling/0XSKKIM) reproduces the default arrangement. A suffix after the seed contains any custom arrangement as versioned data, validated by versions.js. Reproduction assumes this version of the generator and engine. Ambience, master volume, playback position and live playing stay local.
- Save keeps up to 50 favorites in local browser storage. The adjacent arrow opens the list. Each Piece stores its 30-phrase score and settings. Flow stores a deterministic starting point. When storage is unavailable, favorites last until reload. Use Copy link for a portable copy of the settings.
- Download MP3 under More or next to a saved piece. Export renders the score with current ambience, excluding interactive input, loop and master volume. The browser encodes stereo 44.1 kHz MP3 at 192 kbps in a worker. If unavailable, it exports 16-bit stereo WAV. The filename includes the title and seed.
- No account, telemetry, network calls, hardware connection or firmware update required. This is a browser experiment. It does not import or write SZP1.

Web 版、模拟器和固件均通过 SiZhu bc94fc4 接入[丝竹引擎的 Felucca 适配器](https://github.com/du-song/sizhu-engine/tree/08fcc3f931cb8c12c30914887cde8e24109718de/adapters/felucca)，保留全部 54 种音色的永久编号与音区设置。

## 整曲与配器 · Piece and Groups

首次打开从《曲水流觞》的漫游开始。下次打开无参数的首页，恢复上次的曲目、织体、整曲或漫游和种子。带有曲目或版本的链接优先。

「整曲」用同一主题写成五段，共 30 句。引子先露出句首，主题段第 1 句呈示原型。变奏段拆分句首和句尾，作五声调式内的移位、倒影、紧缩和应答。高潮段用加密的起音、合奏和高音长音推到顶点。回归段从原来的完整主题开始，逐步减去伴奏，拉长时值，最后由主奏落在宫音。

点段名可直接跳转，暂停时跳转后再按 Play。段落条表示这一段的乐句进度。分段旁的时间按当前速度估算谱面位置与总长，播放键旁是本次实际播放时间。曲终按 Play 重播，Regenerate 换一个版本。漫游模式连续运行。两次古句之间，自由乐句有时沿用上一句末尾的音程，换用新句的节奏。

每次生成时，从主题中选出三个音，给它们一个固定的长短组合。「遥应」先奏出这三个音，「移位」重新接起，之后拆开、倒转和加快。「归途」再把它们拉长。提高 Variation 会增加倒影、经过音和移位变化。它不改动「呈示」和「再现」的原句。

生成器在整曲范围内选择每句的八度，兼顾乐器音区、相邻乐句的距离与高潮的高度。接句时，下一位主奏可以在上一句的长音上提前唱出下一句的开头。遇到挤在一起的音程会让开。接近曲终时只留简短回应，最后让主奏单独收尾。长音和击节模式另有低音铺底。

「守意」同时影响整曲和漫游。100% 原貌指照奏屏幕上的母题简谱。75% 变奏保留两端和重要跳进，改变部分音高与时值。50% 化用保留上行、下行和同音关系，重写音程和节奏。25% 取意让自由笛句包围短小的母题片段。0% 自由关闭古曲特有的写法，保留所选琴曲的 F 宫五声调式，方便继续跟弹。百分数是控制位置，不能按相同音符的数量来理解。

整曲在主题和回归处奏出同一版母题，守意也会改变对句的来源。漫游按守意分配借用次数，每次借用可有新变化。只在照奏简谱时同步点亮数字，其他时候看上方的旋律轮廓。播放时调守意从下一句生效，暂停时保留当前整曲乐句并从句首试听。

整曲 MP3 从头按当前设置重新合成，含两秒余音，不录入现场弹奏、回应、循环、主音量或播放途中所做的改动。浏览器无法编码 MP3 时自动改用 WAV。

点击七位种子可输入编号或复制当前链接。相同生成器版本、曲目、种子和编配可重现同一版。换曲和再演绎会生成新种子。上一版可找回最近十版。收藏保存在当前浏览器，最多五十条。整曲保存谱面和设置，漫游保存起点。

## 随曲配器

选古曲时自动应用下表。弦歌、长吟、击节各有一套适配每首曲目的编配。换曲时自动载入新曲目的全部推荐设置，重置音色、速度、声部数、混音、混响、演奏参数和 70% 守意。换回之前的曲目也从推荐值开始。选曲后可自由调整，重选同一曲名或再演绎会保留当前调整。「恢复推荐」可随时恢复这首曲目的默认值。环境声每次打开页面时默认关闭，可在「空间」里单独选择。换曲、恢复推荐和播放收藏都保留当前选择。整曲和收藏的下载都采用当前环境声。

独奏允许选一件弹拨、拉弦或吹管乐器，整首使用同一席位。独奏时密度与合奏方式不参与伴奏。合奏时密度归零，主奏仍会轮换。跟弹的自由演奏会把当前乐器留给玩家，因此独奏时选择自由演奏将听不到自动旋律。声部数和配器改变时，整曲从当前句重奏，漫游从头开始。

| 曲名 | 模式与席位顺序 | 首奏 | BPM | 合奏方式 | 密度 | 变化 | 技法 |
| --- | --- | --- | ---: | --- | ---: | ---: | ---: |
| 梅花三弄 | 弦歌 · 古琴、箫 | 古琴 | 66 | 托腔 | 39 | 34 | 27 |
| 渔樵问答 | 弦歌 · 阮、笛 | 阮 | 80 | 接句 | 48 | 55 | 23 |
| 平沙落雁 | 弦歌 · 古筝、中胡、箫 | 古筝 | 62 | 接句 | 48 | 38 | 25 |
| 良宵引 | 弦歌 · 古琴、二胡 | 古琴 | 68 | 托腔 | 32 | 28 | 15 |
| 箕山秋月 | 长吟 · 古琴、埙 | 古琴 | 54 | 托腔 | 32 | 30 | 17 |
| 秋塞吟 | 弦歌 · 琵琶、中胡、埙 | 中胡 | 60 | 托腔 | 47 | 38 | 36 |
| 流水 | 弦歌 · 古筝、二胡、笛、扬琴 | 古筝 | 80 | 穿插 | 54 | 52 | 40 |
| 酒狂 | 击节 · 琵琶、口弦、呼麦、大鼓 | 琵琶 | 108 | 接句 | 52 | 61 | 34 |
| 潇湘水云 | 长吟 · 古琴、低音笙、箫 | 古琴 | 56 | 托腔 | 42 | 38 | 21 |
| [广陵散](https://liushang-sizhu.netlify.app/#guangling) | 击节 · 古琴、低音热瓦普、马头琴、堂鼓 | 古琴 | 92 | 穿插 | 59 | 57 | 32 |
| 普庵咒 | 长吟 · 古琴、呼麦、箫、编钟 | 古琴 | 52 | 托腔 | 36 | 34 | 22 |
| 阳关三叠 | 弦歌 · 古琴、箫 | 古琴 | 64 | 接句 | 43 | 45 | 26 |
| 阳春白雪 | 击节 · 琵琶、阮、低音笙、木鱼 | 琵琶 | 118 | 穿插 | 55 | 57 | 43 |

英文曲名采用写意译法。依表格顺序为 Three Blooms、Oar & Axe、Geese Alight、Night Prelude、Autumn Moon、Border Lament、Flowing Water、Drunken Revelry、River Mist、Hidden Blade、Temple Chant、Westward、Spring Snow。

以下是旧版试听链接，保留指定音色和速度以便比较，恢复推荐会回到上表。

| 试听 | 二重 | 三重加入 | 四重加入 |
| --- | --- | --- | --- |
| [弦歌 · 良宵引](https://liushang-sizhu.netlify.app/#duo) | 古琴和二胡，68 BPM | 吹管 | 衬奏，可选笙、巴乌、阮、箜篌、扬琴或编钟 |
| [长吟 · 平沙落雁](https://liushang-sizhu.netlify.app/#xun) | 古琴和埙，58 BPM | 箫 | 编钟 |
| [长吟 · 箕山秋月](https://liushang-sizhu.netlify.app/#drone) | 古琴和呼麦，58 BPM | 箫 | 编钟 |
| [击节 · 秋塞吟](https://liushang-sizhu.netlify.app/#techno) | 琵琶和口弦，112 BPM | 呼麦 | 大鼓 |

长吟模式中，呼麦的基音贯穿乐句，喉压和口型缓慢变化，泛音随全曲起伏移动。呼麦、芦笙等使用不同长度的慢周期，跨句延续。可以把呼麦换成埙、笙或低音笙。击节模式用同一个十六分音符时钟，遇到奇数长度的乐句也不重置鼓点。口弦保留支点音，在每五或七个十六分音符处轮换重音。主奏起音时避开额外的轻拨。随着乐曲渐强，切分逐渐加密，高潮前后短暂撤鼓。口弦可换阮或箜篌，大鼓可换堂鼓或木鱼。Density 归零后，下一句只保留主线。

**古琴与埙**　选「长吟」第二席或「击节」第三席的「埙 · Xun」。采用 SiZhu 现有埙音色的低音区。埙围绕宫音和徵音吹长音，渐入后略加气震，在句末收弱，趁琴弦起音换气。较长的乐句会分成两口或多口气。丝竹第三席的埙仍可领奏和接句。

**拉弦和芦笙**　选「长吟」第二席或「击节」第三席。以《箕山秋月》为例，[马头琴](https://liushang-sizhu.netlify.app/#matou) 在旋律起音附近换弓，发展段偶用泛音。[芦笙](https://liushang-sizhu.netlify.app/#lusheng) 在同一个声部中渐渐加入五度，回归时收弱。两个入口都选古琴二重奏，58 BPM。

**低音热瓦普**　「长吟」第二席以疏拨衬托长音。「击节」第二席用切分回应鼓点，句子换了仍延续原来的拍子。[试听《秋塞吟》四重奏](https://liushang-sizhu.netlify.app/#rawap)，112 BPM。切到二重可单听琵琶与低音热瓦普。

### 音色覆盖 · SiZhu bc94fc4

丝竹引擎共有 54 种音色。流觞 Web 版的乐器菜单可选 26 种，FM-1 固件和面板模拟器可选 22 种。Web 版多了高胡、京胡、葫芦丝和巴乌。跨声部出现的音色只计一次。

以下 28 种音色暂未列入 Web 版的乐器菜单。

| 类别 | 音色 |
| --- | --- |
| 弹拨 | 柳琴、三弦、月琴、独弦琴、民间热瓦普 |
| 拉弦 | 板胡、坠胡、大胡、椰胡、二弦 |
| 吹管 | 侗笛、排箫、唢呐、管子、小筚篥、中音笙 |
| 打击 | 打击乐组、编磬、板鼓、大锣、钹、碰铃、南梆子、排鼓、小锣、手鼓、云锣、小钹 |

大阮是阮的「琴型」参数一端。流觞目前未把这个参数做成独立的音色选择。出厂参数见 `upstream/src/sizhu-engine/registry/presets.csv`，演奏技法见 `upstream/src/sizhu-engine/registry/play.csv`。

Piece follows a finite 3 + 6 + 9 + 6 + 6 phrase form. The Theme and Return buttons land on the two complete statements. Regenerate changes the setting, while Play after the cadence repeats the same score. Fidelity shapes the subject itself and the likelihood that the contrasting line grows from it. Zero uses free material. Download MP3 renders the complete arrangement at current settings, including a two-second tail, without live input or replies. Choose one to four parts independently of the style. Drone ties a single note across phrases for Khoomei and the sheng family. Xun has its own breath-shaped low line with audible breaks, including in loops. Select it on part two in Drone or part three in Pulse. Pulse keeps the drum on a continuous quarter-note grid while Kouxian changes accents. The natural first and last attacks of a drone can be heard when seeking, restarting, pausing, changing the instrument or taking over its part.

## 合奏与接句 · Ensemble phrasing

主奏不再用概率漏掉中间的音。伴奏根据主旋律的忙闲、音域和停顿安排自己的起音。简谱中的 0 表示主奏休止，其他声部可以接句。先按 Loop，再切换下面三项，可在同一句上比较。深色条是主奏，浅色条是伴奏。技法调到 0% 只关掉主奏的额外装饰。把 Density 调到零，下一句就只剩旋律。

- [梅花三弄 · 托腔](https://liushang-sizhu.netlify.app/#meihua)　留意古琴的音头之后，另一声部怎样托住旋律。伴奏跟随主奏的骨干音，遇到持续的近邻音时提前放开。
- [渔樵问答 · 接句](https://liushang-sizhu.netlify.app/#yuqiao)　短促的拨弦与吹管错开进入。密集音群下减少跟奏，长音中间穿入短应答。
- [平沙落雁 · 接句](https://liushang-sizhu.netlify.app/#pingsha)　主奏将收时，另一个声部提前进入。它可能取开头几个音、截取中段、接住句尾或倒转方向。句末偶尔给全体留一口气。

直达链接采用相应曲目和合奏方式，守意为 70%。每次打开仍会生成新版本。「自动」根据乐句轮换三种处理。玩家弹奏或乐器回复时，伴奏减少弱拍点缀并放轻。按下第一个键时已经发出的音会自然衰减。

### Implementation

The main line adapts to each instrument’s register. Connecting phrases move up a fourth to share the F pentatonic collection. The Silk backing draws on the current line. In Piece, an incoming player may also anticipate the opening notes of the next phrase. It can simplify, echo, reverse or extend those pitches. In Drifting Cups, the flute remains in the original collection. The planner ranks potential next phrases by proximity to the previous landing, recent use and seeded variation. The timing curve is normalised to preserve the nominal BPM over a full phrase. The seed and arrangement settings reproduce both orchestration and timing. Live replies keep their recorded note order and follow the common elastic grid.

## 技法 · Playing techniques

选择《梅花三弄》，跳到「主题」。主奏上方的小圆点标出泛音。点「循环本句」，将技法调至 0% 再听一遍。循环、乐器与速度保持不变。双击滑杆恢复推荐值。

### 为什么有些句子不加技法

以下数字是供试听调整的编排参数，各流派和演奏者可以有不同处理。

- 每句只在主奏挑一处。主奏静音或由玩家接管时，才考虑其他能发声的声部。触键、跟弹和回复不继承自动技法。
- 对照实际速度计算毫秒数。低于 205 毫秒的音保持原状。一般长音至少占三个十六分音符且达到 540 毫秒。句尾有较短的轻揉或气震例外。轮指、轮音、摇指要求原音至少一拍且不短于 920 毫秒。
- 候选中优先考虑适合该乐器的长音、句尾和高点。《潇湘水云》的箫在长音后半段才起气震，其他揉弦和气震让出前 21% 的音头，再渐入渐收。轮奏只开在音的中段。普通滑音和轮奏按奇偶句错开，曲目指定的长音位置可优先轮奏，回归时收起。主动循环同一句时保留同一处理。
- 先按乐器、音长、句位选候选音，再由曲目决定优先位置。《梅花三弄》和《平沙落雁》在琴或筝的主题高点取泛音。《渔樵问答》让开短促的问句。《良宵引》减少装饰，最后一句不加装饰。《箕山秋月》在悬月句末轻吟。《秋塞吟》随叹息推进加深揉弦。《流水》把筝的摇指放在高潮两侧的长音，扬琴点出汇流与飞瀑。《酒狂》优先长拍轮指，回稳句不加装饰。《潇湘水云》让低音笙在最后两句前收住。
- 其他位置按种子和句号决定是否点染。没有合适的音就留白。技法本身不另添音符，其他声部的衬腔和接句由合奏编排产生。
- 简谱和原始键位保持不变，滑音与揉弦是渲染时的音高变化。弹拨的轮奏或轻弹仅影响现有音符的发声。音色控制按声部共享，极短的余音也可能受到同声部下一次控制变化的影响。

## 借古 · Borrowed Echoes

Select a title and press Play. Tap the title again to restart. Fidelity shapes both the theme and its return. At 100% the two statements play the numbered reduction exactly, allowing for the register of the instrument. At 75% the opening, landing and selected inner notes remain. At 50% the direction of each interval survives. Around 25% a short fragment remains within free material. At zero, title-specific development stops and the free material plays in the same F pentatonic collection as the keyboard. In Flow, Fidelity also sets how often a subject enters. At 70% seven of the first ten phrases use variants. At 100% the reading passes between the available voices continuously. Density controls how much space the other instruments fill around the reading. Loop phrase repeats the current backing. Adjusting Fidelity releases the loop.

Regenerate stays on the selected title and reworks the arrangement. Selecting a different title loads all of its recommended settings, even when returning to an earlier title. Customise the arrangement after selection. Tapping the current title restarts it with your adjustments intact. Your own take has its own Keep my phrase switch. Changing the reference alone preserves a completed take. In Answer, tap the numbered buttons during playback and pause for a beat. Paused playback lets you audition notes without recording. The keyboard follows the score in F pentatonic with octave dots, and returns to C pentatonic in Drifting Cups. Octave dots and rests follow standard numbered notation.

### What to listen for in Piece

| 曲目 | 整曲中的变化 |
| --- | --- |
| 梅花三弄 | 第 4、14、25 句三次出现，第二次交给箫，音区允许时升八度，第三次收轻。 |
| 渔樵问答 | 笛子从 C4 起写，五组问答从问句的落音接起，条件允许时交给另一件乐器。 |
| 平沙落雁 | 主旋律成群下落，伴奏错后入场，合阵时收短间隔。 |
| 良宵引 | 相邻音之间轻声回旋，高潮改用慢弓，尾音稍后再揉。 |
| 箕山秋月 | 句首与句尾回到同一个高音，埙等古琴音头过去再换气。 |
| 秋塞吟 | 短倚音落在长音上，中胡接住高潮，埙保持在 G4 或以下。 |
| 流水 | 短波纹接住上一句的落音，触到音区边沿时转向，最后退到稀疏的涟漪。 |
| 酒狂 | 新编的 3 + 3 + 2 重音轮换次序，高潮细分长拍。口弦避开琵琶，轮指时暂撤鼓和口弦，回稳后重新落拍。 |
| 潇湘水云 | 旋律上下缓移，云散时由箫减音接尾，低音笙在最后两句退场。 |
| 广陵散 | 取慢商调低弦同音之意，古琴两击开篇。堂鼓用 2 + 2 + 3 的七拍循环，低音热瓦普错开琴音，高潮前撤鼓，回归时逐层收声。 |
| 普庵咒 | 三组回旋，每组三次，钟声落在各组结尾。 |
| 阳关三叠 | 依王维七言诗句读组织三叠，箫从上一句的落音接起，末叠收短。 |
| 阳春白雪 | 琵琶翻花，阮补后拍，几次变奏用同一音型收尾。 |

The gestures survive in a single melodic line. Additional counterlines depend on Density and the available parts.

## Rebuild

After running `python3 tools/prepare.py`, from the web directory with Bash, Zig 0.13.0, Python 3 and Node.js available, run

    FM1=../upstream ZIG=zig bash compile.sh
    python3 pack.py
    node check.cjs

Only Python is needed to repack after UI changes once sz.wasm has been built. The test runs two minutes of DSP for each ensemble and checks section coverage, event bounds, loop and release. The browser depends on standard Web Audio with a 44.1 kHz context.

Liushang, the SiZhu engine and its adapter use AGPL-3.0-only. Felucca retains GPL-3.0-only. See upstream/src/LICENSE, LICENSING.md, CREDITS.md and LICENSES for the GPL, credits and component terms. Keep the corresponding source archive with the app. See [third-party notices](../vendor/README.md).
