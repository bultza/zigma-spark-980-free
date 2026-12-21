# okami-u100-plus — Issue 15

[All robot variants](README.md) · Documentation snapshot: 2026-12-03 · Firmware identity: `okami-u100-plus-issue15-kernel11`

## 1. Summary and compatibility

Linux 4.14.14 **#11**, **direct** flash layout, **issue15** native protocol family. Legacy relo v0/v1 saved maps can be previewed; protected relo1 copies support native import through the exact Issue15 profile. Active raster/trajectory/pose have a separate passive cache adapter. Individual native saved-map deletion and saved-to-active raster registration are not implemented.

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
| Saved-map preview | Implemented | Legacy relo v0/v1 saved maps can be previewed; protected relo1 copies support native import through the exact Issue15 profile. Active raster/trajectory/pose have a separate passive cache adapter. Individual native saved-map deletion and saved-to-active raster registration are not implemented. |
| Map restore | Implemented for protected relo1 copies | Exact Issue15 profile and nonzero header reference required; all native map slots are backed up before dispatch. relo0/relo4 restore is unsupported. |
| Native individual map deletion | Not implemented | Protected-library deletion is a different operation. |
| No-go polygons | Implemented | Readback does not prove persistence or physical avoidance. |
| Separate no-vacuum / no-mop | Not implemented | Legacy split format has no restriction class. |
| Virtual-wall editing | Implemented | Do not infer wall writing from polygon support. |
| Live LiDAR | Not implemented | Exact navigation hash required; zero/unavailable data is not a live scan. |
| Active pose / heading | Implemented cache reader | Cached coordinates do not establish fresh physical localization. |
| Go-to / rectangle cleaning | Implemented dispatch | Frame, units and actual completion require independent evidence. |
| Measured arrival confirmation | Pending | Fresh sensor time required; cached match is not arrival. |
| Manual drive / held directions | Not enabled for this target | No independently enabled manual-drive target established for this case; the current manual adapter is restricted to Caccamora. Basic clean/pause/dock are separate. |
| Absolute heading command | Not implemented | No verified public adapter. |
| Cold boot / original hardware | See section 9 | See the outstanding limitations for this variant. |

## 2. Identity and provenance

### Rootfs `/version`

`c94e41e38 2019.08.07 15:02:34`. The `/version` file was read directly from the rootfs partition of the received NOR image. This is base-image build metadata, not an installation date or a measurement of the app, voice pack or MCU firmware.

### Factory app and AFW versions

| Field | Value |
| --- | --- |
| `app_server` (`wifi_app_server_grit`) | `1.3.1` |
| `app.afw` (recorded MCU firmware version) | `3.03.15` |

Read from `/root/app_server/version` in the received firmware. The `app.afw` entry is recorded metadata, not a direct measurement of the currently installed MCU firmware.


