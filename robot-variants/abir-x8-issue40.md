# ABIR X8 / iHub X8 Argentina — Issue 40

[All variants](README.md) · Evidence date: 2026-12-09

## 1. Summary and compatibility

Profile `abir-x8-argentina-puron-kernel16`: direct kernel #16 base, Puron native pair.
SSH / Tools / Full are enabled only for the complete matching component inventory.
The owner reports Full installation, cold boot, cleaning, docking, live status and
new map creation on the original device. Other functions remain unverified here.

**Implemented** describes source support; **owner-reported** identifies physical
results supplied in the issue, not an independent hardware test by this project.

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
| Virtual-wall editing | Not implemented | No wall-writing adapter for this native pair. |
| Room query / split / merge | Implemented not verified | Exact app/navigation pair supported; a changed room snapshot and physical edit/save remain unverified. |
| Live LiDAR | Implemented not verified |  |
| Active pose / heading | Implemented not verified | Software support follows an exact binary hash; no complete NOR from this case was supplied. |
| Go-to / rectangle cleaning | Implemented not verified | Dispatch is supported; command completion on this hardware is separate. |
| Arrival at destination confirmed | Implemented not verified | The feedback path requires a post-command live pose; physical arrival remains unverified. |
| Manual drive / held directions | Not implemented | No enabled manual-control profile for this target. |
| Absolute heading command | Not implemented | `setheadingblock` refuses dispatch. |
| Cold boot / original hardware | Implemented | Owner reported a successful hardware cold boot. |

## 2. Identity and provenance

### Rootfs `/version`

`28f784ecd 2019.11.11 10:05:29`. No Issue40 NOR was supplied. Its reported rootfs SHA-256 `4034127dee238bc823c90b6a5afb5ee66f3efed64cd8d9130019d23b1ec872a3` matches the received Issue01b rootfs exactly, so the `/version` value shown here is inferred from those identical partition bytes, not read from an Issue40 dump. This is base-image build metadata, not an installation date or a measurement of the app, voice pack or MCU firmware.

### Factory app and AFW versions

| Field | Value |
| --- | --- |
| `app_server` (`wifi_app_server_grit`) | `V2.7.2 21/10/16` |
| `app.afw` (recorded MCU firmware version) | Unknown |

The app-server version follows from the documented exact `wifi_app_server_grit` hash matching a received variant. No complete NOR or `/root/app_server/version` was supplied for this case, so its `app.afw` entry is unknown.

