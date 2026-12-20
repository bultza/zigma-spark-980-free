# Room and wall protocol review by variant

Status: 2026-12-20, isolated PR #49 integration branch. This is a protocol
review and QEMU software check, not physical validation.

## Zigma variants

| Vendor pair | Rooms | Walls | Evidence and decision |
|---|---|---|---|
| Issue04 app `8084000b…516c`, nav `1b2751ef…e664` | Enabled only for this exact pair | Enabled only for this exact pair | mtype 11 room commands and echoed `extend`/`result_code`; wall mtype 1 and map SHM configuration readback. The new implementation uses `msgsnd` and core IPC reports for both, with no new process-memory offsets. |
| Issue01b app `4cf07099…9a9a`, nav `b10fc7b4…255` | Disabled | Disabled | Existing classified polygon path remains. Room helper refuses this app SHA. Original Ciccia/Ciccio belong to the same executable family, so repeating the room hash gate on both adds little protocol coverage. |
| UART app `ce4c8235…f7fc`, nav `188bef9d…607` | Disabled | Disabled | Distinct executable pair and configuration path. Room and wall command/reply contracts have not been established for this build. |

## Other variants

| Family | Current geometry path | What would be needed for rooms without RAM offsets |
|---|---|---|
| Puron (`784fbcda…d912` / `6b7b1109…d8`) | Classified polygon quads sent directly to navigation by mtype 6, followed by type 16 readback. No wall editor. | Verify mtype 11 parser, navigation opcodes, room units and an echoed response on map SHM. The Issue04 pair gate must stay closed until then. |
| RoboJet Issue08 and Okami Issue09 (`8e323cfe…6c` / `f793e93a…8c`) | Legacy polygon JSON. The RoboJet app contains room command names and room send functions, but that alone does not establish matching geometry or result semantics. | Trace the specific parser and navigation reply, then test request correlation and a fresh room snapshot. |
| Okami Issue15 (`2431bc88…3034` / `74781c54…6034`) | Existing wall editor uses `laser_wall_line_x/y` and configuration feedback. | Keep that wall route; independently establish room commands and observation before enabling rooms. |
| RoboJet X-Style Issue16 (`c8257951…b1b6` / `dc9fb51d…fade`) | Existing native mtype 5/6 wall/polygon edits and type 16 readback. Offline parser analysis identifies `req_zone_info`, split, merge and save names. | Confirm X-Style room coordinate conversion, reply codes, `extend` echo and map snapshot freshness in its own build. |
| Reconstructed or unclassified images | No exact supported room pair. | First identify both running executable hashes and the command/readback contract. |

An IPC-only room implementation is plausible on builds that emit the same
correlated map response and room geometry. A matching command name in a binary
is insufficient to enable editing: the coordinates, navigation opcode, save
behavior and refusal code must also match. Until each pair is verified, the UI
keeps room editing disabled. Existing non-Issue04 wall paths are unchanged by
this branch.

## Validation boundary

The host tests exercise command encoding, request IDs, response matching,
acceptance/refusal/save order and wall conversion. QEMU checks executable
selection and IPC behavior on representative Zigma pairs; its finite MCU
replay does not establish real room segmentation or physical wall enforcement.

## QEMU Zigma checks

| Variant | Observed result |
|---|---|
| Issue04, previously installed local mode | New core V1.4 and helper V1.18 executed in a disposable layer. The core received an empty `laser_wall_line_x/y` configuration report over map IPC. The vendor parsed `req_zone_info`, but navigation's queue returned `EAGAIN`, so no room reply arrived. The helper timed out with rc 1 and did not report a changed room. The full split/merge and wall-edit behavior remains unconfirmed in this emulator. |
| Issue01b, original boot | Branch binaries executed; app/nav hashes were `4cf07099…9a9a` / `b10fc7b4…255`. A room merge attempt returned rc 1 at the app identity gate before dispatch. |
| UART, original boot | Branch binaries executed; app/nav hashes were `ce4c8235…f7fc` / `188bef9d…607`. A room merge attempt returned rc 1 at the app identity gate before dispatch. |

All three runs reached Linux userspace and exited QEMU without a kernel panic;
the original images and backing layers retained their hashes. The room tests
with synthetic replies cover the successful sequence that the Issue04 QEMU
navigation backlog could not complete.
