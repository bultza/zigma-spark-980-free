# zigma-spark-980 — caccamora

[All robot variants](README.md) · Documentation snapshot: 2026-11-29 · Firmware identity: `ciccio-original-kernel20`

## 1. Summary and compatibility

Linux 4.14.14 **#20**, **direct** flash layout, **zigma** native protocol family. Modern saved-map reader (relo 6/7); passive CommVSLAM pose/scan profile implemented. Exact received map versions must be checked per file.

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
| Saved-map preview | Implemented | Modern saved-map reader (relo 6/7); passive CommVSLAM pose/scan profile implemented. Exact received map versions must be checked per file. |
| Map restore | Implemented for reviewed formats | Requires native import contract; see the map format and native import requirements. |
| Native individual map deletion | Implemented adapter | Protected-library deletion is a different operation. |
| No-go polygons | Implemented | Readback does not prove persistence or physical avoidance. |
| Separate no-vacuum / no-mop | Implemented | Classified polygon record. |
| Virtual-wall editing | Pending / see native adapter | Do not infer wall writing from polygon support. |
| Live LiDAR | Implemented profile | Exact navigation hash required; zero/unavailable data is not a live scan. |
| Active pose / heading | Implemented cache reader | Cached coordinates do not establish fresh physical localization. |
| Go-to / rectangle cleaning | Implemented dispatch | Frame, units and actual completion require independent evidence. |
| Measured arrival confirmation | Pending | Fresh sensor time required; cached match is not arrival. |
| Manual drive / held directions | Experimental / Caccamora | Experimental manual control is available only for Caccamora; see the command and stop behavior below. |
| Absolute heading command | Not implemented | No verified public adapter. |
| Cold boot / original hardware | See section 9 | See the outstanding limitations for this variant. |

## 2. Identity and provenance

### Rootfs `/version`

`2b8a8b4b0 2020.06.09 14:18:39`. The `/version` file was read directly from the rootfs partition of the received NOR image. This is base-image build metadata, not an installation date or a measurement of the app, voice pack or MCU firmware.

### Factory app and AFW versions

| Field | Value |
| --- | --- |
| `app_server` (`wifi_app_server_grit`) | `V2.7.12 newforc 22/5/10` |
| `app.afw` (recorded MCU firmware version) | `4.05.43` |

Read from `/root/app_server/version` in the received firmware. The `app.afw` entry is recorded metadata, not a direct measurement of the currently installed MCU firmware.

| Property | Value |
| --- | --- |
| Case | zigma-spark-980/caccamora |
| Installer base | ciccio-original-kernel20 |
| Component/native pair | base pair |
| Kernel | Linux 4.14.14 #20 |
| App SHA-256 | `4cf0709919f0e894a5d3ed1c60ca9d6bf11d7c47120077e23f6c13902c5d9a9a` |
| Navigation SHA-256 | `b10fc7b48d1bdb990a2c37b82f7d45fa4fd7358f428f42d58ae885aca2970255` |
| Wi-Fi executables | /root/bin |
| Wi-Fi library search | /root/lib:/lib:/usr/lib |
| Hardware identity | Model/case name identifies provenance; a shared executable is not proof of identical MCU, LiDAR or calibration. |

The received backup identifies the original firmware sample. It may already contain SSH bootstrap changes. Hashes identify exact bytes; private firmware images and device configuration are not distributed here.

