# Manual control (experimental, original Zigma firmware)

V1.12 integrates the native release/exit sequence into **zigmactl itself**.
No separate helper executable, permanent daemon, SPI interceptor or boot change
is needed. The SPI interceptor is only a diagnostic recorder.

The earlier MoveStop + Pause implementation did not stop the physical robot.
One supervised prototype trial subsequently succeeded using native release
(event 0x14, parameter 0xa1), followed by native pause (0x1b, parameter 0).
The user then verified that the IR remote worked normally. The integrated
version has passed offline tests; its shorter, state-driven timings still need
a supervised physical trial. Controller state is not a measurement of braking
or fan speed.

## CLI

```
zigmactl drive forward 3s
zigmactl drive backward 3000
zigmactl drive left 1s
zigmactl drive right 1s
zigmactl stop
zigmactl manual-check
```

These are alternative examples, not a script to execute together. Duration is
100..10000 milliseconds or 0.1s..10s. It bounds direction requests, not measured
wheel motion, distance or angle. A short request may only start the fan.
`manual-check` runs the same observer and native admission checks as drive,
without commands, events or freezing processes. It returns 3 with a specific
reason if blocked; passing is a snapshot, not a reservation of robot state. Timed `drive` automatically runs wake when the observer reports Hibernating.
The supported firmware check runs first, then the navigation lock stays held
through wake and drive. Wake validates its own fresh telemetry and must succeed;
any failure or cancellation aborts drive. All manual admission checks run again
after wake, and the requested movement duration starts only afterward.
`hold`, `stop` and `manual-check` do not automatically wake the robot.

Drive requires the supported original Zigma executable pair, fresh observer
communication (15 seconds), NoError and idle state. The native app must report
Standby (2) or CleanDone (70), with its direction timer off, wheel commands neutral, and the native
queue empty. Process identity is rechecked during the session. Directions use
the existing app JSON queue and refresh every 500 ms:

| Direction | WorkStatus | Native direction value |
| --- | --- | --- |
| forward | MoveFront | 0 |
| backward | MoveBack | 3 |
| left | MoveLeft | 1 |
| right | MoveRight | 2 |

## Exit and failure handling

Duration expiry, Ctrl+C, SIGTERM, SIGHUP, lease expiry and runtime failures all
enter the same cleanup after any attempted direction submission. An explicit
`stop` invalidates the active generation under a shared gate, preventing its
old driver from submitting another direction. The navigation lock excludes
concurrent CLI navigation sessions; it cannot exclude IR/vendor commands.

Cleanup queues MoveStop then Pause to cancel the native app timer. Timer zero
must remain observed for 250 ms (longer than its 200 ms callback interval), within a 600 ms cancellation budget. It then
publishes release once, waits for both desired/previous wheel pairs to become
neutral, publishes pause once, and verifies native state 26 and app Standby /
NoError with an empty queue. It does not force the native active flag to zero:
the successful physical prototype left that flag set.

The software cleanup budget is 2.5 seconds. Each publication uses a temporary
child of zigmactl: it freezes navigation threads (300 ms budget), refuses queue
critical sections or unexpected state, writes a five-byte slot, publishes the
write pointer last, and resumes the threads. The parent bounds each child to
700 ms or the remaining cleanup budget. A timeout kills only that tracer child;
its exit detaches the traced tasks. No vendor process is killed. Hashing occurs
before movement, not in each exit transaction. These are software deadlines,
not a hard real-time or physical stopping guarantee under kernel failure.

An uncertain publication is never replayed. Failed/unconfirmed cleanup returns
8 and explicitly reports UNCONFIRMED; there is no automatic restart, reboot or
repeated injection. SIGKILL of the driver, power loss, unavailable processes or
kernel failure can still prevent cleanup. A queued command alone never counts
as a successful controller exit.

Exit codes: 0 confirmed controller entry and exit (or no movement requested;
standalone stop only confirms exit); 1 local /
transport error; 2 invalid input; 3 state/link/identity guard; 6 navigation busy;
7 unsupported profile; 8 unconfirmed exit; 9 unconfirmed manual entry despite
confirmed idle exit; 130 interrupted/cancelled after
successful cleanup. Cleanup failure takes precedence over the initiating error.

