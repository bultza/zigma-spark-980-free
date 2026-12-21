# okami-u100-plus — Issue 09

[All robot variants](README.md) · Documentation snapshot: 2026-11-29 · Firmware identity: `okami-u100-plus-issue09-kernel23`

## 1. Summary and compatibility

Linux 4.14.14 **#23**, **overlay** flash layout, **robojet** native protocol family. Native relo v2 map preview/import and type-27 deletion/reset adapter implemented for the exact RoboJet pair. Passive navigation RAM pose and live scan are not established.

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
| Saved-map preview | Implemented | Native relo v2 map preview/import and type-27 deletion/reset adapter implemented for the exact RoboJet pair. Passive navigation RAM pose and live scan are not established. |
| Map restore | Implemented for reviewed formats | Requires native import contract; see the map format and native import requirements. |
| Native individual map deletion | Implemented adapter | Protected-library deletion is a different operation. |
| No-go polygons | Implemented | Readback does not prove persistence or physical avoidance. |
| Separate no-vacuum / no-mop | Not implemented | Legacy split format has no restriction class. |
| Virtual-wall editing | Pending / see native adapter | Do not infer wall writing from polygon support. |
| Live LiDAR | Not implemented | Exact navigation hash required; zero/unavailable data is not a live scan. |
| Active pose / heading | Not implemented | Cached coordinates do not establish fresh physical localization. |
| Go-to / rectangle cleaning | Implemented dispatch | Frame, units and actual completion require independent evidence. |
| Measured arrival confirmation | Pending | Fresh sensor time required; cached match is not arrival. |
| Manual drive / held directions | Not enabled for this target | No independently enabled manual-drive target established for this case; the current manual adapter is restricted to Caccamora. Basic clean/pause/dock are separate. |
| Absolute heading command | Not implemented | No verified public adapter. |
| Cold boot / original hardware | See section 9 | See the outstanding limitations for this variant. |

## 2. Identity and provenance

### Rootfs `/version`

`f2e39dec5 2020.11.09 16:19:44`. The `/version` file was read directly from the rootfs partition of the received NOR image. This is base-image build metadata, not an installation date or a measurement of the app, voice pack or MCU firmware.

### Factory app and AFW versions

| Field | Value |
| --- | --- |
| `app_server` (`wifi_app_server_grit`) | `3.0.9` |
| `app.afw` (recorded MCU firmware version) | `4.00.26` |

Read from `/root/app_server/version` in the received firmware. The `app.afw` entry is recorded metadata, not a direct measurement of the currently installed MCU firmware.

| Property | Value |
| --- | --- |
| Case | okami-u100-plus/issue-09 |
| Installer base | ciccia-original-kernel23 |
| Component/native pair | okami-u100-plus-issue09-kernel23 |
| Kernel | Linux 4.14.14 #23 |
| App SHA-256 | `8e323cfe110e4aa78d680b34c6c26a4276ada7869d58f49de64c0440fa551f6c` |
| Navigation SHA-256 | `f793e93abb85a1a7b1cbe8cec1f53b2c6d9aac7c21c8fb3b956f460fe693f88c` |
| Wi-Fi executables | /root/bin |
| Wi-Fi library search | /root/lib:/lib:/usr/lib |
| Hardware identity | Model/case name identifies provenance; a shared executable is not proof of identical MCU, LiDAR or calibration. |

The received backup identifies the original firmware sample. It may already contain SSH bootstrap changes. Hashes identify exact bytes; private firmware images and device configuration are not distributed here.

| Firmware sample | Whole-image SHA-256 |
| --- | --- |
| Received original | `c580f13ce29ffe7c455ffb595f95ec327c7db1ad5eaba99aa94ee8884b555414` |

## 3. Flash layout and partition hashes

All offsets are from byte zero of the NOR image, with exclusive end addresses. Hashes below cover the **entire partition including padding**, not just the embedded filesystem or kernel.

