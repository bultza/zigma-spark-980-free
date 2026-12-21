# Redmond RV-R670S — Issue 50

[All variants](README.md) · Evidence date: 2026-12-21 · Installer profile: `redmond-r670s-ywls-167-overlay`

## 1. Summary and compatibility

The first reporter's 32 MiB NOR identifies the `yubot-ywls` 1.6.7 Redmond
RV-R670S firmware. It has a six-partition overlay layout and the exact native
app/navigation pair already reviewed for Puron. The owner reported successful
SSH installation. Full installation on Redmond hardware remains to be tested.

| Capability | Implementation status | Validation / limitation |
| --- | --- | --- |
| SSH / Tools / Full | Catalogued for this exact firmware | SSH reported by owner; Full install and activation passed in QEMU. |
| Basic controls and manual drive | Existing Puron-pair adapters | No Redmond physical command result observed. |
| Rectangle cleaning | Up to five per request for this exact Puron app pair | Native parser reviewed; Redmond physical cleaning untested. |
| Status, settings and statistics | Existing Puron-pair adapters | Runtime freshness on this robot unknown. |
| Active and saved maps | Existing Puron-pair adapters | Redmond map formats and persistence not observed. |
| No-go areas and walls | Existing Puron-pair adapters | Physical avoidance untested. |
| Pose, heading and LiDAR | Existing Puron-pair adapters | No live Redmond measurement. |
| Cold boot / hardware | QEMU cold boot passed | Physical MCU, Wi-Fi, motors and LiDAR remain unverified. |

## 2. Identity and provenance

The first Issue 50 reporter supplied a NOR backup and manifest. The complete
32 MiB file, SHA-256 `e877cde34f9398419fea056834619fd2d96f35c744d3533668603cc186d2d9e6`,
matches both recorded complete reads and all 512 recorded 64 KiB blocks.
Matching reads do not prove an atomic snapshot. The active files were
reconstructed with JFFS2 CRC validation, overlay precedence and symlink
resolution. The backup was taken after an SSH bootstrap, so it is not an
untouched factory image. A separate later commenter supplied 23 hashes;
22 match this image exactly, and the remaining `S51hoslam` difference consists
of allowed numeric calibration values. The accounts and physical robots must
not be assumed identical. Original dumps and device state stay private.

The rootfs `/version` is `f51e90cb5 2021.10.21 09:17:33 4.14.202.A.H`,
read from the received image's SquashFS partition. It is a rootfs build
identifier, not the app, MCU or installation version.

### Factory app and AFW versions

| Field | Value |
| --- | --- |
| `app_server` | Not established from the version text in this review |
| `app.afw` | Not established from the version text in this review |

## 3. Flash layout and partition hashes

The six partitions start at `0x0`, `0x50000`, `0x60000`, `0x360000`,
`0x760000` and `0xc00000`; their sizes are 320 KiB, 64 KiB, 3 MiB, 4 MiB,
4.625 MiB and 20 MiB respectively. The exact profile selects the overlay
layout using kernel `6d6c243e80fc75fa59c7ac8b7ede022e4d18e68f4cb793d449e9db487d407d68`
and rootfs `e786224a9f898e572066a786a2e372682b86ea81586e987b8f0925bf66dc80bf`.
DTB SHA-256 is `c8b40dd5905c799df1b5f3570461d44cec90f57343241917e1f8cbc478991485`.
Data and firmware partition hashes describe this capture, not universal robot state.

## 4. Executables and component hashes

The [firmware catalog](../installer/computer/known-firmware.json) checks 24
paths, including the native pair, Wi-Fi driver and tools, `S60wifi` and the
additional `S61network`. The Puron app/navigation hashes are respectively
`784fbcda505db72675bf01a82f5b02f6eca8cb313a7916176ed7bbf10d7dd912`
and `6b7b11091132e75d9787abd59a8ac4f758da3732cccf86dc5702e99bd772a5d8`.
The active `S60wifi` loads `8189fs.ko` and uses GPIO 146/151. `wpa_cli`,
`hostapd` and `S60wifi` match both Issue 50 reports. `S61network` invokes
`ifup -a -i /root/etc/network/interfaces` at start and `ifdown` at stop;
its interfaces file configures loopback and static AP addresses on wlan0/wlan1.
No additional cloud or Zigma hook was found in that script. `S35prepare` is absent.
The active `S99daemon` differs from the lower SquashFS file by `UART_LOG=1`.

The profile accepts a different raw `S51hoslam` hash only when its reviewed
calibration template SHA-256 is
`959b270d49b79f021be68142740d4451762ef9b7025eb36ce87aa72039c70252`.
The robot's numeric calibration is preserved. `strict: false` permits an
otherwise readable SHA-256 for `ygclient` with a warning; it does not waive
checks for the remaining files or allow mixed app/navigation pairs.

## 5. Process memory and address contracts

The native pair is byte-identical to the reviewed Puron pair. Existing
[Puron contracts](puron-issue01a.md#5-process-memory-and-address-contracts)
apply to these executables after process and hash checks. No Redmond runtime
address, cache freshness or hardware result was measured in this review.

## 6. Communications and command formats

The exact binaries use the existing Puron app/navigation adapters. Matching
ELFs support their software protocol selection; queue delivery and physical
command completion on the Redmond remain separate observations.

## 7. Maps, coordinates and persistence

Map readers and writers are selected by the native binary pair. No map from
this owner's robot was imported, changed, restored or tested for persistence.

## 8. Boot, hardware and timezone

The received NOR has an overlay rootfs with JFFS2 data and firmware. A clean
QEMU boot reached userspace without a kernel panic. The installer recognized
all 24 paths, completed Full installation, accepted local mode and passed
target bundle hashes. The web returned HTTP 200 and the control queue was
ready. A cold boot on the installed QEMU layer retained SSH, health, web and
target hashes. At the lab login, `TZ` was
empty and `/etc/localtime` resolved through `/root/etc/localtime` to
`/usr/share/zoneinfo/Asia/Shanghai`; local `date` was CST, eight hours ahead
of UTC. This uses the lab's common Ciccia #23 kernel, adapted DTB, hwsim and
finite MCU replay. It does not establish physical Redmond boot, MCU, Wi-Fi,
motors or LiDAR behavior.

## 9. Known limitations

The later commenter's raw NOR has not been inspected. This profile covers the
observed kernel/rootfs and file set only. An unknown boot script, Wi-Fi tool,
driver or native binary still limits installation to SSH. The QEMU trial uses
an emulated kernel, Wi-Fi and MCU replay; original hardware and physical
cleaning require owner testing.

## 10. Technical references

- [Issue 50](https://github.com/bultza/zigma-spark-980-free/issues/50)
- [Firmware catalog](../installer/computer/known-firmware.json)
- [Puron exact-binary dossier](puron-issue01a.md)

## 11. Additional protocol details

No new protocol constants or hardware offsets are inferred from the Redmond
name or the shared native pair.
