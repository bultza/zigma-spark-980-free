# Web UI and robot controls

How the local web interface of Zigma Free controls the robot. The process names and IPC keys were checked on a Spark 980 running firmware 4.5.56 with the `spark980-fw4556-overlay20` profile. Sources are in `src/robot/src/` and `src/web/`.

## Short answer

Yes, the web server sends commands to factory programs. `free-zigma-agent-arm` never drives the robot directly. It talks to the two factory programs that keep running, `wifi_app_server_grit` and `demo_rplidar`, through the same System V message queues the factory cloud client `ygclient` used. In local mode, `ygclient` is stopped and Zigma takes its place on those queues.

## Architecture

```
 Browser ──HTTPS/HTTP :8765, Bearer token──▶ free-zigma-agent-arm   (web server, API, scheduler, Telegram)
                                                   │ starts a small helper per action
           ┌───────────────┬───────────────┬───────┴───────┬───────────────┬──────────────┐
        zigmactl     zigma-area-arm  zigma-zones-arm  zigma-maps-arm  zigma-options-arm  zigma-settings
           │               │               │               │               │           (hostname, time,
           ▼               ▼               ▼               ▼               ▼            NTP; no IPC)
     ┌──────────── System V message queues (keys from ftok("/", N)) ─────────────┐
     │ queue 1  (0x010f037a) → app server   JSON commands (what the cloud sent)  │
     │ queue 2  (0x020f037a) ← app server   replies / "Connected" handshake      │
     │ shm 3    (0x030f037a, 200 KiB) + sem 4   map frames                       │
     │ queue 14 (0x0e0f037a) → navigation   binary commands                      │
     └───────────────────────────────────────────────────────────────────────────┘
           ▼                                   ▼
   wifi_app_server_grit                 demo_rplidar
   "app server": cleaning logic,        HOSLAM navigation/SLAM, LiDAR,
   status, voice, records, maps         map, pose, no-go zones
           ▲                                   ▲
           └──── read-only /proc/<pid>/mem ────┘
                 zigma-observe-arm → /tmp/zigma-free/observation/status.json, map.json
```

`ipcs` on the robot confirms these objects: message queues `0x010f037a`, `0x020f037a` and `0x0e0f037a`, the 204800-byte shared memory `0x030f037a`, and semaphore `0x040f037a`.

## Three channels

### 1. Commands, written to the factory queues

| Action | Helper | Channel | Payload |
|---|---|---|---|
| Clean, mop, pause, resume, dock, suction, water flow | `zigmactl` (`/root/bin/zigmactl`) | queue 14 | 6-byte frame `aa …`: `02 22 02` clean, `02 22 03` dock, `02 26 00` pause, `02 24 xx` fan level, `02 25 xx` water flow. `mop` is `02 25 xx` followed by `02 22 02` |
| Clean an area | `zigma-area-arm` (web UI), `zigmactl cleanzone x,y,w,h` (SSH) | queue 1 | `{"WorkStatus":"PlanningRect","planning_rect_x":[…],"planning_rect_y":[…],"cmd_origin":"app"}`, the same JSON the phone app sent via the cloud |
| No-go zones | `zigma-zones-arm` | queue 1 (queue 14 for Puron navigation) | Classified zone JSON, read back by a type 16/17 query |
| Volume, crossing obstacles, continue cleaning | `zigma-options-arm` | queue 1 | Native settings messages (`Volume`, `over_ridge`, `ContinueCleaning`) |
| Restore or delete a saved map | `zigma-maps-arm` | queue 1, or queue 14 on some robots | Profile-specific native map messages |
| Go to a point, park at the dock, set heading | `zigmactl goto`, `gotoblock`, `dockblock`, `setheadingblock` | queue 1 | Navigation JSON |

