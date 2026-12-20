# Room and wall protocol review by variant

Status: 2026-12-20, isolated PR #49 integration branch. This is a protocol
review and QEMU software check, not physical validation.

## Zigma variants

| Vendor pair | Rooms | Walls | Evidence and decision |
|---|---|---|---|
| Original/Issue01b app `4cf07099…9a9a`, nav `b10fc7b4…255` | Enabled for this pair | Enabled for this pair | Includes Ciccio, Ciccia, Caccamora and other images with these exact executables. The app room parser is instruction-for-instruction equivalent to Issue04 after linked addresses are normalized (286/286 instructions); its map-config, editing-room and room-result senders have the same sizes. In QEMU the app parsed one wall and `req_zone_info`; navigation returned `zone_info_rsp`. |
| Issue04 app `8084000b…516c`, nav `1b2751ef…e664` | Enabled for this pair | Enabled for this pair | mtype 11 room commands and echoed `extend`/`result_code`; wall mtype 1 and map SHM configuration readback. Room and zone observation use core IPC reports. Issue34 and FW4.5.56 identify the same pair. |
| UART app `ce4c8235…f7fc`, nav `188bef9d…607` | Enabled for this pair | Enabled for this pair | The app room parser is also instruction-for-instruction equivalent to Issue04 (286/286 normalized instructions); its map-config, editing-room and room-result senders have the same sizes. QEMU logged the wall coordinates and parsed `req_zone_info`; navigation's queue was full before a reply. |

## Other variants

| Family | Current geometry path | What would be needed for rooms without RAM offsets |
|---|---|---|
| Puron (`784fbcda…d912` / `6b7b1109…d8`) | Classified polygon quads sent directly to navigation by mtype 6, followed by type 16 readback. No wall editor. | Rooms enabled for this exact pair in the isolated branch. App and navigation implement query, split, merge and save with the Zigma native opcodes and 0x17c records. QEMU navigation returned `EAGAIN`; physical edit/save and fresh snapshot remain to verify. |
| RoboJet Issue08 and Okami Issue09 (`8e323cfe…6c` / `f793e93a…8c`) | Legacy polygon JSON. Its app uses native query `0x2a` and save `0x22`, translating the shared JSON interface; navigation handles both plus split/merge and 0x114 room records. | Rooms enabled for this exact pair. QEMU navigation returned `EAGAIN` before an edit result; physical edit/save and changed geometry remain to verify. |
| Okami Issue15 (`2431bc88…3034` / `74781c54…6034`) | Existing wall editor uses `laser_wall_line_x/y` and configuration feedback. | This app lacks the room command strings. Keep rooms disabled; retain the independently verified wall route. |
| RoboJet X-Style Issue16 (`c8257951…b1b6` / `dc9fb51d…fade`) | Existing native mtype 5/6 wall/polygon edits and type 16 readback. App and navigation implement room query, split, merge and save with 0x13c records. A QEMU query returned `zone_info_rsp` with the echoed request ID, `result_code:1` and map 20. | Rooms enabled for this exact pair. Physical edit/save and fresh geometry remain to verify; the emulator's navigation queue returned `EAGAIN` during edit probes. |
| Reconstructed or unclassified images | No exact supported room pair. | First identify both running executable hashes and the command/readback contract. |

The reviewed pairs share the mtype 11 JSON room adapter. The UI and both
edit helpers require matching app and navigation identities; another brand or
an unreviewed mixed pair remains disabled. A matching command name in a
non-Zigma binary is insufficient to enable editing: the coordinates,
navigation opcode, save behavior and refusal code must also match. Existing
non-Zigma wall paths are unchanged by this branch.

### Native room path in the reviewed binaries

An offline disassembly of each exact app/navigation pair found more than room
command strings. The app translates mtype 11 JSON to native messages; the
navigation message receiver dispatches split, merge, query and save to room
code. The native room record size differs by family, so these binary records
must remain inside the vendor app/navigation pair.

| Pair | Native query / split / merge / save | Room record | Static navigation evidence |
|---|---|---|---|
| Zigma Issue04 | `0x2d` / `0x24` / `0x25` / `0x2e` | `0x17c` | Query reads editing rooms; split and merge call `RoomCleaning`; save writes room info to relocation backups and requests disk save. |
| Puron Issue01a/03 | `0x2d` / `0x24` / `0x25` / `0x2e` | `0x17c` | The navigation receiver branches on all four codes and calls its room split/merge functions; save consumes the room records. |
| RoboJet Issue08 / Okami Issue09 / Abir Issue12 reconstructed | `0x2a` / `0x24` / `0x25` / `0x22` | `0x114` | The receiver calls `RoomCleaning::split_room`/`merge_room`, sends their result back to the app, and on save calls `set_rooms` plus `Relocation::SetDiskSave`. |
| X-Style Issue16 / Ciccia-adapted | `0x2d` / `0x24` / `0x25` / `0x2e` | `0x13c` | The receiver branches on all four codes, calls its split/merge routines, and consumes the family-specific save records. |
| Okami Issue15 / repaired | No mtype 11 room route observed | — | The app ignored all room probes in QEMU; navigation alone cannot make the common JSON interface work. |

