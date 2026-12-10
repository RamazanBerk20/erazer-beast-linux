# Fan control and performance mode

## Short version

- **Use the 4 fan buttons above the keyboard.** The firmware handles them, so they work on Linux without any software.
- **Current mode:** `cat /sys/devices/platform/INTC1042:00/odvp0`. Readable without root. Values 0, 1 and 2 were seen. Which value belongs to which of the 4 buttons hasn't been mapped yet.
- **Custom fan curves or manual fan speed:** not possible yet.
- **Don't use `gtbook-cc-linux`** (reason below).

## Platform

`dmidecode`: vendor `ERAZER`, product `18 X1`, board `N18QA2`, BIOS 1.12, SKU `ML-210019`. It's the same ODM platform family as the Infinix GT Book (BYD N16 keyboard controller, ACPI `\_SB_.AMW0`).

WMI devices (`/sys/bus/wmi/devices`): `\_SB_.PC00.AWMI`, `\_SB_.WFDE`, `\_SB_.WFTE` and `\_SB_.AMW0`. None of them has a Linux driver except `nvidia-wmi-ec-backlight`.

## ACPI: `\_SB_.AMW0.WMBA` (from `research/acpi/DSDT.dsl`)

Signature `0x4C445942` ("BYDL"), the same as on the Infinix. Arguments: `(instance, method_id, buffer)`.

| method_id | Sub-command (`BU01`) | Effect |
|---|---|---|
| 1 | 1 | probe, returns `0x81021B61` |
| 1 | 2 | EC ready (`ECON`) |
| 1 | 3 / 4 | CPU / GPU temperature (`CPUT` 0x56, `GPUT` 0x58) |
| 1 | 7 | `SCPS` (EC 0xAC) |
| 1 | 8 / 9 | CPU / GPU fan speed (RPM) via SuperIO `0x302`, index `0x62/0x63`, `0x64/0x65` |
| 2 | – | memory / SuperIO read and write (`RMEM/WMEM/RSIO/WSIO`) |
| 3 | – | raw SuperIO port read and write |
| 4 | – | `GENS` (unknown) |

Methods 2 and 3 can read and write arbitrary I/O ports. They are powerful and dangerous.

## EC RAM (`ERAM`, EmbeddedControl region)

The DSDT names these fields among others: `CPUT` 0x56, `CP2T` 0x57, `GPUT` 0x58, `TSRD` 0x59, `TSRC` 0x5C, `VOLT` 0x5D, `PCHT` 0x5E, **`TMMD` 0x5F**, `ECCM` 0x60–0x7F, battery 0x90–0xA9, `PSTA` 0xAA, `ECN0` 0xAB, `SCPS` 0xAC, `PWMV` 0xAD.

**0x40–0x55 are not named in the DSDT.**

### `TMMD` (0x5F) is the performance / fan mode

The DSDT copies `TMMD` into Intel DPTF (`ODV0 = TMMD; Notify(IETM, 0x88)`) when it changes. Linux shows it as `/sys/devices/platform/INTC1042:00/odvp0`. During the watch it changed `1 → 0 → 2 → 1` while the mode buttons were pressed.

## Why gtbook-cc-linux isn't safe here

gtbook-cc (written for the Infinix GL613) writes these EC registers through `WMBA` and SuperIO port `0x300`:

| Register | Infinix meaning | Beast 18 X1, read-only observation (`research/fan/ecwatch-log.txt`) |
|---|---|---|
| `0x40` | mode 0/1/2 | always 1, didn't change when the mode buttons were pressed |
| `0x41` | fan manual flag 0/1 | **43**, so not a flag |
| `0x4C` | CPU fan PWM | jumped randomly every second (8–25) |
| `0x4D` | GPU fan PWM | jumped randomly every second (18–247) |

Its daemon writes `0x41 = 0` at every start, which would overwrite an unknown register on this laptop.

## Tools

- `research/fan/ecwatch.py`: read-only EC monitor. Run:
  ```bash
  sudo modprobe ec_sys write_support=0
  sudo python -I research/fan/ecwatch.py
  ```
  Unload it afterwards with `sudo modprobe -r ec_sys`.

## Next steps

- Map the 4 buttons to `odvp0` values (press each one and read `odvp0`).
- Fan RPM could be read with `acpi_call` and `WMBA(0, 1, {BYDL, 8})`, which is read-only. That would allow a fan RPM monitor.
- Custom curves: record what Control Center calls on Windows (ACPI/WMI tracing) before writing anything.
