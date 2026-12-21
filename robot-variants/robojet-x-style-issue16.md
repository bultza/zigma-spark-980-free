# robojet-x-style — Issue 16

[All robot variants](README.md) · Documentation snapshot: 2026-11-29 · Firmware identity: `robojet-x-style-issue16-kernel23`

## 1. Summary and compatibility

Linux 4.14.14 **#23**, **overlay** flash layout, **xstyle** native protocol family. Saved relo v4 is preview-only. Active raster and 5-cm cleaning trajectory have a separate adapter. Active heading/pose producer, saved-to-active registration and relo4 restore remain unimplemented.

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
| Saved-map preview | Implemented | Saved relo v4 is preview-only. Active raster and 5-cm cleaning trajectory have a separate adapter. Active heading/pose producer, saved-to-active registration and relo4 restore remain unimplemented. |
| Map restore | Not implemented for relo0/1/4 | Requires native import contract; see the map format and native import requirements. |
| Native individual map deletion | Not implemented | Protected-library deletion is a different operation. |
| No-go polygons | Implemented | Readback does not prove persistence or physical avoidance. |
| Separate no-vacuum / no-mop | Not implemented | Legacy split format has no restriction class. |
| Virtual-wall editing | Implemented | Do not infer wall writing from polygon support. |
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
| `app_server` (`wifi_app_server_grit`) | `2.1.11` |
| `app.afw` (recorded MCU firmware version) | `4.01.08` |

Read from `/root/app_server/version` in the received firmware. The `app.afw` entry is recorded metadata, not a direct measurement of the currently installed MCU firmware.

| Property | Value |
| --- | --- |
| Case | robojet-x-style/issue-16 |
| Installer base | ciccia-original-kernel23 |
| Component/native pair | robojet-x-style-issue16-kernel23 |
| Kernel | Linux 4.14.14 #23 |
| App SHA-256 | `c825795178830ba5097d40c26d9ca0cea37b4b5f3a4b11b582fbb6b4058bb1b6` |
| Navigation SHA-256 | `dc9fb51d8858cdd83856faf0ab889edb588c0ded3a39f6b70b27aafbe4fcfade` |
| Wi-Fi executables | /root/bin |
| Wi-Fi library search | /root/lib:/lib:/usr/lib |
| Hardware identity | Model/case name identifies provenance; a shared executable is not proof of identical MCU, LiDAR or calibration. |

The received backup identifies the original firmware sample. It may already contain SSH bootstrap changes. Hashes identify exact bytes; private firmware images and device configuration are not distributed here.

| Firmware sample | Whole-image SHA-256 |
| --- | --- |
| Received original | `f3f61df7bf857562c8ae7bb922b03d05ef9ba6e5c0e4f4517ceced62b7befc23` |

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
| data | 0xb60000 | 0x4a0000 | `dbd99ddbcff7e08fc56715beb6d020a6f6e057c0fe145fb608877609a0e08354` |
| firmware | 0x1000000 | 0x1000000 | `03733163d0f96bb88b6fd4ebcecf0d8946f5d6a701bfca1d977caddd8b9e8c5c` |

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
| /root/app_server/daemon | `6af2edd1f967e049cf2ea096dd4b19118d67072ff110ab43e2d323c2aa396107` |
| /root/app_server/wifi_app_server_grit | `c825795178830ba5097d40c26d9ca0cea37b4b5f3a4b11b582fbb6b4058bb1b6` |
| /root/bin/hold380 | `8a5a2538c5b21b6916867b2ea4173d45b2a1d9fafbcc16e1f66eb37f7f536e58` |
| /root/bin/wpa_supplicant | `45b23ee81401f80def60690441d2afb0c18e8d2c27240452b938e1c1ee45f22c` |
| /root/etc/init.d/S50app | `07c8aa36ce74e8f8571eeac5c7002d3161f197ccc0b91ceafd79a079bc24699a` |
| /root/etc/init.d/S51hoslam | `043a67744b8c2fc0cdec94c022997961d3535b698e52fc8b577562ebd899e8de` |
| /root/etc/init.d/S60wifi | `5cf0aa6cceea02072b2c14884391372868c220caa230ecfb911455aa051d5af5` |
| /root/etc/init.d/S70yg | `4763d5eb69652f338f6abf29e92da90753893819b339ea3bf48414a864ea800d` |
| /root/etc/init.d/S99daemon | `8996c8426d0c86b6ac0868a5bc037419bf612914961619fcc83b57788cd38841` |
| /root/hoslam/demo_rplidar | `dc9fb51d8858cdd83856faf0ab889edb588c0ded3a39f6b70b27aafbe4fcfade` |
| /root/lib/libnl.so.1 | `9ab8d584e5f3205f24dcaaed049a562183801741f22206650df5d43f3611cb53` |
| /root/modules/8189fs.ko | `04eb388d14a53145c7b00790519f084d472b1fee87811c8313b6bc418b9fe208` |
| /root/yg/ygclient | `cac314d837606282d9afc012fde31b89ea9a58cf5370420da0e984059ff78615` |
| /usr/sbin/dropbear | `4384269322e256de64f34cbff3d3a9f08735f86e5a4a27daff3997ad3dcbff06` |

