# Virtual walls on Zigma Issue04

Status (2026-12-20): integrated on the isolated PR #49 branch (agent V1.65,
zigma-core-arm V1.5, zigma-observe-arm V1.43, zigma-zones-arm V1.19).
Issue04 wall and polygon readback use the local map IPC channel, without a
process-memory zone read. Physical behavior remains untested.

Source of the protocol: `zigma-spark-980-rev-eng/demo_rplidar/analysis/virtual_wall/README.md`
and `wifi_app_server_grit/src/decompiled/wifi_app_recv.c` (`parse_work_status`,
`parse_virtual_wall_set` @0x1fb84), `robot_comm.c` (type 0x11 handler).

## Path

| Step | What happens |
|---|---|
| Web UI | The existing **Wall** tool (already used for Okami/X-Style) is shown when `capabilities.virtual_walls` is true. That is now also the case for profile `zigma-issue04` outside demo mode. |
| Agent | `set_forbidden` with `kind:"virtual_wall"`. On Issue04, a wall edit puts every wall in `virtual_wall_info`. A zone edit sends no walls, so its wire format is the same as before. Polygon restriction classes (`can_clean`, `can_mop`) stay supported on Issue04; this build is not treated as "legacy". |
| zigma-zones-arm | Only for the exact app-server SHA `8084000b…516c` and hoslam `1b2751ef…e664`. Walls become `{ProtocolVersion, cmd_origin, laser_wall_line_x, laser_wall_line_y}` and are sent as mtype 1. `forbidden_zone_info` is omitted, so the app server sends only hoslam type 5 (walls) and then 0x10 (readback); the zones stay as they are. |
| App server | Negates Y, sends type 5 and then publishes `laser_wall_line_x/y` plus `forbidden_zone_info` on map SHM after the configuration readback. Empty arrays represent no walls or polygons. |
| zigma-core-arm | Retains the validated complete configuration in `wall-config.json` with receiver identity and current map ID. A new map ID invalidates the previous report; historical map records cannot replace it. |
| zigma-observe-arm | Reads the complete report only from the active core generation and matching map. It reconstructs walls first and polygons afterward in `map.zones`, using the vendor's already-negated Y (`x+ox`, `y+oy`). Issue04 zones no longer enter the process-memory zone reader. |

The agent confirms an update the same way as a zone update: it waits until the observed
`zones` equal the target, for up to 30 s, with walls ordered first.

## Notes and risks

- hoslam's `VirtualWall_add_lines` resets the line vector before adding, so type 5 replaces
  the whole wall set, and an empty list clears it.
- While no map is shown, hoslam routes type 5 into `Relocation_append_virtual_walls_locked`
  (append). If a wall turns up twice after an edit, this is the cause. The readback makes it
  visible in the UI.
- hoslam rejects walls unless `StateControl_is_stopped()`. The agent already requires an
  idle robot with no error.
- Up to 12 walls and 12 polygons.
- If a valid complete configuration readback is missing, Issue04 zone publication waits for it
  instead of treating an unknown wall or polygon list as empty. This can temporarily hide zones after a
  core restart or map switch.

## Field test

1. Docked, NoError: add one short wall in an open area. It should appear in red within a few
   seconds, and the zone chips should list "Wall 1".
2. Delete it. The list should be back to the polygons only.
3. Optional: a short clean, to watch the robot stop at the wall.
