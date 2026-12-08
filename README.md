# KP125 Round Power Monitor

A round touch display on your desk that shows live electricity use from TP-Link Kasa smart plugs, read directly over your home network, in a 3D-printed stand: fixed, or hinged with click stops (0-30°), both using the same back cap.

## Features

- Live total power on an arc gauge, with headroom against your circuit limit (`MAX_W`).
- Per-plug power, voltage and current.
- Task meters (all plugs or one plug): press and hold to start; energy, cost, time, average and max; they survive reboots.
- Today, this month and a 7-day history, with an estimated cost from your electricity rate.
- A 24-hour desk clock page, night dimming with touch to wake, and a battery voltage readout when a Li-ion is connected.
- A built-in settings page, opened by holding the screen and scanning a QR code; first setup works through the display's own hotspot.
- Talks to the plugs locally, no cloud: Kasa KP125M over TPAP (TP-Link's newer encrypted protocol, with a device certificate check), plus legacy Kasa and KLAP.

## Parts

| Part | Where to buy |
|---|---|
| Waveshare **ESP32-S3-Touch-LCD-1.28** (touch version) | [Waveshare](https://www.waveshare.com/esp32-s3-touch-lcd-1.28.htm) · [Amazon.com](https://www.amazon.com/s?k=Waveshare+ESP32-S3-Touch-LCD-1.28) · [Amazon.ca](https://www.amazon.ca/s?k=Waveshare+ESP32-S3-Touch-LCD-1.28) |
| TP-Link Kasa **KP125M** smart plug(s) | [TP-Link](https://www.tp-link.com/us/home-networking/smart-plug/kp125m/) · [Amazon.com](https://www.amazon.com/s?k=Kasa+KP125M) · [Amazon.ca](https://www.amazon.ca/s?k=Kasa+KP125M) |
| USB-C data cable (straight plug) | [Amazon.com](https://www.amazon.com/s?k=USB-C+data+cable+short) · [Amazon.ca](https://www.amazon.ca/s?k=USB-C+data+cable+short) |
| 5 V USB power adapter | [Amazon.com](https://www.amazon.com/s?k=5V+USB+wall+charger) · [Amazon.ca](https://www.amazon.ca/s?k=5V+USB+wall+charger) |
| *Optional:* PLA filament for the stand | [Amazon.com](https://www.amazon.com/s?k=PLA+filament+1.75mm) · [Amazon.ca](https://www.amazon.ca/s?k=PLA+filament+1.75mm) |
| *Optional:* 3.7 V Li-ion battery, MX1.25 2-pin (check polarity, see [setup](docs/setup.md#1-what-you-need)) | [Amazon.com](https://www.amazon.com/s?k=3.7V+lipo+battery+MX1.25+2pin) · [Amazon.ca](https://www.amazon.ca/s?k=3.7V+lipo+battery+MX1.25+2pin) |

See [docs/setup.md](docs/setup.md) for details and the list of supported plugs.

### Don't want to build it yourself?

12113775 Canada Inc. offers:

- printed stands and caps (fixed or hinged),
- individual parts,
- a complete kit: the display flashed with this firmware, a printed stand and cap, and a cable.

To ask for a quote, [open an issue](https://github.com/AndreCouture/kp125-round-monitor/issues/new?title=Print%20or%20kit%20request) saying what you need and which country it ships to. Please don't post your address or phone number there: issues are public.

## Quick start

1. Set up the plugs in the Kasa app on 2.4 GHz Wi-Fi and give each a DHCP reservation.
2. Install `arduino-cli` with "esp32 by Espressif" 3.x and the libraries LovyanGFX and ArduinoJson.
3. Flash `firmware/kp125_round_display` with FQBN `esp32:esp32:esp32s3:FlashSize=16M,PSRAM=enabled`.
4. Scan the QR codes on the screen to join its hotspot and open the settings page; enter your Wi-Fi, TP-Link login and plugs ([details](docs/setup.md#5-first-setup-and-secretsh)).
5. Print a stand from `stand/display_stand.scad`: the fixed `stand`, or the hinged `hinge_head` + `hinge_base` + `hinge_pin`, plus the shared `cap` (`fit_test_set` first).
6. After cloning, run `git config core.hooksPath .githooks` so credentials can't be committed.

## Documentation

- [docs/setup.md](docs/setup.md): parts, supported plugs, configuration, settings, using the display, the stand, troubleshooting.
- [docs/hardware.md](docs/hardware.md): board pinout and dimensions, plug protocols and the energy requests used.
- [docs/tpap-design.md](docs/tpap-design.md): how the TPAP client works, its security decisions and review.
- [CLAUDE.md](CLAUDE.md): project brief and status for Claude Code.

## Repository layout

```text
firmware/kp125_round_display/   the display firmware (main sketch)
firmware/kp125_monitor/         serial-only plug reader, useful for testing plugs
stand/display_stand.scad        parametric desk stand and back cap (OpenSCAD)
stand/air_station.scad          closed case with the optional air-quality sensor (not yet printed)
tools/make_vlw.py               generates the display fonts
docs/                           guides and notes
```

## Credits

- TPAP protocol details come from [python-kasa pull request #1592](https://github.com/python-kasa/python-kasa/pull/1592).
- Display fonts: [Inter](https://github.com/rsms/inter), SIL Open Font License 1.1 (see `fonts/Inter-LICENSE.txt`).
- Board dimensions from Waveshare's ESP32-S3-Touch-LCD-1.28 drawing.

## License

Copyright (c) 2026 12113775 Canada Inc. Copies and modified versions must keep this notice and credit.

- **Firmware, tools and git hook:** GPL-3.0-or-later (partly derived from python-kasa, also GPL-3.0-or-later).
- **Stand design and documentation:** CC BY-NC-SA 4.0, so no commercial use without permission. To ask, open an issue.
- **Fonts:** SIL Open Font License 1.1.

See [`LICENSE`](LICENSE) for the details and `LICENSES/` for the full texts.
