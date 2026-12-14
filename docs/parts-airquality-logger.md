# Air-quality logger — parts, wiring, assembly

Two ways to build this. **Merged** reuses the round display's own ESP32-S3 —
cheaper, one board to place near the printer, no second enclosure. **Standalone**
is a second, independent ESP32 — pricier, but fully portable on its own.

Start with Merged unless you specifically want a second, separate unit.

## Option A: Merged into the round display (recommended)

The round display's touch/IMU I2C bus isn't exposed off-board, but its
documented 12-pin connector carries six genuinely free GPIOs — confirmed
directly from Waveshare's schematic (`ESP32-S3-Touch-LCD-1.28-Sch.pdf`), not
assumed. `firmware/kp125_round_display/kp125_round_display.ino` uses two of
them (GPIO17/18) as a second, independent I2C bus for the sensors, built
behind `ENABLE_AIR_QUALITY` so it does nothing unless you turn it on.

### Parts

| Part | Why | Source | ~Price (CAD) |
|---|---|---|---|
| Sensirion **SEN55-SDN-T** (bare module) | PM1.0/2.5/4.0/10, VOC index, NOx index, temp, humidity | [DigiKey.ca](https://www.digikey.ca/en/products/detail/sensirion-ag/SEN55-SDN-T/16342756) | ~$49 |
| Adafruit **SEN54/SEN55 Adapter Breakout** (PID 5964) | Converts the SEN55's JST-GH connector to plain pins, **and** boosts whatever you feed it (3.3–5V) up to a clean 5V/100mA for the SEN55's fan — this is why it's worth keeping even without STEMMA QT elsewhere | [Adafruit](https://www.adafruit.com/product/5964) or DigiKey (search "Adafruit 5964") | ~$8 |
| Sensirion **SCD-41** breakout, *optional* (CO2) | Adafruit's (PID 5190) is the known-good one; a cheaper generic breakout works too if it exposes plain I2C pins | [Adafruit](https://www.adafruit.com/product/5190) | ~$55, or less generic |
| JST-GH **1.25mm** 6-pin to loose-wire pigtail cable (e.g. Adafruit PID 5754) | Connects the bare SEN55 to its adapter. Note the pitch: **1.25mm (GH)**, not the 1.0mm (SH) of the board's own 12-pin cable — different, incompatible connector families despite the similar name | any Sensirion/Adafruit reseller, or any generic "JST GH 1.25mm 6-pin" cable (common, not Sensirion-specific) | ~$1–5 |
| ~~A short length of wire + a connector matching the board's 12-pin SH1.0 cable~~ | **Already on hand** — the board ships with exactly this: a JST-SH 1.0mm 12-pin pigtail, one end matching the board's connector, the other broken out into individual colour-coded jumper leads. Confirmed by photo 2026-11-16 (12 contacts, matches the connector). | — | $0 |

**Total: ~$57 CAD without CO2, ~$112 CAD with it** — no second MCU, no second
enclosure box, and the board-side cable is already in hand.

**Sourcing note (2026-11-16):** Adafruit's own 1.25mm 6-pin cable (PID 5754,
DigiKey part 1528-5754-ND) was on backorder at DigiKey, and already past its
own estimate — "1 past due; estimated in-stock on 04-Nov-2026" showing in a
cart 12 days after that date, with no updated ETA. Don't wait on that
specific order. It's a common, non-Sensirion-specific connector — a generic
"JST GH 1.25mm 6-pin" cable from any other electronics reseller (Amazon,
AliExpress, a local hobby shop) works the same.

### Wiring

The board's 12-pin cable, pin by pin (confirmed from the schematic):
```
1: GND   2: VSYS   3: RUN/RESET   4: BOOT/GPIO0   5: GND   6: ADC_AVDD/3V3
7: GPIO15   8: GPIO16   9: GPIO17   10: GPIO18   11: GPIO21   12: GPIO33
```

**Wire colours are not documented anywhere** — checked Waveshare's own
pinout page and its diagram; neither lists colours for the bundled cable,
and generic JST-SH pigtails don't follow one universal convention. Before
wiring anything, confirm which coloured wire is which pin with a
multimeter continuity check (board powered off): probe one pin on the
board's connector against each jumper end until you find the match, for
all four pins you need. Wiring 3V3 into a GPIO pin by mistake can damage
the sensor or the board.

On the cable that came with one board (check yours, colours can differ), counting from the BOOT side: grey 12, purple 11, blue 10 (SCL), green 9 (SDA), orange 8, brown 7, red 6 (3V3), black 5 (GND), yellow 4, green 3, red 2, black 1.

1. Power the SEN55 adapter from pin **6 (3V3)** and **5 or 1 (GND)**. The
   adapter's own boost converter handles the SEN55 fan's 5V need — this is
   why dropping it in favour of a bare-wired SEN55 isn't worth the ~$8
   saved, unless you've confirmed `VSYS` (pin 2) is a steady 5V on your
   build with a multimeter (it tracks the battery-charger IC's output, not
   guaranteed — see the firmware comment next to `AIR_SDA`/`AIR_SCL`).