| MTD | Region | Start | Size (hex / bytes) | End exclusive |
| --- | --- | --- | --- | --- |
| 0 | uboot | 0x0 | 0x50000 / 327680 | 0x50000 |
| 1 | dtb | 0x50000 | 0x10000 / 65536 | 0x60000 |
| 2 | kernel | 0x60000 | 0x300000 / 3145728 | 0x360000 |
| 3 | rootfs | 0x360000 | 0x800000 / 8388608 | 0xb60000 |
| 4 | data | 0xb60000 | 0x4a0000 / 4849664 | 0x1000000 |
| 5 | firmware | 0x1000000 | 0x1000000 / 16777216 | 0x2000000 |

The data JFFS2 supplies the overlay upper over SquashFS. The separate firmware JFFS2 is mounted at `/root/firmware/arobot`; active `/root` paths may be symlinks/bind mounts into it.

### Original partition inventory

| Region | Start | Size | SHA-256 |
| --- | --- | --- | --- |
| uboot | 0x0 | 0x50000 | `168160f18ce0437a18769a1e73a8b1b6b3845aee3dd1a050a4fc0d9aa54d0489` |
| dtb | 0x50000 | 0x10000 | `0ed7dd1f94706b4202101727c57a4f5a9c966559078c89f7f37ced7115ad3b3b` |
| kernel | 0x60000 | 0x300000 | `0e912343ba5e0ce27e302c3b98b0755540be6c503838d6bf8cca0633d2300d3c` |
| rootfs | 0x360000 | 0x800000 | `84f570dfc1bcdf115e7e009025861a5c2b0a72be6d6315b28a1828e50fcc065f` |
| data | 0xb60000 | 0x4a0000 | `a8fe2ce69401429476ec3371a070d0e92de9d2cfaff7bf9ce75a1e5d5af92614` |
| firmware | 0x1000000 | 0x1000000 | `0d14e81963d513360c52f289b2b0799a8c89ef4aa3c58d29d174779deaf460b5` |

## 4. Executables and component hashes

These are the installer’s reviewed expected hashes, with component overrides applied. They are acceptance inputs, not a new measurement of a running robot. Numeric calibration templates and explicit alternatives retain their own scope.

| Runtime path | Expected SHA-256 |
| --- | --- |
| /bin/busybox | `101dbf222f6ba88368242e9ce8f83ea90aa3b114772ac3ab70bb0a71c73cbccf` |
| /dev/mtd1 | `0ed7dd1f94706b4202101727c57a4f5a9c966559078c89f7f37ced7115ad3b3b` |
| /dev/mtd2 | `0e912343ba5e0ce27e302c3b98b0755540be6c503838d6bf8cca0633d2300d3c` |
| /dev/mtd3 | `84f570dfc1bcdf115e7e009025861a5c2b0a72be6d6315b28a1828e50fcc065f` |
| /etc/init.d/S70user | `dcfe47f7fda31f66bcef490719aff2eb9ac635bfd8a954162367e03acedad2d4` |
| /etc/inittab | `1fa0bd9865c42c44fa045f63abe7b91fe975180c94964ca32f02cb9f0e4a22b4` |
| /root/app_server/daemon | `4e14e5402705225964c977ce3b93b3fed0f0dcaab50f07767dc66cb468897177` |
| /root/app_server/wifi_app_server_grit | `8e323cfe110e4aa78d680b34c6c26a4276ada7869d58f49de64c0440fa551f6c` |
| /root/bin/hold380 | `8a5a2538c5b21b6916867b2ea4173d45b2a1d9fafbcc16e1f66eb37f7f536e58` |
| /root/bin/wpa_supplicant | `45b23ee81401f80def60690441d2afb0c18e8d2c27240452b938e1c1ee45f22c` |
| /root/etc/init.d/S50app | `07c8aa36ce74e8f8571eeac5c7002d3161f197ccc0b91ceafd79a079bc24699a` |
| /root/etc/init.d/S51hoslam | `1fda0aad6abfc488f6fce509569e902b32644c15676208c404fead5af176764d` |
| /root/etc/init.d/S60wifi | `5cf0aa6cceea02072b2c14884391372868c220caa230ecfb911455aa051d5af5` |
| /root/etc/init.d/S70yg | `4763d5eb69652f338f6abf29e92da90753893819b339ea3bf48414a864ea800d` |
| /root/etc/init.d/S99daemon | `c498883ebe9899479c2117f7594d3e11fcb07bf872d59dad5d40f7f7adc9795e` |
| /root/hoslam/demo_rplidar | `f793e93abb85a1a7b1cbe8cec1f53b2c6d9aac7c21c8fb3b956f460fe693f88c` |
| /root/lib/libnl.so.1 | `9ab8d584e5f3205f24dcaaed049a562183801741f22206650df5d43f3611cb53` |
| /root/modules/8189fs.ko | `04eb388d14a53145c7b00790519f084d472b1fee87811c8313b6bc418b9fe208` |
| /root/yg/ygclient | `ce73b4c04b012c7ea57d0e46b8bacd20ab4110596093205fa62cce86b5c77d39` |
| /usr/sbin/dropbear | `4384269322e256de64f34cbff3d3a9f08735f86e5a4a27daff3997ad3dcbff06` |

