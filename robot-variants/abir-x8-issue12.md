# abir-x8 — Issue 12

[All robot variants](README.md) · Original firmware inventory: 2026-11-29 · Capability review: 2026-12-21 · Firmware identity: `abir-x8-issue12-kernel20`

## 1. Summary and compatibility

Linux 4.14.14 **#20**, **direct** flash layout, **robojet** native protocol family. Native relo v2 map preview/import and type-27 deletion/reset adapter implemented for the exact RoboJet pair. Passive navigation RAM pose and live scan are not established.

**Status key:** `Implemented` has evidence on this exact device or firmware case; `Implemented not verified` has a reviewed software adapter without a confirmed result on this case; `Not implemented` has no enabled adapter. A shared executable or QEMU result does not transfer physical validation.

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
| Separate no-vacuum / no-mop | Not implemented | This native zone format does not expose both restriction classes. |
| Virtual-wall editing | Not implemented | No wall-writing adapter for this native pair. |
| Room query / split / merge | Implemented not verified | Exact app/navigation pair supported; a changed room snapshot and physical edit/save remain unverified. |
| Live LiDAR | Not implemented | No validated live scan reader for this navigation build. |
| Active pose / heading | Not implemented | No validated passive pose/heading RAM contract for this navigation build. |
| Go-to / rectangle cleaning | Implemented not verified | Dispatch is supported; command completion on this hardware is separate. |
| Arrival at destination confirmed | Not implemented | No validated fresh pose contract for arrival confirmation. |
| Manual drive / held directions | Not implemented | No enabled manual-control profile for this target. |
| Absolute heading command | Not implemented | `setheadingblock` refuses dispatch. |
| Cold boot / original hardware | Implemented not verified | Physical cold boot with this software has not been established here. |

## 2. Identity and provenance

### Rootfs `/version`

`2b8a8b4b0 2020.06.09 14:18:39`. The supplied Issue12 NOR has erased JFFS2 data, but its intact rootfs partition has SHA-256 `48345cb4721ed905ad2e9613730e9b38088d14156ea83a15eb99b09816194243`. Its `/version` value shown here was read directly from that supplied rootfs. This is base-image build metadata, not an installation date or a measurement of the app, voice pack or MCU firmware.

### Factory app and AFW versions

| Field | Value |
| --- | --- |
| `app_server` (`wifi_app_server_grit`) | `3.0.9` |
| `app.afw` (recorded MCU firmware version) | `4.00.26` |

These values come from the contributor-supplied `root-version.txt`. The supplied Issue12 NOR has erased application data, so byte identity with its omitted `/root/app_server/version` is unverified. The `app.afw` value is not a direct MCU measurement.

| Property | Value |
| --- | --- |
| Case | abir-x8/issue-12 |
| Installer base | ciccio-original-kernel20 |
| Component/native pair | abir-x8-issue12-kernel20 |
| Kernel | Linux 4.14.14 #20 |
| App SHA-256 | `8e323cfe110e4aa78d680b34c6c26a4276ada7869d58f49de64c0440fa551f6c` |
| Navigation SHA-256 | `f793e93abb85a1a7b1cbe8cec1f53b2c6d9aac7c21c8fb3b956f460fe693f88c` |
| Wi-Fi executables | /root/bin |
| Wi-Fi library search | /root/lib:/lib:/usr/lib |
| Hardware identity | Model/case name identifies provenance; a shared executable is not proof of identical MCU, LiDAR or calibration. |

The contributor supplied a sanitized 32 MiB NOR with its JFFS2 data partition
erased, plus separate vendor binaries and version text. The NOR identifies
the base partitions but cannot establish the active application tree, maps,
settings or calibration. Its SHA-256 is
`c3e4eb772b1eadb4c8ee9319e7cbdfa375ac3a5a4f676e030fa843385b9c3283`.
The image and separate files remain private.

## 3. Flash layout and partition hashes

All offsets are from byte zero of the NOR image, with exclusive end addresses. Hashes below cover the **entire partition including padding**, not just the embedded filesystem or kernel.

| MTD | Region | Start | Size (hex / bytes) | End exclusive |
| --- | --- | --- | --- | --- |
| 0 | uboot | 0x0 | 0x100000 / 1048576 | 0x100000 |
| 1 | dtb | 0x100000 | 0x10000 / 65536 | 0x110000 |
| 2 | kernel | 0x110000 | 0x300000 / 3145728 | 0x410000 |
| 3 | rootfs | 0x410000 | 0x600000 / 6291456 | 0xa10000 |
| 4 | data | 0xa10000 | 0x15f0000 / 23003136 | 0x2000000 |

Data is mounted at `/root`; vendor executables live in this writable JFFS2 tree.

### Supplied sanitized NOR partition inventory

