# Documentation

Where to find each document. For installing and using Zigma Free, start with the [main README](../README.md), [USAGE.md](../USAGE.md) and [installer/README.md](../installer/README.md).

## How Zigma Free works

| Document | What it covers |
|---|---|
| [SYSTEM_ARCHITECTURE.md](SYSTEM_ARCHITECTURE.md) | The whole system: web UI, Zigma programs, factory programs, LiDAR, maps, IR remote, boot. Diagrams in [architecture/](architecture/). |
| [WEB_UI_AND_CONTROLS.md](WEB_UI_AND_CONTROLS.md) | How the web UI sends commands: message queues, payloads, process tree. |
| [INSTALLATION_PROCESS.md](INSTALLATION_PROCESS.md) | What the installer does, step by step, and how firmware is identified. |
| [FIRMWARE-CONTROLS.md](FIRMWARE-CONTROLS.md) | When commands are available and the legacy spatial decoder. |
| [ARCHITECTURE_DOCS_REVIEW.md](ARCHITECTURE_DOCS_REVIEW.md) | Review of the documents above against the code, and of the AM580 datasheet. |
| [ARCHITECTURE_DOCS_FIXES.md](ARCHITECTURE_DOCS_FIXES.md) | How the review's suggested next steps were carried out. |

## Hardware

| Document | What it covers |
|---|---|
| [hardware-connections.md](hardware-connections.md) | Wiring between the AM580, AM380, LiDAR and peripherals. |
| [am580/](am580/README.md) | AM580 Linux processor: search results and the forum datasheet. |
| [am380/](am380/README.md) | AM380 chassis microcontroller: patent and notes. [AFW-FORMAT.md](am380/AFW-FORMAT.md) analyses the `upgrade380` update format. |
| [v3s/](v3s/README.md) | Allwinner V3s reference documents, for comparison with the AM580. |

## Design notes

Short notes on specific features and fixes, in [notes/](notes/):

| Document | What it covers |
|---|---|
| [WET_CLEANING.md](notes/WET_CLEANING.md) | Wet cleaning: water-tank/mop accessory detection, water flow and mopping. |

Notes that live next to the code they describe:

| Document | What it covers |
|---|---|
| [src/robot/WAKE.md](../src/robot/WAKE.md) | Experimental `zigmactl wake` (clean/pause wake). |
| [src/robot/STATE_READERS.md](../src/robot/STATE_READERS.md) | How the observer maps each firmware's native state codes to one `working_status` vocabulary. |
| [Pending map restoration guard](../src/README.md#pending-map-restoration-guard) | How the agent hides map geometry while a map restore is pending. |
| [installer/PAIRING_DHCP_HANDOVER.md](../installer/PAIRING_DHCP_HANDOVER.md) | Stopping the factory pairing DHCP server before local networking starts. |

## Elsewhere in the repository

| Folder | What it holds |
|---|---|
| [hack/](../hack/README.md) | How the robot was hacked, with a reading order: [HISTORY.md](../hack/HISTORY.md), [MANUAL-HACK.md](../hack/MANUAL-HACK.md), the UART tools, the Issue15 executable recovery and the cloud Wi-Fi shutdown capture. |
| [robot-variants/](../robot-variants/README.md) | One technical dossier per firmware variant. |
| [installer/](../installer/README.md) | Installer usage and [build notes](../installer/BUILD.md). |
| [src/](../src/README.md) | Building the programs. [MANUAL_CONTROL.md](../src/robot/MANUAL_CONTROL.md) covers manual driving. |
