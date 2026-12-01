# Review of the architecture docs and the AM580 datasheet

Date: 2026-12-01. Branch: `main`.

Reviewed: [`docs/SYSTEM_ARCHITECTURE.md`](SYSTEM_ARCHITECTURE.md), the six diagrams in [`docs/architecture/`](architecture/), [`WEB_UI_AND_CONTROLS.md`](WEB_UI_AND_CONTROLS.md), [`INSTALLATION_PROCESS.md`](INSTALLATION_PROCESS.md), the hardware docs and the AM580 datasheet PDF. Their claims were checked against the code in `src/robot/src/`, `src/web/app.js` and `installer/robot/`.

## Verdict

**The overall picture is correct.** Zigma Free takes `ygclient`'s place and talks to the factory programs through their message queues (1, 2 and 14) and shared memory. It reads their memory without writing, and the IR remote and buttons never go through it. These match the code:

- the boot guard and the 240-second activation trial
- the map paths
- the 6-second LiDAR lease, the 3-second freshness check and the 360 ranges in mm
- the `ROBOT-XXXXXX` setup network

The diagrams render cleanly and the SVGs are up to date. But several specific claims are wrong.

## Wrong (to fix)

| # | Claim | What the code does |
|---|---|---|
| 1 | Every helper checks the SHA-256 of the program reading the queue before sending (SYSTEM_ARCHITECTURE step 4, design rules, the identity-check box in `2-commands.dot`) | Only area, zones, maps and manual-drive check it. `zigmactl` clean/pause/resume/dock/fan (`src/robot/src/zigmactl.c:42`), goto and the other navigation JSON (`src/robot/src/zigma_navigation.h:25`) and `zigma-options-arm` (`src/robot/src/zigma_options.c:23`) send with no check. For these, the only protection is the installer's firmware check. |
| 2 | The LiDAR view polls about 5 times a second ("every 0.2 s" in `3-observation.dot`) | `src/web/app.js:91` polls about once a second (`max(100, 1000 - elapsed)`). The observer only takes a new scan every 2 s (`src/robot/src/zigma_laser_observer.h:38`), so the picture updates about every 2 s. |
| 3 | `/api/map` is fetched "when the map changes" | It is fetched on every 2.5-second refresh while the Control page is open (`src/web/app.js:216`). |
| 4 | Telegram is the only internet traffic | NTP also goes out, to `time.google.com` by default (`installer/robot/src/zigma-settings:17`), at boot through `S96ntpsync`. |
| 5 | `hold380`: "Zigma doesn't use it" (`WEB_UI_AND_CONTROLS.md`) | `zigmactl reboot` runs `/root/bin/hold380 && reboot` (`src/robot/src/zigmactl.c:106`). SYSTEM_ARCHITECTURE.md gets this right, so the two docs contradict each other. |
| 6 | `/dev/ttyS0`: the table says "no process held it open", but the paragraph above it and WEB_UI say the app server opens it | One of the two is wrong. The diagram draws a dashed app server ↔ AM380 link over ttyS0. Re-check with `ls -l /proc/*/fd` on the robot and settle it. |

## Incomplete or minor

