# Wet cleaning support (branch `feature/wet_clean`)

Date: 2026-12-04. Branched from `main` (`b8d8988`).

Sources: [`zigma-spark-980-rev-eng/wifi_app_server_grit/analysis/protocol/README.md`](https://github.com/isabekov/zigma-spark-980-rev-eng/blob/master/wifi_app_server_grit/analysis/protocol/README.md) (README §3.3,
§6.4, §7.3, §9 and `live-2026-12-04.md`) and
[issue #31](https://github.com/bultza/zigma-spark-980-free/issues/31).

## What the web UI does now

- A badge above the start button shows **Dustbin · vacuuming**, **Water tank · mopping**
  or **Accessory unknown**.
- **With the dustbin:** the button reads **Start vacuuming** and you pick the fan power,
  as before.
- **With the water tank:** the button reads **Start mopping**. The fan selector is replaced
  by **Water flow** (1 Low, 2 Medium, 3 High), and a new level is sent as soon as you
  pick it. When paused, the button reads **Resume mopping**.
- **Check again** sends the selected water flow. The robot does not always notice a swap
  while docked, but it does notice on the next water command. With the dustbin fitted, the
  command changes nothing else.
- `Max` is not offered: MCU 4.05.56 refused it in the live tests.

## How it works

| Part | Change |
|---|---|
| Observer (`zigma_observe.c`) | Reads the app server's status cache: fan code 11 = water tank, water code 11 = dustbin. Reports `accessory` (`dustbin` / `water_tank` / `unknown`) and `water {raw, level, name}`. Only on the 100-byte cache variants (`zigma`, `zigma-issue04`); other variants report `unknown`. |
| `zigmactl.c` | New `mop [1-3]`: water level, start (`02 22 02`), water level again after 500 ms (like `clean` does with the fan). New `setwater 1-3`: water level only, never starts cleaning. |
| `zigmactl_status.h` | `status` prints an `Accessory:` line; `status --json` has `accessory` and `water`. |
| Agent API (`zigma_agent.c`) | New `setwater` action (`water_level` 1–3). `clean` / `resume` accept `clean_mode: "mop"` with `water_level`, which runs `zigmactl mop`. Without these fields the old behaviour is unchanged. Demo mode simulates the accessory; **Check again** swaps it. |
| Web (`index.html`, `app.js`, `style.css`) | Badge, water selector, mode-specific button labels, **Check again**. |
| Docs | `USAGE.md` (new commands, "Vacuuming and mopping" section); `robot-variants/zigma-spark-980-issue04.md` (water and accessory rows). |
| Tests | `installer/tests/test_ctl_status.py`: new `test_accessory_and_water`. |

Water levels: CLI 1 / 2 / 3 → native Low 2 / Default 0 / High 1 (sub-opcode `0x25`), the
same byte mapping as the fan (sub-opcode `0x24`).

## Checks

- **Command bytes:** captured from `zigmactl` on a temporary local SysV queue. They match
  the live captures exactly:

  | Command | Frames |
  |---|---|
  | `mop 1` | `aa0302250229`, `aa0302220226`, `aa0302250229` |
  | `mop` (default 2) | `aa0302250027`, `aa0302220226`, `aa0302250027` |
  | `setwater 3` | `aa0302250128` |
  | `clean 2` | `aa0302240026`, `aa0302220226`, `aa0302240026` (unchanged) |

- **API:** the agent ran on the host with a stand-in for `zigmactl`. Each request called
  the right command (`setwater 3`, `mop 1`, `clean 2`, `mop 2`); bad values (`clean_mode`
  `"wet"` or `1`, `water_level` 4, missing level) were rejected.
- **UI:** screenshots in headless Chromium of both states, desktop and mobile; they render
  correctly.
- **Tests:** `test_ctl_status` 11/11 OK; `test_available_controls.js` passes.
  `test_geometry_controls.js` fails, but it fails on `main` too. 14 Python tests could not
  run because `paramiko` is not installed.
- **Builds:** host and ARM (musl) builds without warnings; clang-format 23.1.5 applied.