This establishes **implemented native room capability** for the Puron,
RoboJet and X-Style pairs. The isolated branch enables those exact pairs;
its helper requires correlated edit/save replies and the agent requires a
changed room snapshot before reporting an applied edit. QEMU has not observed
that complete sequence on a real map. `EAGAIN` is not evidence that the
feature is absent.

### Extended non-Zigma QEMU probes

The app accepted `req_zone_info`, split, merge and save messages on Puron
Issue01a/03, RoboJet Issue08, Okami Issue09, reconstructed Abir Issue12, and
X-Style Issue16/Ciccia-adapted. Puron, RoboJet and X-Style converted a split
coordinate of 10 native units to 0.05 m. Query replies were observed on
Puron03, Abir12 and X-Style, with `result_code:1` and no usable room list.
Navigation returned `EAGAIN` for the attempted edits; no split, merge, save
or changed room snapshot was confirmed. Okami Issue15 and its repaired image
ignored all four messages. The isolated branch enables only the reviewed
Puron, RoboJet and X-Style pairs and keeps Okami15 disabled.

Native maps were also placed in disposable QEMU layers for two images that
had none: Puron03 received Puron01a `relo6` MAP_16–21 and Okami09 received
RoboJet08 `relo2` MAP_11. Each guest advertised the imported map ID, yet
navigation still returned `EAGAIN`. Ciccio's `relo7` map has a different
format and was not copied across families. X-Style already had `relo4`
MAP_20, and Okami15 had MAP_0. A saved map ID alone does not establish room
editing support.

## Validation boundary

The host tests exercise command encoding, request IDs, response matching,
acceptance/refusal/save order and wall conversion. QEMU checks executable
selection and IPC behavior on representative Zigma pairs; its finite MCU
replay does not establish real room segmentation or physical wall enforcement.

## QEMU Zigma checks

| Variant | Observed result |
|---|---|
| Issue04, previously installed local mode | Core V1.5, helper V1.19, observer V1.43 and agent V1.65 executed in disposable layers. The core received an empty `laser_wall_line_x/y` configuration report over map IPC. With fuller MCU replay, the helper's wall command returned rc 0 and the vendor logged one wall at `(10,-15)`–`(12,-15)`. Navigation's queue returned `EAGAIN`, and a later IPC readback still had empty walls, so wall application was **not confirmed**. The vendor also parsed `req_zone_info`, but no room reply arrived; the helper returned rc 1 and made no change claim. Full split/merge and physical wall enforcement remain unconfirmed in this emulator. |
| Issue01b, original boot | Branch binaries V1.20/V1.44/V1.67 executed; app/nav hashes were `4cf07099…9a9a` / `b10fc7b4…255`. The wall helper dispatched and the vendor logged one wall with the expected coordinates. In a separate disposable run, the local core received map IPC and correlated `zone_info_rsp` with the request ID, map 16 and `result_code:1`. Navigation reported zero rooms, so the helper stopped before merge and did not claim a change. The wall readback stayed empty after dispatch because navigation's queue returned `EAGAIN`. |
| UART, original boot | Branch binaries V1.20/V1.44/V1.67 executed; app/nav hashes were `ce4c8235…f7fc` / `188bef9d…607`. The local core received an empty wall configuration over map IPC. The wall helper dispatched and the vendor logged one wall with the expected coordinates, but its later readback stayed empty. It parsed `req_zone_info`; the navigation queue returned `EAGAIN`, so no room response was observed. |

All three runs reached Linux userspace and exited QEMU without a kernel panic;
the original images and backing layers retained their hashes. The room tests
with synthetic replies cover the edit/save sequence that QEMU's limited room
state and navigation backlog could not complete.

A positive wall helper exit means the SysV message was dispatched, not that
navigation applied it. The web keeps the edit pending until map feedback; the
Issue04 QEMU readback stayed empty. App V1.68 exposes room editing for the
three Zigma pairs plus exact Puron, RoboJet and X-Style pairs and hides it
when the navigation profile is missing, Okami15 or an unreviewed mix.
