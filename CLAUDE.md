# CLAUDE.md — KP125 round power monitor

Handoff from a claude.ai chat. Read this file, `README.md` and `docs/hardware.md` first.

## What we're building
A small desk gadget that shows live electricity use from TP-Link Kasa **KP125** smart plugs:
- **Board:** Waveshare **ESP32-S3-Touch-LCD-1.28** (round 240×240 GC9A01 IPS, ESP32-S3R2, 16 MB flash, 2 MB PSRAM, CH343 USB-serial, CST816S touch, QMI8658 IMU). Photo: `docs/photos/board.jpeg`. Confirmed on hardware: LCD_RST **14**, backlight **GPIO2** (the non-touch pins leave the screen black); see `docs/hardware.md`.
- **Data:** polls each plug over the LAN. The owner's plugs are actually **KP125M** on firmware 1.4.1, which only speak **TPAP** (SPAKE2+); legacy (TCP 9999) and KLAP are implemented in `kasa.h` but rejected by these plugs. See `docs/hardware.md` for the probed protocol profile.
- **Display:** arc gauge of total W vs `MAX_W`, big total, "W left" headroom, cycling per-plug line, online/offline dots.
- **Enclosure:** 3D-printed tilted desk stand + press-fit back cap (OpenSCAD).

## Repo layout
```
firmware/kp125_round_display/   main sketch for the round display (Arduino, primary)
firmware/kp125_monitor/         serial-only version, handy for testing plug comms on any ESP32
stand/display_stand.scad        stand + cap, parametric, first draft
docs/setup.md                   user guide: parts, supported plugs, configuration, settings, troubleshooting
docs/hardware.md                pinout, dimensions, protocol notes, sources
docs/tpap-design.md             TPAP client design, security decisions, review
tools/make_vlw.py               generates the anti-aliased display fonts (fonts_inter.h)
docs/photos/board.jpeg          photo of the board back
firmware/airquality_logger/     side project: SEN55+SCD41 air-quality logger by the 3D printer, also polls the printer's own KP125M plug (reuses kasa.h/tpap.h) so each row carries printer wattage
tools/airquality-receiver/      NAS-side HTTP ingest service (Flask+SQLite) for the air-quality logger, deployed separately on the DS923plus
stand/airquality_enclosure.scad enclosure for the air-quality logger: box (Feather+FeatherWing) + sensor_mount (vented, for SEN55/SCD41) + fit_test
docs/parts-airquality-logger.md parts list, sourcing, wiring, assembly for the air-quality logger
```

Note: the air-quality logger watches the printer's *environment*, not its power draw. Two build
options, see `docs/parts-airquality-logger.md`: **merged** (recommended, cheaper — SEN55+SCD41
wired onto two free GPIOs of the round display's own 12-pin connector, `ENABLE_AIR_QUALITY=1` in
`kp125_round_display.ino`, no second board) or **standalone** (`firmware/airquality_logger/`, a
second Feather ESP32 V2 — pricier, fully independent). The owner wants to possibly sell this as a
kit: the merged path is the one worth productizing; `stand/*.scad` is currently CC-BY-NC-SA-4.0
(non-commercial), which blocks that until changed — flagged 2026-11-16, not yet resolved.

## Current status
**Update 2026-12-08** (newer than the table below where they differ):
- Settings page on the display (`settings.h`, `portal.h`, `portal_page.h`): hold 3 s, QR code with one-time code, setup hotspot when unconfigured. Settings live in NVS; `secrets.h` is only optional starting values. Plain HTTP is an exception the owner accepted. Tested on hardware: opening and QR sign-in; **not** tested: first-setup hotspot, a no-`secrets.h` board.
- Air quality: SEN55 reads on the real board, AIR page works, the receiver is deployed and receives rows. SCD41 not fitted.
- Phantom touches are filtered (see `docs/hardware.md`); watched only briefly.
- Enclosure: `stand/air_station.scad` (upright SEN55) is the current design. First print 2026-12-08: side-wall sensor supports blocked the cap and the rear plate was loose; revised (cradle on the plate, four clip legs), revision not yet printed. The open wings in `display_stand.scad` were disliked by the owner; ask before removing.