## Held-button contract for the web

`zigmactl hold forward` (also backward/left/right) reads a local pipe. It has no
fixed movement duration and sends no direction before the first renewal:

- `.` renews a 750 ms lease; send every 250 ms or less while pressed.
- `!` or EOF releases immediately into the same cleanup path.
- Missing renewals expire the lease; invalid/oversized input fails closed.

The future authenticated web adapter must own one session at a time, forward
renewals only while the user's button is pressed, and release on pointerup,
pointercancel, lost capture, visibility loss or connection expiry. A server-side
watchdog must stop forwarding stale browser renewals. Changing direction should
release the old session before starting the next. Do not generate unconditional
keepalives just because a socket remains connected. The current change prepares
the CLI contract; **the web endpoints and buttons are not yet implemented**.
A release initiates verified cleanup; it does not promise instantaneous braking.

## Variant investigation (offline images, 21 November 2026)

| Image / robot | App SHA prefix | Navigation SHA prefix | Result |
| --- | --- | --- | --- |
| Caccamora original | 4cf0709919f0 | b10fc7b48d1b | Enabled; prototype physical exit succeeded |
| Ciccio original snapshot | 4cf0709919f0 | b10fc7b48d1b | Enabled for this native pair; physical validation pending |
| Ciccia original | 4cf0709919f0 | b10fc7b48d1b | Enabled for this native pair; physical validation pending |
| German issue01b original | 4cf0709919f0 | b10fc7b48d1b | Enabled for this native pair; physical validation pending |
| Puron issue01a / issue03 | 784fbcda505d | 6b7b11091132 | Different app and navigation; requires an exit-profile port |
| Russian issue04 original | 8084000b686d | 1b2751efd2a4 | Enabled with the `zigma-issue04` exit profile (offline port, see below); physical validation pending |
| Russian issue04 hybrid | 8084000b686d | b10fc7b48d1b | Same navigation, different app; timer/status addresses need research |

Image files were read offline and app/navigation binaries reconstructed from
JFFS2 with CRC checks. No other robot was contacted. Identical binaries support
reusing code/addresses, but do not establish live firmware identity, MCU behavior
or physical timing on a different robot. Models and flash layouts alone are not
compatibility evidence. The device MAC is not an admission criterion. Other executable pairs remain rejected.

Exact supported hashes:

- App: `4cf0709919f0e894a5d3ed1c60ca9d6bf11d7c47120077e23f6c13902c5d9a9a`
- Navigation: `b10fc7b48d1bdb990a2c37b82f7d45fa4fd7358f428f42d58ae885aca2970255`

## Validation

`make test-manual-control test-navigation test-manual-queue zigmactl` builds the
ARM executable and tests direction mapping, durations, cancellation, competing
stop, process/state/IPC failures, uncertain exit without replay, lease loss,
release before first renewal, and a maintained session longer than ten seconds.
The queue test uses a local synthetic two-thread process and real ptrace to
verify both events, pointer wrap and resumption; ptrace permission is required.
Mock timing is not physical timing. The host control/navigation tests also pass
ASan/UBSan with leak detection disabled because this sandbox blocks LSan.

V1.12 admits CleanDone at both the observer and native-app gates, retaining all
error, freshness, neutral-wheel, timer, queue and navigation-state checks.
Rejections now include their reason and observed values. Exit verification and
its timing are unchanged; accepting CleanDone does not weaken exit confirmation.


## V1.29: require observed manual entry

A submitted direction and an idle final state no longer suffice for success.
Timed and held sessions remember a consistent native sample with navigation
state7 and app state21/NoError after direction submission, sampled during the
session and cleanup. When cleanup succeeds but entry was never observed, exit9
reports `Manual start UNCONFIRMED`. This is not proof that movement was
impossible: short transitions can escape sampling. Controller state is not a
wheel-motion measurement. Existing cleanup, cancellation and transport errors
retain precedence; no retry, alternate direction or new MCU opcode is added.
The repeated-direction MCU behavior remains under investigation.

