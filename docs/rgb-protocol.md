# Keyboard RGB protocol (BYD N16, USB `340e:8002`)

## Device

- USB `340e:8002`, product string "KBD N16 CompatibilityHID", two HID interfaces.
- Interface 0 is the normal keyboard. Interface 1 is the RGB controller.
- HID report descriptor of interface 1: vendor page `0xFF00`, report ID `0x06`, 63-byte input and 63-byte output report.
- The controller sends nothing back after a write. `read()` times out.

## Report layout (64 bytes including the report ID)

| Byte | Meaning |
|---|---|
| `[0]` | report ID `0x06` |
| `[1]` | command / effect code (table below) |
| `[2]` | `0x04` (`0x00`/`0x01` made no visible difference) |
| `[7..9]` | R, G, B in the byd-n16-rgb layout. **Ignored on this model.** |
| `[10]` | brightness, 0–254 (0 = dark) ✅ |
| `[63]` | checksum = `sum([1..62]) & 0xFF` |

## Effect codes (`[1]`)

| Code | Effect on the Beast 18 X1 | byd-n16-rgb's name for it |
|---|---|---|
| `0x10` | off | off |
| `0x11` | **on**, with the last effect | always_on |
| `0x12` | static green | breath |
| `0x13` | breathing, new color each breath | clock |
| `0x14` | whole keyboard color shift | rainbow |
| `0x15` | rainbow flow | flow |
| `0x16` | green wave | wave |
| `0x17` | twinkle, random keys and random colors | – |
| `0x18` | ripple (reactive) | – |
| `0x19` | green streaks / rain | – |
| `0x1A` | reactive fade, new color each press | – |
| `0x1B` | rainbow gradient green → blue → purple | – |
| `0x1C`–`0x1F` | nothing visible | – |
| `0x60` (zone 1) | ignored | zone 1 always_on |

Codes above `0x1F` and other command ranges were **not** tried on purpose. Unknown commands to a keyboard controller could hit a firmware or bootloader mode.

## Rules found

1. **Effects only apply while the lights are on.** After `0x10` (off), `0x12`–`0x16` do nothing. Send `0x11` first, wait about 0.3 s, then send the effect. `erazer-kbd.py` does this.
2. **Color can't be set with this report.** Red, green and blue in `[7..9]` gave the same result, and so did the color placed in `[3..5]`, `[6..8]` or `[11..13]`. Sending `0x12` again doesn't step through colors either. Color is probably set by a different command or report.
3. **Brightness in `[10]` works for every effect.**
4. **The zone commands (`0x60`…`0x7x`) are ignored.**

## How it was mapped

- `research/rgb/rgbtest.py`, `rgbtest2.py`, `rgbtest3.py`: interactive probes. Each one sends a variant and asks what the keyboard shows. The answers are in the `*-results.txt` files next to them.
- `research/rgb/rgbsweep.py`: holds each code for 6 s while the keyboard is filmed with a phone. The timing log is `rgbsweep-log.txt`, with lights-off sync marks at the start and end. Frames were taken with ffmpeg (the video was HLG HDR and needed tone mapping) and matched to the log.
- `research/rgb/rgbreactive.py`: checks whether the codes that stayed dark react to typing.

## Next steps

- **Color and zones:** capture USB traffic on Windows (USBPcap + Wireshark) while changing the color, and separately a single zone, in Control Center. Compare those reports with this table.
- Upstream: `issue-comment.md` holds these findings for https://github.com/sanidhyy/byd-n16-kbd-rgb/issues/5.