| Firmware sample | Whole-image SHA-256 |
| --- | --- |
| Received original | `7f3321ab8fa36cf38430fd9daf1662a62d142f707951ee66ee07641904c7b4e3` |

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
| uboot | 0x0 | 0x100000 | `2fa15f30a1f564e2f5840e621c9493239a9ff8e2728883e7eac59fc63833a03b` |
| dtb | 0x100000 | 0x10000 | `c8189701d5e4959d7f2c2e812e655d998cf06dd6988112e7483fdd8636ec82c4` |
| kernel | 0x110000 | 0x300000 | `b23dbe53462d4fa306d1e261c1a6909ce4787873d169bf01a7fe9064cde8da12` |
| rootfs | 0x410000 | 0x600000 | `48345cb4721ed905ad2e9613730e9b38088d14156ea83a15eb99b09816194243` |
| data | 0xa10000 | 0x15f0000 | `1e0927ae1dd6b0e556b770703b64a7146d52f03eff8de24172b7baac5ed79f8c` |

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
| /root/app_server/daemon | `6af2edd1f967e049cf2ea096dd4b19118d67072ff110ab43e2d323c2aa396107` |
| /root/app_server/wifi_app_server_grit | `4cf0709919f0e894a5d3ed1c60ca9d6bf11d7c47120077e23f6c13902c5d9a9a` |
| /root/bin/hold380 | `8a5a2538c5b21b6916867b2ea4173d45b2a1d9fafbcc16e1f66eb37f7f536e58` |
| /root/bin/wpa_supplicant | `f1c4e8601aca30983458b432bdaee106c17eb51b6af68b1ec4a613f59ccb7752` |
| /root/etc/init.d/S70yg | `1c7b3f64b4866358f4b2676b8ec05cd4d0c5e2d7e99544d343edfa1abc362e66` |
| /root/etc/init.d/S99daemon | `8996c8426d0c86b6ac0868a5bc037419bf612914961619fcc83b57788cd38841` |
| /root/hoslam/demo_rplidar | `b10fc7b48d1bdb990a2c37b82f7d45fa4fd7358f428f42d58ae885aca2970255` |
| /root/lib/libnl.so.1 | `9ab8d584e5f3205f24dcaaed049a562183801741f22206650df5d43f3611cb53` |
| /root/modules/8189fs.ko | `04eb388d14a53145c7b00790519f084d472b1fee87811c8313b6bc418b9fe208` |
| /root/yg/ygclient | `b95376d5800281c887d961d92d86151ae90776ee3bf9fd9efd00e8e32e305b98` |
| /usr/sbin/dropbear | `4384269322e256de64f34cbff3d3a9f08735f86e5a4a27daff3997ad3dcbff06` |

### Archived filesystem binary/library inventory

Paths retain the archive namespace (for example `/upper`); these are regular-file hashes from the firmware inventory, distinct from installer expectations. Symlink contents, private settings, maps and credentials are excluded. SquashFS files not present in this writable-tree inventory are not implied to be absent.

