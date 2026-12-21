# Zigma Spark 980 — UART sample 2026-12-12

[All robot variants](README.md) · Source support added 2026-12-13 · Capability review: 2026-12-21 · Installer component profile `zigma-uart-20261212`

## 1. Summary and compatibility

The app is V3.0.6 (22/11/8), navigation embeds 4.6.20.1 (2022-11-24), and
the kernel is Linux 4.14.14 #34. The flash uses the 4 MiB rootfs / 20 MiB
firmware overlay geometry. This component profile belongs to
`spark980-fw4556-overlay20` and preserves the sample's native binaries and radio module.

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
| Manual drive / held directions | Implemented not verified | Exact native profile exists; physical movement on this target is unverified. |
| Absolute heading command | Not implemented | `setheadingblock` refuses dispatch. |
| Cold boot / original hardware | Implemented not verified | Physical cold boot with this software has not been established here. |

These are source capabilities. Physical memory reads confirmed the idle/on-dock
layout. Cleaning, motion, localization, map persistence and complete local-mode
operation remain untested on this hardware.

## 2. Identity and provenance

### Rootfs `/version`

`f51e90cb5 2021.10.21 09:17:33 4.14.202.A.H`. The `/version` file was read directly from the rootfs partition of the received NOR image. This is base-image build metadata, not an installation date or a measurement of the app, voice pack or MCU firmware.

### Factory app and AFW versions

| Field | Value |
| --- | --- |
| `app_server` (`wifi_app_server_grit`) | `V3.0.6 22/11/8` |
| `app.afw` (recorded MCU firmware version) | `4.05.50` |

Read from `/root/app_server/version` in the received firmware. The `app.afw` entry is recorded metadata, not a direct measurement of the currently installed MCU firmware.


The sample was acquired through UART on 2026-12-12. Its original NOR and device
configuration remain private. Runtime SHA256 checks on 2026-12-13 matched the
archived app, navigation and cloud client. The profile name identifies this sample.

## 3. Flash layout and partition hashes

| Partition | Offset | Size |
| --- | --- | --- |
| uboot | `0x0` | `0x50000` |
| dtb | `0x50000` | `0x10000` |
| kernel | `0x60000` | `0x300000` |
| rootfs | `0x360000` | `0x400000` |
| data | `0x760000` | `0x4a0000` |
| firmware | `0xc00000` | `0x1400000` |

DTB, kernel and rootfs hashes match the FW4.5.56 base. Complete required hashes
are recorded in `installer/computer/known-firmware.json`.

The received 32 MiB NOR has SHA-256 `2f9afc9d029d6edb3792095982391d880744dacb12a8fceb4060d12a4d0d2d64`. Complete partition hashes below include padding; the data and firmware partitions describe this capture, not every robot with this profile.

| MTD | Region | Start | Size | SHA-256 |
| --- | --- | --- | --- | --- |
| 0 | uboot | `0x0` | `0x50000` | `96ba40449e9f3edcce5be40bd1b19511ce12236b8579097d6cc0b1e17156faa8` |
| 1 | dtb | `0x50000` | `0x10000` | `652c14660784553f295bf7190e81725a2ea7c50ea30a2ad3dd284b5d025b7521` |
| 2 | kernel | `0x60000` | `0x300000` | `8b7e32c3cdfc1e7487249ba95a454df9867747a7c0c7c2018b614355c3ef7b8a` |
| 3 | rootfs | `0x360000` | `0x400000` | `b3e2dc6afc1a57ab13dd1dafff74e158b6d0cfb280c7bbee40d3a7f01e271efc` |
| 4 | data | `0x760000` | `0x4a0000` | `071e2c732176ebb0acd10d563b1873dcda71b9f3d9f2f47343a8ac83444b4b31` |
| 5 | firmware | `0xc00000` | `0x1400000` | `1cf5b717199b586315eee282197f95acef53420db764db2a89e6c17335bac5f3` |

## 4. Executables and component hashes

The installer checks these exact paths for this component profile. They are archive and catalogue hashes, not measurements of a running process.