2. Wire the adapter's SDA/SCL to **pin 9 (GPIO17)** / **pin 10 (GPIO18)**.
3. If adding the SCD41, daisy-chain it off the same SDA/SCL/3V3/GND (address
   `0x62`, no conflict with the SEN55's `0x69`).
4. No SD card needed — the firmware buffers to the board's own internal
   flash (LittleFS) when the NAS is unreachable.

### Firmware

Build `kp125_round_display.ino` with
`--build-property "compiler.cpp.extra_flags=-DENABLE_AIR_QUALITY=1"` (or set
`ENABLE_AIR_QUALITY` to `1` directly in the sketch), **and switch the FQBN's
partition scheme** — the default one has no room once Sensirion's libraries,
LittleFS and HTTPClient link in (confirmed by actually overflowing it: 101%
of a 1.3MB app partition). Use:
```
esp32:esp32:esp32s3:FlashSize=16M,PartitionScheme=app3M_fat9M_16MB,PSRAM=enabled
```
which gives a 3MB app partition on this board's real 16MB flash — 42% used
with air quality on, comfortable headroom. Building *without*
`ENABLE_AIR_QUALITY` doesn't need this change (90% of the default 1.3MB
partition, same as before this feature existed).

Set the upload address and key, device name, temperature correction and printer plug on the display's settings page (or give starting values in `secrets.h`). A blank upload address means no upload. The receiver in `tools/airquality-receiver/` must have the same key. It serves plain HTTP; if you put it behind HTTPS, also define `NAS_CA` in `secrets.h` (see `secrets.example.h`) and rebuild: without it the firmware sends nothing to an `https://` address. The firmware reads the printer plug's already-polled wattage rather than opening a second session to it.

**Verified on hardware (2026-12-07):** the SEN55 reads, the display has an AIR page, and rows reach the receiver; rows that cannot be sent are queued in flash and sent later. The SCD41 has not been fitted. The VOC and NOx indexes read 0 for about the first minute.

**What the sensor can and cannot tell you:** the SEN55 detects particles from about 0.3 um, while many particles from 3D printing are smaller, and its VOC figure is a relative index, not a concentration. Treat it as a trend monitor, not a safety meter. CO2 says little about printing.

### Enclosure

- **Closed station (current design):** `stand/air_station.scad` holds the display and the SEN55, standing upright and breathing through the left side. The first print needed changes (cap blocked, loose rear plate); the revision is not printed yet. The adapter board size is not measured.
- **Open wings on the hinged stand:** `display_stand.scad`'s `hinge_base` with `sensor_shelf = true` (the default).
- **Separate bracket:** `sensor_mount` from `stand/airquality_enclosure.scad`.

## Option B: Standalone second ESP32

For a fully separate, portable unit — its own MCU, its own enclosure. Pricier
(~$170–180 CAD) because it duplicates what the round display already has
(a Wi-Fi MCU, a stand).

| Part | Why | Source | ~Price (CAD) |
|---|---|---|---|
| Sensirion **SEN55-SDN-T** (bare module) | Main sensor | [DigiKey.ca](https://www.digikey.ca/en/products/detail/sensirion-ag/SEN55-SDN-T/16342756) | ~$49 |
| Adafruit **SEN54/SEN55 Adapter Breakout** (PID 5964) | STEMMA QT + fan power | [Adafruit](https://www.adafruit.com/product/5964) | ~$8 |
| Adafruit **SCD-41** breakout (PID 5190) | CO2, optional | [Adafruit](https://www.adafruit.com/product/5190) | ~$55 |
| Adafruit **Feather ESP32 V2** (PID 5400) | MCU, STEMMA QT port | DigiKey **1528-5400-ND** | ~$35 |
| Adafruit **Adalogger FeatherWing** (PID 2922) | microSD, stacks on the Feather | [Adafruit](https://www.adafruit.com/products/2922) | ~$13 |
| microSD card (4–16 GB) | Queue buffer | any shop | ~$10 |
| STEMMA QT cable ×2 | Feather → SEN55 adapter → SCD41 | [Adafruit](https://www.adafruit.com/product/4209) | ~$6 |

Wiring, firmware target, and the `box`/`lid`/`fit_test` enclosure parts are
all in `firmware/airquality_logger/` and `stand/airquality_enclosure.scad` —
see those files' own header comments. Compiles clean against
`esp32:esp32:adafruit_feather_esp32_v2` (35% flash). Not yet wired, flashed,
or test-printed.

## Both options

Mount sensors near the printer but not in the direct nozzle exhaust or a
cooling fan's draft — ambient room air is what you want. The SEN55 has its
own aspirating fan; don't block its inlet or exhaust vents.

## Licensing note

`stand/*.scad` is currently CC-BY-NC-SA-4.0 (**non-commercial use only**). If
this is going to be sold as a kit, that license needs to change before it
ships to anyone — flagged, not yet resolved.
