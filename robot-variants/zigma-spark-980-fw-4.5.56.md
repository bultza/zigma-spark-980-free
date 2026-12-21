# zigma-spark-980 — fw-4.5.56

[All robot variants](README.md) · Documentation snapshot: 2026-11-29 · Firmware identity: `spark980-fw4556-overlay20`

## 1. Summary and compatibility

Linux 4.14.14 **#34**, **overlay** flash layout, **russian** native protocol family. Modern saved-map reader; navigation pose block is shifted by +12 bytes relative to the original Zigma build. Do not reuse its pose offset.

**State key:** implemented = supported by the current software; verified = observed on this variant; pending = not yet established; not implemented = no supporting functionality. Firmware recognition does not guarantee that every operation completes successfully.

| Capability | Implementation status | Validation / limitation |
| --- | --- | --- |
| SSH / Tools / Full | Catalogued | Exact base and complete required component checks must pass. |
| Basic clean / pause / dock / fan | Implemented | Dispatch enabled; physical completion is not implied by queue success. |
| Status / battery / settings | Implemented | Exact app cache; cache read time is not measurement time. |
| [Y-pattern mopping](../docs/notes/WET_CLEANING.md#y-pattern-mopping-and-do-not-disturb-issue-36) | Implemented in source (2026-12-10) | Exact app hash: command and cache fields verified offline; physical Y-pattern on this case pending. |
| [Do not disturb](../docs/notes/WET_CLEANING.md#y-pattern-mopping-and-do-not-disturb-issue-36) | Implemented in source (2026-12-10) | Exact app hash: command and cache fields verified offline; physical DND behavior on this case pending. |
| Area / cleaning time | Implemented | See the statistics fields and units for this firmware; cache availability does not establish measurement freshness. |
| Active map | Implemented | Unavailable if the native cache is absent; no saved-map substitution. |
| Saved-map preview | Implemented | Modern saved-map reader; navigation pose block is shifted by +12 bytes relative to the original Zigma build. Do not reuse its pose offset. |
| Map restore | Implemented for reviewed formats | Requires native import contract; see the map format and native import requirements. |
| Native individual map deletion | Implemented adapter | Protected-library deletion is a different operation. |
| No-go polygons | Implemented | Readback does not prove persistence or physical avoidance. |
| Separate no-vacuum / no-mop | Implemented | Classified polygon record. |
| Virtual-wall editing | Pending / see native adapter | Do not infer wall writing from polygon support. |
| Live LiDAR | Implemented profile | Exact navigation hash required; zero/unavailable data is not a live scan. |
| Active pose / heading | Implemented cache reader | Cached coordinates do not establish fresh physical localization. |
| Go-to / rectangle cleaning | Implemented dispatch | Frame, units and actual completion require independent evidence. |
| Measured arrival confirmation | Pending | Fresh sensor time required; cached match is not arrival. |
| Manual drive / held directions | Not enabled for this target | No independently enabled manual-drive target established for this case; the current manual adapter is restricted to Caccamora. Basic clean/pause/dock are separate. |
| Absolute heading command | Not implemented | No verified public adapter. |
| Cold boot / original hardware | See section 9 | See the outstanding limitations for this variant. |

## 2. Identity and provenance

### Rootfs `/version`

`f51e90cb5 2021.10.21 09:17:33 4.14.202.A.H`. The referenced FW4.5.56 NOR is not present in this workspace. Its documented rootfs SHA-256 `b3e2dc6afc1a57ab13dd1dafff74e158b6d0cfb280c7bbee40d3a7f01e271efc` matches the received UART 2026-12-12 rootfs exactly. The `/version` value shown here is therefore inferred from the identical partition, not freshly read from the FW4.5.56 NOR. This is base-image build metadata, not an installation date or a measurement of the app, voice pack or MCU firmware.

### Factory app and AFW versions

| Field | Value |
| --- | --- |
| `app_server` (`wifi_app_server_grit`) | `V3.0.12 23/7/27` |
| `app.afw` (recorded MCU firmware version) | Unknown |

The app-server version follows from the documented exact `wifi_app_server_grit` hash matching Issue04. The referenced FW4.5.56 NOR is unavailable here, so its `/root/app_server/version` entry cannot be checked; the dossier name and `/root/fwversion` are not substitutes for `app.afw` metadata.

| Property | Value |
| --- | --- |
| Case | zigma-spark-980/fw-4.5.56 |
| Installer base | spark980-fw4556-overlay20 |
| Component/native pair | base pair |
| Kernel | Linux 4.14.14 #34 |
| App SHA-256 | `8084000b686d071f8f0590448087ff88d71deee3e55e772c86d41f27d704516c` |
| Navigation SHA-256 | `1b2751efd2a4d5afc208fce099401d90c581f0cec41cfe440e9a39d519ece664` |
| Wi-Fi executables | /root/bin |
| Wi-Fi library search | /root/lib:/lib:/usr/lib |
| Hardware identity | Model/case name identifies provenance; a shared executable is not proof of identical MCU, LiDAR or calibration. |

The received backup identifies the original firmware sample. It may already contain SSH bootstrap changes. Hashes identify exact bytes; private firmware images and device configuration are not distributed here.

## 3. Flash layout and partition hashes

All offsets are from byte zero of the NOR image, with exclusive end addresses. Hashes below cover the **entire partition including padding**, not just the embedded filesystem or kernel.

| MTD | Region | Start | Size (hex / bytes) | End exclusive |
| --- | --- | --- | --- | --- |
| 0 | uboot | 0x0 | 0x50000 / 327680 | 0x50000 |
| 1 | dtb | 0x50000 | 0x10000 / 65536 | 0x60000 |
| 2 | kernel | 0x60000 | 0x300000 / 3145728 | 0x360000 |
| 3 | rootfs | 0x360000 | 0x400000 / 4194304 | 0x760000 |
| 4 | data | 0x760000 | 0x4a0000 / 4849664 | 0xc00000 |
| 5 | firmware | 0xc00000 | 0x1400000 / 20971520 | 0x2000000 |

The data JFFS2 supplies the overlay upper over SquashFS. The separate firmware JFFS2 is mounted at `/root/firmware/arobot`; active `/root` paths may be symlinks/bind mounts into it.

A complete received-image partition inventory is not available in this dossier. Catalogue partition hashes are listed below; do not substitute another case’s writable-partition hash.

## 4. Executables and component hashes

These are the installer’s reviewed expected hashes, with component overrides applied. They are acceptance inputs, not a new measurement of a running robot. Numeric calibration templates and explicit alternatives retain their own scope.

| Runtime path | Expected SHA-256 |
| --- | --- |
| /bin/busybox | `101dbf222f6ba88368242e9ce8f83ea90aa3b114772ac3ab70bb0a71c73cbccf` |
| /dev/mtd1 | `652c14660784553f295bf7190e81725a2ea7c50ea30a2ad3dd284b5d025b7521` |
| /dev/mtd2 | `8b7e32c3cdfc1e7487249ba95a454df9867747a7c0c7c2018b614355c3ef7b8a` |
| /dev/mtd3 | `b3e2dc6afc1a57ab13dd1dafff74e158b6d0cfb280c7bbee40d3a7f01e271efc` |
| /etc/init.d/S70user | `dcfe47f7fda31f66bcef490719aff2eb9ac635bfd8a954162367e03acedad2d4` |
| /etc/inittab | `1fa0bd9865c42c44fa045f63abe7b91fe975180c94964ca32f02cb9f0e4a22b4` |
| /root/app_server/daemon | `2f542c25fa1ae967b796467f3bb99f6f75f889b674bf6fe8d1c7f82ea191306e` |
| /root/app_server/wifi_app_server_grit | `8084000b686d071f8f0590448087ff88d71deee3e55e772c86d41f27d704516c` |
| /root/bin/hold380 | `8a5a2538c5b21b6916867b2ea4173d45b2a1d9fafbcc16e1f66eb37f7f536e58` |
| /root/bin/wpa_supplicant | `45b23ee81401f80def60690441d2afb0c18e8d2c27240452b938e1c1ee45f22c` |
| /root/etc/init.d/S35prepare | `45978edb827d6d9a6599e0a7623e2a436af5b1a8e88d80de269ce2c1770331d5` |
| /root/etc/init.d/S50app | `756e79e9c201c1eb8c55cd6e26a26faa0dc5885a4d4b5193f10f74895a66592e` |
| /root/etc/init.d/S51hoslam | `c6c43421c63e2b9850859038c5b1f7b49b01c6e172a259a94bb2013398abc1bc` |
| /root/etc/init.d/S60wifi | `caec448ba14a2849218f900e6dbca87000e7a6ce79e2b3253ee251c9644a450f` |
| /root/etc/init.d/S70yg | `f35a6e787454ff4f9470f60fd23dd56c91841654f83b14b6f9f107dc5491735e` |
| /root/etc/init.d/S99daemon | `de2d94a390b0f1bffda89f51d2a65b1c0a2b0b485c29cb0c5d55103d22838576` |
| /root/firmware/arobot/modules/8723ds.ko | `7458199f2da7f87a6c2d06f60e4b2f8a7396883f7cf4b035c792c4a585c3dcc9` |
| /root/hoslam/demo_rplidar | `1b2751efd2a4d5afc208fce099401d90c581f0cec41cfe440e9a39d519ece664` |
| /root/lib/libnl.so.1 | `5286469bf4c3720c1126c2b54f6a0f2e648b7dc738ef91fffeb1edae488ad08f` |
| /root/yg/ygclient | `2bc882825a5d8d56286f5f792add41a842593d292ee059317ff2d3fbc8c95d2e` |
| /usr/sbin/dropbear | `4384269322e256de64f34cbff3d3a9f08735f86e5a4a27daff3997ad3dcbff06` |

Normalized calibration template: `ae34c42ee68144c45f72cbb5fda55df743ce6ace2736328d3f7c6fcc390d9e9b`. This is a separate acceptance rule, not permission to substitute an arbitrary script.

## 5. Process memory and address contracts

The host ABI is ARM32 little-endian. Hex offsets below are byte offsets. Integers are unsigned 32-bit unless marked otherwise; floats are IEEE-754 binary32. A process virtual address is not a NOR offset, a physical RAM address or an ELF file offset. SysV `long mtype` is outside the payload passed to `msgsnd`. Match `/proc/<pid>/exe` SHA-256 and process identity before using any address. Repeated snapshots and bounds checks are required; never call a native getter merely to inspect a cache.

| App object | Virtual address / size |
| --- | --- |
| Status cache | 0x49c44 / 100 bytes |
| Initialization | 0x4ab5c |
| Volume byte | 0x49d92 |
| Classified zone pointer | 0x4ab88 |

| Navigation object | Address / offset |
| --- | --- |
| Singleton pointer slot | 0x4687a4 |
| Expected singleton base | 0x47e440 |
| Expected vtable | 0x45f544 |
| Pose block offset | 0x112c |

Russian navigation pose offset is `+0x112c`, not `+0x1120`. Constructor `0x74498`, getter `0x5f1d0` and writer `0x7d354` establish the shift. Original-hardware RAM validation remains separate.

Sources: [app profiles](../src/robot/src/zigma_app_profile.h), [navigation profiles](../src/robot/src/zigma_navigation_profile.h), [split configurations](../src/robot/src/zigma_robojet_zones.h). Addresses describe these hashes only; RAM, code entry addresses and structure offsets must remain labelled separately.

### Pose structure and raster conversion

At singleton + pose_offset, read 40 bytes: validity bytes +0/+1 must both be 1; float X/Y/heading at +28/+32/+36. At singleton +`0xe44`, read 28 bytes: float origin +8/+12, u32 dimensions +16/+20, float resolution +24. Compare both snapshots, singleton and vtable. Grid conversion is `x=origin_x+pose_x/resolution`, `y=origin_y-pose_y/resolution`; heading is `atan2(-sin(theta),cos(theta))`. This is a cached pose with no measurement timestamp.

The scan starts at singleton base +4 and contains 360 float32 ranges (1440 bytes). The reader compares two copies, retries up to three times, requires finite values in [0,100], and revalidates the singleton/vtable. Demand-driven samples are spaced by 2000 ms; no scan request is sent to the controller. For validity and sampling behavior, see the exact-hash [LiDAR reader](../src/robot/src/zigma_laser_observer.h); scan snapshots do not prove continuous fresh sensor input.

## 6. Communications and command formats

The host ABI is ARM32 little-endian. Hex offsets below are byte offsets. Integers are unsigned 32-bit unless marked otherwise; floats are IEEE-754 binary32. A process virtual address is not a NOR offset, a physical RAM address or an ELF file offset. SysV `long mtype` is outside the payload passed to `msgsnd`.

The current CLI looks up, rather than creates, navigation queue `ftok("/", 14)`. Basic controls use mtype 1 and **4096 zero-padded payload bytes**: payload +0 is little-endian length 6; +4 is `AA 03 group opcode value checksum`; checksum is `(group + opcode + value) & 255`. The app JSON route uses `ftok("/", 1)`, a command-specific mtype (1 for control, 4 for settings, 9 for supported map management), a NUL-terminated JSON string in a 4096-byte zero-padded payload. Queue numbers are runtime values; project 14 is not a hard-coded queue ID. A successful send establishes dispatch only.

| Operation | Wire contract | Completion / caveat |
| --- | --- | --- |
| Clean / resume | group `02`, opcode `22`, value `02` (`AA 03 02 22 02 26`) | CLI sends fan first, start once, waits 500 ms, then repeats fan. |
| Pause | `AA 03 02 26 00 28` | Confirm state separately; early pause can precede a pending start. |
| Dock | `AA 03 02 22 03 27` | Charging/arrival requires subsequent evidence. |
| Fan Quiet / Normal / Strong | group `02`, opcode `24`, value `02` / `00` / `01`; checksum `28` / `26` / `27` | CLI levels 1/2/3 differ from native values. `setfan` does not send clean. |
| Go to | app JSON `{"ProtocolVersion":"1.0","FanStatus":"0","goto_point":[x,y],"cmd_origin":"app"}` | Coordinate conversion is variant-specific; cached pose cannot establish measured arrival. |
| Volume | app mtype4 JSON `{"ProtocolVersion":"1.0","Volume":n,"cmd_origin":"app"}`, integer 0–100 | Current CLI checks subsequent volume readback. |
| Configuration readback | navigation mtype 16; zeroed 4096-byte payload; native reply mtype 17 | Reads native configuration into the app cache; do not consume the firmware's queue. |
| Zone replacement | Variant-specific contract below | Dispatch, cache readback, persistence and physical exclusion are separate results. |
| Saved-map import / delete / reset | Variant-specific contracts and historical evidence below | A preview decoder does not establish a writer. |
| Absolute heading | No verified public adapter (`setheadingblock` exits without dispatch) | Not implemented. |
| Wake | Experimental timed clean/pause, documented in [wake research](../src/robot/WAKE.md) | No independent universally verified wake opcode. May initiate cleaning. |
| Manual directions | [Manual control contract](../src/robot/MANUAL_CONTROL.md) and [implementation](../src/robot/src/zigma_manual.h) | Timing, state and deadman behavior are part of the contract. |
| Reboot | Local `/root/bin/hold380 && reboot` | Linux shell operation, not an ordinary navigation JSON request. |

These are implementation contracts, not a claim that every firmware or MCU completes every command. The SPI/RPC layer below navigation is distinct from SysV IPC. Where a variant-specific MCU opcode, response or frame has not been decoded, it remains **unknown**; do not substitute another binary's addresses. See [control semantics](../docs/FIRMWARE-CONTROLS.md), [CLI](../src/robot/src/zigmactl.c), [navigation JSON](../src/robot/src/zigma_navigation.h) and [zone encoders](../src/robot/src/zigma_zones.c).

### Other decoded app messages and passive map channel

The reviewed original app interface also uses these JSON fields, always with `ProtocolVersion:"1.0"` and `cmd_origin:"app"`. A native parser in one family does not establish support in another; map import/deletion overrides below take precedence.

| Message | mtype | JSON fields / encoding |
| --- | --- | --- |
| Rectangle cleaning | Up to 5 | `WorkStatus:"PlanningRect"`, `planning_rect_x`, `planning_rect_y`; coordinate arrays after this variant's raster-to-control transform |
| Continue cleaning setting | 1 | `ContinueCleaning`; use the reviewed settings adapter for value validation |
| Voice volume | 4 | `Volume`: integer 0–100 |
| Obstacle crossing | 4 | `over_ridge`; use the reviewed settings adapter |
| Clear current map | 1 | `WorkStatus:"ClearMap"`; exact native clear contract still required |
| Individual map deletion | navigation 27 | Shared checked sender: `ftok("/",14)`, type 27, length word followed by a nonzero, inactive map ID. Exact app/navigation identities are checked; see [native deletion](../src/robot/src/zigma_map_delete_zigma.h). Queue delivery alone is not deletion confirmation. |
| Map loading (original JSON family only) | 9 | `HisMapId`, `HisFilePath`; archive/import requirements remain variant-specific |

The original passive map channel is System V shared memory `ftok("/",3)`, 204800 bytes, attached read-only and compared across snapshots. The local IPC implementation is [zigma_local_ipc.c](../src/robot/src/zigma_local_ipc.c). Issue15/X-Style use the dedicated native-cache readers described here; stale generic shared memory is not a substitute. Local queue IDs and shared-memory IDs are allocated at runtime.

### Variant-specific geometry messages

Classified polygons as in the reviewed app profile. Configuration readback dispatcher `0x76faa` → handler `0x77e20` → type17 sender `0x77e60` belongs to Russian navigation only.

## 7. Maps, coordinates and persistence

Modern saved-map reader; navigation pose block is shifted by +12 bytes relative to the original Zigma build. Do not reuse its pose offset.

Saved files have `relo` magic, version at +4 and total size at +8; the ordinary modern parser checks the native ID at +20 against `MAP_<id>`. Legacy slots need separate identity handling. Filenames, logical references, active-map frame identifiers and spatial alignment are different concepts.

| Encoding | Header and blocks | Integrity / support |
| --- | --- | --- |
| relo v0 / v1 | 24 / 156-byte header; three little-endian length-prefixed blocks: zones, 16-byte metadata, Grid2D protobuf | Checksum at header−4: sum bytes up to file-size−4, excluding checksum field. Preview decoding; relo1 import additionally requires the exact Issue15 restore profile. |
| relo v2 | 156-byte header; four length-prefixed blocks: zones, 16-byte metadata, Grid2D, relocation | Additive uint32 byte sum over whole file excluding +152..155. |
| relo v4 | 156-byte header; six length-prefixed blocks: zones, metadata, GRID, three opaque relocation blocks | Same checksum exclusion +152..155. Preview only; relocation payloads are not an implemented restore contract. |
| relo v6 / v7 | Embedded GRID v2 | Supported GRID decoder; exact native import still depends on executable profile. |
| GRID v2 | 120-byte header; version +4, size +8, f64 resolution +16, f64 maxima X/Y +24/+32, u32 width/height +40/+44, cells +76, compressed size +80, auxiliary size +84 | LZ4 cell payload starts +120; decoded occupancy is two bytes/cell. Dimensions ≤2048 each and ≤1,000,000 cells. |
| Vendor Grid2D protobuf | Limits field1: resolution f64 field1, maxima message field2, dimensions message field3; cells field2; empty occupancy marker field4 | Cells contain N uint16 costs (≤32767) then N uint8 auxiliary values. Exactly 2N values, not upstream Cartographer's single matrix. TSDF field5 is rejected. |
| Split zone block | 12-byte header; wall count +4 and polygon count +8 | Exact size `12 + 16*walls + 32*polygons`; 2 or 4 float coordinate pairs per record, no class. |

The parser bounds every block and validates repeated file reads. Runtime revision is an FNV-derived change identifier, not a SHA-256 evidence hash. Native grids, display cells and navigation/control coordinates must not be interchanged. Full decoder: [map reader](../src/robot/src/zigma_maps.c), [relo formats](../src/robot/src/zigma_map_v2.h), [native import](../src/robot/src/zigma_map_native.h).
## 8. Boot, hardware and timezone

Wi-Fi executables: `/root/bin`; library path: `/root/lib:/lib:/usr/lib`. Startup scripts, driver and calibration hashes are in section 4. Use the driver, LiDAR model and calibration belonging to this firmware and device.

Timezone audit must inspect `/etc/profile`, login/startup scripts, `TZ`, `/etc/localtime` and `/root/etc/localtime`, then separately compare UTC, SSH, selected web zone, cron, native processes and log timestamps after an authorized boot. An offline Asia/Shanghai file does not prove the effective process zone. Do not offset UTC to compensate. RoboJet mismatch was recorded; Ciccio/Caccamora checks were consistent. For this exact image, unrecorded runtime checks remain pending.

## 9. Known limitations

Local mode, web UI, maps and physical cleaning have been reported working. The storage-script change applies to new installations: upgrades do not replace S02zigma-storage.

## 10. Technical references

- [Firmware catalogue](../installer/computer/known-firmware.json): exact firmware recognition rules.
- [App memory profiles](../src/robot/src/zigma_app_profile.h) and [navigation memory profiles](../src/robot/src/zigma_navigation_profile.h).
- [Map formats](../src/robot/src/zigma_map_v2.h), [map reader](../src/robot/src/zigma_maps.c) and [zone protocol](../src/robot/src/zigma_zones.c).

## 11. Additional protocol details

### Robot

- QR label: `spark-980-2022, Hardware: 4.0`
- `fwversion` 4.5.56, Linux 4.14.14 #34 (Aug 18 2021), Buildroot 2017.08
- Vendor SDK 4.5.49, according to the OTA image name `X8_2_SDK4.5.49_v4.5.…` in
  `/root/LogFilePath`. The profile is named after the firmware version (`fw4556`),
  not the SDK.
- Wi-Fi: RTL8723DS (SDIO `024c:d723`, module `8723ds`)
- Source: verified NOR dump `ZigmaSpark980-20261128-005311/nor-backup.bin`
  (SHA-256 `f67cf620a642bd27a75a5febecfe0b18c9d74e4c23c608cb3a06446e5f052a4b`, both read passes identical)

### NOR flash memory layout

| mtd | name     | size       | original Ciccia | content |
|-----|----------|------------|-----------------|---------|
| 0   | uboot    | `0x050000` | same            | |
| 1   | dtb      | `0x010000` | same            | FDT |
| 2   | kernel   | `0x300000` | same            | zImage |
| 3   | rootfs   | `0x400000` | `0x800000`      | squashfs 4.0, zlib |
| 4   | data     | `0x4a0000` | same            | JFFS2, overlay upper |
| 5   | firmware | `0x1400000`| `0x1000000`     | JFFS2, mounted ro at `/root/firmware/arobot` |

Boot (`/init-overlay.sh`) uses the same scheme as the original Ciccia: mtdblock4 is
the overlayfs upper over the squashfs root, and mtdblock5 is mounted at
`/root/firmware/arobot`. Only the rootfs and firmware sizes differ. About 12.3 MiB
of the 20 MiB firmware partition is used (uncompressed estimate). The full stack
needs about 3.4 MiB plus a 2 MiB reserve.

### Comparison with issue #6 (`issue04-russian-original`)

These match exactly: app server `8084000b…`, navigation `1b2751ef…`, `ygclient`
`2bc88282…`, `8723ds.ko` `7458199f…`, `wpa_supplicant` `45b23ee8…`, dropbear,
busybox, `S70user`, `inittab`, `hold380`, `S35prepare`, `S60wifi`.

| path | 4.5.56 | issue04-russian-original |
|------|--------|--------------------------|
| `/dev/mtd1` | `652c1466…` | `0ed7dd1f…` |
| `/dev/mtd2` | `8b7e32c3…` | `0e912343…` |
| `/dev/mtd3` | `b3e2dc6a…` | `84f570df…` |
| `/root/app_server/daemon` | `2f542c25…` | `a0a587b6…` |
| `/root/lib/libnl.so.1` | `5286469b…` | `9ab8d584…` |
| `/root/etc/init.d/S50app` | `756e79e9…` | `07c8aa36…` |
| `/root/etc/init.d/S51hoslam` | `c6c43421…` (template `ae34c42e…`) | `7805c5c4…` (template `fd7bca14…`) |
| `/root/etc/init.d/S70yg` | `f35a6e78…` | `4763d5eb…` |
| `/root/etc/init.d/S99daemon` | `de2d94a3…` | `09569de8…` |

The overlay copies of `S35prepare`, `S51hoslam` and `S60wifi` were written by the
vendor OTA. Earlier Zigma transactions changed only `authorized_keys` and
`S98dropbear`.