| Piece | State |
|---|---|
| `kp125_monitor.ino` | Compiles and runs. Legacy + KLAP + TPAP + discovery; reads the owner's KP125M plugs. |
| `kp125_round_display.ino` | Compiles and runs on the touch board. LovyanGFX (replaced Arduino_GFX) with anti-aliased Inter fonts from `tools/make_vlw.py`; touch pages gauge/TASK/TODAY/MONTH/7 DAYS/CLOCK, cost estimate, night dimming, battery readout; `DEMO_MODE` for layout checks. Gauge steps through LIVE - ALL and each plug; vertical dots + arrows hint swipe up/down. Touch sampled every ~10 ms; tap <= 8 px, swipe >= 15 px (measured on the panel). Optional `ENABLE_AIR_QUALITY=1` (see `docs/parts-airquality-logger.md`): SEN55+SCD41 on a second I2C bus (GPIO17/18), queued to LittleFS, pushed to the NAS receiver — compiles clean (42% flash, needs the `app3M_fat9M_16MB` partition scheme; the default one overflows once Sensirion+LittleFS+HTTPClient link in). Default build (flag off) unaffected: 90% flash, unchanged. **Air-quality path not yet run on real hardware.** |
| TPAP transport | Ported to the ESP32 (`tpap.h`, see `docs/tpap-design.md`); self-test (known-answer + rejection paths) passes, reads the owner's KP125M plugs live; back-off on failed logins. Reviewed by the local LLM gateway 2026-10-06 (see the design doc). |
| `display_stand.scad` | Renders clean (OpenSCAD 2026.06, Manifold). Fixed `stand` (printed, works) and a new hinged version (`hinge_head`/`hinge_base`/`hinge_pin`, click stops at 0/10/20/30 deg; collision-checked, not yet printed). Pocket follows the board's real outline (`clr` 0.4 from `fit_test_set`); cap with six extended crush ribs (`cap_fit` 0.3) + four feet, the two right-hand ones (seen from the back) trimmed 0.5 mm via `foot_trim` (printed 2026-10-08: seats flat, holds firmly). Optional cable-tie anchors in both bases. `hinge_base` (not yet printed, so added now rather than as a retrofit) also carries an optional vented `sensor_shelf` for the air-quality add-on's SEN55 adapter + SCD41 — unioned onto the base's right edge, clear of the pivot cheeks; checked manifold + PNG preview for `hinge_base` and `hinge_both`. Hit and fixed two of the by-now-familiar OpenSCAD/Arduino variable-ordering bugs along the way (`shelf_y0` referenced `shelf_l`, then `hbase_d`, before either was defined — moved both, verified by rerendering, not by re-reasoning about where "later in the file" actually was). Board dimensions for the two sensor breakouts are the same unconfirmed placeholders as `airquality_enclosure.scad`'s `sensor_mount`. |
| `airquality_logger.ino` | Compiles clean against the reference target `esp32:esp32:adafruit_feather_esp32_v2` (35% flash) and also against a generic `esp32:esp32:esp32` (88% flash, tighter default partition). **Not yet wired, flashed, or run on real hardware.** Investigated the Inkbird IAQM-129-W's own app/cloud first (Tuya-backed, no supported live API or LAN protocol; manual CSV/xlsx export only, one metric at a time, hourly-at-best) before building this instead. |
| `tools/airquality-receiver/` | Flask+SQLite ingest service. Verified locally with curl: auth (401 without key), validation (400 on missing fields), insert, and dedupe-on-replay (same `device_id`+`ts` overwrites, doesn't duplicate) all work. **Not yet deployed to the DS923plus.** |
| `airquality_enclosure.scad` | Renders clean (OpenSCAD 2026.06, Manifold backend; checked manifold + PNG preview for `box`/`lid`/`sensor_mount`/`fit_test`/`both`). **Not yet test-printed.** `feather_w/l/t` and `wing_*` are from Adafruit's published specs for the exact parts (solid); `sen55_adapter_*`/`scd41_board_*` are unconfirmed placeholders (no published dimension found), which is why `sensor_mount` is a loose vented tray, not a snug pocket — measure with calipers and tighten once the boards are in hand, same as `display_stand.scad`'s own "measure these" workflow. |

## Tasks, in order
1. **Toolchain.** Prefer `arduino-cli` (or PlatformIO if the owner prefers). Install core `esp32:esp32` (3.x is fine; Waveshare's own demos pin 2.0.12 only because of TFT_eSPI — we don't use it). Libraries: `GFX Library for Arduino`, `ArduinoJson`. FQBN: `esp32:esp32:esp32s3:FlashSize=16M,PSRAM=enabled` (verify option names with `arduino-cli board details`).
2. **Secrets.** Move `WIFI_SSID`/`WIFI_PASS` and the plug list into a git-ignored `secrets.h` (+ committed `secrets.example.h`) in both sketches. Ask the owner for plug names/IPs; suggest DHCP reservations.
3. **Compile both sketches**; fix any API mismatches (Arduino_GFX constructor signatures and `Arduino_Canvas` have changed across versions — check the installed version's examples for GC9A01 on ESP32-S3).
4. **Flash `kp125_monitor` first** and confirm on the serial monitor (115200) that the plugs answer. If every plug times out on port 9999 even with correct IPs, the plugs have newer firmware using the **KLAP** protocol → implement KLAP (handshake1/handshake2 with SHA-256 of credentials, then AES-128-CBC; reference: python-kasa `kasa/transports/klaptransport.py`) using mbedtls, behind the same `readPlug()` interface. Needs the owner's TP-Link account email/password in `secrets.h`.
5. **Flash `kp125_round_display`** and check: backlight on, no flicker, arc/text positions look centred on the round glass, offline plug doesn't stall the UI. Tune `MAX_W` with the owner.
6. **Stand.** Install OpenSCAD (CLI) and render: `openscad -o out/stand.stl -D 'PART="stand"' stand/display_stand.scad`, same for `cap` and `fit_test`; also render PNG previews (`--render --imgsize=1000,800 -D 'PART="both"'`) and look at them. Fix any non-manifold/geometry bugs. Then ask the owner to measure with calipers and update the "measure these" block: `board_d`, `stack_t` (front glass → tallest back component incl. the 12-pin header), `view_d`, `usb_out`, `usb_y`, and their USB-C plug (`plug_straight`, right-angle or straight). They should print `fit_test` before the full stand.
7. **Nice-to-haves (ask before doing):** MQTT or a tiny web page with the readings; daily kWh; screen dimming at night (backlight PWM on the BL pin); IMU-based auto-rotate or tap-to-wake; battery voltage readout (GPIO1, ×3 divider).

## Conventions
- Arduino folder name must equal the sketch name — keep that structure.
- Never commit Wi-Fi or TP-Link credentials.
- Keep the stand fully parametric; all fit-critical numbers live at the top of the .scad.
- Stand print orientation: front face down on the bed (no supports except a short bridge over the cable tunnel); cap prints flat.

## Owner context
- Has KP125 plugs already installed and using the Kasa app.
- Prints their own parts and uses OpenSCAD (style reference: their toothbrush stand design — parameters at top, `PART` selector, print orientation baked in).
- Uses a right-angle USB-C cable on the board (elbow turns sideways), so the stand has a cross-tunnel for the elbow.