Normalized navigation calibration template SHA-256: `31b734aa1656672ef1f88f9840150fb1ac63e56d0633b7449bc021d026d13420`. Only the reviewed numeric fields may differ.

### Archived filesystem binary/library inventory

Paths retain the archive namespace (for example `/upper`); these are regular-file hashes from the firmware inventory, distinct from installer expectations. Symlink contents, private settings, maps and credentials are excluded. SquashFS files not present in this writable-tree inventory are not implied to be absent.

| Archived path | Bytes | SHA-256 |
| --- | --- | --- |
| /upper/root/app_server/daemon | 17096 | `4e14e5402705225964c977ce3b93b3fed0f0dcaab50f07767dc66cb468897177` |

Normalized calibration template: `31b734aa1656672ef1f88f9840150fb1ac63e56d0633b7449bc021d026d13420`. This is a separate acceptance rule, not permission to substitute an arbitrary script.

## 5. Process memory and address contracts

The host ABI is ARM32 little-endian. Hex offsets below are byte offsets. Integers are unsigned 32-bit unless marked otherwise; floats are IEEE-754 binary32. A process virtual address is not a NOR offset, a physical RAM address or an ELF file offset. SysV `long mtype` is outside the payload passed to `msgsnd`. Match `/proc/<pid>/exe` SHA-256 and process identity before using any address. Repeated snapshots and bounds checks are required; never call a native getter merely to inspect a cache.

| App object | Virtual address / size |
| --- | --- |
| Status cache | 0x4395c / 92 bytes |
| Initialization | 0x43e08 |
| Volume byte | 0x43a7e |
| Classified zone pointer | 0x43e28 |

App split configuration: initialized `0x43e08`, wall pointer `0x43e24`, polygon pointer `0x43e28`. Navigation passive pose/scan layout is not established; zero fields in the generic profile mean unsupported, not address zero to read.

Sources: [app profiles](../src/robot/src/zigma_app_profile.h), [navigation profiles](../src/robot/src/zigma_navigation_profile.h), [split configurations](../src/robot/src/zigma_robojet_zones.h). Addresses describe these hashes only; RAM, code entry addresses and structure offsets must remain labelled separately.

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
| Individual map deletion (original JSON family only) | 9 | `cmd:"del_local_map"`, `DelHismapIds`; not the RoboJet type27 protocol and not an Issue15/X-Style implementation |
| Map loading (original JSON family only) | 9 | `HisMapId`, `HisFilePath`; archive/import requirements remain variant-specific |

The original passive map channel is System V shared memory `ftok("/",3)`, 204800 bytes, attached read-only and compared across snapshots. The local IPC implementation is [zigma_local_ipc.c](../src/robot/src/zigma_local_ipc.c). Issue15/X-Style use the dedicated native-cache readers described here; stale generic shared memory is not a substitute. Local queue IDs and shared-memory IDs are allocated at runtime.