Normalized navigation calibration template SHA-256: `00302fe847aba66a83fa1c6e622ca309e50b045419a9bfde6bac5abb39208360`. Only the reviewed numeric fields may differ.

### Archived filesystem binary/library inventory

Paths retain the archive namespace (for example `/upper`); these are regular-file hashes from the firmware inventory, distinct from installer expectations. Symlink contents, private settings, maps and credentials are excluded. SquashFS files not present in this writable-tree inventory are not implied to be absent.

| Archived path | Bytes | SHA-256 |
| --- | --- | --- |
| /upper/root/app_server/daemon | 17112 | `6af2edd1f967e049cf2ea096dd4b19118d67072ff110ab43e2d323c2aa396107` |
| /upper/root/app_server/ulog_transfer | 28324 | `fb929e4a0a6e1f762e88fc34f6ede9814bac9cc81150b514360fa2f64789ad01` |
| /upper/root/bin/uart_log_set | 1342 | `6ec2f4a4f9ca1004eae42aa7b06d8e542c39111fcf7032660a6d05f54b9940a9` |
| /upper/root/bin/usb_log_set | 4075 | `50893b8bd7d8d195b7163f0810658cb128891b166d8cfff2dfcad0942ca4a197` |

Normalized calibration template: `00302fe847aba66a83fa1c6e622ca309e50b045419a9bfde6bac5abb39208360`. This is a separate acceptance rule, not permission to substitute an arbitrary script.

## 5. Process memory and address contracts

The host ABI is ARM32 little-endian. Hex offsets below are byte offsets. Integers are unsigned 32-bit unless marked otherwise; floats are IEEE-754 binary32. A process virtual address is not a NOR offset, a physical RAM address or an ELF file offset. SysV `long mtype` is outside the payload passed to `msgsnd`. Match `/proc/<pid>/exe` SHA-256 and process identity before using any address. Repeated snapshots and bounds checks are required; never call a native getter merely to inspect a cache.

Active map guard `0x61e774`, object `0x61e780+0x5a4`; raster vector +24, origin +44/+48, dimensions +52/+56, resolution +60. Trajectory `0x629328`, publisher pose words `0x629340` (producer semantics incomplete). Relocation guard `0x61b768`, object `0x61b770`, map-valid +0x569, result-valid +0x56a, X/Y +0x56c/+0x570, angle +0x574, correction +0x580. MultipleMap guard `0x6299e8`, object `0x6299ec`, logical ID +0x44. Split config wall/polygon pointers `0x45e44/0x45e48`; no fabricated initialization flag. App status offsets +0 state, +4 fan, +8 water, +12 battery, +16 continue, +20 YMop, +24 DND, +28 ridge, +32 cliff, +36 area, +40 time, +44 error.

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

Navigation mtype5 walls and mtype6 polygons: u32 size `8+16*N` / `8+32*N`, u32 count, float pairs, native Y inverted, units 5 cm. Always 4096 zero-padded payload bytes. Then send type16 for type17 readback. App encoders `0x1cbb4/0x1cea0`, navigation handlers `0x71240/0x710de`, sender `0x19aec`. Direct navigation avoids the optimistic app JSON cache. Walls/polygons are separate sends, not an atomic transaction; no class field.

## 7. Maps, coordinates and persistence

