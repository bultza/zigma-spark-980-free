# Zigma Spark 980 — Issue34 / firmware 4.5.58

[All variants](README.md) · Evidence date: 2026-12-05 · Installer profile: `spark980-fw4558-issue34-overlay20`

## 1. Summary and compatibility

Firmware **4.5.58**, Linux **4.14.14 #33**, six-partition **overlay** layout with
4 MiB rootfs and 20 MiB firmware. The exact app/navigation binaries match the
reviewed Issue04 / firmware 4.5.56 family (`russian` in the source registry).
This identifies executable contracts, not the owner's language or hardware revision.

| Capability | Implementation status | Comments |
| --- | --- | --- |
| SSH / Tools / Full | Implemented not verified | Exact firmware recognition exists; physical Full activation is not established for this case. |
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
| Virtual-wall editing | Implemented not verified | Exact native pair supported; physical wall enforcement on this case is unverified. |
| Room query / split / merge | Implemented not verified | Exact app/navigation pair supported; a changed room snapshot and physical edit/save remain unverified. |
| Live LiDAR | Implemented not verified |  |
| Active pose / heading | Implemented not verified |  |
| Go-to / rectangle cleaning | Implemented not verified | Dispatch is supported; command completion on this hardware is separate. |
| Arrival at destination confirmed | Implemented not verified | The feedback path requires a post-command live pose; physical arrival remains unverified. |
| Manual drive / held directions | Not implemented | No enabled manual-control profile for this target. |
| Absolute heading command | Not implemented | `setheadingblock` refuses dispatch. |
| Cold boot / original hardware | Implemented not verified | Physical cold boot with this software has not been established here. |

## 2. Identity and provenance

### Rootfs `/version`

`2bec86209 2021.05.14 08:56:00 4.14.201.A.H`. The `/version` file was read directly from the rootfs partition of the received NOR image. This is base-image build metadata, not an installation date or a measurement of the app, voice pack or MCU firmware.

### Factory app and AFW versions

| Field | Value |
| --- | --- |
| `app_server` (`wifi_app_server_grit`) | `V3.0.12 23/7/27` |
| `app.afw` (recorded MCU firmware version) | `4.05.58` |

Read from `/root/app_server/version` in the received firmware. The `app.afw` entry is recorded metadata, not a direct measurement of the currently installed MCU firmware.