| Runtime path | Expected SHA-256 |
| --- | --- |
| `/bin/busybox` | `101dbf222f6ba88368242e9ce8f83ea90aa3b114772ac3ab70bb0a71c73cbccf` |
| `/dev/mtd1` | `652c14660784553f295bf7190e81725a2ea7c50ea30a2ad3dd284b5d025b7521` |
| `/dev/mtd2` | `8b7e32c3cdfc1e7487249ba95a454df9867747a7c0c7c2018b614355c3ef7b8a` |
| `/dev/mtd3` | `b3e2dc6afc1a57ab13dd1dafff74e158b6d0cfb280c7bbee40d3a7f01e271efc` |
| `/etc/init.d/S70user` | `dcfe47f7fda31f66bcef490719aff2eb9ac635bfd8a954162367e03acedad2d4` |
| `/etc/inittab` | `1fa0bd9865c42c44fa045f63abe7b91fe975180c94964ca32f02cb9f0e4a22b4` |
| `/root/app_server/daemon` | `2f542c25fa1ae967b796467f3bb99f6f75f889b674bf6fe8d1c7f82ea191306e` |
| `/root/app_server/wifi_app_server_grit` | `ce4c823597b34578bbdd4f95510e2a65c53cbc802cf285f2815fc97a7326f7fc` |
| `/root/bin/hold380` | `8a5a2538c5b21b6916867b2ea4173d45b2a1d9fafbcc16e1f66eb37f7f536e58` |
| `/root/bin/wpa_supplicant` | `45b23ee81401f80def60690441d2afb0c18e8d2c27240452b938e1c1ee45f22c` |
| `/root/etc/init.d/S35prepare` | `45978edb827d6d9a6599e0a7623e2a436af5b1a8e88d80de269ce2c1770331d5` |
| `/root/etc/init.d/S50app` | `756e79e9c201c1eb8c55cd6e26a26faa0dc5885a4d4b5193f10f74895a66592e` |
| `/root/etc/init.d/S51hoslam` | `61a22d248bda8291b20fc6222d217de75e395765f3b8b8459f428953e2ab6ab1` |
| `/root/etc/init.d/S60wifi` | `caec448ba14a2849218f900e6dbca87000e7a6ce79e2b3253ee251c9644a450f` |
| `/root/etc/init.d/S70yg` | `f35a6e787454ff4f9470f60fd23dd56c91841654f83b14b6f9f107dc5491735e` |
| `/root/etc/init.d/S99daemon` | `de2d94a390b0f1bffda89f51d2a65b1c0a2b0b485c29cb0c5d55103d22838576` |
| `/root/firmware/arobot/modules/8723ds.ko` | `bd589f6fd3996bde9d6eec386d2267970412244628ffbcfc09470e11c4e83158` |
| `/root/hoslam/demo_rplidar` | `188bef9d3b7a22d93c4a6b2df414fac94441139806e850cb41a1cc8bd14d8607` |
| `/root/lib/libnl.so.1` | `5286469bf4c3720c1126c2b54f6a0f2e648b7dc738ef91fffeb1edae488ad08f` |
| `/root/yg/ygclient` | `6f9a7e1aa2ef30e7c277bdc4ae47ff9f7e04546dbd1c1210afe5cc224aef26cd` |
| `/usr/sbin/dropbear` | `4384269322e256de64f34cbff3d3a9f08735f86e5a4a27daff3997ad3dcbff06` |

Service activation requires the exact app/navigation pair. The startup template
check accepts reviewed numeric calibration differences while preserving device values.

## 5. Process memory and address contracts

| App field | Address |
| --- | --- |
| 100-byte report | `0x4998c` |
| Initialization flag | `0x4a8a4` |
| Independent work state | `0x49a14` |
| Volume byte | `0x49ada` |
| Classified-zone pointer | `0x4a8d0` |
| Map ID | `0x49fd8` |
| Remote-control timer flag | `0x49770` |

Navigation singleton slot `0x4c6b1c` points to `0x4ddb80`, whose vtable is
`0x4bd4d0`. The 360-float scan begins at object+`0x14`, pose flags/block at
object+`0x11b8`, and geometry block at object+`0xe60`. Readers double-read
snapshots and validate object identity, dimensions, finite coordinates and flags.

