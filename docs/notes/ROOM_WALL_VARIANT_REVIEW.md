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

| Native pair | Rooms | Walls | Evidence and limit |
|---|---|---|---|
| Puron (`784fbcda…d912` / `6b7b1109…d8`) | Enabled for this exact pair | Existing polygon route; no wall editor | The app accepts mtype 11 query, split, merge and save. In QEMU, split units `10` became `0.05 m`; the app uses the same room navigation opcodes and a room-result sender with `room_zone_info`, `extend`, `result_code` and `map_id`. Navigation returned `EAGAIN`, so no edit was confirmed. Issue01a has native `relo6` maps; Issue03 did not. |
| RoboJet Issue08 and Okami Issue09 (`8e323cfe…6c` / `f793e93a…8c`) | Enabled for this exact pair | Existing legacy polygons | The app accepts the same room JSON, converts `10` to `0.05 m`, and its result sender includes room geometry, echoed `extend`, result code and map ID. Its internal query opcode is `0x2a` rather than Zigma's `0x2d`; the native RoboJet app performs that translation. QEMU navigation returned `EAGAIN`, including when Okami09 was supplied with RoboJet's native `relo2` map. |
| RoboJet X-Style Issue16 (`c8257951…b1b6` / `dc9fb51d…fade`) | Enabled for this exact pair | Existing native wall/polygon route | Query returned a correlated `zone_info_rsp` with map 20 and `result_code:1`; split and merge parsed the same JSON and units. Its native `relo4` MAP_20 exists. Navigation returned `EAGAIN` for edits, so success and updated room geometry remain unconfirmed. |
| Okami Issue15 (`2431bc88…3034` / `74781c54…6034`) | Disabled | Existing wall editor | The app lacks the room commands and ignored all four mtype 11 probes in QEMU despite having native MAP_0. The repaired image has the same result. |
| Reconstructed or unclassified image | Only if its running app/navigation hashes match one of the pairs above | Existing route by profile | Abir Issue12 reconstructed matches the RoboJet pair; X-Style adapted matches the X-Style pair. An unreviewed mixed pair stays disabled. |

Room selection is separate from wall selection. Each app receives the common
room JSON through mtype 11 and translates it to its own navigation opcode;
the helper never sends those opcodes directly. The UI and helper require both
running executable identities. The agent reports an edit only after the
correlated reply and changed room geometry, so a parsed message or successful
`msgsnd` alone does not become an applied result. Existing non-Zigma wall
paths remain unchanged.

## Validation boundary

The host tests exercise command encoding, exact pair selection, request IDs,
response matching, acceptance/refusal/save order and wall conversion. QEMU
checks executable selection and IPC behavior on each distinct non-Zigma pair;
its finite MCU replay does not establish successful native room editing or
physical wall enforcement.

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
Issue04 QEMU readback stayed empty. App V1.68 exposes room editing for the six
reviewed native pairs and hides it when the navigation profile is missing or
an unreviewed mix. Wall editing still uses its own profile gates.

## QEMU non-Zigma checks and map fixtures

The disposable runs tested `req_zone_info`, `zone_split` and `zone_merge` with
nonexistent room IDs 254/255, then `save_zone_info`. Puron Issue01a, Puron
Issue03, RoboJet Issue08, Okami Issue09, Abir Issue12 reconstructed, X-Style
Issue16 and its Ciccia-adapted image all logged the native room commands.
Okami Issue15 and its repaired image ignored them. X-Style and the no-map
Puron/Abir builds returned a correlated query refusal (`result_code:1`);
the other navigation queues returned `EAGAIN`. No split, merge or save reply
confirmed an edit. All nine representative boots reached Linux userspace,
closed QEMU normally and left original/backing images unchanged.

Issue03 was also booted with the six native `relo6` Puron maps and index from
Issue01a, copied only into its writable QEMU layer. Okami09 was similarly
booted with RoboJet08's native `relo2` MAP_11 and index. Both advertised the
fixture's saved map ID (`HisMapId` 21 and 11 respectively), but their
navigation queues still returned `EAGAIN`. Issue16 already had native
`relo4` MAP_20; Issue15 already had MAP_0. Ciccio's `relo7` MAP_16 cannot be
copied as a native map into these different format families. A saved map ID
does not prove an active room list or native edit completion.

Four further disposable runs staged helper V1.21 and agent V1.68 on Puron
Issue01a, RoboJet Issue08, X-Style Issue16 and Okami Issue15. The first three
passed the exact room-pair identity gate; the helper requested rooms and
returned rc 1 without sending an edit when no accepted room list arrived.
Okami15 was rejected before dispatch. All four boots exited normally with
original and backing image hashes unchanged.
