# How Zigma Free works: system architecture

This guide explains how the parts of a Zigma Spark-980 running Zigma Free fit together: the web UI, the Zigma programs, the factory programs, the LiDAR, map management and the physical controls (buttons, IR remote, dock). It stays at the level of "who talks to whom and why". For byte-level details, follow the links at the end.

The diagrams are Graphviz files in [`architecture/`](architecture/). Each `.dot` file is the editable source and the `.svg` next to it is the rendered picture. See [Editing the diagrams](#editing-the-diagrams).

## The short answer

**Yes, Zigma Free still uses the factory programs, on purpose.** It does not drive motors, read the LiDAR or compute maps itself. Two factory programs keep doing all of that:

| Factory program | What it does | In Zigma Free local mode |
|---|---|---|
| `wifi_app_server_grit` (the **app server**) | The robot's "brain" for user-level behaviour: the cleaning state machine (idle, cleaning, returning, charging, error), settings, voice prompts, cleaning records and the saved-map catalog. It is what the phone app used to talk to. | **Running, unchanged** |
| `demo_rplidar` (**navigation**) | HOSLAM navigation: reads the LiDAR, builds the map (SLAM), knows where the robot is, plans paths, respects no-go zones, docks, and talks to the chassis controller that drives the motors. | **Running, unchanged** |
| `ygclient` (cloud client) | Connected the robot to the manufacturer's cloud and relayed the phone app's commands. | **Stopped.** Its job is done locally by Zigma Free. |
| `daemon` (supervisor) | Restarted the programs above if they crashed. | **Stopped.** Replaced by `zigma-mode`. |

What Zigma Free adds is everything the dead cloud and phone app used to provide: a local web UI, a REST API, schedules, cleaning history, a map library, Wi-Fi management and optional Telegram control. It does this by **taking the seat of `ygclient`**: it sends the same messages the cloud used to send, through the same local message queues, and it reads the robot's state without changing it.

## The hardware, in one paragraph

The robot has two boards. The **AM580 main board** runs Linux and all the programs in this document. The **AM380 chassis controller** is a separate microcontroller with its own firmware. It drives the wheels, brushes and fan and reads the bumpers, cliff sensors, IR receivers, buttons and battery. The LiDAR is connected directly to the main board (UART `/dev/ttyS1`). The AM380 is connected to the main board over SPI (`/dev/spidev0.1`) and a UART (`/dev/ttyS0`). Of the two factory programs, `demo_rplidar` opens the LiDAR port and the SPI link, so **navigation is the program that talks to the motors and sensors**. `/dev/ttyS0` is the AM380's log and firmware-update port. In normal operation no program holds it open: the app server opens it only in a factory AM380 upgrade test, after stopping navigation. The app server plays voice prompts with `madplay`. See [hardware-connections.md](hardware-connections.md) for the wiring.

### Serial ports and device files

The main board has three UARTs. No device name mentions the LiDAR: there is no `/dev/lidar`, and the LiDAR is not a USB device (`/dev/ttyUSB*`). You find it by checking which process has each port open (`ls -l /proc/<pid>/fd`):

| Device | UART (MMIO) | Opened by | Purpose |
|---|---|---|---|
| `/dev/ttyS0` | `0x1c28000` | no process held it open when checked. The app server opens it only in a factory AM380 upgrade test; navigation has an AM380 log reader for it (`DEV_HOSLAM_380_LOG`) that was not active | AM380 log and firmware-update link |
| `/dev/ttyS1` | `0x1c28400` | `demo_rplidar` | **LiDAR**, 115200 baud |
| `/dev/ttyS2` | `0x1c28800` | kernel console (`console=ttyS2,115200`), `autologin`, `debug_server` | Debug console |

`demo_rplidar` also holds `/dev/spidev0.1` and `/dev/spi_irq` (the SPI link to the AM380). Observed on a running robot, kernel 4.14.14 (armv7l).

Only one reader can take bytes from a UART cleanly. To capture raw LiDAR data yourself, pause navigation first (`kill -STOP $(pidof demo_rplidar)`) and resume it afterwards (`kill -CONT …`). Otherwise both readers get corrupted scans. Zigma Free never does this. It reads the scan from navigation's memory instead (see [The LiDAR path](#the-lidar-path)).

## The whole system on one page

![Overview of Zigma Free in local mode](architecture/1-overview.svg)

Read the picture from top to bottom:

1. **Your devices.** The browser, the optional Telegram app and SSH all end up at Zigma Free. The IR remote does not: it talks straight to the robot's hardware (see [Physical controls](#physical-controls-ir-remote-buttons-and-the-dock)).
2. **Zigma Free** (blue, everything under `/root/zigma-free`).
   - `free-zigma-agent-arm`: the web server and API on port 8765. It is the only program the browser talks to.
   - Short-lived **helpers**, one per kind of command. The agent (or you, over SSH) runs one, it sends one message and exits.
   - `zigma-core-arm`: reads the app server's replies and map frames, the job `ygclient` used to do.
   - `zigma-observe-arm`: reads the factory programs' memory, read-only, to publish status, map and LiDAR data.
   - `zigma-network-arm`: owns Wi-Fi and the local pairing portal.
   - `zigma-mode`: starts and watches `zigma-core-arm` and `zigma-network-arm`, and decides between local mode and vendor mode.
3. **System V IPC** (grey cylinder): the factory programs' own message queues and shared memory. This is the "socket" Zigma Free plugs into.
4. **Factory programs** (orange): unchanged.
5. **Hardware** (green).

### The three ways Zigma Free touches the factory programs

| Channel | Direction | Used by | What travels |
|---|---|---|---|
| **Command queues** (queue 1 and queue 14) | Zigma → factory | Helpers (`zigmactl`, `zigma-area-arm`, …) | Queue 1: JSON messages, the same ones the phone app sent through the cloud (for example "clean this rectangle"). Queue 14: short binary frames for navigation (start, pause, dock, fan level). |
| **Reply queue + map shared memory** (queue 2, shm 3) | factory → Zigma | `zigma-core-arm` | Status reports and map frames the app server pushes, as it used to push them to the cloud. |
| **Memory observation** (`/proc/<pid>/mem`) | factory → Zigma, read-only | `zigma-observe-arm` | Work state, battery, error code, the live map grid, the robot's position and path, zones and the latest LiDAR scan. Nothing is ever written. |

Queue numbers come from `ftok("/", N)`, so queue 1 has the key `0x010f037a`, queue 14 has `0x0e0f037a`, and so on. You can list them on the robot with `ipcs`.

**Why read memory as well as the replies?** The app server only pushes some information, and only at its own pace. Things like the exact position, the live LiDAR scan or the navigation path are never sent, so the observer reads them where the factory programs keep them. Where each value sits in memory differs between firmware builds, so the observer first takes the SHA-256 of each running executable and picks the matching layout. An unknown build gets no spatial data rather than wrong data.

## How a command travels

![Command path from the web UI to the factory programs](architecture/2-commands.svg)

Every command follows the same pattern:

1. **Web UI → agent.** The page sends `POST /api/commands` with the web token (`Authorization: Bearer …`). Requests without the token are refused.
2. **Agent checks the state.** Before doing anything that moves the robot or changes its map, the agent checks the latest observed status:
   - Is there an error?
   - Is the robot idle (for example, area cleaning needs `Standby`, charging, finished (`CleanDone`), asleep (`Hibernating`) or paused)?
   - Is the status fresh?
   - Does the request match the map currently loaded?
   The web page applies the same rules to grey out buttons, but the agent decides.
3. **Agent runs one helper.** Each helper knows one message format, sends it, and exits.
4. **Some helpers check who is listening.** `zigma-area-arm`, `zigma-zones-arm`, `zigma-maps-arm`, `zigmactl cleanzone` and manual driving ask the kernel which process reads the target queue, hash that process's executable, and refuse to send unless it is a reviewed factory build. A message with the wrong format for a given firmware could confuse it.
   The other `zigmactl` commands (clean, mop, pause, resume, dock, fan, water flow, goto) and `zigma-options-arm` send **without** this check. For them, the only protection is the installer's firmware check: Zigma Free is installed in full only on recognised firmware.
5. **Factory program acts.** The app server or navigation receives the message exactly as if it came from the old phone app or cloud.

| What you do in the web UI | Helper | Queue | Who receives it |
|---|---|---|---|
| Clean, mop, pause, resume, return to dock, fan level, water flow | `zigmactl` | 14 | navigation |
| Clean an area (rectangle) | `zigma-area-arm` (web UI), `zigmactl cleanzone` (SSH) | 1 | app server |
| Go to a point, park at the dock | `zigmactl goto…` | 1 | app server |
| Edit no-go zones | `zigma-zones-arm` | 1 (14 on Puron builds) | app server (navigation) |
| Restore or delete a saved map | `zigma-maps-arm` | 1 or 14, depends on the build (deleting goes straight to navigation on Puron and, since Maps V1.25, Issue04) | app server / navigation |
| Volume, crossing thresholds, continue after recharge | `zigma-options-arm` | 1 | app server |
| Name, time zone, NTP | `zigma-settings` | none | Linux only |
| Reboot | `zigmactl reboot` | none | Holds the AM380 in reset with the factory `hold380`, then reboots Linux, so both processors restart together |

**Example: "Clean an area".**
- You draw a rectangle on the map and press **Clean area**.
- The page converts it to map coordinates and posts `{rects, map_context}`.
- The agent checks that the robot is idle with no error, and that `map_context` still matches the loaded map.
- It runs `zigma-area-arm`, which builds the factory's own `PlanningRect` JSON, checks the app server's identity and puts the message on queue 1.
- The app server turns the rectangle into a navigation job and passes it to `demo_rplidar`, which drives the robot via the AM380.
- The web UI sees the robot start through the observation path described next.

The agent does not wait for a "done" reply. Sending a command does not prove the robot carried it out. The web UI only shows what the robot reports afterwards.

**Schedules** use the same helpers. The agent writes cron lines such as `/root/bin/zigmactl clean` into `/root/etc/crontabs/root`, and the factory BusyBox `crond` runs them at the set time. Because they run on the robot's own clock, schedules work without Wi-Fi.

## How the web UI sees the robot: status, map and LiDAR

![Read-only paths for status, map and LiDAR](architecture/3-observation.svg)

Three independent read paths feed the agent. None of them sends commands:

1. **Observer** (`zigma-observe-arm`). It reads both factory programs' memory, follows the factory log `/tmp/app_server.log`, and writes small JSON files in RAM under `/tmp/zigma-free/observation/`:
   - `status.json`: work state, battery, error, cleaning statistics, position.
   - `map.json`: the live map grid, path and zones.
   - `laser.json`: the latest LiDAR scan.
2. **Core** (`zigma-core-arm`). At start it sends the app server the same "connected" handshake the cloud client used to send, and asks for the map once. After that it receives whatever the app server pushes on queue 2 and the map shared memory. It caches that in `/tmp/zigma-core` and keeps persistent records under `/root/zigma-free/data/core-records`. It refuses to run while `ygclient` or the factory `daemon` is alive, because two readers of one queue would steal each other's messages.
3. **Agent's own records.** Cleaning sessions, events and schedules are stored under `/root/zigma-free/data`.

The **web UI polls** the agent:
- `/api/status` about every 2.5 seconds.
- `/api/map` on every refresh while the Control page is open, so also about every 2.5 seconds.
- `/api/laser` about once per second, only while the LiDAR view is open.

There is no push channel, so a page left open simply keeps polling.

### The LiDAR path

The LiDAR spins and sends distance readings over UART to `demo_rplidar`. Navigation uses them for SLAM and keeps the latest scan in memory. Zigma Free never opens the LiDAR port itself, because that would take it away from navigation.

To show the scan:
- The LiDAR view calls `/api/laser`.
- Each call renews a **6-second lease file** (`laser-demand`).
- While the lease is valid, the observer copies the scan from navigation's memory into `laser.json`, as 360 distances in millimetres. It takes a new scan at most every 2 seconds, so the picture changes about every 2 seconds even though the page asks every second.
- The agent checks the file is fresher than 3 seconds and comes from the running observer, then returns it.
- Close the view and the lease runs out, so the observer stops reading scans.

The scan reflects what navigation last received. It is not a separate measurement.

## Map management

![Where maps live and who moves them](architecture/4-maps.svg)

There are four kinds of "map", kept in different places:

| Map | Where | Owner | How Zigma Free uses it |
|---|---|---|---|
| **Live map** | memory of `demo_rplidar` | navigation | Read by the observer and drawn in the Map tab, with the robot position, path and zones. |
| **Saved native maps** (the factory catalog) | `/root/hoslam/MAP_<slot>` | app server / navigation | Listed and previewed by `zigma-maps-arm` **read-only**. The robot loads one of them to relocalize after a restart. |
| **Map library** (Zigma's own copies) | `/root/zigma-free-master-maps` | Zigma Free | Immutable copies you save from the web UI, so a good map can be brought back after the robot rebuilds or loses it. |
| **History snapshots** | agent data | Zigma Free | Each finished cleaning session keeps the map and path it was cleaned on, shown in History. |

Rules that keep maps safe:
- **Viewing never sends anything.** The catalog, previews and library are read from files.
- **Saving a copy** only writes to the map library.
- **Restoring a copy** goes through the factory's own import path, the one the cloud used to download a map:
  - `zigma-maps-arm` validates the copy and builds the same kind of `tar.gz` the cloud sent.
  - It backs up the current native maps.
  - It sends the import message on queue 1.
  - The app server then replaces its catalog and loads the map.
  - Until the robot confirms the new map, the agent hides map geometry, so that you don't draw zones on a map that is about to change. See the [pending map restoration guard](../src/README.md#pending-map-restoration-guard).
- **Deleting / clearing** native maps uses a build-specific factory message and needs an idle robot. On Issue04 (Spark 980 firmware 4.5.56) the app server's own delete message crashes it, so `zigma-maps-arm` sends the delete to navigation on queue 14 instead, as it already did for Puron. Clearing the active map still goes through the app server.
- **Saved maps can be rendered on a computer.** `src/computer/map-render` reuses the robot's own map decoder to turn copied `MAP_<slot>` files into full-resolution PNG/JPG images, instead of the small preview the robot serves.
- **No-go zones and area cleaning** carry a `map_context`. If the robot has loaded a different map since the page was drawn, the agent refuses the command instead of applying coordinates to the wrong map.

## Physical controls: IR remote, buttons and the dock

![IR remote, buttons and dock inputs](architecture/5-physical-inputs.svg)

The IR remote, the buttons on the robot and the dock's infrared beacons **never pass through Zigma Free**:

- **IR remote and buttons.** The IR receivers and buttons are on the chassis side, read by the AM380. The press reaches the factory programs, which react as they always did: start, dock, or the arrow keys' "remote control" drive mode, which the app server times out by itself. The app server contains this logic (`robot_start_remote_control`, `remote control start/stop/timeout`).
- **Dock beacons.** The dock sends left, centre and right infrared signals. Navigation uses them to line up with the dock (`ir_dock_*` in `demo_rplidar`).
- **What Zigma Free sees.** Only the result. When the remote starts a clean, the observer sees the work state change to cleaning, and the web UI shows it a few seconds later like any other state change.

What this means in practice:
- The IR remote keeps working in local mode, exactly as before (confirmed during the manual-control trials).
- Zigma Free **cannot block or override** the remote or buttons. Its locks (for example the navigation lock used by `zigmactl drive` and `wake`) only stop other Zigma commands. A remote press during a Zigma command can still change what the robot does. [WAKE.md](../src/robot/WAKE.md) and [MANUAL_CONTROL.md](../src/robot/MANUAL_CONTROL.md) note this.

Not traced yet: how exactly the remote's codes travel from the AM380 to the app server. Since no program holds `/dev/ttyS0` in normal operation, they most likely arrive over SPI through navigation, but this is not confirmed. For using the robot this makes no difference.

### Infrared on the main board: no device, no transmitter

There is **no infrared device file** on the main board. Linux only receives decoded results from the AM380. Checked on a running robot:

- No `/dev/lirc*`, and no `/sys/class/rc` or `/sys/class/lirc` (where Linux puts IR remote devices).
- `/proc/bus/input/devices` is empty: the board has no input devices at all.
- The device tree has no node with "ir" in its name.

The factory programs show where the infrared data ends up:

| Program | Strings | What it means |
|---|---|---|
| `wifi_app_server_grit` | `Infrared_Receiver`, in a list with `LeftWheel_Corotation`, `CollisionBar`, `WaterTank`, `Geomagnetism`, … | Probably the factory self-test list of chassis parts. The receiver belongs to the chassis. |
| `wifi_app_server_grit` | `robot_start_remote_control`, `remote control start/stop/timeout` | Remote key presses arrive already decoded. |
| `demo_rplidar` | `left_signal`, `center_signal`, `right_signal`, `dock_closed`, `max_ir_chan`, `navigation_dock_signal` | Navigation receives per-channel dock beam readings from the AM380. |
| `demo_rplidar` | `aovw_chan`, `aovw_signal`, `last_see_avoid_chan` | Probably "avoid virtual wall", a reaction to an infrared barrier beacon. This is a guess from the abbreviation and has not been confirmed. |

**No infrared transmitter is usable from Linux.** Neither program contains anything that sends infrared signals (no `ir_send`, `emitter` or `transmit` strings). The things that transmit are the remote, the dock (left, centre and right beams) and, if the model has one, a virtual-wall beacon. `WallInspection_Right` in the self-test list is probably a wall-following distance sensor. Sensors like that contain an infrared emitter, but the AM380 controls it and it does not send codes.

To watch infrared events, look at the SPI traffic between `demo_rplidar` and the AM380 (`/dev/spidev0.1`), not at a Linux device.

## Other services

| Service | How it works |
|---|---|
| **Schedules** | Cron lines run `zigmactl` at the set time (see above). The clock is kept by `S01time`/NTP, set in Settings. |
| **Time (NTP)** | `S96ntpsync` and `zigma-time-sync` set the clock with `ntpdate`, at boot and when you ask in Settings. The server is `time.google.com` unless you choose another one. This is internet traffic. |
| **Cleaning history** | Built by the agent from its own event records and the core records. Nothing goes to a cloud. |
| **Telegram** (optional) | The agent polls the Telegram Bot API through `zigma-curl-arm` (HTTPS with a bundled CA list), receives your commands and sends notifications. Only if you set it up. |
| **Voices and songs** | Voice prompts are MP3 files in `/root/voice`, played by the app server. The agent can replace and restore them and play songs. |
| **Wi-Fi** | `zigma-network-arm` runs the factory `wpa_supplicant` and `udhcpc` with the saved network. When you request it with the button, it opens its own setup access point `ROBOT-XXXXXX` with a small page to change Wi-Fi or add an SSH key ([USAGE.md](../USAGE.md)). |
| **Vendor cloud** | Known vendor hostnames are redirected to the robot itself in `/etc/hosts`, and `ygclient` is not started, so the robot has no reason to contact the old cloud. |
| **NOR backup** | The agent can read the 32 MiB flash and offer it as a download (`/api/backup/nor`). |

## Boot and supervision

![Boot order and supervision](architecture/6-boot.svg)

On boot, BusyBox `init` runs the start scripts in `/root/etc/init.d` in order:

1. **Factory programs start as always.**
   - `S50app` starts the app server.
   - `S51hoslam` starts navigation with the robot's own calibration.
2. **The cloud is skipped.**
   - The factory scripts `S70yg` and `S99daemon` are wrapped by a small Zigma guard.
   - If `/root/zigma-free/local-mode.lock` exists, the guard exits, so `ygclient` and `daemon` never start.
   - Without the lock file, the guard runs the original script, and the robot boots exactly as from the factory (**vendor mode**).
3. **Zigma Free starts.**
   - `S98zigma-free` runs `zigma-free-service boot`, which starts the observer and the agent.
   - `S98zigma-mode` bind-mounts `inittab.local` (the factory `inittab` plus one respawn line) over `/etc/inittab` and tells `init` to reload it. That respawn line keeps `zigma-mode` running.
   - `zigma-mode` starts and watches `zigma-core-arm` and `zigma-network-arm`.
4. **Schedules.** `S97crond` runs the schedules.

**Activation is a trial first.** The installer turns local mode on for 240 seconds. If SSH and the web UI are not confirmed in that time, or the robot reboots, it falls back to vendor mode by itself. Only after you confirm (`activate accept`) does local mode stay on. Nothing in the factory firmware is deleted. Removing the lock file and the guards returns to vendor mode, and the NOR backup can restore everything. See [INSTALLATION_PROCESS.md](INSTALLATION_PROCESS.md).

## Design rules worth knowing

- **Factory code is used, never modified.** No factory executable is patched or replaced. Zigma Free only stops two of them (`ygclient`, `daemon`) and takes their place.
- **Exact identity before installing, and before complex commands.** The installer installs the full stack only on firmware whose SHA-256 hashes are all listed in a profile; unknown firmware gets SSH only. The observer, the area, zones, maps and manual-drive helpers, and `zigmactl cleanzone` also check the running program's hash each time. The other basic commands (`zigmactl`, `zigma-options-arm`) rely on the install-time check.
- **Read-only where possible.** Status, maps and LiDAR are observed. Commands are short, one-shot messages in the factory's own format.
- **The robot decides.** A sent command is not a finished action. The UI shows what the robot reports afterwards.
- **Local only.** No cloud. The only internet traffic is NTP time sync (`time.google.com` by default) and, if you set it up, Telegram.

## Still closed and still factory

These parts still run factory code that Zigma Free depends on:
- The AM380 firmware.
- The two factory programs (cleaning logic, SLAM, docking).
- The Linux kernel and boot loader.

Replacing them is the long-term plan in the [main README](../README.md#plan-for-the-future). Until then, Zigma Free can only do what the factory programs accept. That's why, for example, multiple cleaning areas in one run were accepted by the parser but failed on the robot ([MULTI_AREA_CLEANING.md](../hack/MULTI_AREA_CLEANING.md), on the `feature/multi_area_clean` branch).

## Where to look next

| Topic | Document or source |
|---|---|
| Message formats, queue keys, process tree | [WEB_UI_AND_CONTROLS.md](WEB_UI_AND_CONTROLS.md) |
| Installation and activation, step by step | [installer/README.md](../installer/README.md), [INSTALLATION_PROCESS.md](INSTALLATION_PROCESS.md), [installer/BUILD.md](../installer/BUILD.md) |
| Building the programs | [src/README.md](../src/README.md) |
| Using the robot day to day | [USAGE.md](../USAGE.md) |
| Board wiring | [hardware-connections.md](hardware-connections.md) |
| Agent / API | `src/robot/src/zigma_agent.c` |
| Observer | `src/robot/src/zigma_observe.c`, `zigma_app_profile.h`, `zigma_navigation_profile.h`; state names in [STATE_READERS.md](../src/robot/STATE_READERS.md) |
| Reply bridge | `src/robot/src/zigma_core.c`, `zigma_local_ipc.c` |
| Maps | `src/robot/src/zigma_maps.c`, `zigma_map_*.h`; host renderer in `src/computer/map-render/` |
| Web UI | `src/web/app.js` |
| Boot and mode | `installer/robot/src/zigma-mode`, `zigma-free-service`, `installer/robot/activate.sh` |

## Editing the diagrams

The diagrams are written in Graphviz's text format, which keeps them reviewable in git. To change one, edit its `.dot` file and render it again:

```sh
cd docs/architecture
dot -Tsvg 1-overview.dot -o 1-overview.svg      # one diagram
for f in *.dot; do dot -Tsvg "$f" -o "${f%.dot}.svg"; done   # all of them
```

Graphviz is in the `graphviz` package on Debian/Ubuntu. Dia is not needed. If you prefer to edit by hand in a drawing tool, the SVG files open in Inkscape, and Dia can import SVG and export Dia files.
