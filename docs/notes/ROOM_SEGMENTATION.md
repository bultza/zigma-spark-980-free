# Room segmentation in the web UI

## What the user gets

Map toolbar → **Rooms** (shown only when `capabilities.rooms` is true):

- rooms drawn over the map, one color each, labeled `Room N`
- click rooms (or their chips) to select; selection order is the cleaning order
- **Clean selected rooms** → `selected_zone` (mtype 1 → hoslam 0x40)
- **Merge rooms** (exactly 2 selected) → `zone_merge` (mtype 11 → hoslam 0x25)
- **Split room** (exactly 1 selected) → draw a line wall to wall → `zone_split`
  (mtype 11 → hoslam 0x24)

All actions require the robot idle or docked with `NoError`.

## Units

`room_point_x/y` and `split_line_x/y` are `round(world_m / 0.05 × 10)` with y
already negated by the app server, so on both axes

```
grid_cell = native / 10 + MapOrigin        native = (grid_cell − MapOrigin) × 10
```

The Issue04 outlines were overlaid on its raster. Original and UART use the
same app command parser and coordinate conversion. Puron, RoboJet and X-Style
also convert split coordinates to 0.05 m per ten native units in the reviewed
app binaries. Their room outlines still need a populated map and live readback
to confirm placement.

## Pieces

| Layer | Change |
|---|---|
| `zigma_rooms_command.h` | strict encoder: `split ID X1 Y1 X2 Y2`, `merge A B`, `clean ID:TIMES…` (≤16 rooms, times 1–3) |
| `zigma-zones-arm --rooms [--dry-run] …` (V1.21) | checks both receivers' SHA-256 against three Zigma pairs and exact Puron, RoboJet and X-Style pairs before `msgsnd`; dry run prints `mtype json`; split/merge use a request ID, wait for corresponding vendor replies and serialize edits with a local lock |
| `zigma_rooms_api.h`, agent V1.68 | `GET /api/rooms`; `POST /api/commands` actions `room_split`, `room_merge`, `room_clean`; capability `rooms`; optional `--core-dir` (default `/tmp/zigma-core`) |
| `zigma_command_feedback.h` | `room_clean` confirmed by `SelectClean`/`AutoClean` |
| `src/web` | Rooms tool, panel, en/de/es strings |

### How results are confirmed

For split/merge, the helper sends `req_zone_info`, the edit and `save_zone_info`
in sequence through mtype 11. Each command carries a fresh `extend.zigma_request_id`.
The app server echoes it in `zone_info_rsp`, `zone_split_rsp` or `zone_merge_rsp`,
and `zone_save_rsp` on the map SHM channel. `zigma-core` retains the correlated
command, ID and `result_code` in `room-response.json` and the latest non-empty
room list in `room-snapshot.json`, bound to the receiver generation and map.
The helper checks each reply before the next command. No vendor memory offsets are
read to decide whether an edit was accepted.

After the save reply, the agent waits for a new `room_zone_info` signature on
the same map. It reports `applied` only on a changed room list; a 20 s timeout
means updated geometry was not observed, so the physical result remains
unconfirmed. `zone_info_rsp` can carry an empty list, which never replaces a
known room list. The web UI does not issue `req_zone_info` by itself.

## Tests

`make -C src/robot test-rooms-command test-zone-commands test-core-raw-status
test-spatial-feedback`, `node installer/tests/test_rooms_web.js`.

## Open

- Puron, RoboJet and X-Style use the reviewed room IPC path in this isolated
  branch. QEMU has not confirmed an edit, save and fresh room snapshot through
  navigation. The helper stops without claiming a change when replies or a
  usable room list are missing; see `ROOM_WALL_VARIANT_REVIEW.md`.
- Room cleaning without "room mode" (hoslam 0x41/0x42) has not been observed.
  If the robot ignores `selected_zone`, room mode may have to be switched on first.
- Per-room policies (`save_zone_info`) and order (`set_clean_policy`) are not exposed yet.
