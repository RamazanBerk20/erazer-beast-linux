# erazer-beast-linux

Keyboard lighting control and hardware notes for the **Medion Erazer Beast 18 X1** on Linux. The official Control Center only runs on Windows. This repo collects what works without it.

```bash
erazer ripple 80      # keys ripple when you type, 80% brightness
erazer cycle          # whole keyboard fades through colors
erazer off
```

> Unofficial community project, not affiliated with Medion or Lenovo. Only tested on one laptop: board `N18QA2`, BIOS 1.12, RTX 5090, CachyOS (kernel 7.3, KDE Plasma 6). Use at your own risk.

## What works

| Feature | Linux | How |
|---|---|---|
| Keyboard lighting on/off | ✅ | `erazer off` / `erazer on` |
| 11 lighting effects | ✅ | `erazer <effect>` |
| Brightness | ✅ | `erazer <effect> <0-100>` |
| Reactive typing (ripple, fade) | ✅ | `erazer ripple`, `erazer reactive` |
| Choosing a color | ❌ | not reverse-engineered yet |
| Per-zone lighting | ❌ | the zone commands are ignored |
| Fan / performance mode | ✅ | the 4 fan buttons above the keyboard (handled by firmware) |
| Read current fan mode | ✅ | `cat /sys/devices/platform/INTC1042:00/odvp0` |
| Custom fan curve or manual fan speed | ❌ | not reverse-engineered yet |

## Install

Requirements: Python 3 and the `hid` module (hidapi).

```bash
# Arch / CachyOS
sudo pacman -S python-hidapi
# Debian / Ubuntu
sudo apt install python3-hidapi   # or: pip install hidapi
```

```bash
git clone https://github.com/RamazanBerk20/erazer-beast-linux.git
cd erazer-beast-linux
sudo ./install.sh --udev   # lets your user access the RGB controller without root
./install.sh               # puts the `erazer` command in ~/.local/bin
```

`install.sh` creates a symlink to the script in the repo, so after a `git pull` you already have the new version. To uninstall, run `rm ~/.local/bin/erazer /etc/udev/rules.d/99-erazer-kbd.rules`.

## Usage

```
erazer EFFECT [BRIGHTNESS 0-100]
```

| Effect | What it looks like |
|---|---|
| `off` | lights off |
| `on` | lights on with the last effect |
| `static` | steady green |
| `breath` | breathing, a new color each breath |
| `cycle` | whole keyboard shifts red → orange → yellow … |
| `flow` | rainbow flowing across the keyboard |
| `wave` | green wave |
| `twinkle` | random keys light up in random colors |
| `ripple` | a key press sends a ripple outward (reactive) |
| `rain` | green streaks moving across keys |
| `reactive` | pressed key lights up in a new color and fades (reactive) |
| `gradient` | rainbow gradient, green → blue → purple |

Brightness defaults to 100. The colors are chosen by the keyboard's firmware; picking a color isn't supported yet.

## Fans

The 4 fan buttons above the keyboard switch the mode in the firmware, so they work on Linux without any software. The active mode is in EC register `0x5F` (`TMMD`), which the kernel exposes as `odvp0` of Intel DPTF. You can read it without root:

```bash
cat /sys/devices/platform/INTC1042:00/odvp0
```

> ⚠️ **Don't use [gtbook-cc-linux](https://github.com/p-poudel/gtbook-cc-linux) on this laptop.** It uses the same ACPI `AMW0.WMBA` interface, but its EC register map is for the Infinix GT Book. On the Beast 18 X1, `0x41` isn't a fan flag and `0x4C`/`0x4D` aren't fan speeds. Its daemon writes `0x41=0` at every start. See [docs/fan-control.md](docs/fan-control.md).

## Relation to byd-n16-rgb

The keyboard uses the same BYD N16 RGB controller (`340e:8002`) as the Infinix GT Book, which [byd-n16-kbd-rgb](https://github.com/sanidhyy/byd-n16-kbd-rgb) supports. On the Beast 18 X1 that tool's effect codes are off by one, and its color and zone options do nothing. This repo uses the codes mapped on this laptop. Findings were also reported upstream in [issue #5](https://github.com/sanidhyy/byd-n16-kbd-rgb/issues/5).

## Documentation

- [docs/rgb-protocol.md](docs/rgb-protocol.md): HID report layout, every effect code, the rules found, and how they were mapped (probe scripts and a filmed sweep matched to frames)
- [docs/fan-control.md](docs/fan-control.md): ACPI `WMBA` commands, EC RAM layout, the fan mode register, and why gtbook-cc isn't compatible
- [research/](research/): the probe scripts with their raw result logs, the read-only EC monitor, and the decompiled DSDT (BIOS 1.12)

## Help wanted

- **Color and zones:** a USB capture from Windows (USBPcap + Wireshark) while changing the keyboard color, or a single zone, in Control Center.
- **Fan curves:** an ACPI/WMI trace of what Control Center calls when it changes fan settings.
- **Other models:** if you have a laptop with `340e:8002` (`lsusb`), run the effects and open an issue with what you see.

## License

[MIT](LICENSE)
