# Room segmentation in the web UI

Status: **deployed 2026-12-16 as `v1.1-rc41-rooms1`; split, merge and room
cleaning not yet field-tested on the robot.** The room list is read live.

Firmware basis: `zigma-spark-980-rev-eng/demo_rplidar/analysis/room_segmentation/README.md`
and `wifi_app_server_grit/analysis/protocol/json_messages.md` (mtype 11).
Only the exact reviewed pair is accepted: `wifi_app_server_grit`
`8084000b…516c` (profile `zigma-issue04`) and `demo_rplidar` `1b2751ef…e664`.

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

Confirmed by overlaying the live outlines on the raster: they fit the free space.

## Pieces

| Layer | Change |
|---|---|
| `zigma_rooms_command.h` | strict encoder: `split ID X1 Y1 X2 Y2`, `merge A B`, `clean ID:TIMES…` (≤16 rooms, times 1–3) |
| `zigma-zones-arm --rooms [--dry-run] …` (V1.15) | checks both receivers' SHA-256 before `msgsnd`; dry run prints `mtype json` |
| `zigma_rooms_api.h`, agent V1.61 | `GET /api/rooms`; `POST /api/commands` actions `room_split`, `room_merge`, `room_clean`; capability `rooms`; optional `--core-dir` (default `/tmp/zigma-core`) |
| `zigma_command_feedback.h` | `room_clean` confirmed by `SelectClean`/`AutoClean` |
| `src/web` | Rooms tool, panel, en/de/es strings |

### How results are confirmed

`zigma-core` keeps `room_zone_info` from every shm-3 document but not the
factory `result_code`. The agent records the room-list signature at dispatch;
a later snapshot with a different list → `applied`; no change within 20 s →
`unchanged` (the robot refused: e.g. a split whose pieces are smaller than the
robot footprint, hoslam result -4). `zone_info_rsp` may carry an empty list, so
an empty list never replaces a known one, and the UI never sends `req_zone_info`.

## Tests

`make -C src/robot test-rooms-command`, `node installer/tests/test_rooms_web.js`.

## Open

- Room cleaning without "room mode" (hoslam 0x41/0x42) has not been observed.
  If the robot ignores `selected_zone`, room mode may have to be switched on first.
- Per-room policies (`save_zone_info`) and order (`set_clean_policy`) are not exposed yet.
