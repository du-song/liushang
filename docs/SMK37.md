# LiuShang on SMK-37 Elite

This native engineering build shares the board drivers and synthesis engine with SiZhu. It has no installer and has not been tried on a physical Elite. **Do not flash this image or use an FM-1 package on the keyboard.**

## Build

With the usual device build dependencies and JieLi compiler set up, run `make smk37-elite`. The output is `.build/smk37-elite/build/smk37-elite/liushang.bin`. The target uses the pinned [fm1-host submodule](../fm1-host) and its nested SiZhu engine and leaves the FM-1 application and package paths alone. Run `make test` for the arrangement and gesture checks.

## Play

- The middle 27 keys keep the FM-1 layout. The 16 RGB pads duplicate the white-key gestures, with the low notes on the bottom row. A key and pad held together release the gesture only when both are up.
- The lowest five keys jump to the five sections. The highest five mute parts 1–4 or unmute all. These duplicate the first ten black keys. The last middle black key keeps its held brush gesture.
- K1 adjusts master volume. K2–K8 replace Select, Algorithm, Presets and the four knobs, in order. The faders and wheels have no assigned LiuShang actions.
- Patch and BT stand for Home and Save. Chord, Note Repeat, Para and Globe replace ENV, LFO, EDIT and GLO. FX, Scale, Arp, Seq, Play, Rec and the octave pair retain their roles.

## Limits

The Elite application keeps favorites in memory only. Save reports temporary storage. Clearing favorites affects only the running session. No journal, USB collection transfer or OTA code is enabled. The FM-1 journal addresses overlap stock resources on the reference Elite map.

Before an installer can be released, verify a device backup and rollback, scan timing, RGB and LCD operation, quiet audio start, QR readability, USB and recovery on real hardware. Check model identity and interrupted updates. Confirm a separate safe journal region and test cross-app retention before enabling writes.