The supported navigation identity is now the reconstructed executable (`74781c54f9f95f30a2783d3a156fd47aaa5e40a16840ddd9281071e0c03317c6`). The owner [confirmed on 2026-12-02](https://github.com/bultza/zigma-spark-980-free/issues/15#issuecomment-7357799990) that driving, cleaning and the clean/dock buttons work without the previous SIGSEGV. The received executable (`7c9cbd01f1f115252ac5af002e7e17c8fcff745a3d43fe20a7dbc124f6672bc7`) had a missing 4-KiB Ceres table page and is retained below only as historical dump provenance, not as an accepted navigation build. Installation does not repair or replace vendor binaries automatically. The Issue15 kernel11 and Ciccia kernel23 profiles now require the repaired hash; other variant identities are unchanged.

This confirmation does not validate every feature: the owner separately reports fan/volume behavior and missing position telemetry. Those limitations are not resolved by changing the profile hash.

| Property | Value |
| --- | --- |
| Case | okami-u100-plus/issue-15 |
| Installer base | okami-u100-plus-issue15-kernel11 |
| Component/native pair | base pair |
| Kernel | Linux 4.14.14 #11 |
| App SHA-256 | `2431bc88d36cd71cb673be997706b5ca9cc0ed1ebd7b49b0d8e4546a93903034` |
| Navigation SHA-256 | `74781c54f9f95f30a2783d3a156fd47aaa5e40a16840ddd9281071e0c03317c6` |
| Wi-Fi executables | /usr/bin |
| Wi-Fi library search | /usr/lib:/lib |
| Hardware identity | Model/case name identifies provenance; a shared executable is not proof of identical MCU, LiDAR or calibration. |

The received backup identifies the original firmware sample. It may already contain SSH bootstrap changes. Hashes identify exact bytes; private firmware images and device configuration are not distributed here.

| Firmware sample | Whole-image SHA-256 |
| --- | --- |
| Received original | `4007fdb299dbf79738f5d1f3c8cbb68e02f2641dafa5ff2cd9ccc14d4dee2bf8` |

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

### Original partition inventory

| Region | Start | Size | SHA-256 |
| --- | --- | --- | --- |
| uboot | 0x0 | 0x100000 | `8f946fb310c5a2f6f734b69fb469d1194ba756aa04b431d3ed2a904b9ad6cf4a` |
| dtb | 0x100000 | 0x10000 | `c8189701d5e4959d7f2c2e812e655d998cf06dd6988112e7483fdd8636ec82c4` |
| kernel | 0x110000 | 0x300000 | `9bfd62b086394388e71c30a9f2b7c75b721afc9da0a119565a4221e7d9c08226` |
| rootfs | 0x410000 | 0x600000 | `359bb1822d6a12ca4d0a4b29f7ccf1a9ac7d88060f9836aa4678e62765610f81` |
| data | 0xa10000 | 0x15f0000 | `4927a2e8a750236a3be19a5088916772745b60563d4d3791a05749f651cc28e5` |

## 4. Executables and component hashes

These are the installer’s reviewed expected hashes, with component overrides applied. They are acceptance inputs, not a new measurement of a running robot. Numeric calibration templates and explicit alternatives retain their own scope.

| Runtime path | Expected SHA-256 |
| --- | --- |
| /bin/busybox | `1e81aa78ca0fd0bb74133c35f8b3c033d858d0fb362b78b5f3984970599a0e27` |
| /dev/mtd1 | `c8189701d5e4959d7f2c2e812e655d998cf06dd6988112e7483fdd8636ec82c4` |
| /dev/mtd2 | `9bfd62b086394388e71c30a9f2b7c75b721afc9da0a119565a4221e7d9c08226` |
| /dev/mtd3 | `359bb1822d6a12ca4d0a4b29f7ccf1a9ac7d88060f9836aa4678e62765610f81` |
| /etc/init.d/S70user | `dcfe47f7fda31f66bcef490719aff2eb9ac635bfd8a954162367e03acedad2d4` |
| /etc/inittab | `60d49ff4c71e5935df11959e1bd12e172ff5db055b08bbf17848158325350a59` |
| /root/app_server/daemon | `28a9e9398cf63618806d193528bbbab20f04852c3c19cd11ca1c92ead57abf89` |
| /root/app_server/wifi_app_server_grit | `2431bc88d36cd71cb673be997706b5ca9cc0ed1ebd7b49b0d8e4546a93903034` |
| /root/bin/hold380 | `328f034b9606980589bfa38a9abe83c69c7cf827451ec5888a240ffc9268401b` |
| /root/etc/dropbear.conf | `1538fc46b756db721fb45ee464b448451337143a95bc90100c3d8864cc33100e` |
| /root/etc/init.d/S50app | `f5684ec4d5402c9988dbc5a101fc28ebeb7dbbf09d0a9f256ff44262d2de3a1a` |
| /root/etc/init.d/S51hoslam | `04f99f3caf281615b32ec3a88b042c8e346d0b81fc4aa68a062a5ea08224d5ac` |
| /root/etc/init.d/S60wifi | `2b955b38b135e7ab6280aec734da79876e40fb1994f6a33fe055fda49f459b5e` |
| /root/etc/init.d/S62dropbear | `0fd3c32c7512b7bb5e1728495fd78a451369a445332f10d97c364ae8a165f1ba` |
| /root/etc/init.d/S70yg | `c45204d779ed198802d6402505fcf21b25ec63aa01b9d212e8fa09cdf5aa72cc` |
| /root/etc/init.d/S99daemon | `047fb052bce3b0a9dbe9719d6e5d30154596a47400d691cf19d9af863f298993` |
| /root/etc/udhcpc.script | `7f9428aae1e5f35592b21e418c3d366cc91c7c6e58e07a02771d929f1a0f8a7a` |
| /root/hoslam/demo_rplidar | `74781c54f9f95f30a2783d3a156fd47aaa5e40a16840ddd9281071e0c03317c6` |
| /root/modules/8189fs.ko | `1b20e5720dba89ae0d29f06c5af8ae39ee5e2205ef72039c5ec4f9149c490ecc` |
| /root/yg/ygclient | `ce73b4c04b012c7ea57d0e46b8bacd20ab4110596093205fa62cce86b5c77d39` |
| /usr/bin/hostapd | `17f9aa7ba04653d10026b815a3ee97bb407cae9ca2ee5d542bc975b86848174f` |
| /usr/bin/wpa_cli | `a938d8b857711cb94ce1fcf03d2560e0cc30ab2114df8b07764c40329d18291b` |
| /usr/bin/wpa_supplicant | `471adf407c968deb82eeb5a759644df597e34a8d9541637ede56c420b3fc5a1b` |
| /usr/lib/libnl.so.1 | `5286469bf4c3720c1126c2b54f6a0f2e648b7dc738ef91fffeb1edae488ad08f` |
| /usr/sbin/dropbear | `4384269322e256de64f34cbff3d3a9f08735f86e5a4a27daff3997ad3dcbff06` |

### Archived filesystem binary/library inventory

Paths retain the archive namespace (for example `/upper`); these are regular-file hashes from the firmware inventory, distinct from installer expectations. Symlink contents, private settings, maps and credentials are excluded. SquashFS files not present in this writable-tree inventory are not implied to be absent.

| Archived path | Bytes | SHA-256 |
| --- | --- | --- |
| /app_server/daemon | 10916 | `28a9e9398cf63618806d193528bbbab20f04852c3c19cd11ca1c92ead57abf89` |
| /app_server/wifi_app_server_grit | 76116 | `2431bc88d36cd71cb673be997706b5ca9cc0ed1ebd7b49b0d8e4546a93903034` |
| /bin/_poweroff | 444 | `d5c776dc53aef2dda8e2aa647e6c270421dca7c08bd9075280b5567410f2665f` |
| /bin/_poweron | 181 | `0ae6d95d579741422036ef2dd577e0a4a2accfa989832542b0562acd41f00ee6` |
| /bin/connectap | 1694 | `eb0782ae63f283dd490e2f595e21b5ab9905e10abf666af1ca79ea89f08ee000` |
| /bin/disconnectap | 909 | `e2a099bf955d21328f66d00be907e8fdce3f38eebf77a8de21317ed7b6836e7e` |
| /bin/display_meminfo.sh | 726 | `b652ed87db92ef420c06244b4ab0591b2a11a30395e7751650b27f01608dd42b` |
| /bin/display_version.h | 542 | `ba7948a6ae0a88ada17fb46f77cf6f23da2f4a9b0765d3642b4e27a70a305948` |
| /bin/hold380 | 445 | `328f034b9606980589bfa38a9abe83c69c7cf827451ec5888a240ffc9268401b` |
| /bin/kill_app.sh | 213 | `b591a5ee95b6f6a60a785c4bf16ccbfaa06e2600cbd47257f636bfd83ae8a8fb` |
| /bin/laser | 431 | `8bcee53fcdeb6d7d50ec177bcaac56ae4bd586ae02b7710a61b2f0bb635a862e` |
| /bin/reset380 | 442 | `a1ba39df62b61c31f9c63c1230cdb0f8cfa9cebb55f4457db3181914bd3948ce` |
| /bin/rtwpriv | 12684 | `49d8e7c7b7243cc672652a43c802b6607011e1155210855820d2f89437ed098c` |
| /bin/scanap | 140 | `076ae34b7d0bf3eb63e8fe34c5c236d8de06fd18cdc3911703d1ca23cbee4fc2` |
| /bin/startap | 2116 | `a7ae1315d27ef749bbb9f912111a5792acaf89e69f750a0095337fe65e10f7a0` |
| /bin/upgrade380 | 23100 | `a66fea90f6f5aafc7c5fb7fff6d0b5bf0eeec840f35f7aaa148a9ba3abce618b` |
| /bin/usb_log_set | 669 | `79496a3115231acc714c48e373b3399b7c1c0aa4f9789da5eed28cc3fc8138fb` |
| /hoslam/demo_rplidar | 7309432 | `7c9cbd01f1f115252ac5af002e7e17c8fcff745a3d43fe20a7dbc124f6672bc7` |
| /modules/8189fs.ko | 1573752 | `1b20e5720dba89ae0d29f06c5af8ae39ee5e2205ef72039c5ec4f9149c490ecc` |
| /modules/spi_slave_irq.ko | 5988 | `c88e3c7bbef4f5108336e4513e41151ae60b7fd7add5749251fcf237588c715a` |
| /yg/ygclient | 1038140 | `ce73b4c04b012c7ea57d0e46b8bacd20ab4110596093205fa62cce86b5c77d39` |
| /modules/4.14.14/modules.dep | 1854 | `f42ad6e0a1d71fec3a0fb3af22d3dd0a6feb11fdfbda74b7711d75d9c8941439` |
| /modules/4.14.14/kernel/fs/fat/fat.ko | 67364 | `0d227c98ea3a260d6ecfe4e0f2b2142976189645657d1227114d47a2f70f4382` |
| /modules/4.14.14/kernel/fs/fat/vfat.ko | 14272 | `a5faecc028a009af998c3a7bd8bd694f9cb4d8aef2acfc72950cc40863556f9e` |
| /modules/4.14.14/kernel/drivers/usb/class/cdc-acm.ko | 34588 | `9cab2d162595e13fca003b7de6f716bfffba72b76613d4590e02ca908208efbf` |
| /modules/4.14.14/kernel/drivers/usb/core/usbcore.ko | 213964 | `3577bd7fce37d9587ca7c1a4457f036a42f7403811d55d96bf27c6c0cc1d53ef` |
| /modules/4.14.14/kernel/drivers/usb/gadget/libcomposite.ko | 50136 | `60a55036ed4379d7df5f157a91441f388a44561c0e00ef7f19e890f028d79a36` |
| /modules/4.14.14/kernel/drivers/usb/host/ehci-hcd.ko | 51024 | `c4fb8a207bc28308be45065d0500a41c4cb721499d0624e4f15d9ccd123eae59` |
| /modules/4.14.14/kernel/drivers/usb/host/ehci-platform.ko | 11612 | `1f29120f618363ea5d1c92ddfe0a2379d00df6152dc8767390414b80193bcdd7` |
| /modules/4.14.14/kernel/drivers/usb/host/ohci-hcd.ko | 37788 | `8156361bf4e4d1fef654d920df804ab32dacea64dd2c2d84ce34093302aad416` |
| /modules/4.14.14/kernel/drivers/usb/host/ohci-platform.ko | 11032 | `1df6cd35eb97c3ff217a5efc7d87bc109b930bb3c90b161cf2c5e94c5fecad57` |
| /modules/4.14.14/kernel/drivers/usb/musb/musb_hdrc.ko | 86620 | `5685c02a4e817e2847b882867fb31ed09b3e58cdde303a04517fd18ea68a836b` |
| /modules/4.14.14/kernel/drivers/usb/musb/sunxi.ko | 16332 | `85d672ab3840df4ddc5cd43d0d1280597c4501a13bcf49e3c1a2a328d1003ece` |
| /modules/4.14.14/kernel/drivers/usb/phy/phy-generic.ko | 9824 | `d5d0343a954dd8f088fb9e7b4392c17a4397e99a1d9b288ccbabaaf0f8a58bf9` |
| /modules/4.14.14/kernel/drivers/usb/storage/usb-storage.ko | 92888 | `bd12e73abd9c45f7caac80ca0ad4c31541372604329d368a754a9718fb07eb12` |
| /modules/4.14.14/kernel/drivers/usb/gadget/function/u_serial.ko | 14904 | `9b4a21b8868241827d8dc175e63291290e744a4702dd97518d6c2e532c479287` |
| /modules/4.14.14/kernel/drivers/usb/gadget/function/usb_f_acm.ko | 9948 | `1f28e473f3aae29f6c27ff3e45dd46835f2ec3d0921c8accbfed4661627bfd23` |
| /modules/4.14.14/kernel/drivers/usb/gadget/function/usb_f_obex.ko | 7572 | `1b1f14da3dab6a4f6e0f399617470740d15078c3c846ba3e74fac57f3194930c` |
| /modules/4.14.14/kernel/drivers/usb/gadget/function/usb_f_serial.ko | 7116 | `806d32546a40fa02954a07c607f3233d06a3e2f64fe717c86faa541b5200bfdd` |
| /modules/4.14.14/kernel/drivers/usb/gadget/legacy/g_serial.ko | 9076 | `426076a9f7e088e9d9a4894b2b403b88d74df83955ebe91ef2d4fc75de6887f0` |
| /modules/4.14.14/kernel/drivers/usb/gadget/udc/udc-core.ko | 21988 | `42612f92d0a66cd81b054d3cd97d6e20b42685fdc674b3f51ad7b2f2ace231e4` |

Normalized calibration template: `230ae6ce59d8e82c8088f9b16727d64fd50752b964be34348f03c6171eb58680`. This is a separate acceptance rule, not permission to substitute an arbitrary script.

## 5. Process memory and address contracts

The host ABI is ARM32 little-endian. Hex offsets below are byte offsets. Integers are unsigned 32-bit unless marked otherwise; floats are IEEE-754 binary32. A process virtual address is not a NOR offset, a physical RAM address or an ELF file offset. SysV `long mtype` is outside the payload passed to `msgsnd`. Match `/proc/<pid>/exe` SHA-256 and process identity before using any address. Repeated snapshots and bounds checks are required; never call a native getter merely to inspect a cache.

Active map: guard `0x718f90`, object `0x718fa0+0x5a4`; raster vector +24, dock +36/+40, origin +44/+48, dimensions +52/+56, resolution +60. Trajectory `0x71880c`, types `0x718818`, pose `0x718824`. Relocation guard `0x718ad8`, object `0x718ae0`, map-valid +0xcd, pose-valid +0xce, pose +0xd0/+0xd4/+0xd8, heading correction +0xe4, logical ID +0x294, relocated +0x330. Split config initialized `0x3cbd8`, walls `0x3cbe4`, polygons `0x3cbe8`. Optional diagnostic watermark `0x77df88`, guard `0x77dfc0`, singleton `0x77dec8`; units unknown, not a measurement timestamp.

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

Split unclassified polygons and walls. App JSON uses flat `forbidden_zone_x/y` arrays and optional `laser_wall_line_x/y` arrays. Missing wall keys preserve walls. The receiver uses 5-cm control units, independently of displayed raster resolution. Type16→17 readback is separate from physical avoidance.

## 7. Maps, coordinates and persistence

Legacy relo v0/v1 saved maps can be previewed; protected relo1 copies support native import through the exact Issue15 profile. Active raster/trajectory/pose have a separate passive cache adapter. Individual native saved-map deletion and saved-to-active raster registration are not implemented.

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
Active cache: 68-byte metadata with a C++ vector of one-byte raster cells at +24; vector layout is start/end/capacity (three 32-bit pointers). Cells `<120` map to display 1, `120..129` to 3, `>=130` to 0. Trajectory has float X/Y pairs and a separate byte-type vector. App projection is `grid_x=origin_x-world_y/resolution`, `grid_y=origin_y-world_x/resolution`. Issue15 origin uses truncation; publisher heading projects as atan2(-cos(theta),-sin(theta)). Pose requires a valid nonempty trajectory. Measurement time remains unknown; saved-file alignment is not inferred from reference equality.

## 8. Boot, hardware and timezone

Wi-Fi executables: `/usr/bin`; library path: `/usr/lib:/lib`. Startup scripts, driver and calibration hashes are in section 4. Use the driver, LiDAR model and calibration belonging to this firmware and device.

Timezone audit must inspect `/etc/profile`, login/startup scripts, `TZ`, `/etc/localtime` and `/root/etc/localtime`, then separately compare UTC, SSH, selected web zone, cron, native processes and log timestamps after an authorized boot. An offline Asia/Shanghai file does not prove the effective process zone. Do not offset UTC to compensate. RoboJet mismatch was recorded; Ciccio/Caccamora checks were consistent. For this exact image, unrecorded runtime checks remain pending.

## 9. Known limitations

Individual native saved-map deletion and saved-to-active map registration are not implemented. Clear-all, geometry placement and command completion still need confirmation on the original device. Pose has no established measurement timestamp; a cached target match does not establish arrival.

## 10. Technical references

- [Firmware catalogue](../installer/computer/known-firmware.json): exact firmware recognition rules.
- [App memory profiles](../src/robot/src/zigma_app_profile.h) and [navigation memory profiles](../src/robot/src/zigma_navigation_profile.h).
- [Map formats](../src/robot/src/zigma_map_v2.h), [map reader](../src/robot/src/zigma_maps.c) and [zone protocol](../src/robot/src/zigma_zones.c).

## 11. Additional protocol details

### Audited native contract

The ARM disassembly provides the following independent producer/consumer pairs:

- `CommVSLAM::GetMap` at `0x209a60` copies the 68-byte MapOutput at
  `0x718fa0 + 0x5a4`. Singleton initialization guard: `0x718f90`.
- `MapAppserverWriter::WriteMap` at `0x1ee948` publishes the third vector
  (MapOutput +24), dock +36/+40, origin +44/+48, width/height +52/+56,
  and resolution +60. The raster is one byte per cell, not packed bits.
- App handler `0x1b574` converts values below 120 to cell 1, 120–129 to 3,
  and 130 or above to 0. Its origin is `[trunc(ox), trunc(height - oy)]`.
- `MapSenderThread` at `0x1d9d14` copies the trajectory vector at `0x71880c`,
  point-type vector at `0x718818`, and three published pose floats at `0x718824`.
  It passes these to `WriteTrajectoryIncludeType` at `0x1eece8` (vtable +24).
- The producer at `0x1cf532` rebuilds the two vectors from trajectory nodes.
  At `0x1cf612..0x1cf692`, it writes the published pose from CommVSLAM
  +0x858/+0x85c/+0x860, converting it to `(y, -x, wrap(theta - pi/2))`.
  The reader uses the already-converted publisher fields, not MCU odometry.
- App path handler `0x1c650` projects world points into the same raster frame:
  `grid_x = origin_x - world_y / resolution`,
  `grid_y = origin_y - world_x / resolution`.
  The corresponding heading is `atan2(-cos(theta), -sin(theta))`.
  The planner's separate integer transform has a one-cell offset and is not
  used for this app frame.

### Semantics and limitations

All reads use O_RDONLY. The adapter reads metadata and buffers twice, checks
bounds, lengths, initialization and process generation, and rejects mismatches.
It never takes native locks, consumes updated flags, reads message queues,
requests a map, or sends movement commands. Double reads detect observed
changes; they cannot provide a native mutex-protected atomic transaction.

A nonempty, valid trajectory is required before exposing the associated
published pose. Invalid trajectory/pose data does not suppress a valid raster.
An absent raster produces `active_map_unavailable`; saved MAP files are never
used as an active-map fallback. No raster or trajectory is retained across
failed reads. Native point types are preserved without assigning unsupported
cleaning semantics. Planned paths are not merged into recorded trajectories.

`live:false`, `freshness:unknown` and `measured_at:null` are intentional:
reading a cache now does not establish a new sensor measurement. Position is
labelled cached by the UI. The map frame identifier combines native process
start time and geometry; it is not a saved-file ID or a durable map identity.
The saved-file ID remains null. The independent Relocation reference stays
separate and does not establish saved-map alignment.

The API rejects snapshots older than 15 monotonic seconds, mismatched process
identity, and old generic SHM documents in this firmware mode. ETag caching
also expires so a stopped observer cannot leave a successful 304 indefinitely.
Saved maps remain a separate view; map editing and movement support are not
extended by this read adapter.

### Telemetry

The app's 88-byte cache contains unsigned counters at +32/+36, read without scaling from 16-bit packet fields at +33/+35 (recv_packet 0x16106..0x16110). Its history and status serializers forward them unchanged as CleanArea/CleanTime (0x1bf1c..0x1bf38 and 0x1c34c..0x1c360).

**Units established by the exact native cloud client:** CleanTime is minutes and CleanArea is square metres. In ygclient (SHA256 ce73b4c04b012c7ea57d0e46b8bacd20ab4110596093205fa62cce86b5c77d39), IotClient::mHandleUploadCleanRecord loads CleanTime, loads constant 60 at 0x6faa4, and multiplies at 0x6fabc. At 0x6fafe it passes that integer to mInsertUpload; that function preserves it in r9 (0x6eee8) and writes it under the explicit key clean_time_s (literal 0xdeda3, use 0x6f51c..0x6f54a). CleanArea is passed without a scale conversion (0x6fab0..0x6fab8, 0x6fafa) and serialized under clean_area_m2 (literal 0xdedb0, use 0x6f560..0x6f58a). Area string formatting can truncate decimal places in the uploader, but does not introduce a unit scale.

Therefore the required normalization is clean_time_s = CleanTime * 60 and clean_area_m2 = CleanArea. This establishes the vendor protocol units without requiring robot motion or MCU modification; it does not establish timestamp freshness or physical measurement accuracy. Observer V1.31 applies this normalization only to the exact Issue15 profile, retains raw counters and labels statistics_units_source as issue15_native_history_contract. Cache/core receipt agreement continues to compare raw counters; unit normalization does not make a cached reading fresh. Zero and the full uint16 range are supported.

The core now preserves raw counters and marks whether an individual incoming status message contains all required valid fields. Observer compares raw counters with the exact legacy cache, avoiding false mismatches against null converted statistics. It preserves unverified units during merging. The API separately exposes status_report_recent/status_report_age_s using monotonic receipt time, complete-report evidence and receiver/cache agreement. Receipt is not a sensor measurement timestamp. The web explains this distinction and exposes the raw counters in statistics tooltips.

### Editing

Issue15's native app uses a split wall/polygon cache at 0x3cbd4: configuration received flag +4, wall pointer +16, polygon pointer +20. recv_packet at 0x1647c and wifi_app_msg_send_map_config at 0x1c448 agree on count+16*n walls and count+32*n polygons. Both sets are read twice; uninitialized or inconsistent data is not presented as an empty map.

The polygon JSON contract is forbidden_zone_x/forbidden_zone_y. Parser 0x1abfe checks those keys, negates Y at 0x1ad22 and sends native type6 at 0x1aca4. The adapter uses this exact branch and paired navigation hash. Only unclassified no-clean/no-mop polygons are supported by that format; separate mop/vacuum classes are not encoded. Virtual walls now use laser_wall_line_x/laser_wall_line_y: parser 0x1aedc..0x1af7e reads endpoint pairs and negates Y; native type5 is dispatched at 0x1a73a. The web supports creation, moving, endpoint editing and deletion, including horizontal, vertical and negative-slope lines. Each update sends the complete wall and polygon sets, with explicit empty wall arrays for deletion. The canonical helper also supports omitted wall keys for preservation. Up to 12 walls and 12 polygons are encoded independently; readback order matches the native wall-first publication.

### Saved maps

The exact Issue15 app/navigation pair now supports restoring a protected relo1 copy. App dispatch table entry 0x20488 selects type9 handler 0x1a108; HisMapId/HisFilePath lead to native type24. Navigation setCurrentMapFromFile at 0x239d38 verifies the parsed reference against the requested ID (0x239e7e..0x239e88). A nonzero header ID is sent even when the source filename is MAP_0. The legacy checksum excludes the final four bytes. Import backs up every MAP_<slot> before dispatch because the native import handler clears the local catalog; unreadable or changed files abort dispatch, and partial protected backups are retained. The generated archive contains only hoslam_map.

Native success and the matching reference terminate restoration as native_restored. This does not assert raster alignment or start cleaning. Existing modern formats retain their stricter publication checks. Individual native deletion remains unimplemented: the modern del_local_map contract is absent. Agent V1.52/maps V1.23 add a separate Clear all robot maps action, POST /api/maps/clear-all and clear-all-native helper. It sends the native app WorkStatus=ClearMap with explicit catalog-wide scope, never a single-slot deletion. Backups default to all readable native MAP files; users can explicitly opt out. The inventory is checked before/after backup, the exact app/navigation identity and queue receiver are checked before dispatch, and changes/unreadable files abort dispatch. The response is dispatched, not completion; an empty catalog with reference zero is reported separately as catalog_empty_observed. Existing protected library copies remain untouched. Library trash/purge operations remain available; they affect protected copies only.

### Spatial commands

Native app goto_point parsing at 0x1a87e converts integer X and negated Y to floats and emits command0x20. Existing PlanningRect and goto command routes are reused. Navigation receiver 0x219dbe loads 0.05 from 0x21a090, establishing a 5-cm control unit independently of raster resolution. Agent converts raster-relative destinations, rectangles and polygons into these units; observer converts cached zones back; CLI bounds/arrival checks convert native targets into raster coordinates. Nonrepresentable integer coordinates are reported, not silently rounded. Readers accept the same 4-MiB map bound as the active-map API.

Area and goto now retain explicit feedback. Area start requires a post-dispatch complete report of PlanningRect; a subsequent CleanDone is completion_reported, while returning to idle is ended_unconfirmed. Timeout never silently marks an area complete. Goto compares the requested map frame and destination against a changed pose; a cache match is target_cache_observed, not arrival. arrival_observed additionally requires a fresh live measurement timestamp. Boot changes, errors, missing reports and timeouts remain explicit. These observations are not command-ID acknowledgements: the protocol does not carry a request ID.

### Reference selection and measurement-time audit

The Detailed view now selects the unique saved slot matching the native reference, including MAP_0/reference12 among multiple saved maps. It verifies the preview header reference and discards a result if the active frame/reference changes during the fetch. Ambiguous or unmatched references are not silently selected. This is saved-file selection, not spatial registration; position/path overlays remain in their own demonstrated frame.

The binary audit traces the published fused pose to CommVSLAM::on_float_async channel2 (0x20d25e): float payload +24/+28/+32 is copied to singleton +0x858/+0x85c/+0x860 at 0x20d38e..0x20d39a. Main publishes those fields through the existing axis/heading transform at 0x1cf612 onward. That copy does not store a measurement timestamp with the pose. OnLocalSlamResult accepts a Cartographer time, but its correspondence to this independently received fused pose has not been established. No timestamp from that callback is assigned to the cached pose; live=false and measured_at=null remain correct.

### Optional fused-message progress

The exact Issue15 navigation binary has an optional diagnostic high watermark. OnFlatRpcRequestCallback passes message +12 to on_float_async (0x21a8a6..0x21a8c0). Channel 2 calls ADebugHelper::SendFloats before copying the fused pose. SendFloats updates its +0xc0 field only when this unsigned value increases (0x26be4c..0x26be58). The guarded singleton is at 0x77dec8, its initialization guard at 0x77dfc0 and watermark at 0x77df88. The raw value's units are unknown; it is not labelled a sensor timestamp or packet count.

The observer passively reads this optional watermark only for the exact binary hash and an initialized singleton, using repeated reads and process-generation checks. It never enables native diagnostics. API status may include native_pose_reports with raw_watermark, advance_observed, progress_recent and the monotonic observation window. The first sample establishes a baseline. A process change, decreasing value or invalid read resets it. A detected increase is recent only if the entire observation window is within 15 seconds; long sampling gaps cannot manufacture freshness. The agent recalculates age at request time and removes expired snapshots or mismatched native processes. The metadata is omitted from map.json.

This indicates progress of the native debug watermark when available. Debug may be disabled, and native high-watermark handling suppresses decreases/wraparound; lack of progress does not establish lack of messages. Because the watermark is updated before the fused-pose cache, it does not timestamp the displayed pose. pose_measurement_time_known=false, live=false and measured_at=null remain unchanged. Command availability is unchanged.

### Proven transform and outstanding binding

PoseGraph2D::GetLocalToGlobalTransform (0x2f2d90) calls ComputeLocalToGlobalTransform (0x2f2bc4). For an existing optimized submap the latter computes:

    T_global_from_local = T_global_submap * inverse(T_local_submap)

The global pose lookup/Embed3D is at 0x2f2c5e/0x2f2c66; local inverse and multiplication are at 0x2f2d2e/0x2f2d38. RestoreInfo chooses an existing submap and replaces its Grid2D (0x238faa). DrawBitmap paints global submap slices and swaps raster axes; the existing active-grid projection is grid_x = origin_x - world_y/resolution, grid_y = origin_y - world_x/resolution.