### Variant-specific geometry messages

App JSON contains `ProtocolVersion:"1.0"`, `cmd_origin:"app"`, flattened `forbidden_zone_x` and `forbidden_zone_y` arrays. App parser `0x1d4de` uses 32 bytes/quad; `0x1d588` negates Y; `0x1d506` sends navigation type6; `0x1cd3e` requests type16. Omit wall keys to preserve walls. No separate mop/vacuum class.

## 7. Maps, coordinates and persistence

Native relo v2 map preview/import and type-27 deletion/reset adapter implemented for the exact RoboJet pair. Passive navigation RAM pose and live scan are not established.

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

Features marked pending in the compatibility table have not been confirmed for this exact device and firmware. Map placement, command completion and persistence after reboot must not be inferred from successful dispatch or a readable cache. Missing addresses and command contracts remain unknown.

## 10. Technical references

- [Firmware catalogue](../installer/computer/known-firmware.json): exact firmware recognition rules.
- [App memory profiles](../src/robot/src/zigma_app_profile.h) and [navigation memory profiles](../src/robot/src/zigma_navigation_profile.h).
- [Map formats](../src/robot/src/zigma_map_v2.h), [map reader](../src/robot/src/zigma_maps.c) and [zone protocol](../src/robot/src/zigma_zones.c).

## 11. Additional protocol details

### App entry and archive contract

JSON dispatcher entry 0x25aac/0x25ab0 maps command 9 to Thumb handler 0x1c67c.
Both `HisMapId` and `HisFilePath` must be JSON strings. The ID is converted to
an integer. Omitting both fields requests the current map instead (navigation
type 0x16); supplying only an ID is not a proven activate-only shortcut.

At 0x1c6fe–0x1c714 the app executes, in order:

```
mv -f <HisFilePath> /tmp/tmp.tar.gz
gzip -d /tmp/tmp.tar.gz
tar -xf /tmp/tmp.tar -C /tmp
rm -f /tmp/tmp.tar
```

It then requires `/tmp/hoslam_map` to be readable and sends navigation message
0x18 via `send_msg_to_hoslam_app` (0x19480), with requested ID and that path.
The archive is consumed/moved, not retained. The existing generated single-file
tar.gz container is the right contract: its sole member is `hoslam_map`, holding
the complete original v2 file, without conversion to v6/v7 or a preview raster.
The path buffer is 128 bytes; use a short generated path with no shell syntax.
The app does not use each shell command's return value to decide success, so
exclusive empty temporary workspaces and subsequent native-result checks matter.

### Navigation dispatch, validation and activation

`app_ctrl_msg_receive_func` (0x27a718) dispatches type 0x18 at 0x27a852.
It tests `StateControl::OnStandby()` (0x28537c), otherwise returning result 5.
That predicate accepts its internal states 1, 2 and 4, but the receiver also
has a state-4 transition before dispatch. Do not equate those internal values
with app-cache state names or broaden UI idle guards without separate validation.

The accepted request calls `Relocation::setReEmployMap` (0x296078), storing ID
at +0xac8, filename string at +0xacc, and pending flag +0xac4. It signals worker
operation 14. The worker calls `reEmployMap` (0x29e4a8), which consumes the flag
and invokes `reEmploy` (0x29e1dc).

The actual import sequence is:

1. Require a nonzero requested ID.
2. Parse the extracted file with `MapFileInput::parse` (0x376610).
3. Require its embedded ID to equal the requested ID (0x29e25e–0x29e26c).
4. Copy it with `AmCopyFile` (0x2488e0) to `./MAP_<id>` (0x29e2b8).
   The native launcher runs navigation in `/root/hoslam`.
5. Invoke `MultipleMap::employ(id)` (0x37b8c0; call 0x29e390); its selected-ID
   store is at 0x37bdb4. Invoke `saveMapsFile` through 0x296278, which writes
   the `./maps` index through 0x37a4e8. Publish the current map ID via 0x296168.
