# Redmond RV-R670S — Issue 50

[All variants](README.md) · Evidence date: 2026-12-21 · Installer profile: `redmond-r670s-ywls-167-overlay`

## 1. Summary and compatibility

The first reporter's 32 MiB NOR identifies the `yubot-ywls` 1.6.7 Redmond
RV-R670S firmware. It has a six-partition overlay layout and the exact native
app/navigation pair already reviewed for Puron. The owner reported successful
SSH installation. Full installation on Redmond hardware remains to be tested.

| Capability | Implementation status | Comments |
| --- | --- | --- |
| SSH / Tools / Full | Implemented not verified | Full passed in QEMU; physical installation on Redmond remains pending. |
| Basic clean / pause / dock / fan | Implemented not verified |  |
| Status / battery / settings | Implemented not verified |  |
| [Y-pattern mopping](../docs/notes/WET_CLEANING.md#y-pattern-mopping-and-do-not-disturb-issue-36) | Implemented not verified |  |
| [Do not disturb](../docs/notes/WET_CLEANING.md#y-pattern-mopping-and-do-not-disturb-issue-36) | Implemented not verified |  |
| Area / cleaning time | Implemented not verified |  |
| Multiple cleaning areas | Implemented not verified |  |
| Active map | Implemented not verified |  |
| Saved-map preview | Implemented not verified |  |
| Map restore | Implemented not verified |  |
| Native individual map deletion | Implemented not verified |  |
| No-go polygons | Implemented not verified |  |
| Separate no-vacuum / no-mop | Implemented not verified |  |
| Virtual-wall editing | Not implemented | No wall-writing adapter for this native pair. |
| Room query / split / merge | Implemented not verified | Exact app/navigation pair supported; a changed room snapshot and physical edit/save remain unverified. |
| Live LiDAR | Implemented not verified |  |
| Active pose / heading | Implemented not verified |  |
| Go-to / rectangle cleaning | Implemented not verified | Dispatch is supported; command completion on this hardware is separate. |
| Arrival at destination confirmed | Implemented not verified | The feedback path requires a post-command live pose; physical arrival remains unverified. |
| Manual drive / held directions | Not implemented | No enabled manual-control profile for this target. |
| Absolute heading command | Not implemented | `setheadingblock` refuses dispatch. |
| Cold boot / original hardware | Implemented not verified | QEMU cold boot passed; original hardware remains unverified. |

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
| `app_server` (`wifi_app_server_grit`) | `V2.7.2 21/10/16` |
| `app.afw` (recorded MCU firmware version) | `4.05.15` |

Read from `/root/app_server/version` in the active data overlay of the received NOR image (SHA-256 `654cece7fe7d6b4fd2715546bd124928f8be2b6df2da9da4a5a40dc00ee9909e`). The `app.afw` entry is recorded metadata, not a direct measurement of the currently installed MCU firmware.

## 3. Flash layout and partition hashes

The six partitions start at `0x0`, `0x50000`, `0x60000`, `0x360000`,
`0x760000` and `0xc00000`; their sizes are 320 KiB, 64 KiB, 3 MiB, 4 MiB,
4.625 MiB and 20 MiB respectively. The exact profile selects the overlay
layout using kernel `6d6c243e80fc75fa59c7ac8b7ede022e4d18e68f4cb793d449e9db487d407d68`
and rootfs `e786224a9f898e572066a786a2e372682b86ea81586e987b8f0925bf66dc80bf`.
DTB SHA-256 is `c8b40dd5905c799df1b5f3570461d44cec90f57343241917e1f8cbc478991485`.
Data and firmware partition hashes describe this capture, not universal robot state.

### Original partition inventory

| MTD | Region | Start | Size | SHA-256 |
| --- | --- | --- | --- | --- |
| 0 | uboot | `0x0` | `0x50000` | `ce7ddb9ca1f5d9432ee69980ed66a066c92da4dee88384be35ba3791b5d95f14` |
| 1 | dtb | `0x50000` | `0x10000` | `c8b40dd5905c799df1b5f3570461d44cec90f57343241917e1f8cbc478991485` |
| 2 | kernel | `0x60000` | `0x300000` | `6d6c243e80fc75fa59c7ac8b7ede022e4d18e68f4cb793d449e9db487d407d68` |
| 3 | rootfs | `0x360000` | `0x400000` | `e786224a9f898e572066a786a2e372682b86ea81586e987b8f0925bf66dc80bf` |
| 4 | data | `0x760000` | `0x4a0000` | `43e9bfada257f2b20a5aaa68af13b6efa9fbca5945c64d76d988ee478fb5eb5f` |
| 5 | firmware | `0xc00000` | `0x1400000` | `5a2e14e7207129fec0be1ee2b38c50406628480a2f4a936dad7e7923b2936f0e` |

## 4. Executables and component hashes

The [firmware catalog](../installer/computer/known-firmware.json) checks 24
paths, including the native pair, Wi-Fi driver and tools, `S60wifi` and the
additional `S61network`.

| Runtime path | Expected SHA-256 |
| --- | --- |
| `/dev/mtd1` | `c8b40dd5905c799df1b5f3570461d44cec90f57343241917e1f8cbc478991485` |
| `/dev/mtd2` | `6d6c243e80fc75fa59c7ac8b7ede022e4d18e68f4cb793d449e9db487d407d68` |
| `/dev/mtd3` | `e786224a9f898e572066a786a2e372682b86ea81586e987b8f0925bf66dc80bf` |
| `/usr/sbin/dropbear` | `4384269322e256de64f34cbff3d3a9f08735f86e5a4a27daff3997ad3dcbff06` |
| `/bin/busybox` | `101dbf222f6ba88368242e9ce8f83ea90aa3b114772ac3ab70bb0a71c73cbccf` |
| `/etc/init.d/S70user` | `dcfe47f7fda31f66bcef490719aff2eb9ac635bfd8a954162367e03acedad2d4` |
| `/etc/inittab` | `1fa0bd9865c42c44fa045f63abe7b91fe975180c94964ca32f02cb9f0e4a22b4` |
| `/root/yg/ygclient` | `ce73b4c04b012c7ea57d0e46b8bacd20ab4110596093205fa62cce86b5c77d39` |
| `/root/app_server/daemon` | `6af2edd1f967e049cf2ea096dd4b19118d67072ff110ab43e2d323c2aa396107` |
| `/root/app_server/wifi_app_server_grit` | `784fbcda505db72675bf01a82f5b02f6eca8cb313a7916176ed7bbf10d7dd912` |
| `/root/hoslam/demo_rplidar` | `6b7b11091132e75d9787abd59a8ac4f758da3732cccf86dc5702e99bd772a5d8` |
| `/root/bin/wpa_supplicant` | `45b23ee81401f80def60690441d2afb0c18e8d2c27240452b938e1c1ee45f22c` |
| `/root/modules/8189fs.ko` | `04eb388d14a53145c7b00790519f084d472b1fee87811c8313b6bc418b9fe208` |
| `/root/lib/libnl.so.1` | `5286469bf4c3720c1126c2b54f6a0f2e648b7dc738ef91fffeb1edae488ad08f` |
| `/root/bin/hold380` | `8a5a2538c5b21b6916867b2ea4173d45b2a1d9fafbcc16e1f66eb37f7f536e58` |
| `/root/etc/init.d/S70yg` | `f35a6e787454ff4f9470f60fd23dd56c91841654f83b14b6f9f107dc5491735e` |
| `/root/etc/init.d/S99daemon` | `8996c8426d0c86b6ac0868a5bc037419bf612914961619fcc83b57788cd38841` |
| `/root/etc/init.d/S50app` | `756e79e9c201c1eb8c55cd6e26a26faa0dc5885a4d4b5193f10f74895a66592e` |
| `/root/etc/init.d/S51hoslam` | `6c7d99b8cbdd438cddc9380adb1a54a33fe4bb038975e517ecdcfb882753fa49` |
| `/root/etc/init.d/S60wifi` | `4889998722e9d25089677f456928940c465ec868607bbaf87c809496ddcaceb3` |
| `/root/bin/wpa_cli` | `04b7f4cdba1fdb35a344a56af241d961bce251a454e5a14330a03c629d7f7aff` |
| `/root/bin/hostapd` | `a5241abb0a9800ef2511d784828302d3469b001d5a46fac107ba4b5270b167f9` |
| `/root/etc/udhcpc.script` | `7f9428aae1e5f35592b21e418c3d366cc91c7c6e58e07a02771d929f1a0f8a7a` |
| `/root/etc/init.d/S61network` | `d38d4b9319973cc33c0e7e37c8e64db731f51d311cfe498ad32f723232024676` |

 The Puron app/navigation hashes are respectively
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
apply to these executables after process and hash checks. These are ARM32
virtual addresses, not NOR or physical memory addresses:

| App object | Address / size |
| --- | --- |
| Status cache | `0x48980` / 96 bytes |
| Initialization flag | `0x49870` |
| Independent work state | `0x48a04` |
| Volume byte | `0x48ab6` |
| Classified-zone pointer | `0x4989c` |

| Navigation object | Address / offset |
| --- | --- |
| Singleton pointer slot | `0x3a5e30` |
| Expected singleton / vtable | `0x3b6020` / `0x39d400` |
| Pose block | singleton + `0x1120` |
| Scan / geometry | singleton + `0x4` / `0xe44` |

The passive readers compare process hashes, object identity and repeated
snapshots. The scan is 360 float32 ranges; pose and map geometry use separate
blocks. The exact executable match supports these *software* contracts, but
no Redmond runtime address, fresh scan or pose was measured in this review.

## 6. Communications and command formats

The exact binaries use the existing Puron app/navigation adapters. Matching
ELFs support their software protocol selection; queue delivery and physical
command completion on the Redmond remain separate observations.

| Operation | Exact-pair software contract | Redmond limit |
| --- | --- | --- |
| Clean / pause / dock / fan | Navigation queue `ftok("/",14)`, type 1, 4096-byte padded frame; fan levels map to native values `02` / `00` / `01` | No physical result observed. |
| App commands and settings | Queue `ftok("/",1)` with command-specific type and NUL-terminated JSON | Runtime response unmeasured. |
| Up to five cleaning rectangles | `PlanningRect` arrays contain four corners per rectangle; the exact app iterates over their count | Route completion unmeasured. |
| Classified no-go polygons | Navigation type 6: size, count, then 36-byte records with class and four float pairs; type 16 requests configuration readback | Avoidance and persistence unmeasured. |
| Individual saved-map deletion | Puron app JSON map-management route, type 9; inactive nonzero map IDs require confirmation | No Redmond map deletion tested. |
| Room query / split / merge | Exact app/navigation pair has the reviewed type-11 room route | Changed room snapshot and save unverified. |

No Puron virtual-wall writer or manual-drive profile is enabled for this pair.
The exact command and safety checks remain in the [Puron dossier](puron-issue01a.md#6-communications-and-command-formats).

## 7. Maps, coordinates and persistence

Map readers and writers are selected by the native binary pair. No map from
this owner's robot was imported, changed, restored or tested for persistence.
The shared parser recognizes bounded `relo` saved-map versions, validates
checksums and native IDs, and decodes `GRID` occupancy independently of the
live raster. The Puron pair uses its own classified-zone adapter and
native-map import contract; preview support does not prove a successful
restore on Redmond. Active-map raster, saved-map identity, coordinates and
fresh physical pose must be checked separately. See the [map formats and
limits](puron-issue01a.md#7-maps-coordinates-and-persistence).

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
