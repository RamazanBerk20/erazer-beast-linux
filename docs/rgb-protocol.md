# Keyboard RGB protocol (BYD N16, USB `340e:8002`)

The protocol comes from **Medion's official Control Center** (package `BYDPERCISIONMANUFACTURE.MedionControlCenter`, v1.3.2.0, from the Beast 18 X1 driver package `drv_beast18x1_.zip`). It's a .NET app: the packet builder is `ControlCenter.Core.Models.TxBuf` and the lighting page is `BydContral/Page2`. It was decompiled with ILSpy and then checked on the keyboard. No Medion code is included in this repo, only the facts about the protocol.

## Device

- USB `340e:8002`, "KBD N16 CompatibilityHID". Interface 0 is the keyboard, interface 1 is the RGB controller.
- The app writes 64 bytes to interrupt endpoint `0x02` of interface 1 (LibUsbDotNet). On Linux, writing the same 64 bytes to the hidraw node of interface 1 works the same way.
- HID descriptor of interface 1: vendor page `0xFF00`, report ID `0x06`, 63-byte input and output reports, **no feature reports**.

## Report layout

| Byte | Field | Value |
|---|---|---|
| `[0]` | report ID | `0x06` |
| `[1]` | command | `(group << 4) \| index` |
| `[2]` | flags | bit 0 = **use the given color** (`Color_Specify`), bit 1 = direction (`Effect_Dir`, no visible effect on this laptop), bit 2 = selected keys only (`Key_Specify`) |
| `[3..4]` | reserved | 0 |
| `[5]` | data size | 0 |
| `[6]` | pack sequence | `0x11` (pack index 1, pack count 1) |
| `[7..10]` | color | R, G, B, brightness (`L`, 0–255 = percent × 2.55) |
| `[7..46]` | color array | up to 10 × RGBL (overlaps the key list in the app's struct) |
| `[17..26]` | key list | key numbers, used with the `Key_Specify` flag |
| `[63]` | checksum | `sum([1..62]) & 0xFF` |

## Command groups (`[1]` high nibble)

| Group | Meaning |
|---|---|
| `0x0_` | device control |
| `0x1_` | keyboard light |
| `0x2_` | side light strip (no strip on the Beast 18 X1) |
| `0x3_` | logo light |

### `0x1_` keyboard light

| `[1]` | Official name | What it does on the Beast 18 X1 | App sends color? |
|---|---|---|---|
| `0x10` | LightOFF | off | – |
| `0x11` | LightON | on, with the last effect | – |
| `0x12` | Always | static, **any color** | yes (`[2]=0x01`) |
| `0x13` | Breath | breathing. With a color: that color. Without: a new color each breath. | yes |
| `0x14` | GradualChange | whole keyboard shifts through colors | no |
| `0x15` | Flow | rainbow flowing left to right | no (`Strip_Led.Flow` in the app) |
| `0x16` | Wave | green wave | no |
| `0x17` | StarLight | random keys twinkle | no |
| `0x18` | Ripples | reactive: a ripple spreads from each key press | no |
| `0x19` | Snake | streaks moving across the keys | yes |
| `0x1A` | Mark | reactive: pressed key glows, new color each press | no |
| `0x1B` | Radar | rainbow colors sweeping around in a circle (the app also uses it for "gradient breath") | no |
| `0x1C` | Music | stays dark. It needs audio data from the host, but Medion's app computes a volume level (`AudioCapturer.MaxVolumn`) and never sends it, and its UI doesn't offer the mode. Playing audio doesn't light it up either, so it's left out. | no |

### `0x0_` device control

`0x00` Reset · `0x01` SaveKeyboard · `0x02` Version · `0x03` AutoCloseLight · `0x04` NoAutoCloseLight · `0x05` WinBan (Windows key off) · `0x06` WinEnable · `0x07` GetBrightness.

These are sent with `[2]=0` and no data. **`0x01` works on this laptop:** it stores the current lighting in the keyboard, which then shows it from power-on instead of the rainbow (verified with static purple at 80 %; the keyboard sends no reply). The app only sends it on request, since each save may wear the flash. **The others are not tested yet.** `0x00` resets the controller. On the Infinix GT Book, `0x04` is "firmware update", so don't assume these codes carry over to other models.

## Things that turned out to be true

1. **Color needs flag `[2]` bit 0.** byd-n16-rgb and gtbook-cc always send `[2]=0x04` (Key_Specify), so the keyboard ignored their colors. With `[2]=0x01`, `[7..9]` set the color (verified: static red, light blue and purple, breath orange).
2. **There is no speed command.** In the official app, the speed slider's `Speed_ValueChanged` handler is empty, so it never sends anything. Filmed tests agree: bytes `[3..6]`, `[11..62]` and payload sizes 5/8/60 didn't change the loop time of cycle (about 19.5 s) or breath (5.0 s). See `research/rgb/rgbspeedsweep*-results.txt`.
3. **The direction bit does nothing visible.** The app never sets it either. With bit 1 set, wave and flow kept moving left to right.
4. **Effects need the lights on.** `erazer` sends `0x11` first, then the effect.
5. **Brightness `[10]` works for every effect.**
6. **Per-key or zone lighting** would use the `Key_Specify` flag with key numbers in `[17..26]`. The keyboard's key numbering hasn't been mapped yet.

## How it was found

1. **Probing by hand** (`research/rgb/rgbtest*.py`): effect codes, the on-first rule, brightness.
2. **Filmed sweeps** (`rgbsweep.py`, `rgbspeedsweep*.py` + `measure_speed.py`): each code or variant held for 6–12 s and filmed with a phone. Frames were tone-mapped from HLG HDR with ffmpeg, and the loop time was measured from hue travel after subtracting the ambient light recorded during the lights-off sync marks.
3. **Decompiling the official Control Center**, which explained the color flag and settled the speed question. To repeat it:
   ```bash
   # from drv_beast18x1_.zip: 05.Apps/MedionInstaller_*/…msixbundle → MedionInstaller_1.3.2.0_x64.msix
   ilspycmd -p -o out ControlCenter/ControlCenter.Core.dll   # TxBuf: packet layout
   ilspycmd -p -o out ControlCenter/ControlCenter.dll        # BydContral/Page2: what each effect sends
   ```