Saved relo v4 is preview-only. Active raster and 5-cm cleaning trajectory have a separate adapter. Active heading/pose producer, saved-to-active registration and relo4 restore remain unimplemented.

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
Active cache: 68-byte metadata with a C++ vector of one-byte raster cells at +24; vector layout is start/end/capacity (three 32-bit pointers). Cells `<120` map to display 1, `120..129` to 3, `>=130` to 0. Trajectory has float X/Y pairs and a separate byte-type vector. App projection is `grid_x=origin_x-world_y/resolution`, `grid_y=origin_y-world_x/resolution`. X-Style origin preserves tenths; trajectory alignment is established only at 0.05 m resolution. Active heading remains unknown. Measurement time remains unknown; saved-file alignment is not inferred from reference equality.

## 8. Boot, hardware and timezone

Wi-Fi executables: `/root/bin`; library path: `/root/lib:/lib:/usr/lib`. Startup scripts, driver and calibration hashes are in section 4. Use the driver, LiDAR model and calibration belonging to this firmware and device.

Timezone audit must inspect `/etc/profile`, login/startup scripts, `TZ`, `/etc/localtime` and `/root/etc/localtime`, then separately compare UTC, SSH, selected web zone, cron, native processes and log timestamps after an authorized boot. An offline Asia/Shanghai file does not prove the effective process zone. Do not offset UTC to compensate. RoboJet mismatch was recorded; Ciccio/Caccamora checks were consistent. For this exact image, unrecorded runtime checks remain pending.

## 9. Known limitations

Saved relo4 maps can be previewed but cannot be restored. Active raster and 5-cm trajectory reading, no-go polygons, virtual-wall readback and cleaning statistics are implemented. Area is in square metres and time in minutes. Active position/heading, saved-to-active map alignment, physical arrival, exclusion behavior and persistence after reboot remain unconfirmed or unsupported as indicated in the compatibility table.

## 10. Technical references

- [Firmware catalogue](../installer/computer/known-firmware.json): exact firmware recognition rules.
- [App memory profiles](../src/robot/src/zigma_app_profile.h) and [navigation memory profiles](../src/robot/src/zigma_navigation_profile.h).
- [Map formats](../src/robot/src/zigma_map_v2.h), [map reader](../src/robot/src/zigma_maps.c) and [zone protocol](../src/robot/src/zigma_zones.c).

## 11. Additional protocol details

### Status and statistics

`get_system_info` at `0x17644` copies 92 bytes from `0x45964`; `recv_packet` at `0x177a2` builds the cache. Initialization is at `0x45e24`; volume getter `0x1a264` reads `0x45a8a`. Read initialization, compare two copies and validate field ranges. The cache's read time is not the measurement time.

App fields +36/+40 are serialized as `CleanArea`/`CleanTime`. In the exact `ygclient` listed in section 4, conversion at `0x728d4` multiplies time by 60 before serialization as seconds at `0x72330`; area is serialized as square metres at `0x72374`. The native cache therefore carries square metres and minutes.

### Native map publication

CommVSLAM getter `0x6ca6c` and setter `0x6cbb4` agree on the map structure in section 5. The getter consumes the update flag at object +`0x5e8`; this is not persistent map validity and a passive reader must not clear it.

Typed message4 writer `0x52a08` emits a 16-byte envelope, 12-byte pose and 12-byte point records. The producer and meaning of all pose words remain unknown. App cleaning-trajectory conversion swaps and negates both axes; navigation-route conversion keeps axes and negates Y. They cannot share an assumed raster transform.

### Control and coordinate handling

Native type1 handler `0x70e0c` uses RPC `0x404f/0x4050` and polling routine `0x6b760`. An IPC send or RPC response does not by itself establish physical completion.

The app parses `goto_point` as two numeric integer fields, converts to floats, negates Y and constructs group2/opcode `0x20`. The rectangle receiver at `0x70a04` loads `0.05` from `0x70cd8`, establishing 5-cm control units. Native parsers also exist for room selection, split/merge and room policies; parser presence alone does not establish a complete public feature.

### Relocation and saved maps

Relocation getter `0x9b28c` requires object +`0x56a` and returns X/Y with wrapped angle plus correction. Its frame is separate from the active raster. MultipleMap publishes its employer reference through `0x9aad4`, singleton `0x9a970` and getter `0x1478f4`. Reference equality does not prove spatial alignment.

The relo4 writer at `0x9b598` produces the six-block format in section 7. Its three opaque relocation blocks prevent treating a decoded preview as a supported restore image.