Public hashes and user tests from [Issue 40](https://github.com/bultza/zigma-spark-980-free/issues/40).
Marketed as iHub X8 in Argentina; WeBack app. No NOR image was supplied or inspected.
This is distinct from the RoboJet-family [ABIR Issue 12](abir-x8-issue12.md).

| Property | Value |
| --- | --- |
| Installer base | `direct-kernel16` |
| Component profile | `abir-x8-argentina-puron-kernel16` |
| Native family | Puron app/navigation pair |
| Wi-Fi executable directory | `/usr/bin` |
| Wi-Fi library path | `/usr/lib:/lib` |
| Evidence | Public component hashes and owner test reports |
| Whole-NOR / writable-data SHA-256 | Not supplied |
| MCU / LiDAR / calibration identity | Not independently established |

## 3. Flash layout and partition hashes

Direct layout reported by the installer. The owner reports two matching NOR
reads and an on-device checksum verification. The image was not supplied, so these
hashes are reported evidence, not an independent acquisition. Partition offsets
and writable-data contents were not independently inspected for this case.

| Partition | Region | Reported SHA-256 |
| --- | --- | --- |
| mtd0 | uboot | `937cf9ef59f8d1c5912e6219bec9fcbc147741c8e9a85ea93afb258d347af59c` |
| mtd1 | dtb | `c8189701d5e4959d7f2c2e812e655d998cf06dd6988112e7483fdd8636ec82c4` |
| mtd2 | kernel | `0c34365f28425204029bd194d4797b703814ec4fe50125a764ff09f6a10b3d41` |
| mtd3 | rootfs | `4034127dee238bc823c90b6a5afb5ee66f3efed64cd8d9130019d23b1ec872a3` |
| mtd4 | writable data | Not supplied |


## 4. Executables and component hashes

The complete 20-file inventory is in
[known-firmware.json](../installer/computer/known-firmware.json), under
`direct-kernel16.component_profiles`, name `abir-x8-argentina-puron-kernel16`.
It retains the Issue 10 base/startup and changes app, navigation and vendor client.
Every required file is checked strictly, including the vendor client.

| Runtime path | SHA-256 |
| --- | --- |
| `/dev/mtd1` | `c8189701d5e4959d7f2c2e812e655d998cf06dd6988112e7483fdd8636ec82c4` |
| `/dev/mtd2` | `0c34365f28425204029bd194d4797b703814ec4fe50125a764ff09f6a10b3d41` |
| `/dev/mtd3` | `4034127dee238bc823c90b6a5afb5ee66f3efed64cd8d9130019d23b1ec872a3` |
| `/usr/sbin/dropbear` | `4384269322e256de64f34cbff3d3a9f08735f86e5a4a27daff3997ad3dcbff06` |
| `/bin/busybox` | `1e81aa78ca0fd0bb74133c35f8b3c033d858d0fb362b78b5f3984970599a0e27` |
| `/etc/init.d/S70user` | `dcfe47f7fda31f66bcef490719aff2eb9ac635bfd8a954162367e03acedad2d4` |
| `/etc/inittab` | `1fa0bd9865c42c44fa045f63abe7b91fe975180c94964ca32f02cb9f0e4a22b4` |
| `/root/yg/ygclient` | `ce73b4c04b012c7ea57d0e46b8bacd20ab4110596093205fa62cce86b5c77d39` |
| `/root/app_server/daemon` | `6af2edd1f967e049cf2ea096dd4b19118d67072ff110ab43e2d323c2aa396107` |
| `/root/app_server/wifi_app_server_grit` | `784fbcda505db72675bf01a82f5b02f6eca8cb313a7916176ed7bbf10d7dd912` |
| `/root/hoslam/demo_rplidar` | `6b7b11091132e75d9787abd59a8ac4f758da3732cccf86dc5702e99bd772a5d8` |
| `/root/modules/8189fs.ko` | `1b20e5720dba89ae0d29f06c5af8ae39ee5e2205ef72039c5ec4f9149c490ecc` |
| `/root/bin/hold380` | `eec3bbb4eb729d4f15e2dd2003c3d69882d080099035811f1223ebf4db71ec99` |
| `/root/etc/init.d/S70yg` | `1c7b3f64b4866358f4b2676b8ec05cd4d0c5e2d7e99544d343edfa1abc362e66` |
| `/root/etc/init.d/S99daemon` | `8996c8426d0c86b6ac0868a5bc037419bf612914961619fcc83b57788cd38841` |
| `/usr/bin/wpa_supplicant` | `471adf407c968deb82eeb5a759644df597e34a8d9541637ede56c420b3fc5a1b` |
| `/usr/bin/wpa_cli` | `a938d8b857711cb94ce1fcf03d2560e0cc30ab2114df8b07764c40329d18291b` |
| `/usr/bin/hostapd` | `17f9aa7ba04653d10026b815a3ee97bb407cae9ca2ee5d542bc975b86848174f` |
| `/usr/lib/libnl.so.1` | `5286469bf4c3720c1126c2b54f6a0f2e648b7dc738ef91fffeb1edae488ad08f` |
| `/root/etc/udhcpc.script` | `7f9428aae1e5f35592b21e418c3d366cc91c7c6e58e07a02771d929f1a0f8a7a` |


## 5. Process memory and address contracts

The exact existing Puron executable hashes select existing adapters. No new
addresses were inferred or introduced. See [Puron Issue 03](puron-issue03.md).

## 6. Communications and command formats

Existing Puron protocols apply to the matching executables. Queue acceptance
alone does not demonstrate physical completion.

## 7. Maps, coordinates and persistence

Map creation was reported by the owner; saved-map restore, deletion, restrictions,
coordinate accuracy and persistence of edits were not independently tested here.

## 8. Boot, hardware and timezone

Owner-reported cold boot passed. RTC, MCU, sensor and calibration equivalence to
other variants is not established. Set the timezone during setup.

## 9. Known limitations

No independent hardware or QEMU campaign for this case. Offline regression tests
exercise profile selection and rejection of missing or changed components.
Unreachable DNS can delay the SSH banner; installer connections now allow 30 seconds.

## 10. Technical references

[Issue 40](https://github.com/bultza/zigma-spark-980-free/issues/40),
[installer guide](../installer/README.md), [Puron Issue 03](puron-issue03.md).

## 11. Additional protocol details

No additional protocol discovery in this integration. Existing authentication,
firmware checks, backup verification and activation trial remain in place.