6. Clear previous relocation info and call `loadFromMapFile` (0x298fa4), loading
   the decoded grid and saved restriction arrays (16-byte walls and 32-byte
   forbidden polygons), then update the room data path.
7. On success, notify reset/map refresh, invoke `SendBackupMapToMapWriter`
   (vtable +0xc0 -> 0x279f70), send saved restrictions to the app (0x27629c),
   and report the result. No second user-level activation command is needed
   on this route: import also selects and loads the map.

The destination MAP file can overwrite a map with the same ID. Restriction
content belongs to the imported map: do not promise to preserve newer current
no-go edits unless they were included in the saved copy. Back up current map,
colliding target and index/configuration before importing a map.

### Version 2 integrity

The parser branches on the version word at +4. Versions greater than 1 use
`AmCalcCheckSum` (0x247c34): it saves and clears the word at +0x98, then compares
the sum of file bytes. Version 2 follows that path and the existing v2 layout:
header ID at +0x14, data blocks beginning with a length at +0x9c, including the
protobuf grid and saved restrictions. This does not justify accepting arbitrary
future versions or malformed lengths. Keep the adapter's bounded v2 decoder.

### Completion and errors

Navigation reports message 0x19 via 0x25eff4. App handler 0x2039c logs
`send set map result: %d` and emits `SetHistMap: 1` only for result 0;
nonzero results produce `SetHistMap: 0`. On success the app also requests
navigation updates 0x29 and 0x2b.

| Result | Observed code branch |
|---|---|
| 0 | Completed import path |
| 1 | Requested ID is zero (also wrapper default before an import runs) |
| 2 | Embedded ID differs from requested ID |
| 3 | Native file parsing/validation failed |
| 4 | Copy to MAP_<id> failed |
| 5 | Receiver's standby predicate rejects the request |

An accepted local queue send is not completion. In addition, `reEmploy` does
not propagate every later selection/index-save return value as a new error.
Verify a new result log, active ID, actual MAP/index content and map/restriction
readback; result 0 alone does not prove durable activation or physical relocation.

### Binary findings

The app compares `WorkStatus` with `ClearMap` at 0x1cef8, refuses movement
and repeated requests within three seconds, then builds command bytes 0x2b/1.
It does not contain the `del_local_map` / `DelHismapIds` JSON interface used by
other variants. Merely enabling the generic JSON writer would not implement
saved-map deletion.

Navigation creates the app-control queue using `ftok("/",14)` at 0x27a73a.
Its dispatcher selects message type 27 at 0x27a85e and loads the target ID
at 0x27b06e from stack+0x50; the received message starts at stack+0x48.
Thus the ARM wire layout is mtype, length, target ID. The adapter sends a
4096-byte zero-filled payload with uint32 length 8 and uint32 nonzero ID.
No foreign executable offsets or JSON deletion assumptions are reused.

The handler calls `Relocation::localMapDelete` (0x29e630). For a saved,
inactive map it calls `MultipleMap::remove` (0x37b1ec) and refreshes map data.
For the selected map it checks native state via 0x28537c (states 1, 2 or 4),
then runs the active reset branch at 0x27b53c. The removal routine removes the
map record/file; the active path also relinquishes the selected map and resets
related navigation state. Zero ID is rejected by this executable and by our
adapter; bulk deletion is never requested.

### Integration

Both actions use this reviewed navigation operation. Saved-map deletion requires
a different ID from the active map; clear/reset requires the exact active ID and
the existing CLEAR confirmation. Existing revision, optional-backup and idle/error
checks remain. A required backup must match the source revision before dispatch.
The exact app/navigation pair and active ID are checked again before sending;
the queue receiver must belong to that navigation process (including its threads).
No map files are unlinked directly by Zigma Free, and no native binary is patched.

A successful queue send means dispatched, not completed. Refresh must establish
the resulting catalog/ID/map state. The web retains its reset-pending behavior;
no cleaning is started automatically. Native standby rejection or a stalled queue
can still prevent completion, so requests must not be repeated automatically.