| Archived path | Bytes | SHA-256 |
| --- | --- | --- |
| /app_server/daemon | 17112 | `6af2edd1f967e049cf2ea096dd4b19118d67072ff110ab43e2d323c2aa396107` |
| /app_server/ulog_transfer | 34888 | `33b463ca512484d1278ce783d8fc029e92bb5fc73c458f819ffca368903ff376` |
| /app_server/wifi_app_server_grit | 126456 | `4cf0709919f0e894a5d3ed1c60ca9d6bf11d7c47120077e23f6c13902c5d9a9a` |
| /bin/_poweroff | 458 | `48d7fbe45f45299622cdeda9321a6acf6b7f82a1af04c0c3c6032bbedd49f171` |
| /bin/_poweron | 185 | `fcf9f0cf6b381ba7452fb3af16f43f888ee9a96fac22f68d2e482c9a9f8aa73c` |
| /bin/audio_player | 598 | `770088607c800465ceb67a8d25f3a0b8ee78bfcc1617ae958854baa19c904a6a` |
| /bin/bt.sh | 1297 | `0ea51ea0dbc9ccd8c6484c1b16e20dddacfd99aa33629d557d99c4560d841211` |
| /bin/connectap | 1694 | `eb0782ae63f283dd490e2f595e21b5ab9905e10abf666af1ca79ea89f08ee000` |
| /bin/dbus.sh | 1692 | `ae75fce42873ad4c2cc343826024b63e43cccd4ab8d28b4aa56695b6269ba483` |
| /bin/debug | 2 | `4355a46b19d348dc2f57c046f8ef63d4538ebb936000f3c9ee954a27460dd865` |
| /bin/debug_server | 22552 | `e9009d847c249616af1cbe61b10abe4c5e59cb630e311c9c824eb68a61edd76d` |
| /bin/debug_server_set | 428 | `09cc4506001dd992422f5d1832d0d2fc1547c30f64c7d4719fccd45725b91a45` |
| /bin/disconnectap | 915 | `a802c63658dbc9f17c97aaee3eafd3c40b3a45eab97aafdeef35d48e63adb89a` |
| /bin/display_meminfo.sh | 726 | `b652ed87db92ef420c06244b4ab0591b2a11a30395e7751650b27f01608dd42b` |
| /bin/display_version.sh | 638 | `c258d9687f4abf83a6bfa443b6dbf12d586be50af6d192be4c3ea4c51be9e4c1` |
| /bin/hold380 | 477 | `8a5a2538c5b21b6916867b2ea4173d45b2a1d9fafbcc16e1f66eb37f7f536e58` |
| /bin/hoslam_env | 1497 | `0b90d658b479f112017209a55aed3fa3d9e2c791655542650aa5e723efcc86f3` |
| /bin/hoslam_gyro_kgtg | 656 | `99886d24dd588ad12f288e9f5a115567fddeb473592509b68581f2648ecb5bd5` |
| /bin/hoslam_laser_angle | 670 | `49ddf1d42225e9c585767918f79b88916f4efe72191ceaa0b5a2e7c2ef3ffbe0` |
| /bin/hoslam_tof_offset | 664 | `60b7a21c36403499dbdf32e888ffacaa46bcb24dfe658a278ed07ea4880f1365` |
| /bin/hostapd | 285924 | `63e649d3b10485ec9f30607871a33b95fe3277c5884e62031f2d8ba5ce88e7da` |
| /bin/hostapd_cli | 22684 | `476be56825b54964e355c2acaec152fab0ea9d08359ffd80728667ec2b85163e` |
| /bin/kill_app.sh | 243 | `2412583df514a7c1ceeaf400ef3696021a62e469740dfa2f66f69b64105c9a38` |
| /bin/laser | 431 | `8bcee53fcdeb6d7d50ec177bcaac56ae4bd586ae02b7710a61b2f0bb635a862e` |
| /bin/reset380 | 555 | `9b55b9caa2360ab6f639ee155200f685a52a5ebdb39b21ce3e33776f503c38b6` |
| /bin/rtk_hciattach | 95856 | `edabc9f0cbbdeceaac7b86afbd5d9ff8028e97042ad7a16ad2b96d2d5f59549c` |
| /bin/rtwpriv | 12684 | `49d8e7c7b7243cc672652a43c802b6607011e1155210855820d2f89437ed098c` |
| /bin/scanap | 140 | `076ae34b7d0bf3eb63e8fe34c5c236d8de06fd18cdc3911703d1ca23cbee4fc2` |
| /bin/sshd.sh | 1383 | `ceb511154a8a864c1f4d0de4387337a68cdd101978ed6214b273242fd0afae61` |
| /bin/startap | 2173 | `1415e0298a67071200794fb0bbb3b7953257800e74962064056c476e2367dd9d` |
| /bin/uart_log_set | 1342 | `6ec2f4a4f9ca1004eae42aa7b06d8e542c39111fcf7032660a6d05f54b9940a9` |
| /bin/upgrade380 | 36352 | `6e2b7fe3e3c9ef1d2f69a31c77b433f164ca2ad25e2e27a68d4ef719d82b7964` |
| /bin/usb_log_set | 4075 | `50893b8bd7d8d195b7163f0810658cb128891b166d8cfff2dfcad0942ca4a197` |
| /bin/wifi_debug_server | 23752 | `4d7bdadff76076c3143b4957308a32f47e60eea8fcc0f1ed4d57c93d8a97a0b6` |
| /bin/wpa_cli | 49496 | `0d58624f8745381405e98b159b15154b77fe8155e98e592647140e9112228abe` |
| /bin/wpa_passphrase | 20052 | `7f5901a9fcf0f10ec1aeb56f5d788d9a9ddc54e723b01ce131d5729dd84346a7` |
| /bin/wpa_supplicant | 646516 | `f1c4e8601aca30983458b432bdaee106c17eb51b6af68b1ec4a613f59ccb7752` |
| /hoslam/demo_rplidar | 4394832 | `b10fc7b48d1bdb990a2c37b82f7d45fa4fd7358f428f42d58ae885aca2970255` |
| /lib/.gitkeep | 72 | `475f4739a7bfb5e5ac00c92d81292a8ce2c25ce2b64ba8641c4d9622ca16338f` |
| /lib/libnl.so.1.1.4 | 257032 | `9ab8d584e5f3205f24dcaaed049a562183801741f22206650df5d43f3611cb53` |
| /modules/8189fs.ko | 1628324 | `04eb388d14a53145c7b00790519f084d472b1fee87811c8313b6bc418b9fe208` |
| /modules/spi_slave_irq.ko | 5988 | `c88e3c7bbef4f5108336e4513e41151ae60b7fd7add5749251fcf237588c715a` |
| /yg/ygclient | 1636024 | `2bc882825a5d8d56286f5f792add41a842593d292ee059317ff2d3fbc8c95d2e` |
| /modules/4.14.14/modules.dep | 2190 | `4957abf5f2a77d614a2de72a7fdb5e42b06efe614b58fdf6314f83fa057bdf79` |
| /modules/4.14.14/kernel/crypto/ecdh_generic.ko | 240536 | `bc0abe682110ffd267e5ed3b18d6d338ebfc01bb64c5423fcba30a370087128c` |
| /modules/4.14.14/kernel/lib/crc16.ko | 59252 | `510738ee8a1673277a1af2de65aea5b0e92cd0bf6f4f302a5fc844befd225e5b` |
| /modules/4.14.14/kernel/fs/fat/fat.ko | 67364 | `0d227c98ea3a260d6ecfe4e0f2b2142976189645657d1227114d47a2f70f4382` |
| /modules/4.14.14/kernel/fs/fat/vfat.ko | 14272 | `a5faecc028a009af998c3a7bd8bd694f9cb4d8aef2acfc72950cc40863556f9e` |
| /modules/4.14.14/kernel/net/bluetooth/.gitkeep | 72 | `475f4739a7bfb5e5ac00c92d81292a8ce2c25ce2b64ba8641c4d9622ca16338f` |
| /modules/4.14.14/kernel/drivers/usb/class/cdc-acm.ko | 34588 | `9cab2d162595e13fca003b7de6f716bfffba72b76613d4590e02ca908208efbf` |
| /modules/4.14.14/kernel/drivers/usb/core/usbcore.ko | 213964 | `3577bd7fce37d9587ca7c1a4457f036a42f7403811d55d96bf27c6c0cc1d53ef` |
| /modules/4.14.14/kernel/drivers/usb/gadget/libcomposite.ko | 50136 | `60a55036ed4379d7df5f157a91441f388a44561c0e00ef7f19e890f028d79a36` |
| /modules/4.14.14/kernel/drivers/usb/host/ehci-hcd.ko | 51024 | `bf4c08c7f1737345eb5e5c105ce16d2a2a2816a794dc330eda04a49cbf20cfab` |
| /modules/4.14.14/kernel/drivers/usb/host/ehci-platform.ko | 11612 | `1f29120f618363ea5d1c92ddfe0a2379d00df6152dc8767390414b80193bcdd7` |
| /modules/4.14.14/kernel/drivers/usb/host/ohci-hcd.ko | 37788 | `35dda39c4df030a713e67af42803ac9ee400437592bc298c4ce2b4baa868b39d` |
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