## V1.30: continuous console drive and web hold

`zigmactl drive forward` (also backward, left, right) has no total duration
limit. It runs in the foreground until Ctrl+C, termination, a guard failure,
or `zigmactl drive stop` from another terminal. The existing finite durations
and `zigmactl stop` remain supported. Console continuous drive auto-wakes as
finite drive does. The stop alias never wakes or starts motion.

The web Manual control pad uses the leased `hold` worker, not unbounded console
drive. Pointer or keyboard release, pointer cancellation, lost capture, blur,
page change and hiding/closing the page request release. Hold requires an awake,
idle robot with the existing supported firmware checks. No automatic wake is
performed by the web hold worker.

Authenticated POST `/api/manual/start` creates a worker without sending motion.
The returned random session identifies subsequent `renew`, `stop`, and `status`
requests. Only the next integer sequence renews the current session. The server
expires renewal admission after 500 ms; the child independently enforces the
absolute monotonic expiry of each renewal. A renewal is an atomic 17-byte pipe
packet (`@` followed by 16 hexadecimal digits of the expiry in milliseconds).
Delayed/expired packets cannot start or extend motion, and EOF discards queued
renewals. The legacy CLI `hold` dot protocol remains available with its 750 ms
lease. The browser has at most one renewal in flight and does not retry failed
renewals. These are lease deadlines, not a measured physical braking time.

Release responses say `release_requested` until the worker exits. The UI polls
for the exit code and displays failure, including code 9 (entry unconfirmed) or
8 (exit unconfirmed), rather than claiming movement or stopping was measured.
The output is retained for the current session until another session starts.

Host tests cover a hold longer than ten seconds, cancellation before the start
response, failed renewal, ownership, replay, expiry, authentication, delayed pipe
packets and exit status. ARM compilation does not validate real MCU behaviour.
## V1.31: experimental two-direction start

At the user's request, each new finite drive, continuous drive and web/pipe hold
queues the opposite direction immediately followed by the requested direction.
Forward primes backward, backward primes forward, left primes right and right
primes left. There is no intentional delay. The pair is sent once per session;
500 ms refreshes contain only the requested direction. Standalone stop never
primes. An unrenewed hold sends neither direction. Failure of either enqueue
runs cleanup; cancellation or an expired/released lease between enqueues aborts
the requested direction and runs cleanup.

This is an experiment, not an identified MCU release opcode. The initial command
may cause a brief opposite movement. Controller entry/exit verification cannot
distinguish entry caused by the prime from acceptance of the requested direction;
it is not direction-specific or physical motion confirmation. No-entry still
returns code 9. Hardware repetition and the actual SPI sequence remain untested.


## V1.32: 100 ms gap on repeated directions

The opposite/requested pair remains once per session. When the requested
direction matches the last successfully queued requested direction, wait at
least 100 ms after queuing the opposite before queuing the requested direction.
A first request or direction change keeps the back-to-back pair. Timing is
measured at the local app queue, not at the MCU or physical wheels.

History occupies one byte after the existing generation counter in
`/tmp/zigma-manual.gate`, protected by the same lock. It survives separate CLI
invocations and stop, and is lost on reboot. A hold without a renewal does not
change history. No previous command is inferred on upgrade from V1.31.
The delay releases the gate and checks cancellation, generation, health and
lease on each loop; stop/Ctrl+C during the gap prevents the requested direction.
Finite drive keeps its duration by adding the gap to its deadline. Web leases
are not extended. Foreground continuous drive and Ctrl+C are unchanged.

## V1.33: one-second gap on repeated directions

The user reports that V1.32 still did not resolve repeated directions. The
conditional gap is now 1 second, replacing 100 ms; first requests and direction
changes still use the immediate pair. The foreground CLI and Ctrl+C are
unchanged. Timed drive adds 1 second to its deadline. Hold still requires fresh
renewals throughout the gap; no lease is extended automatically. The opposite
direction may remain active during this second. This experiment does not prove
MCU rearming or direction-specific physical movement.