Before sending, `zigma-area-arm`, `zigma-zones-arm`, `zigma-maps-arm`, `zigmactl cleanzone` and manual driving check who is reading the target queue. They get the reader's PID from `msgctl(IPC_STAT)` (`msg_lrpid`) and hash `/proc/<pid>/exe`, and refuse unless that is a reviewed `wifi_app_server_grit` or `demo_rplidar` build. The other `zigmactl` commands (clean, mop, pause, resume, dock, fan, water flow, goto) and `zigma-options-arm` send without this check; they rely on the installer, which installs the full stack only on recognised firmware. This is why the exact binary hashes in the firmware profile matter.

### 2. Replies, read from the factory queues

`zigma-core-arm` (`zigma_core.c`, with transport in `zigma_local_ipc.c`) takes `ygclient`'s place as the only reader of the reply queue (queue 2) and the map shared memory.
- At start it sends the local handshake `{"ProtocolVersion":"1.0","Connected":true}` and asks for the map once (`{"send_map_flag":true}`).
- It then caches the status reports and map frames that `wifi_app_server_grit` pushes, under `/tmp/zigma-core` and `/root/zigma-free/data/core-records`.
- It refuses to run while `ygclient` or `daemon` is alive, because two readers would steal each other's messages.

### 3. Observation, reading memory without sending anything

`zigma-observe-arm` (`zigma_observe.c`) reads memory from `wifi_app_server_grit` and `demo_rplidar` through `/proc/<pid>/mem`. The memory offsets are chosen by the SHA-256 of each running executable:
- `zigma_app_profile.h` for the app server
- `zigma_navigation_profile.h` for navigation

Spark 980 firmware 4.5.56 uses the `zigma-issue04` profile for both.
- **What it reads:** working state, battery, vendor error code, cleaning statistics, which accessory is fitted (dustbin or water tank, on firmware with the 100-byte status cache), the map grid, robot pose, path, zones and the live LiDAR scan.
- **How it names states:** each firmware's native state codes are mapped to one vocabulary (for example native 4 and 70 become `Hibernating` and `CleanDone`). See [STATE_READERS.md](../src/robot/STATE_READERS.md).
- **Where it writes them:** `/tmp/zigma-free/observation/status.json`, `map.json` and, while the LiDAR view is open, `laser.json`. The web API and `zigmactl status` read these files.
- **Inputs it combines:** `/tmp/app_server.log` and the `zigma-core-arm` cache.

## Factory programs

| Program | Role | In local mode |
|---|---|---|
| `/root/app_server/wifi_app_server_grit` | App server: the cleaning state machine, voice prompts, cleaning records and saved maps, and receiving the app's commands | **Running.** Receives commands on queue 1 |
| `/root/hoslam/demo_rplidar` | Navigation: HOSLAM SLAM, LiDAR, motion planning, zones | **Running.** Receives commands on queue 14 and its memory is read |
| `/root/yg/ygclient` | Cloud client (vendor servers), linking the queues to the internet | **Stopped** by the `S70yg` wrapper; `zigma-core-arm` replaces it |
| `/root/app_server/daemon` | Supervisor that restarts the programs above | **Stopped** by the `S99daemon` wrapper; `zigma-mode` supervises the local programs instead |
| `/root/bin/wpa_supplicant`, `/root/bin/wpa_cli`, `/root/bin/hostapd`, `/usr/sbin/udhcpd`, `/sbin/udhcpc` | Wi-Fi | **Used**, but started by `zigma-network-arm` instead of the vendor scripts `S60wifi`, `S61network` and `S63ap` |
| `/root/bin/hold380` | Vendor helper that holds the AM380 in reset | Hash-checked by the firmware profile. `zigmactl reboot` runs `hold380 && reboot`, so both processors restart together |