## 5. Process memory and address contracts

The host ABI is ARM32 little-endian. Hex offsets below are byte offsets. Integers are unsigned 32-bit unless marked otherwise; floats are IEEE-754 binary32. A process virtual address is not a NOR offset, a physical RAM address or an ELF file offset. SysV `long mtype` is outside the payload passed to `msgsnd`. Match `/proc/<pid>/exe` SHA-256 and process identity before using any address. Repeated snapshots and bounds checks are required; never call a native getter merely to inspect a cache.

| App object | Virtual address / size |
| --- | --- |
| Status cache | 0x48e24 / 100 bytes |
| Initialization | 0x49d30 |
| Volume byte | 0x48f66 |
| Classified zone pointer | 0x49d5c |

| Navigation object | Address / offset |
| --- | --- |
| Singleton pointer slot | 0x444594 |
| Expected singleton base | 0x45a200 |
| Expected vtable | 0x43b4f4 |
| Pose block offset | 0x1120 |

For app hash 4cf07099…, robot_work_state at `0x48eac` is the reviewed state source; the ordinary app cache can contain misleading state 70. Do not apply that override to other app hashes.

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

Classified polygon records: class word plus four float X/Y pairs (36 bytes). Use the exact app JSON adapter; its cache stores count followed by 36-byte records.

## 7. Maps, coordinates and persistence

Modern saved-map reader (relo 6/7); passive CommVSLAM pose/scan profile implemented. Exact received map versions must be checked per file.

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

### CLI