### User validation (2026-11-28)

After installing CLI V1.33 on Caccamora, the user reported that repeated drive
worked perfectly with the one-second gap. The user had also confirmed that
Ctrl+C stopped the robot. These are user-observed physical results on Caccamora,
not an identified MCU release opcode or validation on other firmware profiles.
The new web pad and agent V1.40 have only been tested locally and have not been
installed on the robot.

## V1.34 CLI / V1.41 agent: admission, Wake and renewal scheduling

Web directions are admitted only in awake `Standby`, with NoError and recent
observer cache/native-link timestamps. The server checks this independently of
the disabled browser buttons. Admission applies when starting; an existing
manual session can continue in DirectionControl. Stop remains available during
that session. `Wake` is a separate, explicit button, admitted in Hibernating
only. It invokes the existing guarded `zigmactl wake`; the browser waits up to
25 seconds and refreshes status before enabling directions. No automatic retry.

Web absolute renewal expiry is now 1.5 seconds in both agent and CLI. Explicit
release still closes the pipe immediately; lost connection expires without an
automatic restart. The legacy dot protocol retains a 750 ms renewal. Renewal
errors now distinguish expiry, an ended worker and sequence mismatch.

While manual control is active, HTTP receive/send timeouts are 100 ms instead
of 3 seconds so an idle browser preconnection cannot hold the event loop for
longer than the lease. Slow non-manual API operations are refused, while status
and events remain readable; Telegram ticks resume after the session ends.
The browser suspends background status/map/event/lidar rendering while held,
renews every 100 ms and retains the reason for an unexpected stop.

The prior user trial still expired after the browser-only change (38 accepted
renewals, worker exit 0). Server reads measured 12–52 ms, but those observations
do not establish the cause of the user's delay. Tests cover 650 ms renewal
spacing, expiry/replay, a socket that sends no request, all blocked start modes,
synthetic Wake, and the CLI absolute deadline bounds. Physical validation of
these changes remains pending.

## V1.42 agent: allow Dock to complete automatic wake

Web Dock previously used a 4-second subprocess timeout, shorter than the wake
sequence's minimum confirmation time (5.5 seconds). The browser also expired
its request at 6.5 seconds. Dock now allows 20 seconds in the agent and 25 seconds
in the browser, matching the explicit Wake action's budgets. Other basic
commands retain their existing timeouts. Dispatch is attempted once and errors
still propagate; successful dispatch does not claim arrival at the dock.
A host-only fake adapter taking 7 seconds verifies the regression without
executing robot commands.

### Web validation by the user (2026-11-28)

The user confirmed the web controls worked after the V1.41 agent / V1.34 CLI
updates, except Dock from sleep. After installing V1.42 and refreshing the web,
the user confirmed that Dock from sleep also worked. These observations apply
to Caccamora; no cross-profile physical validation is implied.

## V1.35 CLI / V1.43 agent: configurable experimental features

Settings → Experimental features contains two independent, saved switches:

- Automatic wakeup: controls wake-before-drive/dock/goto/gotoblock/dockblock
  and the web Wake button. When disabled, the automatic wake phase is skipped;
  the requested command's original admission checks remain. Explicit
  `zigmactl wake` and `wake --check` are always available.
- Enable manual control: shows/hides the web directional pad and its Stop button,
  and gates manual start/renew requests on the agent. It does not remove the
  explicit CLI drive/hold/stop commands. Enabling it alone does not enable wake.

Both switches are stored as JSON booleans in `/root/etc/zigma-experiments.json`,
shared by agent and CLI. Settings writes lock, preserve the other switch, fsync
and atomically replace the file. They take effect without a restart for new
commands. A change does not cancel an already running automatic wake. Invalid
configuration disables both features and is not silently overwritten.

