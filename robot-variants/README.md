# Robot variants

One technical dossier per received firmware case, with the same numbered structure. Each dossier describes the original firmware, its memory layout, command protocols and supported features. The historical hacking narrative remains in [hack/HISTORY.md](../hack/HISTORY.md).

## Variant directory

| Variant | Flash / kernel | Native family | Installer profile |
| --- | --- | --- | --- |
| [zigma-spark-980/ciccio](zigma-spark-980-ciccio.md) | direct / #20 | zigma | `ciccio-original-kernel20` |
| [zigma-spark-980/caccamora](zigma-spark-980-caccamora.md) | direct / #20 | zigma | `ciccio-original-kernel20` |
| [zigma-spark-980/ciccia](zigma-spark-980-ciccia.md) | overlay / #23 | zigma | `ciccia-original-kernel23` |
| [zigma-spark-980/issue-01b](zigma-spark-980-issue01b.md) | direct / #16 | zigma | `direct-kernel16` |
| [zigma-spark-980/issue-04](zigma-spark-980-issue04.md) | overlay / #23 | russian | `issue04-russian-original` |
| [zigma-spark-980/issue-10](zigma-spark-980-issue10.md) | direct / #16 | zigma | `ciccio-issue10-kernel16` |
| [zigma-spark-980/issue-20](zigma-spark-980-issue20.md) | direct / #20 | zigma | `zigma-spark-980-issue20-kernel20` |
| [puron/issue-01a](puron-issue01a.md) | overlay / #23 | puron | `puron` |
| [puron/issue-03](puron-issue03.md) | direct / #20 | puron | `puron` |
| [robojet-x-one/issue-08](robojet-x-one-issue08.md) | direct / #16 | robojet | `robojet-issue08-kernel16` |
| [okami-u100-plus/issue-09](okami-u100-plus-issue09.md) | overlay / #23 | robojet | `okami-u100-plus-issue09-kernel23` |
| [okami-u100-plus/issue-15](okami-u100-plus-issue15.md) | direct / #11 | issue15 | `okami-u100-plus-issue15-kernel11` |
| [robojet-x-style/issue-16](robojet-x-style-issue16.md) | overlay / #23 | xstyle | `robojet-x-style-issue16-kernel23` |
| [abir-x8 / iHub X8 Argentina / issue-40](abir-x8-issue40.md) | direct / #16 | puron | `abir-x8-argentina-puron-kernel16` |
| [abir-x8/issue-12](abir-x8-issue12.md) | direct / #20 | robojet | `abir-x8-issue12-kernel20` |
| [zigma-spark-980/fw-4.5.56](zigma-spark-980-fw-4.5.56.md) | overlay / #34 | russian | `spark980-fw4556-overlay20` |
| [zigma-spark-980/UART 2026-12-12](zigma-spark-980-uart-20261212.md) | overlay / #34 | zigma UART | `zigma-uart-20261212` |
| [zigma-spark-980/issue-34 — firmware 4.5.58](zigma-spark-980-issue34.md) | overlay / #33 | russian | `spark980-fw4558-issue34-overlay20` |

## Y-pattern mopping and Do not disturb

Source support was added on 10 December 2026 for all six exact app-server hashes
used by the 17 dossiers above. Each compatibility table records the evidence for
its own case. Shared executable hashes establish software contracts; they do not
transfer physical validation between robots. The Issue36 owner confirmed the
RC32 controls on Issue04 and reported that DND mutes voice prompts. Physical
validation of these options on the other variants remains pending.

In current source (13 December 2026), both Home-card controls stay visible with
any accessory. Y-pattern applies only when mopping with the water tank; it can
be configured beforehand. Accessory changes do not reset either setting. The shared
[wet-cleaning guide](../docs/notes/WET_CLEANING.md#y-pattern-mopping-and-do-not-disturb-issue-36)
is the canonical description of the UI, API, cache semantics and required
component versions. These are source capabilities, not a claim that an older
release package contains them. Partial cases below retain their unknowns.

## Flash geometry quick comparison

| Family | Partition starts (hex) | Rootfs / separate firmware |
| --- | --- | --- |
| Direct five-partition | 0, 100000, 110000, 410000, a10000 | 6 MiB / none |
| Original overlay six-partition | 0, 50000, 60000, 360000, b60000, 1000000 | 8 MiB / 16 MiB |
| Firmware 4.5.56 / 4.5.58 overlay | 0, 50000, 60000, 360000, 760000, c00000 | 4 MiB / 20 MiB |

All three total 32 MiB. Each dossier records exact partition sizes and image-specific hashes. The profile name `spark980-fw4556-overlay20` refers to the 20-MiB firmware geometry; its Linux build is #34. Issue34 uses the same geometry with Linux build #33 and its own exact profile.

## Reading the dossiers

Start with the compatibility table. **Implemented** refers to source support, **verified** must name the device and observation, **pending** is not established, and **not implemented** means the adapter is missing. Compatibility refers to the original device and its firmware. A shared Linux build or native pair does not imply shared flash offsets, MCU, Wi-Fi, LiDAR or calibration.

All hashes are full SHA-256 unless explicitly described otherwise. Partition hashes include padding. Addresses are labelled by address space; unknown values remain explicit. Firmware files, owner maps and credentials stay private. Dossiers retain their original evidence dates; dated capability updates describe newer source support. Software support depends on the installed component versions.

## Partial cases and naming

- **Issue02:** only an installer log is recorded; direct layout reported, three blocks differed between reads, native/kernel combination unknown. It cannot be assigned another case’s hashes or memory layout.
- **Issue06:** the reported native pair/RTL8723DS matches the Issue04 family; a complete independent image/component inventory is not established here. See [Issue04](zigma-spark-980-issue04.md).
- Ciccio, Ciccia and Caccamora have separate dossiers even where binary hashes match, because acquisition and hardware observations differ.

## Common dossier layout

1. Summary and compatibility
2. Identity and provenance
3. Flash layout and partition hashes
4. Executables and component hashes
5. Process memory and address contracts
6. Communications and command formats
7. Maps, coordinates and persistence
8. Boot, hardware and timezone
9. Known limitations
10. Technical references
11. Additional protocol details

New cases must preserve this structure, including explicit unknowns. Use [TEMPLATE.md](TEMPLATE.md). Technical discoveries belong in their variant dossier; `hack` retains the story and shared hacking procedures.