- **Core refuses to start:** the doc says it refuses while `ygclient` runs. It also refuses while the factory `daemon` runs (`src/robot/src/zigma_core.c:51`).
- **Boot section:** it doesn't mention `S98zigma-mode`. That script bind-mounts `inittab.local` over `/etc/inittab` and sends HUP to init, which is how the respawn line gets in (`installer/robot/activate.sh:104`).
- **WEB_UI file list:** it says the observer writes `status.json` and `map.json`. It also writes `laser.json`.
- **`docs/am580/README.md`:** it said "There is no datasheet PDF in this directory". Fixed: it now describes the partial datasheet, an English translation of the [16RD forum post](https://bbs.16rd.com/thread-654076-1-1.html).

## Does the AM580 datasheet help?

**Yes, for the wiring. Not for the CPU specs.** It's a translated forum post: one pin table and a block diagram, with the rest hidden from guests.

### What it confirms or adds

- **Remote and buttons:** the block diagram puts the remote, buttons, wall/cliff sensors, odometer, gyroscope and ToF on the AM380E motion-control board. That backs the IR section in SYSTEM_ARCHITECTURE.md. The gyroscope and ToF placement also explains why `S51hoslam` passes `GYRO_*` and `TOF_*` calibration to navigation.
- **SPI link:** pins 13–15 and 18–19 (`HOSLAM_SPI_SS`, `HOSLAM_SPI_IRQ`) match `/dev/spidev0.1` and `/dev/spi_irq`. They also show the AM580 is the SPI master.
- **Reset lines:** pin 22 (`AM580_RESET_AM380`) is the line `hold380` / GPIO148 uses. **Pin 16 is new:** the AM380 can reset the AM580. `hardware-connections.md` doesn't show this.
- **AM380 UART:** pins 17 and 21 are a UART between the two chips, which matches ttyS0.
- **LiDAR:** there is only `RADAR_RX` (pin 8) plus `RADAR_PWR_EN` (pin 12, GPIO34), so the LiDAR link is one-way. The two-way arrows in `hardware-connections.md` and `1-overview.dot` should point one way.
- **USB D+/D− (pins 5–6):** no doc mentions these. They could matter for the plan to replace the boot stack, since a V3s-like chip may have a USB recovery boot mode (FEL). That is unconfirmed.

### What doesn't fit

The datasheet lists 128 MB DDR, an 800 MHz SLAM co-processor and a DSP. The boot log of the Zigma Spark-980 (hardware version?) (`hack/uart-boot-original.txt`) shows `DRAM: 64 MiB`, and the UART, MMC and audio addresses (`0x1c28000`, `0x1c10000`, `0x1c22c00`) match the Allwinner V3s map exactly. There are many variants of this robot and their hardware can differ, so this holds for the specific hardware version only. Either the datasheet describes another module version or the figures are marketing, so treat its spec numbers as unverified.

The `WIFI_WAKE` direction also disagrees: the datasheet says output, `hardware-connections.md` says GPIO132 input.

### Before committing the PDF

- Done: [`docs/am580/SHA256SUMS`](am580/SHA256SUMS) now lists the PDF (`80f6352b…6ba5`), in the same format as `docs/v3s/` and `docs/am380/`. Check it with `cd docs/am580 && sha256sum -c SHA256SUMS`.
- Done: [`docs/am580/README.md`](am580/README.md) records that the partial datasheet is a translation of the [16RD forum post](https://bbs.16rd.com/thread-654076-1-1.html). Only the main post is included; the part hidden from guests is missing.
- Decide whether it may be redistributed. It contains 16RD forum watermarks and is a translation of someone else's post.

## Notes

- The hash check that matters is **who reads the queue right now** (`msgctl(IPC_STAT)` → `msg_lrpid` → hash `/proc/<pid>/exe`), not whether the program file on disk is right. It catches a factory program being swapped or restarted after installation, which the installer's one-time firmware check can't. That's why finding #1 is a real difference in safety, not just wording.
- The register addresses in the boot log are stronger evidence than any datasheet. Memory-mapped I/O addresses are fixed by the chip design, so an exact match with the V3s map tells you more about what the AM580 really is than a forum spec sheet.

## Suggested next steps

1. ~~Fix findings 1–6 in the docs and `.dot` files, then re-render the SVGs (`for f in *.dot; do dot -Tsvg "$f" -o "${f%.dot}.svg"; done`).~~
2. ~~Add the remaining datasheet findings (pin 16 reset, one-way LiDAR, USB pins) to `docs/am580/README.md`.~~
3. ~~In `hardware-connections.md`, make the LiDAR arrow one-way and add the AM380 → AM580 reset line (pin 16).~~