Automatic wakeup can be enabled manually on every installed commands profile.
Wake confirmation accepts the reviewed separate work-state cache or the
validated app-server cache used by variants without a separate work-state word.
It still requires recent observer data, a recent local link and a supported
idle transition; enabling the switch does not imply physical validation.

Tools and Full installations create the file only if absent: both true for the
reviewed native Zigma app hashes (original/Issue01b/Issue04/4.5.56), both false
for Puron, RoboJet, ABIR, OKAMI and unknown firmware. Existing saved choices are
never replaced by installation or software upgrades. Upgrades from older builds
with no file use the same hash-based defaults until settings are saved. The
cosmetic web brand is not used for this decision. Enabling a feature does not
bypass the existing firmware, identity or state guards.

Host tests cover all catalogued installer profiles and saved combinations,
independent settings API writes, concurrent updates, invalid configuration,
web visibility/API gating, navigation with auto-wake disabled, drive admission,
and explicit Wake with both switches off. These are software tests; they do not
establish physical compatibility on other robot variants.

### Map Go-to

The Go-to map tool dispatches `zigmactl goto X Y` on a click or tap release. Dragging, cancelled pointers and changed map contexts do not dispatch. Live grid coordinates (including aligned Detailed view selections) are converted using the current map origin. The agent checks the map identity, dimensions, origin and destination bounds; the CLI retains its status, navigation and configurable automatic-wake checks. The UI reports dispatch, not confirmed arrival, and returns to Explore after a selection. Path-only and Laser views do not offer destination selection.

## Issue04 exit profile (offline port, 6 December 2026)

The native constants live per firmware in `src/zigma_manual_profile.h`; the
navigation hash selects the profile and the app profile name must match it.
Issue04 values come from the `zigma-spark-980-rev-eng` decompilation of the
exact pair (app `8084000b…`, navigation `1b2751ef…`) and a read-only memory
sample of a live issue04 robot:

| Item | Zigma | Issue04 | Issue04 evidence |
| --- | --- | --- | --- |
| App direction timer | 0x48c08 | 0x49a28 | `g_remote_control_active`, 0x21c before the status cache as on Zigma |
| Event queue / slots | 0x4a9004 / 0x4a9130 | 0x4d18dc / 0x4d1a08 | "hoslam event" ring, initialised by 0x1d0020 (5 B × 10) |
| Current mode | 0x4a8c48 | 0x4d1518 | `hoslam_set_mode` 0x1c8420; 0x4d151c/0x4d1520 are history |
| Joystick block | 0x4a9668 | 0x4d1f40 | `joy_event` 0x1d3dec, `tangent_follow` 0x1d400c |
| Queue code PCs | 0x1bc580–0x1bc800 | 0x1cff2c–0x1d01fc | wrappers, init, push and pop |
| Release key | 0xa1 | 0xa2 | issue04 `joy_event` drives on 0x9e–0xa1; other keys zero the wheels |
| Idle modes | 0, 26 | 1, 26 | `enter_idle_mode` sets 1; event 0x10 sets 2 (on dock) |
| App Standby | 2 | 1, 2 | app enum maps both to `Standby` |

Event 0x14 in mode 7 changes no mode and runs no action; it only calls
`joy_event`. Event 0x1b from mode 7 goes through `cleanup_stop` to mode 26.

Unlike Zigma, issue04 enters mode 7 before the joystick loop runs:
`clean_start(7)` calls `undock()` and `relocation_if_needed()` before
`tangent_follow` sets the active flag. The issue04 profile therefore publishes
release and pause in mode 7 even while the flag is clear (`release_inactive`).
`joy_event` only writes the wheel block, so a later loop start reads neutral
wheels. Without this, a short session ended in exit 8 and the loop later
replayed the last turn key, spinning the robot until a manual `zigmactl stop`.

Live issue04 trial, 6 December 2026 (web UI arrow keys, six held sessions of
2–5 s): each session entered DirectionControl (21) and the app returned to
Standby (2) about one second after release; navigation history showed the
final exit in mode 26. Very short taps and turn directions still need a
supervised check. An unconfirmed exit now reports the failing step, the event
result and the sampled state.