```
zigmactl drive forward 3s
zigmactl drive backward 3000
zigmactl drive left 1s
zigmactl drive right 1s
zigmactl stop
zigmactl manual-check
```

These are alternative examples, not a script to execute together. Duration is
100..10000 milliseconds or 0.1s..10s. It bounds direction requests, not measured
wheel motion, distance or angle. A short request may only start the fan.
`manual-check` runs the same observer and native admission checks as drive,
without commands, events or freezing processes. It returns 3 with a specific
reason if blocked; passing is a snapshot, not a reservation of robot state. Timed `drive` automatically runs wake when the observer reports Hibernating.
The supported firmware check runs first, then the navigation lock stays held
through wake and drive. Wake validates its own fresh telemetry and must succeed;
any failure or cancellation aborts drive. All manual admission checks run again
after wake, and the requested movement duration starts only afterward.
`hold`, `stop` and `manual-check` do not automatically wake the robot.

Drive requires Caccamora's identity, exact executable hashes, fresh observer
communication (15 seconds), NoError and idle state. The native app must report
Standby (2) or CleanDone (70), with its direction timer off, wheel commands neutral, and the native
queue empty. Process identity is rechecked during the session. Directions use
the existing app JSON queue and refresh every 500 ms:

| Direction | WorkStatus | Native direction value |
| --- | --- | --- |
| forward | MoveFront | 0 |
| backward | MoveBack | 3 |
| left | MoveLeft | 1 |
| right | MoveRight | 2 |

### Exit and failure handling

Duration expiry, Ctrl+C, SIGTERM, SIGHUP, lease expiry and runtime failures all
enter the same cleanup after any attempted direction submission. An explicit
`stop` invalidates the active generation under a shared gate, preventing its
old driver from submitting another direction. The navigation lock excludes
concurrent CLI navigation sessions; it cannot exclude IR/vendor commands.

Cleanup queues MoveStop then Pause to cancel the native app timer. Timer zero
must remain observed for 250 ms (longer than its 200 ms callback interval), within a 600 ms cancellation budget. It then
publishes release once, waits for both desired/previous wheel pairs to become
neutral, publishes pause once, and verifies native state 26 and app Standby /
NoError with an empty queue. The native active flag may remain set after stopping; it is not forced to zero.

The software cleanup budget is 2.5 seconds. Each publication uses a temporary
child of zigmactl: it freezes navigation threads (300 ms budget), refuses queue
critical sections or unexpected state, writes a five-byte slot, publishes the
write pointer last, and resumes the threads. The parent bounds each child to
700 ms or the remaining cleanup budget. A timeout kills only that tracer child;
its exit detaches the traced tasks. No vendor process is killed. Hashing occurs
before movement, not in each exit transaction. These are software deadlines,
not a hard real-time or physical stopping guarantee under kernel failure.

An uncertain publication is never replayed. Failed/unconfirmed cleanup returns
8 and explicitly reports UNCONFIRMED; there is no automatic restart, reboot or
repeated injection. SIGKILL of the driver, power loss, unavailable processes or
kernel failure can still prevent cleanup. A queued command alone never counts
as a successful controller exit.

Exit codes: 0 confirmed controller entry and exit (or no movement requested;
standalone stop only confirms exit); 1 local /
transport error; 2 invalid input; 3 state/link/identity guard; 6 navigation busy;
7 unsupported profile; 8 unconfirmed exit; 9 unconfirmed manual entry despite
confirmed idle exit; 130 interrupted/cancelled after
successful cleanup. Cleanup failure takes precedence over the initiating error.

### Held-button contract for the web

`zigmactl hold forward` (also backward/left/right) reads a local pipe. It has no
fixed movement duration and sends no direction before the first renewal:

- `.` renews a 750 ms lease; send every 250 ms or less while pressed.
- `!` or EOF releases immediately into the same cleanup path.
- Missing renewals expire the lease; invalid/oversized input fails closed.

The future authenticated web adapter must own one session at a time, forward
renewals only while the user's button is pressed, and release on pointerup,
pointercancel, lost capture, visibility loss or connection expiry. A server-side
watchdog must stop forwarding stale browser renewals. Changing direction should
release the old session before starting the next. Do not generate unconditional
keepalives just because a socket remains connected. The current change prepares
the CLI contract; **the web endpoints and buttons are not yet implemented**.
A release initiates verified cleanup; it does not promise instantaneous braking.
