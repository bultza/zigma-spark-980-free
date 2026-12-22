# robojet-x-one — Issue 08

[All robot variants](README.md) · Original firmware inventory: 2026-11-29 · Capability review: 2026-12-22 · Firmware identity: `robojet-issue08-kernel16`

## 1. Summary and compatibility

Linux 4.14.14 **#16**, **direct** flash layout, **robojet** native protocol family. Native relo v2 map preview/import and type-27 deletion/reset adapter implemented for the exact RoboJet pair. Passive navigation RAM pose and live scan are not established.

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
| Active map | Implemented | Issue #52 shows a map in the web UI on the owner's RoboJet; the live map can remain incomplete after a cleaning cycle. |
| Saved-map preview | Implemented | Issue #52 shows the saved robot-map preview loaded in the web UI. |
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

`28f784ecd 2019.11.11 10:05:29`. The `/version` file was read directly from the rootfs partition of the received NOR image. This is base-image build metadata, not an installation date or a measurement of the app, voice pack or MCU firmware.

### Factory app and AFW versions

| Field | Value |
| --- | --- |
| `app_server` (`wifi_app_server_grit`) | `3.0.9` |
| `app.afw` (recorded MCU firmware version) | `4.00.26` |

Read from `/root/app_server/version` in the received firmware. The `app.afw` entry is recorded metadata, not a direct measurement of the currently installed MCU firmware.

### Owner field report (Issue #52, 2026-12-22)