The owner supplied a 32 MiB NOR backup and its verification metadata for
[issue #34](https://github.com/bultza/zigma-spark-980-free/issues/34).
Capture time: **2026-12-05 00:36:17 UTC**. The image matches both recorded full
reads and all 512 recorded 64-KiB block hashes. Data and firmware JFFS2
node/data CRCs and active inode reconstruction passed. Matching live reads do
not establish an atomic filesystem snapshot.

NOR SHA-256: `9df0bb4f28a7e593157b5343816d69f941fbd9753141e913416a4f169af943f4`.

The backup was taken after SSH bootstrap, not from an untouched factory image.
Firmware declares `4.5.58`; the decompressed kernel banner is
`Linux version 4.14.14 (root@ubuntu) #33 SMP Mon May 10 17:43:20 CST 2021`.
Board/QR revision and MCU firmware identity remain unknown. Original image,
credentials and device configuration remain private.

## 3. Flash layout and partition hashes

Offsets are bytes from the start of NOR; end addresses are exclusive. Hashes
cover complete partitions including padding. Data hashes identify this capture,
not a required universal device state.

| MTD | Region | Start | Size (hex / bytes) | End exclusive | SHA-256 |
| --- | --- | --- | --- | --- | --- |
| 0 | uboot | 0x0 | 0x50000 / 327680 | 0x50000 | `7f215ea91137261a90f21242f47dc0106f987e1b5215605c5bc22eaf54af39e8` |
| 1 | dtb | 0x50000 | 0x10000 / 65536 | 0x60000 | `c8b40dd5905c799df1b5f3570461d44cec90f57343241917e1f8cbc478991485` |
| 2 | kernel | 0x60000 | 0x300000 / 3145728 | 0x360000 | `46284634fe1aa014e60b0eb07fa0681fdcdd813ccb9ca0d45a0416192dbb6497` |
| 3 | rootfs | 0x360000 | 0x400000 / 4194304 | 0x760000 | `e3fcc85cb607dcc74ad43a2e56956f6166f0fb9a04e7d802e81393f9838b19ab` |
| 4 | data | 0x760000 | 0x4a0000 / 4849664 | 0xc00000 | `6854edc278703fae35e3fe15be9700605cb15905302934c8156e583c3364f45f` |
| 5 | firmware | 0xc00000 | 0x1400000 / 20971520 | 0x2000000 | `fd8c7747ec0ed09fb30aeeba271241bc358df6a12c96a2bf7fa24e61fda4bb7b` |

`init-overlay.sh` mounts mtdblock4 as the overlay upper over SquashFS and
mtdblock5 read-only at `/root/firmware/arobot`. Active file lookup must apply
`/upper` precedence and resolve symlinks. The lower rootfs's 8189fs startup is
superseded by the active overlay's RTL8723DS startup.

## 4. Executables and component hashes

All 21 catalogue inputs below match the received NOR's effective filesystem.
The profile uses `strict: true`, including the ygclient check. Files are not
replaced merely because the installer recognizes them.

| Runtime path | SHA-256 |
| --- | --- |
| `/dev/mtd1` | `c8b40dd5905c799df1b5f3570461d44cec90f57343241917e1f8cbc478991485` |
| `/dev/mtd2` | `46284634fe1aa014e60b0eb07fa0681fdcdd813ccb9ca0d45a0416192dbb6497` |
| `/dev/mtd3` | `e3fcc85cb607dcc74ad43a2e56956f6166f0fb9a04e7d802e81393f9838b19ab` |
| `/usr/sbin/dropbear` | `4384269322e256de64f34cbff3d3a9f08735f86e5a4a27daff3997ad3dcbff06` |
| `/bin/busybox` | `101dbf222f6ba88368242e9ce8f83ea90aa3b114772ac3ab70bb0a71c73cbccf` |
| `/etc/init.d/S70user` | `dcfe47f7fda31f66bcef490719aff2eb9ac635bfd8a954162367e03acedad2d4` |
| `/etc/inittab` | `1fa0bd9865c42c44fa045f63abe7b91fe975180c94964ca32f02cb9f0e4a22b4` |
| `/root/yg/ygclient` | `2bc882825a5d8d56286f5f792add41a842593d292ee059317ff2d3fbc8c95d2e` |
| `/root/app_server/daemon` | `6af2edd1f967e049cf2ea096dd4b19118d67072ff110ab43e2d323c2aa396107` |
| `/root/app_server/wifi_app_server_grit` | `8084000b686d071f8f0590448087ff88d71deee3e55e772c86d41f27d704516c` |
| `/root/hoslam/demo_rplidar` | `1b2751efd2a4d5afc208fce099401d90c581f0cec41cfe440e9a39d519ece664` |
| `/root/bin/wpa_supplicant` | `45b23ee81401f80def60690441d2afb0c18e8d2c27240452b938e1c1ee45f22c` |
| `/root/firmware/arobot/modules/8723ds.ko` | `7458199f2da7f87a6c2d06f60e4b2f8a7396883f7cf4b035c792c4a585c3dcc9` |
| `/root/lib/libnl.so.1` | `5286469bf4c3720c1126c2b54f6a0f2e648b7dc738ef91fffeb1edae488ad08f` |
| `/root/bin/hold380` | `8a5a2538c5b21b6916867b2ea4173d45b2a1d9fafbcc16e1f66eb37f7f536e58` |
| `/root/etc/init.d/S70yg` | `f35a6e787454ff4f9470f60fd23dd56c91841654f83b14b6f9f107dc5491735e` |
| `/root/etc/init.d/S99daemon` | `de2d94a390b0f1bffda89f51d2a65b1c0a2b0b485c29cb0c5d55103d22838576` |
| `/root/etc/init.d/S35prepare` | `45978edb827d6d9a6599e0a7623e2a436af5b1a8e88d80de269ce2c1770331d5` |
| `/root/etc/init.d/S50app` | `756e79e9c201c1eb8c55cd6e26a26faa0dc5885a4d4b5193f10f74895a66592e` |
| `/root/etc/init.d/S51hoslam` | `ee9cfea73bb88da50e3c1c6ab55213ad606c0763745af1aa194b0e125183d03e` |
| `/root/etc/init.d/S60wifi` | `caec448ba14a2849218f900e6dbca87000e7a6ce79e2b3253ee251c9644a450f` |

S51hoslam normalized calibration template: `ae34c42ee68144c45f72cbb5fda55df743ce6ace2736328d3f7c6fcc390d9e9b`.
Only the existing permitted numeric calibration exports are normalized; all
other script content must match. This preserves the robot's own calibration.
Compared with firmware 4.5.56, 16 exact file hashes match; DTB, kernel, rootfs,
daemon and raw S51hoslam differ. S51hoslam has the same normalized template;
the daemon hash is already known from original Zigma profiles.

## 5. Process memory and address contracts

The binaries are byte-identical to the reviewed firmware 4.5.56 app/navigation
pair. The following are existing source contracts, not newly observed Issue34
RAM values. ARM32 little-endian; virtual addresses are not NOR offsets.

| Object | Address / offset |
| --- | --- |
| App status cache | VA 0x49c44, 100 bytes |
| App initialization | VA 0x4ab5c |
| App volume | VA 0x49d92 |
| App classified-zone pointer | VA 0x4ab88 |
| Navigation singleton pointer slot | VA 0x4687a4 |
| Expected singleton / vtable | VA 0x47e440 / 0x45f544 |
| Pose block | Singleton +0x112c, not +0x1120 |

Match executable SHA-256 and process identity before reading. Preserve pointer,
vtable, bounds and repeated-snapshot checks. Runtime initialization and freshness
on Issue34 remain unverified. See the [shared exact-binary contracts](zigma-spark-980-fw-4.5.56.md#5-process-memory-and-address-contracts)
and canonical [app](../src/robot/src/zigma_app_profile.h) /
[navigation](../src/robot/src/zigma_navigation_profile.h) profiles.

## 6. Communications and command formats

Existing contracts for this exact native pair use navigation SysV queue
`ftok("/",14)` and app JSON queue `ftok("/",1)`. These project IDs are not fixed
runtime queue IDs. Basic navigation control uses mtype 1, 4096 zero-padded
payload bytes, a little-endian length word at +0 and the native frame at +4.
SysV `long mtype` is outside that payload. Successful sends establish dispatch only.

The [shared command tables](zigma-spark-980-fw-4.5.56.md#6-communications-and-command-formats)
describe these byte-identical binaries. Native MCU responses, command completion
and physical behavior on Issue34 have not been captured. No new protocol adapter
was introduced by the catalogue change.

## 7. Maps, coordinates and persistence

Existing modern saved-map and exact-navigation adapters apply in source. No
Issue34 saved-map operation, restore, deletion or persistence test was performed.
Use [shared format and coordinate contracts](zigma-spark-980-fw-4.5.56.md#7-maps-coordinates-and-persistence)
and the [native map adapter](../src/robot/src/zigma_map_native.h); actual files
must pass their own header, ID, bounds and checksum checks. A decoded preview
does not prove native import or physical localization. Cached pose has no
independent sensor measurement timestamp.

## 8. Boot, hardware and timezone

Active S60wifi selects `8723ds.ko` from `/root/firmware/arobot/modules`.
Wi-Fi executables use `/root/bin` and libraries `/root/lib:/lib:/usr/lib`.
S35prepare, S50app, S60wifi, S70yg and S99daemon match firmware 4.5.56.
Preserve the device's active S51hoslam and its calibration; do not copy another
robot's startup configuration. Physical board, MCU and LiDAR identification
remain unverified in this review.

The captured installation is SSH-only. The vendor client startup remains
enabled; hosts overrides are present. `UPGRADE_TIMES=0`; the firmware backup
directory contains only `.empty`, with no `other.bak` found.
Effective process timezone, RTC/NTP behavior, cron and web timezone are unknown
without runtime observations. The kernel build's CST timestamp is not evidence
of the robot's effective timezone.

## 9. Known limitations

The original RC28 refusal is explained by an unregistered kernel/rootfs base.
The new profile passes the offline installer suite (169 tests, including three
new regression tests) and retains strict component checks. This is source
support; no new deployment archive, QEMU run or physical installation was
produced by this review. Full installation and cold boot require owner validation.

The owner reported Wi-Fi loss after about one minute. At capture time,
`/root/yg/etc/wpa_supplicant.conf` was present in the active overlay, 152 bytes,
with a configured network. The dump does not prove execution of a Wi-Fi deletion
command. It also cannot exclude a later event or earlier file recreation.
Volatile runtime/network evidence is needed to establish causality.

## 10. Technical references

- [Issue34](https://github.com/bultza/zigma-spark-980-free/issues/34).
- [Firmware catalogue](../installer/computer/known-firmware.json) and [installer profile documentation](../installer/BUILD.md#spark-980-firmware-4558-issue34).
- [Firmware regression tests](../installer/tests/test_firmware_checks.py).
- [Related 4.5.56 dossier](zigma-spark-980-fw-4.5.56.md), shared exact app/navigation contracts only.
- [App profiles](../src/robot/src/zigma_app_profile.h), [navigation profiles](../src/robot/src/zigma_navigation_profile.h), [map formats](../src/robot/src/zigma_map_v2.h).
- [Hosts override](../installer/robot/vendor-hosts.sh) and [cloud shutdown evidence](../hack/WIFI-SHUTDOWN-CAPTURE.md).

## 11. Additional protocol details

Offline ygclient inspection found no new literal vendor URL hostname outside
the existing 16-host blocklist. The received hosts file contains all 16 entries.
Configured cloud endpoints are also known. The binary contains the direct-IP
HTTPDNS URL `http://203.107.1.33/182088/d?host=`, which is outside hosts-file
control. This identifies a name-resolution service, not the source of a received
shutdown command. Dynamic endpoint discovery means embedded host strings are
not an exhaustive list of destinations a server could supply.

No cloud connection or command reception was reproduced for this case. Embedded
public DNS resolver strings likewise do not prove runtime use. Device tokens,
Wi-Fi credentials, certificates, private keys and maps are excluded from this dossier.