| MTD | Region | Start | Size | SHA-256 |
| --- | --- | --- | --- | --- |
| 0 | uboot | `0x0` | `0x100000` | `2fa15f30a1f564e2f5840e621c9493239a9ff8e2728883e7eac59fc63833a03b` |
| 1 | dtb | `0x100000` | `0x10000` | `c8189701d5e4959d7f2c2e812e655d998cf06dd6988112e7483fdd8636ec82c4` |
| 2 | kernel | `0x110000` | `0x300000` | `b23dbe53462d4fa306d1e261c1a6909ce4787873d169bf01a7fe9064cde8da12` |
| 3 | rootfs | `0x410000` | `0x600000` | `48345cb4721ed905ad2e9613730e9b38088d14156ea83a15eb99b09816194243` |
| 4 | erased data | `0xa10000` | `0x15f0000` | `513aad96264538aa618cd7144e857fcd441cf123d11c4bd903a3a63b7a0e1dd7` |

The final partition is entirely `0xff`. Its hash records the sanitized image,
not an operational robot's writable data. The expected runtime-file hashes
below come from the separate contributor files and catalogue, not this
erased partition.

## 4. Executables and component hashes

These are the installer’s reviewed expected hashes, with component overrides applied. They are acceptance inputs, not a new measurement of a running robot. Numeric calibration templates and explicit alternatives retain their own scope.

| Runtime path | Expected SHA-256 |
| --- | --- |
| /bin/busybox | `101dbf222f6ba88368242e9ce8f83ea90aa3b114772ac3ab70bb0a71c73cbccf` |
| /dev/mtd1 | `c8189701d5e4959d7f2c2e812e655d998cf06dd6988112e7483fdd8636ec82c4` |
| /dev/mtd2 | `b23dbe53462d4fa306d1e261c1a6909ce4787873d169bf01a7fe9064cde8da12` |
| /dev/mtd3 | `48345cb4721ed905ad2e9613730e9b38088d14156ea83a15eb99b09816194243` |
| /etc/init.d/S70user | `dcfe47f7fda31f66bcef490719aff2eb9ac635bfd8a954162367e03acedad2d4` |
| /etc/inittab | `1fa0bd9865c42c44fa045f63abe7b91fe975180c94964ca32f02cb9f0e4a22b4` |
| /root/app_server/daemon | `4e14e5402705225964c977ce3b93b3fed0f0dcaab50f07767dc66cb468897177` |
| /root/app_server/wifi_app_server_grit | `8e323cfe110e4aa78d680b34c6c26a4276ada7869d58f49de64c0440fa551f6c` |
| /root/bin/hold380 | `8a5a2538c5b21b6916867b2ea4173d45b2a1d9fafbcc16e1f66eb37f7f536e58` |
| /root/bin/hostapd | `63e649d3b10485ec9f30607871a33b95fe3277c5884e62031f2d8ba5ce88e7da` |
| /root/bin/wpa_cli | `0d58624f8745381405e98b159b15154b77fe8155e98e592647140e9112228abe` |
| /root/bin/wpa_supplicant | `f1c4e8601aca30983458b432bdaee106c17eb51b6af68b1ec4a613f59ccb7752` |
| /root/etc/init.d/S50app | `d1cb4da37406e17ca3f5bc67c97bac1ba146efe8007e2955521c36da811a0547` |
| /root/etc/init.d/S51hoslam | `6849b146f24fa79180a50aa41c78b50f2315a094a30d5d07864cea82ed13f944` |
| /root/etc/init.d/S60wifi | `5cf0aa6cceea02072b2c14884391372868c220caa230ecfb911455aa051d5af5` |
| /root/etc/init.d/S70yg | `1c7b3f64b4866358f4b2676b8ec05cd4d0c5e2d7e99544d343edfa1abc362e66` |
| /root/etc/init.d/S99daemon | `c498883ebe9899479c2117f7594d3e11fcb07bf872d59dad5d40f7f7adc9795e` |
| /root/etc/udhcpc.script | `7f9428aae1e5f35592b21e418c3d366cc91c7c6e58e07a02771d929f1a0f8a7a` |
| /root/hoslam/demo_rplidar | `f793e93abb85a1a7b1cbe8cec1f53b2c6d9aac7c21c8fb3b956f460fe693f88c` |
| /root/lib/libnl.so.1 | `9ab8d584e5f3205f24dcaaed049a562183801741f22206650df5d43f3611cb53` |
| /root/modules/8189fs.ko | `04eb388d14a53145c7b00790519f084d472b1fee87811c8313b6bc418b9fe208` |
| /root/yg/ygclient | `ce73b4c04b012c7ea57d0e46b8bacd20ab4110596093205fa62cce86b5c77d39` |
| /usr/sbin/dropbear | `4384269322e256de64f34cbff3d3a9f08735f86e5a4a27daff3997ad3dcbff06` |

Normalized navigation calibration template SHA-256: `317847c0c71912c8db075a1af2bf22e61632768507c8a978243a9bfdbab73306`. Only the reviewed numeric fields may differ.

Normalized calibration template: `317847c0c71912c8db075a1af2bf22e61632768507c8a978243a9bfdbab73306`. This is a separate acceptance rule, not permission to substitute an arbitrary script.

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

Capabilities marked `Implemented not verified` still need a result on this exact device or firmware case. Map placement, command completion and persistence after reboot must not be inferred from successful dispatch or a readable cache. Missing addresses and command contracts remain unknown.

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
