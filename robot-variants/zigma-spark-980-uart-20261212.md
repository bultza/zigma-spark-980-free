# Zigma Spark 980 — UART sample 2026-12-12

[All robot variants](README.md) · Source support added 2026-12-13 · Installer component profile `zigma-uart-20261212`

## 1. Summary and compatibility

The app is V3.0.6 (22/11/8), navigation embeds 4.6.20.1 (2022-11-24), and
the kernel is Linux 4.14.14 #34. The flash uses the 4 MiB rootfs / 20 MiB
firmware overlay geometry. This component profile belongs to
`spark980-fw4556-overlay20` and preserves the sample's native binaries and radio module.

| Capability | Source implementation | Verification |
| --- | --- | --- |
| SSH / Tools / Full recognition | Exact component profile | Generated installer checks and mismatch tests |
| Status, battery, settings, volume | Exact app cache profile | Static native code, synthetic tests and physical read-only memory checks |
| LiDAR scan and pose | Independent scan, pose and geometry offsets | Static producer/getter review and synthetic reader tests |
| Basic clean, pause, dock, fan and water | Existing app JSON routes | Static app parser review and local dispatch tests |
| Y-pattern mopping and Do not disturb | Shared command/cache contracts | Native settings parser and synthetic tests |
| Rectangle cleaning | Up to five rectangles per request | Native count/loop review and local helper/API tests |
| Classified no-go polygons | App JSON route and cache readback | Native 36-byte records and local tests |
| Active map, saved-map reader, restore and clear | Exact app map profile and existing file decoders | Static import/clear paths and synthetic tests |
| Individual native-map deletion | Exact app/navigation pair transport | Native type-27 receiver and local framing tests |
| Held manual control | Exact timer, event queue, mode and joystick profile | Native code, physical read-only queue checks and synthetic process tests |
| Local-mode activation and cold boot | Integrated startup profile | Physical installation and cold boot pending |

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

## 4. Executables and component hashes

| Executable | SHA256 |
| --- | --- |
| `wifi_app_server_grit` | `ce4c823597b34578bbdd4f95510e2a65c53cbc802cf285f2815fc97a7326f7fc` |
| `demo_rplidar` | `188bef9d3b7a22d93c4a6b2df414fac94441139806e850cb41a1cc8bd14d8607` |
| `ygclient` | `6f9a7e1aa2ef30e7c277bdc4ae47ff9f7e04546dbd1c1210afe5cc224aef26cd` |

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

## 8. Boot, hardware and timezone

Native startup uses `camsense`, lidar power GPIO 34 and RTL8723DS. Hardware
calibration values remain device-specific. Wi-Fi executables live under
`/root/bin`, with library search `/root/lib:/lib:/usr/lib`.

An original-backed QEMU boot completed without panic using the laboratory's
Ciccia #23 kernel/DTB, hwsim and finite MCU replay. This checks userspace startup
under that laboratory environment. The device's own #34 kernel was observed
through read-only SSH. Saved localtime selects Asia/Shanghai.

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
