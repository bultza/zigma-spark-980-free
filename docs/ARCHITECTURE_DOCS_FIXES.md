# Fixes from the architecture docs review

Date: 2026-12-01. Branch: `main`.

This records how the three "Suggested next steps" in [ARCHITECTURE_DOCS_REVIEW.md](ARCHITECTURE_DOCS_REVIEW.md) were carried out. They are struck through there.

## Step 1: findings 1–6 fixed in the docs and diagrams

| # | What changed |
|---|---|
| 1 Identity check | [SYSTEM_ARCHITECTURE.md](SYSTEM_ARCHITECTURE.md) step 4, its design rules and [WEB_UI_AND_CONTROLS.md](WEB_UI_AND_CONTROLS.md) now say only area, zones, maps and manual-drive check the queue reader's hash. `zigmactl` and `zigma-options-arm` rely on the installer's firmware check instead. In [`2-commands.dot`](architecture/2-commands.dot), those two now go through a red "no identity check" box. |
| 2 LiDAR rate | The page asks about once a second, and the observer takes a new scan every 2 s. Both are now in the text and in [`3-observation.dot`](architecture/3-observation.dot). |
| 3 `/api/map` | It's now described as fetched on every 2.5-second refresh while the Control page is open. |
| 4 Internet traffic | A "Time (NTP)" row was added (`time.google.com` by default). The "only internet traffic" claims now name NTP and Telegram. |
| 5 `hold380` | WEB_UI_AND_CONTROLS.md now says `zigmactl reboot` runs `hold380 && reboot`. |
| 6 `/dev/ttyS0` | **Settled from the factory programs themselves** (copies of `wifi_app_server_grit` and `demo_rplidar` kept outside this repository). In normal operation nothing holds ttyS0 open, so the table was right. The app server opens it only in a factory "380 upgrade test", after stopping navigation. Navigation has an AM380 log reader for it (`DEV_HOSLAM_380_LOG`) that wasn't running. The text, the IR-remote paragraph and both diagrams now say "factory test only". |

Three of the minor findings were also fixed while editing the same paragraphs:

- The core also refuses to start while the factory `daemon` runs.
- `S98zigma-mode` is now described in the text and drawn in [`6-boot.dot`](architecture/6-boot.dot).
- `laser.json` is now in the WEB_UI_AND_CONTROLS.md file list.

All six SVGs in [architecture/](architecture/) were re-rendered.

## Step 2: datasheet findings added to the AM580 README

[am580/README.md](am580/README.md) has a new pin table. It covers:

- the one-way LiDAR link;
- the SPI link to the AM380, with the AM580 as master;
- the ttyS0 UART;
- both reset lines, including **pin 16: the AM380 can reset the AM580**;
- the USB pins;
- audio and the debug UART;
- the unresolved `WIFI_WAKE` direction.

New finding on the USB pins: the app server has a factory test that loads the USB gadget serial driver (`g_serial`) and opens `/dev/ttyGS0`. A USB recovery boot mode (like FEL on the Allwinner V3s) is still unconfirmed.

## Step 3: hardware diagram

- **New source file [hardware-connections.dot](hardware-connections.dot):** the SVG had no source in the repository, so one was recreated with the same layout and colours. The re-rendered [hardware-connections.svg](hardware-connections.svg) has a one-way LiDAR data arrow and a grey dashed "Reset of AM580 · module pin 16" line.
- **[hardware-connections.md](hardware-connections.md):** the same two changes were made to the Mermaid diagram. The new line shifts the link numbers, so the orange `linkStyle` indices were updated. A note on how the SVG is rendered was added.

## Open item

SYSTEM_ARCHITECTURE.md still links to `../hack/MULTI_AREA_CLEANING.md`. That file was moved to `docs/notes/` and is untracked, so the link is broken. Pointing it at `docs/notes/` would still break on GitHub while the file is untracked. Decide whether to keep or remove the link.

## Notes

- The ttyS0 question was answered by the factory binaries, not by guessing between the two docs. The decompiled upgrade routine runs `S51hoslam stop` and then opens `/dev/ttyS0`. That explains why the robot showed no process holding ttyS0 even though the app server's strings mention it.
- Mermaid's `linkStyle` refers to links by their position, so adding one link in the middle silently recolours every link after it. Graphviz attaches styles to each edge, which is one reason the `.dot` source is easier to maintain.