The [owner's follow-up](https://github.com/bultza/zigma-spark-980-free/issues/52#issuecomment-7937791175) reports an update to `v1.1-rc46b`, with the component inventory marked verified (agent V1.72, observer V1.44, maps V1.27, zones V1.21 and `zigmactl` V1.47). The owner reports `app_server 3.0.9` and `app.afw 4.00.26` in About; these agree with the archived version file above and do not establish a direct MCU reading.

In the [earlier screenshots and API reply](https://github.com/bultza/zigma-spark-980-free/issues/52#issuecomment-7925725163), the web UI displays a robot map and its saved-map preview. `/api/maps` reports `restore_available: true`, `restore_context.id: "12"`, `idle: true` and `profile: "robojet-issue08"`. The screen shows zero protected master copies; the robot map named “Master” is not a protected copy, so there is no master-restore button beside it. The owner also reports that `zigmactl reboot` brings back the complete persistent map after an incomplete live map. This is one reported recovery, not a verified repeatable reload or a native master-copy restoration. No successful restore, map deletion, zone edit, room edit or cleaning completion was shown by this report.

| Property | Value |
| --- | --- |
| Case | robojet-x-one/issue-08 |
| Installer base | direct-kernel16 |
| Component/native pair | robojet-issue08-kernel16 |
| Kernel | Linux 4.14.14 #16 |
| App SHA-256 | `8e323cfe110e4aa78d680b34c6c26a4276ada7869d58f49de64c0440fa551f6c` |
| Navigation SHA-256 | `f793e93abb85a1a7b1cbe8cec1f53b2c6d9aac7c21c8fb3b956f460fe693f88c` |
| Wi-Fi executables | /usr/bin |
| Wi-Fi library search | /usr/lib:/lib |
| Hardware identity | Model/case name identifies provenance; a shared executable is not proof of identical MCU, LiDAR or calibration. |

The received backup identifies the original firmware sample. It may already contain SSH bootstrap changes. Hashes identify exact bytes; private firmware images and device configuration are not distributed here.

| Firmware sample | Whole-image SHA-256 |
| --- | --- |
| Received original | `0804a6dbac73c9fffa5814d8090e96a55f429fea8621c77f026329376db61193` |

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
| uboot | 0x0 | 0x100000 | `f50232bdbcc66ae9016af4bcd1d80825c895b23349e01e5022b1000bc9496e80` |
| dtb | 0x100000 | 0x10000 | `c8189701d5e4959d7f2c2e812e655d998cf06dd6988112e7483fdd8636ec82c4` |
| kernel | 0x110000 | 0x300000 | `0c34365f28425204029bd194d4797b703814ec4fe50125a764ff09f6a10b3d41` |
| rootfs | 0x410000 | 0x600000 | `4034127dee238bc823c90b6a5afb5ee66f3efed64cd8d9130019d23b1ec872a3` |
| data | 0xa10000 | 0x15f0000 | `5c8f818a787193960f7be41522791fd5d324ddfd9f647722b530eb76b4713e66` |

## 4. Executables and component hashes

These are the installer’s reviewed expected hashes, with component overrides applied. They are acceptance inputs, not a new measurement of a running robot. Numeric calibration templates and explicit alternatives retain their own scope.

| Runtime path | Expected SHA-256 |
| --- | --- |
| /bin/busybox | `1e81aa78ca0fd0bb74133c35f8b3c033d858d0fb362b78b5f3984970599a0e27` |
| /dev/mtd1 | `c8189701d5e4959d7f2c2e812e655d998cf06dd6988112e7483fdd8636ec82c4` |
| /dev/mtd2 | `0c34365f28425204029bd194d4797b703814ec4fe50125a764ff09f6a10b3d41` |
| /dev/mtd3 | `4034127dee238bc823c90b6a5afb5ee66f3efed64cd8d9130019d23b1ec872a3` |
| /etc/init.d/S70user | `dcfe47f7fda31f66bcef490719aff2eb9ac635bfd8a954162367e03acedad2d4` |
| /etc/inittab | `1fa0bd9865c42c44fa045f63abe7b91fe975180c94964ca32f02cb9f0e4a22b4` |
| /root/app_server/daemon | `4e14e5402705225964c977ce3b93b3fed0f0dcaab50f07767dc66cb468897177` |
| /root/app_server/wifi_app_server_grit | `8e323cfe110e4aa78d680b34c6c26a4276ada7869d58f49de64c0440fa551f6c` |
| /root/bin/hold380 | `eec3bbb4eb729d4f15e2dd2003c3d69882d080099035811f1223ebf4db71ec99` |
| /root/etc/init.d/S50app | `d1cb4da37406e17ca3f5bc67c97bac1ba146efe8007e2955521c36da811a0547` |
| /root/etc/init.d/S51hoslam | `8ee10e6812bebacfa77531b4a56adaef8d6e86f4dded5c774dc9323bf3e27341` |
| /root/etc/init.d/S60wifi | `5cf0aa6cceea02072b2c14884391372868c220caa230ecfb911455aa051d5af5` |
| /root/etc/init.d/S70yg | `15b68c8417f990841af60b0da6a4b78e07ec572127816568b97b06fa9e60ff1a` |
| /root/etc/init.d/S99daemon | `c498883ebe9899479c2117f7594d3e11fcb07bf872d59dad5d40f7f7adc9795e` |
| /root/etc/udhcpc.script | `7f9428aae1e5f35592b21e418c3d366cc91c7c6e58e07a02771d929f1a0f8a7a` |
| /root/hoslam/demo_rplidar | `f793e93abb85a1a7b1cbe8cec1f53b2c6d9aac7c21c8fb3b956f460fe693f88c` |
| /root/modules/8189fs.ko | `1b20e5720dba89ae0d29f06c5af8ae39ee5e2205ef72039c5ec4f9149c490ecc` |
| /root/yg/ygclient | `cac314d837606282d9afc012fde31b89ea9a58cf5370420da0e984059ff78615` |
| /usr/bin/hostapd | `17f9aa7ba04653d10026b815a3ee97bb407cae9ca2ee5d542bc975b86848174f` |
| /usr/bin/wpa_cli | `a938d8b857711cb94ce1fcf03d2560e0cc30ab2114df8b07764c40329d18291b` |
| /usr/bin/wpa_supplicant | `471adf407c968deb82eeb5a759644df597e34a8d9541637ede56c420b3fc5a1b` |
| /usr/lib/libnl.so.1 | `5286469bf4c3720c1126c2b54f6a0f2e648b7dc738ef91fffeb1edae488ad08f` |
| /usr/sbin/dropbear | `4384269322e256de64f34cbff3d3a9f08735f86e5a4a27daff3997ad3dcbff06` |

### Archived filesystem binary/library inventory

Paths retain the archive namespace (for example `/upper`); these are regular-file hashes from the firmware inventory, distinct from installer expectations. Symlink contents, private settings, maps and credentials are excluded. SquashFS files not present in this writable-tree inventory are not implied to be absent.

| Archived path | Bytes | SHA-256 |
| --- | --- | --- |
| /app_server/daemon | 17096 | `4e14e5402705225964c977ce3b93b3fed0f0dcaab50f07767dc66cb468897177` |
| /app_server/wifi_app_server_grit | 104760 | `8e323cfe110e4aa78d680b34c6c26a4276ada7869d58f49de64c0440fa551f6c` |
| /bin/_poweroff | 444 | `d5c776dc53aef2dda8e2aa647e6c270421dca7c08bd9075280b5567410f2665f` |
| /bin/_poweron | 181 | `0ae6d95d579741422036ef2dd577e0a4a2accfa989832542b0562acd41f00ee6` |
| /bin/audio_player | 598 | `770088607c800465ceb67a8d25f3a0b8ee78bfcc1617ae958854baa19c904a6a` |
| /bin/bt.sh | 1284 | `c39796f4dad0d53606d0a433f24a0b0aa261c156ee7dc198c37477a07e090eec` |
| /bin/connectap | 1694 | `eb0782ae63f283dd490e2f595e21b5ab9905e10abf666af1ca79ea89f08ee000` |
| /bin/debug | 2 | `4355a46b19d348dc2f57c046f8ef63d4538ebb936000f3c9ee954a27460dd865` |
| /bin/debug_server | 30740 | `bbcf763f9f66b52584c2cacb1b2959b8bdf13a85b2701e715723ab151bfd1573` |
| /bin/disconnectap | 909 | `e2a099bf955d21328f66d00be907e8fdce3f38eebf77a8de21317ed7b6836e7e` |
| /bin/display_meminfo.sh | 726 | `b652ed87db92ef420c06244b4ab0591b2a11a30395e7751650b27f01608dd42b` |
| /bin/display_version.sh | 542 | `ba7948a6ae0a88ada17fb46f77cf6f23da2f4a9b0765d3642b4e27a70a305948` |
| /bin/hold380 | 450 | `eec3bbb4eb729d4f15e2dd2003c3d69882d080099035811f1223ebf4db71ec99` |
| /bin/hoslam_env | 1332 | `1cadc84345b40b8d3444eb267ad7ad1b9170ab0f259713c9df9bc1163ecb4c6b` |
| /bin/hoslam_gyro_kgtg | 656 | `99886d24dd588ad12f288e9f5a115567fddeb473592509b68581f2648ecb5bd5` |
| /bin/hoslam_laser_angle | 670 | `49ddf1d42225e9c585767918f79b88916f4efe72191ceaa0b5a2e7c2ef3ffbe0` |
| /bin/hoslam_tof_offset | 664 | `60b7a21c36403499dbdf32e888ffacaa46bcb24dfe658a278ed07ea4880f1365` |
| /bin/kill_app.sh | 213 | `b591a5ee95b6f6a60a785c4bf16ccbfaa06e2600cbd47257f636bfd83ae8a8fb` |
| /bin/laser | 431 | `8bcee53fcdeb6d7d50ec177bcaac56ae4bd586ae02b7710a61b2f0bb635a862e` |
| /bin/reset380 | 485 | `bbe59d0bcd13087a86048a6b1910b3de58b2ab2a361d6af5faaf140824795b95` |
| /bin/rtk_hciattach | 95984 | `bc164d6528558371515b7dc1cdeb30268b7f5acc75de2dd5e8d116f49d3b0e75` |
| /bin/rtwpriv | 12684 | `49d8e7c7b7243cc672652a43c802b6607011e1155210855820d2f89437ed098c` |
| /bin/scanap | 140 | `076ae34b7d0bf3eb63e8fe34c5c236d8de06fd18cdc3911703d1ca23cbee4fc2` |
| /bin/sshd.sh | 1383 | `ceb511154a8a864c1f4d0de4387337a68cdd101978ed6214b273242fd0afae61` |
| /bin/startap | 2116 | `a7ae1315d27ef749bbb9f912111a5792acaf89e69f750a0095337fe65e10f7a0` |
| /bin/uart_log_set | 1054 | `13b181af14f9ee7c5d0b500084b40a321284a9e0d0c512a9c7e169fa003bb5a3` |
| /bin/upgrade380 | 29172 | `4c1fcc86e9f870afdd643d4854d43f1a5bfcd3182632e1150cb0ecd9397f540e` |
| /bin/usb_log_set | 1655 | `8f1d43dbd8136d15776941c4fdd5fa72ea95e5c8930adb416edcaadee58f8662` |
| /hoslam/demo_rplidar | 10477148 | `f793e93abb85a1a7b1cbe8cec1f53b2c6d9aac7c21c8fb3b956f460fe693f88c` |
| /modules/8189fs.ko | 1573752 | `1b20e5720dba89ae0d29f06c5af8ae39ee5e2205ef72039c5ec4f9149c490ecc` |
| /modules/spi_slave_irq.ko | 5988 | `c88e3c7bbef4f5108336e4513e41151ae60b7fd7add5749251fcf237588c715a` |
| /yg/ygclient | 1029752 | `cac314d837606282d9afc012fde31b89ea9a58cf5370420da0e984059ff78615` |
| /modules/4.14.14/modules.dep | 1992 | `16f430507a075bbda72f19ec9644ce3ef3f9e20425621b303d846fdca1c3ae9f` |
| /modules/4.14.14/kernel/crypto/ecdh_generic.ko | 240536 | `bc0abe682110ffd267e5ed3b18d6d338ebfc01bb64c5423fcba30a370087128c` |
| /modules/4.14.14/kernel/lib/crc16.ko | 59252 | `510738ee8a1673277a1af2de65aea5b0e92cd0bf6f4f302a5fc844befd225e5b` |
| /modules/4.14.14/kernel/fs/fat/fat.ko | 67364 | `0d227c98ea3a260d6ecfe4e0f2b2142976189645657d1227114d47a2f70f4382` |
| /modules/4.14.14/kernel/fs/fat/vfat.ko | 14272 | `a5faecc028a009af998c3a7bd8bd694f9cb4d8aef2acfc72950cc40863556f9e` |
| /modules/4.14.14/kernel/net/bluetooth/bluetooth.ko | 4892432 | `b8b911872211523e323a046eef4c46acabae667de22de0c00cbc7e697bea9287` |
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

Wi-Fi executables: `/usr/bin`; library path: `/usr/lib:/lib`. Startup scripts, driver and calibration hashes are in section 4. Use the driver, LiDAR model and calibration belonging to this firmware and device.

Timezone audit must inspect `/etc/profile`, login/startup scripts, `TZ`, `/etc/localtime` and `/root/etc/localtime`, then separately compare UTC, SSH, selected web zone, cron, native processes and log timestamps after an authorized boot. An offline Asia/Shanghai file does not prove the effective process zone. Do not offset UTC to compensate. RoboJet mismatch was recorded; Ciccio/Caccamora checks were consistent. For this exact image, unrecorded runtime checks remain pending.

## 9. Known limitations

Live LiDAR and passive navigation-memory pose/heading are unavailable. Separate mop/vacuum restriction classes and virtual-wall editing are unsupported. The owner reports one map recovery after reboot, but reliable reload after reboot or standby, native deletion/reset outcomes and physical localization remain unconfirmed on this variant. The incomplete live-map report in Issue #52 remains open.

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
