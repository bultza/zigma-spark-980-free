# How the free robot programs talk to the vendor processes

The C programs in `src/robot/src` never call functions inside the stock
`/root/app_server/wifi_app_server_grit` (app server) or
`/root/hoslam/demo_rplidar` (SLAM/navigation). They do not link against them,
load them, start them, or inject calls into them: there is no
`PTRACE_SETREGS`, `PTRACE_POKETEXT` or code injection anywhere. Both vendor
programs keep running as normal stock processes. The zigma programs are
separate, statically linked ARM programs (see `src/robot/Makefile`) that work
with those processes from outside, in four ways.

The vendor addresses in the source comments (`0x233f30`, `0x19aec` and so on)
are reverse-engineering notes. They record which vendor function handles a
message or fills a variable, so the zigma code knows what format to send and
where to read. Nothing ever jumps to those addresses.

## 1. Sending messages to the vendor's message queues (the main command path)

The two vendor programs already talk to each other, and to their cloud
client, through System V message queues. The zigma tools look those queues up
with `msgget(key, 0)`, which never creates a queue, and drop in messages in
the vendor's own format.

| Queue key | Receiver (checked) | Used by | What is sent |
|---|---|---|---|
| `ftok("/",1)` | `wifi_app_server_grit` | `zigma_observe.c`, `zigma_options.c`, `zigma_area.c`, `zigma_area_command.h` (`zigmactl cleanzone`), `zigma_zones.c`, `zigma_map_library.h`, `zigma_map_restore.h`, `zigma_navigation.h` | JSON text in the cloud/app protocol, e.g. type 8 `{"ProtocolVersion":"1.0"}` asks for system info; type 9 restores or deletes a map; type 1 clears |
| `ftok("/",14)` | `demo_rplidar` | `zigmactl.c`, `zigma_map_delete_puron.h`, `zigma_map_delete_issue04.h`, `zigma_zones.c`, `zigma_area.c` | Binary frames `[len32][AA 03 b0 b1 b2 checksum]` for movement, fan and water-flow commands (`send_command` in `zigmactl.c`), plus zone and map-ID messages. Saved-map deletion on Puron and Issue04 is type 27 `{u32 length, u32 id}` (`navigation_map_send`), because the Issue04 app server crashes on its own delete message |
| `ftok("/",1..4)`: request queue, response queue, 200 KB shared memory, 2 semaphores | `wifi_app_server_grit` (zigma side attaches only) | `zigma_local_ipc.c`, `zigma_core.c` | `zigma-core` takes the place of the vendor cloud client. It sends `{"Connected":true}` and `{"send_map_flag":true}`, reads replies from the response queue, and reads the map from shared memory (attached `SHM_RDONLY`) |

Before every send there is a safety check. `msgctl(IPC_STAT)` returns the PID
that last read from the queue (`msg_lrpid`). The code then confirms that
`/proc/<pid>/exe` is the expected binary and that its SHA-256 matches a known
firmware build (`zigma_app_profile.h`, `zigma_queue_identity.h`,
`zigma_native_identity.h`, `zigma_zones.c`). If the binary is unknown, nothing
is sent. This is how one codebase supports several firmwares ("zigma",
"puron", "zigma-issue04", "robojet-issue08", "okami-issue15",
"robojet-x-style-issue16"), whose message formats differ slightly.

So in effect, "calling" a vendor feature means sending the same message the
vendor's app or cloud would send. The vendor's own message handler then runs
its code (e.g. `send_msg_to_hoslam_app` at `0x19aec`, or the type 16 handler
at `0x76faa`).

## 2. Reading process memory through `/proc/<pid>/mem` (reading state)

For data that no message exposes, the tools open `/proc/<pid>/mem` read-only
and `pread` from fixed addresses that are only valid for one firmware build:

- **App server status cache** (`zigma_app_profile.h`,
  `zigma_puron_settings.h`, `zigma_map_native.h`): the 88–100-byte
  system-info block copied by `recv_packet`, the `system_info_init` flag,
  voice volume and the current map ID.
- **demo_rplidar SLAM state** (`zigma_issue15_active.h`,
  `zigma_issue15_spatial.h`, `zigma_issue15_progress.h`,
  `zigma_laser_observer.h`, `zigma_xstyle_*.h`, `zigma_map_native.h`): the
  live map raster, trajectory, laser pose and active map ID, read from the
  vendor's objects (`CommVSLAM::GetMap`, `Relocation::Instance`,
  `GetCurrentLaserPosition`).

Before trusting an address, the code checks that the right code is there: it
reads a few bytes of vendor machine code at a known address and compares them
(`zigma_map_native.h`). It also reads guard flags and values twice to catch
them changing mid-read.

## 3. Writing to memory under ptrace (the only write into a vendor process)

`zigma_manual_exit.h` is used by `zigmactl` for manual-drive release/pause,
on the Caccamora firmware only. It:

1. stops every thread of `demo_rplidar` with `PTRACE_SEIZE` and
   `PTRACE_INTERRUPT`;
2. uses `PTRACE_GETREGS` to make sure no thread is currently inside the queue
   code (`0x1bc580`–`0x1bc800`);
3. `pwrite`s a 5-byte event (`1b 00 …` for pause or `14 a1 …` for release)
   through `/proc/<pid>/mem` into a free slot of the vendor's in-memory ring
   buffer (`0x4a9130`), then publishes the new write pointer at
   `0x4a9004 + 8`; the pointer write is the commit and is never retried;
4. detaches with `PTRACE_DETACH`.

The vendor's own loop then finds the event and handles it as if it came from
its own code. The vendor's registers and code are never changed.

## 4. Passive sources and system commands

- They read `/tmp/app_server.log`, the vendor's log file, to learn whether a
  map restore succeeded (`zigma_map_restore.h`) and to parse vendor state
  codes (`zigma_observe.c`).
- `/proc/<pid>/stat` start times keep a PID from being mistaken for a new
  process with the same number (`zigma_process.h`).
- `zigmactl reboot` runs the stock `/root/bin/hold380 && reboot` so the AM380
  controller is held and restarted in step (`zigmactl.c`).

## How the programs fit together

| Program | Role | Vendor interaction |
|---|---|---|
| `free-zigma-agent` | HTTP/JSON API server and scheduler (cron), with Telegram support; runs the other tools as child processes | Mostly indirect, through the tools it runs; checks `demo_rplidar` identity and start time to decide whether observed data is fresh |
| `zigma-observe` | Polls status and maps; writes `/tmp/zigma-free/observation/status.json` and `map.json` | Queues (1), memory reads (2), log (4) |
| `zigma-core` | Stands in for the vendor cloud client on the app server's IPC | Queues and shared memory (1) |
| `zigma-zones`, `zigma-area`, `zigma-maps`, `zigma-options` | One-shot command senders | Queues (1) |
| `zigmactl` | Command-line controller for movement, manual drive, wake and reboot | Queues (1), ptrace write (3), reboot (4) |
| `zigma-network` | Wi-Fi pairing and the access-point portal | None |
| `zigma-nor-backup` | Dumps the NOR flash through `/dev/mtdN` | None |

## Caveat

The core IPC, identity and memory code was read closely, and the ptrace path
was confirmed to be the only write into a vendor process. The per-firmware
message formats in `zigma_zones.c` and `zigma_map_*.h` were only skimmed.
