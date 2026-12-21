# zigma-spark-980 — Issue 20

[All variants](README.md) · Evidence reviewed: 2026-12-05 · Firmware identity: `zigma-spark-980-issue20-kernel20`

## 1. Summary and compatibility

Zigma Spark 980 with the **direct, Linux 4.14.14 #20** base identified by partition hashes. Its original app/navigation pair matches Ciccio, while `ygclient` and `S70yg` match the reviewed German Issue01b files. This is a distinct component combination, not the complete Issue01b firmware.

**Implemented** means support for the identified executable hashes; it does not mean physical verification on this owner's robot. Full installation is catalogued, but successful activation and cold boot on this device remain unconfirmed. The latest supplied error stops during initial SSH installation confirmation, before Full activation.

| Capability | Implementation status | Comments |
| --- | --- | --- |
| SSH / Tools / Full | Implemented not verified | Exact firmware recognition exists; physical Full activation is not established for this case. |
| Basic clean / pause / dock / fan | Implemented not verified |  |
| Status / battery / settings | Implemented not verified |  |
| [Y-pattern mopping](../docs/notes/WET_CLEANING.md#y-pattern-mopping-and-do-not-disturb-issue-36) | Implemented not verified |  |
| [Do not disturb](../docs/notes/WET_CLEANING.md#y-pattern-mopping-and-do-not-disturb-issue-36) | Implemented not verified |  |
| Area / cleaning time | Implemented not verified |  |
| Multiple cleaning areas | Implemented not verified | Exact app hash supports up to five; this case has no complete independent NOR. |
| Active map | Implemented not verified | Software support follows an exact binary hash; no complete NOR from this case was supplied. |
| Saved-map preview | Implemented not verified | Software support follows an exact binary hash; no complete NOR from this case was supplied. |
| Map restore | Implemented not verified | Software support follows an exact binary hash; no complete NOR from this case was supplied. |
| Native individual map deletion | Implemented not verified |  |
| No-go polygons | Implemented not verified | Software support follows an exact binary hash; no complete NOR from this case was supplied. |
| Separate no-vacuum / no-mop | Implemented not verified |  |
| Virtual-wall editing | Implemented not verified | Exact native pair supported; physical wall enforcement on this case is unverified. |
| Room query / split / merge | Implemented not verified | Exact app/navigation pair supported; a changed room snapshot and physical edit/save remain unverified. |
| Live LiDAR | Implemented not verified |  |
| Active pose / heading | Implemented not verified | Software support follows an exact binary hash; no complete NOR from this case was supplied. |
| Go-to / rectangle cleaning | Implemented not verified | Dispatch is supported; command completion on this hardware is separate. |
| Arrival at destination confirmed | Implemented not verified | The feedback path requires a post-command live pose; physical arrival remains unverified. |
| Manual drive / held directions | Not implemented | No enabled manual-control profile for this target. |
| Absolute heading command | Not implemented | `setheadingblock` refuses dispatch. |
| Cold boot / original hardware | Implemented not verified | Physical cold boot with this software has not been established here. |

## 2. Identity and provenance

### Rootfs `/version`

`2b8a8b4b0 2020.06.09 14:18:39`. No complete Issue20 NOR was supplied. Its reported rootfs SHA-256 `48345cb4721ed905ad2e9613730e9b38088d14156ea83a15eb99b09816194243` matches the received Ciccio rootfs exactly, so the `/version` value shown here is inferred from those identical partition bytes, not read from an Issue20 dump. This is base-image build metadata, not an installation date or a measurement of the app, voice pack or MCU firmware.

### Factory app and AFW versions

| Field | Value |
| --- | --- |
| `app_server` (`wifi_app_server_grit`) | `V2.7.12 newforc 22/5/10` |
| `app.afw` (recorded MCU firmware version) | Unknown |

The app-server version follows from the documented exact `wifi_app_server_grit` hash matching a received variant. No complete NOR or `/root/app_server/version` was supplied for this case, so its `app.afw` entry is unknown.


The owner identifies the label as **Zigma Spark 980** and reports German firmware; a commercial firmware version is unknown. Evidence is the [full-install diagnostic posted in issue 20](https://github.com/bultza/zigma-spark-980-free/issues/20#issuecomment-7355338780), dated 2026-12-01, rather than a received and audited complete NOR image.

| Property | Value |
| --- | --- |
| Installer base | `ciccio-original-kernel20` |
| Component profile | `zigma-spark-980-issue20-kernel20` |
| Layout | Direct five-partition layout reported by the installer |
| Kernel identity | Matches the reviewed Linux 4.14.14 #20 partition |
| Native family | Original Zigma app/navigation pair |
| Wi-Fi executable directory | `/root/bin` |
| Wi-Fi library path | `/root/lib:/lib:/usr/lib` |
| Whole-NOR / bootloader / writable-data SHA-256 | Unknown for this case |
| MCU / LiDAR / calibration identity | Not independently established |

The diagnostic prints 13 passing hashes and two differing hashes. Its `Native firmware: original` result additionally establishes the exact app/navigation pair through the installer's pair comparison; those two hashes are not printed separately in that output.

| Comparison | Shared identity | Important difference |
| --- | --- | --- |
| [Ciccio](zigma-spark-980-ciccio.md) | Base partitions, native pair and remaining checked components | Issue20 uses different `ygclient` and `S70yg`. |
| [Issue01b](zigma-spark-980-issue01b.md) | Native pair, `ygclient` and `S70yg` | Issue01b uses kernel #16, different rootfs and Wi-Fi paths. |
| [Issue10](zigma-spark-980-issue10.md) | Native pair and `ygclient` | Issue10 uses the #16 base and Ciccio's `S70yg`; it is not this profile. |

## 3. Flash layout and partition hashes

The following geometry is identified by the installer's exact direct-layout match, not by an independently received Issue20 dump. Offsets are from NOR byte zero; ends are exclusive. Only the three partition hashes reported in the diagnostic are known for this case.

| MTD | Region | Start | Size | End exclusive | SHA-256 |
| --- | --- | --- | --- | --- | --- |
| 0 | uboot | `0x0` | `0x100000` | `0x100000` | Unknown |
| 1 | dtb | `0x100000` | `0x10000` | `0x110000` | `c8189701d5e4959d7f2c2e812e655d998cf06dd6988112e7483fdd8636ec82c4` |
| 2 | kernel | `0x110000` | `0x300000` | `0x410000` | `b23dbe53462d4fa306d1e261c1a6909ce4787873d169bf01a7fe9064cde8da12` |
| 3 | rootfs | `0x410000` | `0x600000` | `0xa10000` | `48345cb4721ed905ad2e9613730e9b38088d14156ea83a15eb99b09816194243` |
| 4 | data | `0xa10000` | `0x15f0000` | `0x2000000` | Unknown |

Total size: 32 MiB. The direct layout uses writable JFFS2 data at `/root`, without a separate firmware partition. Do not copy another case's bootloader or data-partition hash into this record.

## 4. Executables and component hashes

These are the 17 exact catalogue inputs established from the original full-install diagnostic. They identify that observation, not the robot's current post-reset state. App/navigation identity is derived from the exact original-pair result described above.

| Runtime path | SHA-256 |
| --- | --- |
| `/dev/mtd1` | `c8189701d5e4959d7f2c2e812e655d998cf06dd6988112e7483fdd8636ec82c4` |
| `/dev/mtd2` | `b23dbe53462d4fa306d1e261c1a6909ce4787873d169bf01a7fe9064cde8da12` |
| `/dev/mtd3` | `48345cb4721ed905ad2e9613730e9b38088d14156ea83a15eb99b09816194243` |
| `/usr/sbin/dropbear` | `4384269322e256de64f34cbff3d3a9f08735f86e5a4a27daff3997ad3dcbff06` |
| `/bin/busybox` | `101dbf222f6ba88368242e9ce8f83ea90aa3b114772ac3ab70bb0a71c73cbccf` |
| `/etc/init.d/S70user` | `dcfe47f7fda31f66bcef490719aff2eb9ac635bfd8a954162367e03acedad2d4` |
| `/etc/inittab` | `1fa0bd9865c42c44fa045f63abe7b91fe975180c94964ca32f02cb9f0e4a22b4` |
| `/root/yg/ygclient` | `2bc882825a5d8d56286f5f792add41a842593d292ee059317ff2d3fbc8c95d2e` |
| `/root/app_server/daemon` | `6af2edd1f967e049cf2ea096dd4b19118d67072ff110ab43e2d323c2aa396107` |
| `/root/app_server/wifi_app_server_grit` | `4cf0709919f0e894a5d3ed1c60ca9d6bf11d7c47120077e23f6c13902c5d9a9a` |
| `/root/hoslam/demo_rplidar` | `b10fc7b48d1bdb990a2c37b82f7d45fa4fd7358f428f42d58ae885aca2970255` |
| `/root/bin/wpa_supplicant` | `f1c4e8601aca30983458b432bdaee106c17eb51b6af68b1ec4a613f59ccb7752` |
| `/root/modules/8189fs.ko` | `04eb388d14a53145c7b00790519f084d472b1fee87811c8313b6bc418b9fe208` |
| `/root/lib/libnl.so.1` | `9ab8d584e5f3205f24dcaaed049a562183801741f22206650df5d43f3611cb53` |
| `/root/bin/hold380` | `8a5a2538c5b21b6916867b2ea4173d45b2a1d9fafbcc16e1f66eb37f7f536e58` |
| `/root/etc/init.d/S70yg` | `d700033a380b880f8a68a0d67f80ae012cfdec0733f43ff4f0305bb67bf04a35` |
| `/root/etc/init.d/S99daemon` | `8996c8426d0c86b6ac0868a5bc037419bf612914961619fcc83b57788cd38841` |

Selection uses the native app/navigation pair plus `S70yg` within the #20 base, followed by strict verification of all 17 files. An unknown cloud-client hash is not accepted by this component profile.

## 5. Process memory and address contracts

The exact app/navigation hashes share the [Ciccio memory contracts](zigma-spark-980-ciccio.md#5-process-memory-and-address-contracts). These are ARM32 little-endian process virtual addresses, not flash offsets. Runtime executable identity, process lifetime, pointer bounds and repeated snapshots must still be checked on Issue20.

| Object | Address / offset |
| --- | --- |
| App status cache | `0x48e24`, 100 bytes |
| App initialization | `0x49d30` |
| App work-state source | `0x48eac` for app hash `4cf07099…` |
| App volume byte | `0x48f66` |
| App classified-zone pointer | `0x49d5c` |
| Navigation singleton pointer slot | `0x444594` |
| Expected singleton / vtable | `0x45a200` / `0x43b4f4` |
| Pose-block offset from singleton | `0x1120` |

No Issue20 process-memory capture or sensor-freshness measurement has been supplied. See the [app profiles](../src/robot/src/zigma_app_profile.h) and [navigation profiles](../src/robot/src/zigma_navigation_profile.h) for executable guards.

## 6. Communications and command formats

The native pair uses the existing [original Zigma command contracts](zigma-spark-980-ciccio.md#6-communications-and-command-formats). Navigation IPC looks up `ftok("/",14)`; basic commands use mtype 1, a 4096-byte zero-padded payload, a little-endian length word of 6, then `AA 03 group opcode value checksum`. The checksum is `(group + opcode + value) & 255`; SysV mtype is outside the payload.

| Operation | Six-byte payload |
| --- | --- |
| Clean | `AA 03 02 22 02 26` |
| Pause | `AA 03 02 26 00 28` |
| Dock | `AA 03 02 22 03 27` |

App JSON uses `ftok("/",1)` with command-specific mtypes and bounded, NUL-terminated payloads. Queue IDs are allocated at runtime. Successful dispatch is not confirmation of MCU execution or physical completion. No Issue20-specific MCU command or response has been captured.

## 7. Maps, coordinates and persistence

Existing readers and native adapters for the identified pair are described in [Ciccio's map contracts](zigma-spark-980-ciccio.md#7-maps-coordinates-and-persistence). Modern `relo` v6/v7 with embedded GRID v2 is supported by those readers, but no Issue20 map file has been supplied to establish its actual format or contents.

Do not infer saved-map alignment from matching filenames or IDs. Native-grid, raster and control coordinates remain distinct; cache reads do not prove fresh position. Map import, individual deletion, zone readback and persistence on this robot are unverified. See [map formats](../src/robot/src/zigma_map_v2.h) and [native map adapters](../src/robot/src/zigma_map_native.h).

## 8. Boot, hardware and timezone

`S70yg` has exactly the reviewed Issue01b hash. Compared with Ciccio's script, it omits `OOM_SCORE_ADJ=0`, the `usleep 100000` after starting `ygclient`, and the write to `/proc/$(pidof ygclient)/oom_score_adj`. The executable path, launch arguments and start/stop logic are otherwise identical. The missing assignment leaves the inherited OOM adjustment; it does not establish a hardware incompatibility.

Full installation preserves the original script under `/root/zigma-free/vendor-init/S70yg`. Activation installs a mode-aware wrapper that suppresses vendor start/restart/reload in local mode and otherwise delegates to that saved script. Recognition does not require replacing the original with Ciccio's version.

The Wi-Fi module file matches the #20 base, but physical Wi-Fi, MCU, LiDAR and calibration identities have not been independently inventoried. Effective login/native-process/cron/web timezone and RTC/NTP behavior are unknown. Do not assume a process timezone from another case or compensate by changing UTC.

## 9. Known limitations

- Successful Full acceptance, operation and cold-boot persistence on the owner's hardware remain unconfirmed.
- The [latest supplied error](https://github.com/bultza/zigma-spark-980-free/issues/20#issuecomment-7410070376) is an initial SSH-installation confirmation timeout. The PC served `install.sh`, but execution and authenticated SSH completion were not established in that attempt. It does not demonstrate a firmware-check rejection or a local-mode acceptance failure.
- The owner reports a reset and new installation; the exact reset operation and resulting firmware state are not yet established. Earlier hashes must not be presented as a fresh post-reset inventory.
- No complete Issue20 NOR acquisition, live memory capture, map sample or physical command validation is established here. Similar executable hashes do not identify MCU firmware, sensor model or calibration.

## 10. Technical references

- [Issue20 discussion and diagnostic attachments](https://github.com/bultza/zigma-spark-980-free/issues/20).
- [Firmware catalogue](../installer/computer/known-firmware.json) and [installer firmware checks](../installer/computer/installer.py).
- [Installer integration notes](../installer/BUILD.md#issue-20-german-startupclient-on-the-kernel20-base).
- [Ciccio](zigma-spark-980-ciccio.md), [Issue01b](zigma-spark-980-issue01b.md), and [Issue10](zigma-spark-980-issue10.md): shared contracts and differences, not substitute device evidence.
- [Activation wrapper](../installer/robot/activate.sh) and [native deletion adapter](../src/robot/src/zigma_map_delete_zigma.h).

## 11. Additional protocol details

No separate Issue20 protocol extension has been demonstrated. The exact native pair permits reuse of its established binary contracts; the differing cloud-client/startup files do not establish a new MCU protocol. Cloud-client version text, pairing-field behavior and hardware-specific responses remain unverified for this case unless independently traced against its exact binary.
