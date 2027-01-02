# LiuShang on SMK-37 Elite

This native engineering build shares the board drivers and synthesis engine with SiZhu. It has not been tried on a physical Elite. **Do not flash a raw image or use an FM-1 package on the keyboard.**

## Build

With the usual device build dependencies and JieLi compiler set up, run `make smk37-elite`. The output is `.build/smk37-elite/build/smk37-elite/liushang-smk37-elite.fwsc`. CI places the package, manifest and SDK license in `web-inputs/elite/`. The shared USB installer selects it by model. Keep a full backup and an independent recovery method before testing. The target uses the pinned [fm1-host submodule](../fm1-host) and its nested SiZhu engine and leaves the FM-1 application and package paths alone. Run `make test` for the arrangement and gesture checks.

## Play

The 37 velocity-sensitive keys play a chromatic lead from C3 through C6. OCT − / + moves it down or up one octave. The most recent note takes the lead. Releasing it returns to the highest held note with its original pitch and velocity. Pitch and Mod act on the manual lead. Scale toggles the ensemble's reply.

Tap **Patch** (Home) repeatedly for the landscape, panel guide 1/2, pad guide 2/2 and back to the landscape. Play a key or tap Globe to return to the arrangement. Hold Patch for 0.7 seconds to change language.

### Left arrow · Ensemble (default)

| Row | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Top | Intro | Theme | Variation | Climax | Return | Cantabile | Drone | Pulse |
| Bottom | Mute 1 | Mute 2 | Mute 3 | Mute 4 | Unmute all | Reply | Ambience | Strum |

While playing, tap a section to queue it for the next phrase. Tap it again to cancel. The current section is blue and a queued one flashes. Switching style reloads the parts and space defaults. Green parts are playing, red parts are muted and dim parts are unavailable. Hold Strum with the keys up for a sweep.

### Right arrow · Drums

| Row | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Top | Daluo | Xiaoluo | Cymbal | Bells | Chime | Muyu | Bangzi | Stop |
| Bottom | Dagu | Tanggu | Paigu | Bangu | Shougu | Dagu roll | Bangu roll | Accent |

Two kit voices ring independently of all four parts. Hold either roll for tempo-synced hits. Hold Accent for full velocity. Stop cuts the kit alone. Live hits are not stored in the take or QR code.

### Mix and arrange

- K1–K4 adjust master volume, tempo, style and theme. K5–K8 follow the page. Knob Bank toggles instrument selection and arrangement.
- F1–F4 control reverb, size, echo and shimmer. Fader Bank switches to part levels (lit). Cross the displayed target to take over. The four effects use the same seven steps as the FX page. Hold FX to restore score settings.
- Chord cycles part count. Tap Note Repeat to cycle ambience or hold to change its level. Para switches between levels and instruments. BT opens session favorites. Arp shows a QR code. Seq changes playback mode. Play starts or stops. Tap Rec for a new take or hold for the previous one.

## Limits

The Elite application keeps favorites in memory only. Save reports temporary storage. Clearing favorites affects only the running session. OTA uses the Elite V016 layout. Journal writes and USB collection transfer are disabled. The FM-1 journal addresses overlap stock resources on the reference Elite map.

Before a stable release, verify a device backup and rollback, scan timing, RGB and LCD operation, quiet audio start, QR readability, USB and recovery on real hardware. Check model identity and interrupted updates. Confirm a separate safe journal region and test cross-app retention before enabling writes.
