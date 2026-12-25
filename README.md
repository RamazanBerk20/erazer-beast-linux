# erazer-beast-linux

<img src="app/icons/hicolor/128x128/apps/erazer-control.png" align="right" width="96" alt="Erazer Control icon">

Keyboard lighting control and hardware notes for the **Medion Erazer Beast 18 X1** on Linux. The official Control Center only runs on Windows; **Erazer Control** brings it to Linux as a small native desktop app with a built-in `erazer` command.

![Erazer Control: light page with live keyboard preview](docs/screenshots/light.png)

```bash
erazer static red 80     # solid red keyboard, 80% brightness
erazer breath 00aaff     # breathing in any color
erazer ripple            # keys ripple when you type
erazer off
```

> Unofficial community project, not affiliated with Medion or Lenovo. Only tested on one laptop: board `N18QA2`, BIOS 1.12, RTX 5090, CachyOS (kernel 7.3, KDE Plasma 6). Use at your own risk.

## What works

| Feature | Linux | How |
|---|---|---|
| Keyboard lighting on/off | ✅ | app, or `erazer off` / `erazer on` |
| 10 lighting effects | ✅ | app, or `erazer <effect>` |
| Any color (static, breath, snake) | ✅ | color wheel, or `erazer static ff8800` |
| Brightness | ✅ | slider, or `erazer <effect> [color] <0-100>` |
| Your lighting from power-on, before login | ✅ | **Save to keyboard** button, or `erazer save` (tested with static purple) |
| Reactive typing (ripple, mark) | ✅ | `erazer ripple`, `erazer mark` |
| Effect speed / direction | ➖ | fixed in firmware; the official app's speed slider sends nothing either |
| Music mode | ➖ | the firmware mode needs audio data that even Medion's app never sends, so it stays dark and is left out |
| Per-key / zone lighting | ❌ | protocol known (key list), key numbering not mapped yet |
| Fan / performance mode | ✅ | the 4 fan buttons above the keyboard (handled by firmware) |
| Custom fan curve or manual fan speed | ❌ | not reverse-engineered yet |

## Install

**Arch Linux / CachyOS / Manjaro (AUR):**

```bash
yay -S erazer-control        # builds the release from source
yay -S erazer-control-bin    # prebuilt binary, no compiling
yay -S erazer-control-git    # latest commit
```