Motors and sensors are driven by the AM380 chassis microcontroller, which appears as `AM380` in `/tmp/app_server.log`. `demo_rplidar` opens the SPI link to it (`/dev/spidev0.1`) and the LiDAR port (`/dev/ttyS1`); The AM380 UART (`/dev/ttyS0`) is its log and firmware-update port; in normal operation no program holds it open (`wifi_app_server_grit` opens it only in a factory AM380 upgrade test). Zigma never touches this hardware directly; everything goes through the two running factory programs. See [SYSTEM_ARCHITECTURE.md](SYSTEM_ARCHITECTURE.md) for the overall picture.

## What the web server does itself

`free-zigma-agent-arm` (`zigma_agent.c`) serves the web page from `/root/zigma-free/src` and the REST API on port 8765:
- `/api/status`, `/api/map`, `/api/laser`
- `/api/commands`, `/api/maps`, `/api/schedules`, `/api/sessions`
- `/api/settings`, `/api/telegram`, `/api/voices`, `/api/ssh`, `/api/about`
- `/api/backup/nor`

It checks the Bearer token (`/root/zigma-free/data/access.token`) and then runs the matching helper for each command:
- `clean`, `pause`, `resume`, `dock`, `setfan`, `setwater` (`clean` and `resume` take `clean_mode: "mop"` to mop instead)
- `area_clean`, `set_forbidden`, `restore_master`
- `volume`, `over_ridge`, `continue_clean`
- `reboot`, `name`, `timezone`, `ntp_server`, `ntp_sync`
- `play_song`, `random_song`, `custom_command`, `area_unit`

It also checks each command before sending it:
- **Area cleaning** requires no error (`error == "NoError"`), a fresh status or an active local link, and an idle state: `Standby`, `PileCharging`, `DirCharging`, `charging`, `idle`, `CleanDone`, `Hibernating`, `Pause` or `paused`.
- **No-go zone editing** requires the same, except that `Pause` and `paused` are not accepted.
- **`CleanDone` and `Hibernating`** (finished and parked, or asleep) are accepted on every firmware profile. Both checks share `geometry_idle()` in `zigma_agent.c`. Earlier versions accepted `Hibernating` only on `robojet-issue08`, which kept these buttons disabled after a clean ([PR #22](https://github.com/bultza/zigma-spark-980-free/pull/22)). Accepting the command means it was sent, not that a sleeping robot carried it out.

The web page (`src/web/app.js`) applies the same rules (`zoneEditingReady()`, `geometryIdle()`). For example, a robot in `Hibernating` with `VendorError20` greys out both "Clean an area" and "No-go zone" because of the error, not the state. `VendorError20` is the trap error: voice prompt `52_UI_VOICE_ERROR_20_TRAP.mp3`.

Beyond that, it handles everything that needs no factory program:
- schedules (`/root/etc/crontabs/root` via `zigma-cron`)
- cleaning history and its master-map library (`/root/zigma-free-master-maps`)
- Telegram (`zigma-curl-arm`)
- songs and voices
- SSH key management (`/root/.ssh/authorized_keys`)
- the NOR backup download
- hostname, timezone and NTP via `zigma-settings`

The only internet traffic is NTP time sync (`time.google.com` by default, via `zigma-settings` and `S96ntpsync`) and, if you set it up, Telegram.

## Process tree in local mode

Parent PIDs observed on the robot:

```
init
├── zigma-mode serve → zigma-mode run      mode supervisor (replaces vendor daemon)
│   ├── zigma-core-arm                     queue/shm bridge (replaces ygclient)
│   └── zigma-network-arm                  Wi-Fi owner + local pairing AP
│       ├── wpa_supplicant
│       └── udhcpc
├── zigma-observe-arm                      read-only memory observer   ┐ started detached (nohup nice -n 10)
├── free-zigma-agent-arm                   web UI / API on :8765       ┘ by zigma-free-service (S98zigma-free)
│   └── (per request) zigmactl | zigma-area-arm | zigma-zones-arm |
│                     zigma-maps-arm | zigma-options-arm | zigma-settings
├── wifi_app_server_grit                   factory, untouched
└── demo_rplidar                           factory, untouched
```