The app report may contain synthetic state 70. The separate work-state cache is
used to normalize the current state. Reading either cache retains freshness semantics.

## 6. Communications and command formats

App JSON commands use queue `ftok("/", 1)` with a 4096-byte body. The app forwards
navigation messages through queue `ftok("/", 14)`. Rectangle messages contain
length, count and 16 bytes per rectangle. Classified polygons contain 36 bytes
per record. Native type 16 requests zone configuration readback.

| Operation | Reviewed exact-pair route | Remaining verification |
| --- | --- | --- |
| Clean / pause / dock / fan / water | Native command and app settings adapters | Physical command completion on this robot. |
| Up to five cleaning rectangles | `PlanningRect` JSON arrays contain four corners per area; app counts and forwards the rectangles in one session | Five-area route completion. |
| Classified no-go polygons | App JSON route, class word plus four float coordinate pairs per 36-byte record | Persistence and physical avoidance. |
| Virtual walls | `laser_wall_line_x/y` app JSON route for this exact app/navigation pair | Fresh wall readback and physical enforcement. |
| Room query / split / merge | App type-11 JSON route with exact-pair native response correlation | Changed room snapshot and native save. |
| Held manual control | Exact timer, event queue, joystick and deadman profile in section 11 | Physical movement and safe release. |

The app's individual-deletion logging defect also exists in this build. Saved
inactive-map deletion uses the reviewed navigation type-27 frame, with the
nonzero target ID at payload+4. Existing active-map and explicit-confirmation
checks apply. ClearMap uses the app route.

## 7. Maps, coordinates and persistence

The app map getter is `0x22abc`, with cache base `0x49f90` and map ID at +`0x48`.
Navigation's map object has four vector members before the scalar geometry.
Pose conversion uses the reviewed origin, dimensions and resolution fields.
Runtime localization flags were unset during the physical read-only check, with
map ID zero. A valid map and pose are required before spatial overlays are available.
The saved-map parser validates file size, checksum and native map ID before
decoding `relo`/`GRID` content. Preview, native import, active-map clear and
individual deletion are separate operations. No saved map from this sample
was round-tripped, and a readable cache is not proof of persistent map edits.
The exact-pair [room and wall review](../docs/notes/ROOM_WALL_VARIANT_REVIEW.md)
documents native parsing and the limits of its QEMU checks.

## 8. Boot, hardware and timezone

Native startup uses `camsense`, lidar power GPIO 34 and RTL8723DS. Hardware
calibration values remain device-specific. Wi-Fi executables live under
`/root/bin`, with library search `/root/lib:/lib:/usr/lib`.

An original-backed QEMU boot completed without panic using the laboratory's
Ciccia #23 kernel/DTB, hwsim and finite MCU replay. This checks userspace startup
under that laboratory environment. The device's own #34 kernel was observed
through read-only SSH. Saved localtime selects Asia/Shanghai. The reviewed
startup/profile files do not activate the commented `TZ=CST-8` assignment.
Effective SSH, web, cron and native-process zones after a local installation
remain unverified; no UTC adjustment follows from this offline audit.

## 9. Known limitations

Full source recognition does not establish physical completion of an operation.
Physical installation, local-mode activation, motion, localization, saved-map
round trips and a cold boot remain separate validation steps. Global features
without an implemented adapter, including absolute-heading control, retain
their existing availability.

## 10. Technical references

- `src/robot/src/zigma_app_profile.h`
- `src/robot/src/zigma_navigation_profile.h`
- `src/robot/src/zigma_manual_profile.h`
- `src/robot/src/zigma_map_native.h`
- `src/robot/src/zigma_map_delete_zigma.h`
- `installer/computer/known-firmware.json`
- `installer/robot/src/zigma-free-service`

## 11. Additional protocol details

The manual event queue is at `0x52ef88`, with ten five-byte slots beginning at
`0x52f0b4`. The current mode is at `0x52eba8`, and joystick state at `0x52fbc8`.
Event `0x14` carries a joystick key and event `0x1b` requests pause. Key `0xa2`
takes the native zero-wheel branch. The supported manual-control implementation
retains its leases, queue consistency checks and exact executable identities.