The packages install the udev rule too, so the app works without root right away (if the lights don't respond, reboot once).

**From source**

Needs Qt 6 (already there on KDE Plasma), CMake, a C++ compiler and libxkbcommon:

```bash
# Arch / CachyOS
sudo pacman -S --needed qt6-base cmake ninja gcc pkgconf libxkbcommon
# Debian / Ubuntu
sudo apt install qt6-base-dev cmake ninja-build g++ pkg-config libxkbcommon-dev
```

```bash
git clone https://github.com/RamazanBerk20/erazer-beast-linux.git
cd erazer-beast-linux
sudo ./install.sh --udev   # lets your user access the RGB controller without root
./install.sh               # builds and installs the app + the `erazer` command into ~/.local
```

You get **Erazer Control** in your app menu and the `erazer` command in `~/.local/bin`; both are the same 340 KB binary. To uninstall: `rm ~/.local/bin/erazer ~/.local/bin/erazer-control ~/.local/share/applications/erazer-control.desktop` and `rm ~/.local/share/icons/hicolor/*/apps/erazer-control.png`.

No compiler? `./install.sh --script` installs a Python version of the command instead (`tools/erazer-kbd.py`, needs `python-hidapi`).

## Erazer Control (desktop app)

| | |
|---|---|
| ![System overview](docs/screenshots/overview.png) | ![Settings](docs/screenshots/settings.png) |
| ![Turkish UI with a Turkish Q keyboard](docs/screenshots/light-tr.png) | Turkish UI, Turkish Q keyboard in the preview |

- **Light:** on/off, 10 modes with icons, a color wheel for Static/Breath/Snake (**Default** lets the keyboard pick its own colors), brightness, and **Save to keyboard**, which stores the lighting in the keyboard so it shows from the moment you press the power button. The animated keyboard preview shows how each mode looks; click keys or type to try Ripple and Mark.
- **Your keyboard layout:** the preview draws real legends for the keyboard layout you use (read from KDE's keyboard settings or the system, via xkbcommon), including the ISO shape with the extra key and the tall Enter. Turkish Q shows Ğ Ü Ş İ Ö Ç, German shows Ä Ö Ü, and so on. You can override it in Settings.
- **System overview:** CPU, GPU, memory and VRAM usage, temperatures and the current fan mode. The NVIDIA GPU is only queried while it's already awake, so the overview never keeps the dGPU from sleeping.
- **Languages:** English, Türkçe, Español, Français, Deutsch, Русский, العربية (right-to-left), 中文, 日本語 and 한국어. It follows the system language by default, and you can change it in Settings.
- **Tray:** closing the window keeps the app in the tray. The tray menu has on/off and every mode.
- **Settings:** start at login, start minimized, restore lighting when the app starts, close to tray, language, preview keyboard layout.

**Built to stay light:**

| State | Memory (PSS) | CPU |
|---|---|---|
| Started into the tray | ~9 MB | 0 % (no timers) |
| Window open, static mode | ~25 MB | 0 % |
| Window open, animated preview | ~25 MB | ~6 % of one core (25 fps, only while visible) |

How it stays this small:
- **Window destroyed in the tray:** when the window closes to the tray it's deleted entirely and the memory is handed back to the OS (`malloc_trim`). Reopening rebuilds it in a few milliseconds.
- **Nothing extra loaded:** it uses Qt Widgets only (no QML/WebEngine), the built-in Fusion style (no style plugin), and translations compiled in (no extra files to load).
- **Timers only when needed:** the system overview only polls while that page is open, and the preview only animates moving effects.

Running `erazer-control` again brings the existing window up. `erazer-control --minimized` starts straight into the tray, and that's what the login entry uses. Settings are stored in `~/.config/erazer-control/erazer-control.conf`.

## Command line

```
erazer EFFECT [COLOR] [BRIGHTNESS]   set an effect (brightness 0-100)
erazer off | on                      lights off / back on
erazer color COLOR                   change the color, keep the effect
erazer brightness N                  change the brightness, keep the effect
erazer save                          keep the current lighting in the keyboard, from power-on
erazer status                        show the current settings
erazer list                          list effects
erazer gui                           open the Erazer Control window
```

| Effect | What it looks like | Color |
|---|---|---|
| `static` | one steady color | ✅ |
| `breath` | breathing (without a color: a new color each breath) | ✅ |
| `snake` | streaks moving across the keys | ✅ |
| `cycle` | whole keyboard shifts red → orange → yellow … | – |
| `flow` | rainbow flowing across the keyboard | – |
| `wave` | green wave | – |
| `starlight` | random keys twinkle in random colors | – |
| `ripple` | a key press sends a ripple outward (reactive) | – |
| `mark` | pressed key glows in a new color and fades (reactive) | – |
| `radar` | rainbow colors sweeping around in a circle | – |

`COLOR` is a name (`red`, `green`, `blue`, `white`, `yellow`, `orange`, `cyan`, `purple`, `pink`), hex (`ff8800`) or `r,g,b`. The CLI and the app share their settings: a running app window updates immediately when you use `erazer`.

## Fans

The 4 fan buttons above the keyboard switch the mode in the firmware, so they work on Linux without any software. The active mode is in EC register `0x5F` (`TMMD`), which the kernel exposes as `odvp0` of Intel DPTF. You can read it without root:

```bash
cat /sys/devices/platform/INTC1042:00/odvp0
```

> ⚠️ **Don't use [gtbook-cc-linux](https://github.com/p-poudel/gtbook-cc-linux) on this laptop.** It uses the same ACPI `AMW0.WMBA` interface, but its EC register map is for the Infinix GT Book. On the Beast 18 X1, `0x41` isn't a fan flag and `0x4C`/`0x4D` aren't fan speeds. Its daemon writes `0x41=0` at every start. See [docs/fan-control.md](docs/fan-control.md).

## Relation to byd-n16-rgb

The keyboard uses the same BYD N16 RGB controller (`340e:8002`) as the Infinix GT Book, which [byd-n16-kbd-rgb](https://github.com/sanidhyy/byd-n16-kbd-rgb) supports. On the Beast 18 X1 that tool's effect names are off by one, and its colors are ignored because it always sends flag byte `[2]=0x04` ("selected keys only") instead of `0x01` ("use this color"). The protocol here comes from Medion's own Control Center. Findings were also reported upstream in [issue #5](https://github.com/sanidhyy/byd-n16-kbd-rgb/issues/5).

## Documentation

- [docs/rgb-protocol.md](docs/rgb-protocol.md): the full HID protocol from Medion's official Control Center (decompiled .NET), every effect, the color flag, why there's no speed or music, and how it was verified
- [docs/fan-control.md](docs/fan-control.md): ACPI `WMBA` commands, EC RAM layout, the fan mode register, and why gtbook-cc isn't compatible
- [app/](app/): source of Erazer Control (C++/Qt 6). The app icon was generated with Gemini (Nano Banana); two alternative designs are in `app/icons/alternatives/`.
- [research/](research/): the probe scripts with their raw result logs, the read-only EC monitor, and the decompiled DSDT (BIOS 1.12)

## Help wanted

- **Per-key lighting:** map the keyboard's key numbers for the `Key_Specify` flag (see the protocol doc).
- **Fan curves:** an ACPI/WMI trace of what Control Center calls when it changes fan settings.
- **Other models:** if you have a laptop with `340e:8002` (`lsusb`), run the effects and open an issue with what you see.
- **Translations:** corrections from native speakers are welcome (`app/src/translations.inc`).

## License

[MIT](LICENSE)
