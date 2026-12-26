# Instructions and troubleshooting

## Restart the robot over SSH

> [!WARNING]
> ⚠️ Avoid running the plain Linux `reboot` command over SSH. Use `/root/bin/zigmactl reboot`. The robot will recover internet but might lose all mobility capabilities and you will need to manually powercycle it.

Use `/root/bin/zigmactl reboot` when you need to restart the robot over SSH. A plain Linux `reboot` restarts the main processor while the separate AM380 chassis controller can keep running. The two processors can then come back out of sync. `zigmactl reboot` runs `/root/bin/hold380` to hold the AM380 in reset and restarts Linux only if that step succeeds. Your SSH session will disconnect during the restart.

## Connect over SSH

Run this on your computer. Replace `ROBOT_IP` with the robot's local IP address and use the private key that matches the public key you added:

```sh
ssh -i ~/.ssh/zigma -o IdentitiesOnly=yes root@ROBOT_IP
```

If you are using the original key from the installation wizard, use the path to `zigma_key` from the session's `connection.txt` in place of `~/.ssh/zigma`. On the first connection, check that the address belongs to your robot before accepting its host key.

## Use zigmactl

On the robot now you have a new tool to command your robot. Run these commands in the robot's SSH shell. If `zigmactl` is missing from the shell's path, use `/root/bin/zigmactl`.

| Command | What it does |
| --- | --- |
| `zigmactl --version` | Prints the installed version. |
| `zigmactl`, `zigmactl help`, `zigmactl --help` | Shows grouped commands, levels and examples without sending commands to the robot. |
| `zigmactl help drive` | Explains manual movement durations and stop controls. |
| `zigmactl check-control` | Checks that the local control queue is available without sending a command. |
| `zigmactl clean [1-3]` | Starts cleaning. The optional suction level is 1 for Quiet, 2 for Normal, or 3 for Strong. The default is 3. |
| `zigmactl resume [1-3]` | Resumes cleaning using the same suction levels and default. |
| `zigmactl mop [1-3]` | Starts mopping with the water tank fitted. The optional water flow is 1 for Low, 2 for Medium, or 3 for High. The default is 2. |
| `zigmactl setfan 1-3` | Sets the suction level without starting or resuming cleaning. |
| `zigmactl setwater 1-3` | Sets the water flow without starting or resuming cleaning. With the dustbin fitted, the robot accepts the command and does nothing. Either way, it makes the robot check again whether the dustbin or the water tank is fitted. |
| `zigmactl cleanzone [--dry-run] [--fan 1-3] x,y,w,h [x,y,w,h ...]` | Starts one session covering one to five rectangles in the current map. `--fan` dispatches the selected suction level after the area request. `--dry-run` prints the request without sending it. |
| `zigmactl pause` | Pauses the current activity. |
| `zigmactl dock` | Sends the return-to-dock command and returns after dispatch. |
| `zigmactl dockblock [timeout_s]` | Sends the return-to-dock command and waits for confirmed charging at the dock. |
| `zigmactl goto x y` | Sends the robot to a point in the current map and returns after dispatch. Coordinates are integer cells relative to the map origin. |
| `zigmactl gotoblock x y [timeout_s]` | Sends the robot to a point and waits for confirmed arrival. |
| `zigmactl getvolume` | Reads the current speaker volume. |
| `zigmactl setvolume 0-100` | Sets the speaker volume and waits for confirmation. |
| `zigmactl reboot` | Restarts the robot using the coordinated sequence above. |

`getvolume` and `setvolume` require a recent observation from Zigma Free. A standalone copy of `zigmactl` on an SSH-only installation can find the control queue while reporting `Current volume unavailable; no change sent`.

The blocking navigation commands default to a 300-second timeout and accept 10 to 3,600 seconds. A successful nonblocking command confirms dispatch. For `goto` and `dock`, check the robot's status to see whether it arrived. The experimental `setheadingblock` command reports that absolute heading control is unsupported and sends no movement.

### Vacuuming and mopping

The robot reports which accessory is fitted, and Zigma Free shows it above the start button: **Dustbin · vacuuming** or **Water tank · mopping**. With the dustbin, the button reads **Start vacuuming** and you choose the fan power. With the water tank, it reads **Start mopping** and you choose the water flow (Low, Medium or High). A new water flow is sent to the robot as soon as you pick it. `zigmactl status` prints the same information on the `Accessory:` line.

The robot does not always notice a swap while it sits on the dock. If the badge still shows the old accessory, press **Check again**: it sends the selected water flow, and the robot then reports the accessory that is fitted. The status reports the accessory on the Zigma Spark-980 profiles with the 100-byte app-server status (`zigma`, `zigma-issue04`); on other variants it shows **Accessory unknown** and the start button keeps vacuuming. Scheduled cleans run `zigmactl clean`: with the water tank fitted, the robot mops with the water flow last set.

### Clean up to five rectangles

```sh
zigmactl cleanzone --dry-run -20,10,40,30
zigmactl cleanzone -20,10,40,30
zigmactl cleanzone --fan 2 -20,10,40,30 50,60,20,20
```

`x,y` is the minimum corner; `w,h` are positive width and height. This example
covers corners `(-20,10)` and `(20,40)`. All four values must be integers in
native control-grid units relative to the map origin, using the same coordinate
frame as the area's internal command. Each rectangle is a separate argument;
one command starts a single session for all of them. They are not metres or image pixels.
For Issue15 and X-Style the native control grid is 5 cm per unit, independently
of the map image resolution. Both corners must be within `-20000..20000`.

The command uses the existing rectangular-cleaning protocol and checks the
native receiver identity before sending. Without `--fan`, it leaves the current
suction setting alone. With `--fan`, it dispatches the selected suction level
after the area request because some controllers ignore a setting sent before
cleaning starts. `setfan` remains available to adjust suction separately;
with a water tank, use `setwater` for water flow. The command does not create or
save a no-go zone or wait for cleaning to finish. Exit code 0 means
the request was dispatched (or printed for `--dry-run`), not that physical
cleaning succeeded. Invalid arguments return 2, receiver/transport failures
return 1, and another control operation holding the lock returns 6.

## Web interface

Open `http://ROBOT_IP:8765` in your browser. Replace `ROBOT_IP` with the robot's local IP address and keep the port number.

The pages are labelled in the interface. Here's what you'll find on each one.

- **My robot** shows the current status, cleaning controls, and map views. [Desktop screenshot](images/zigma-free-dashboard-desktop.png) · [Mobile screenshot](images/zigma-free-dashboard-mobile.png)
- **Saved maps** lets you view robot maps and manage master copies. [Desktop screenshot](images/zigma-free-saved-maps-desktop.png) · [Mobile screenshot](images/zigma-free-saved-maps-mobile.png)
- **Schedules** lets you set weekly cleaning routines. [Desktop screenshot](images/zigma-free-schedules-desktop.png) · [Mobile screenshot](images/zigma-free-schedules-mobile.png)
- **Activity** shows recent events and cleaning reports. [Desktop screenshot](images/zigma-free-activity-desktop.png) · [Mobile screenshot](images/zigma-free-activity-mobile.png)
- **Settings** covers the robot's name, time, audio, SSH keys, web password, and Telegram. [Desktop screenshot](images/zigma-free-settings-desktop.png) · [Mobile screenshot](images/zigma-free-settings-mobile.png)
- **About** shows a Software versions table with the Zigma Free version and the `app_server` and `app.afw` values recorded in `/root/app_server/version`. It also links to the API documentation on the robot and lists installed components.

## Telegram

To set up Telegram notifications and remote control, follow [Telegram setup in the installation guide](installer/README.md#telegram-setup).

## Custom schedule examples

Schedules run on the robot's own clock. Here is an area-cleaning example, followed by two things Ciccio does at home.

### Clean a specific area at 08:00

To schedule just part of your house, use **Custom command** with `zigmactl cleanzone`:

1. Choose the rectangle in your current map. Use the native control-grid coordinates described in [Clean up to five rectangles](#clean-up-to-five-rectangles), rather than image pixels or metres. The example below uses `-20,10,40,30`; replace it with your own area.
2. Test the command over SSH while you can watch the robot. First run `/root/bin/zigmactl cleanzone --dry-run --fan 2 -20,10,40,30` to check the arguments without starting cleaning, then run it without `--dry-run` to verify the actual area.
3. Open **Schedules → New schedule**, enter a name such as **Kitchen at 08:00**, and set **Start time** to **08:00**. Check the robot's time zone shown beside the time.
4. Choose the days, or click **Every day**.
5. Select **Custom command** under **Action**, and enter:

   ```sh
   /root/bin/zigmactl cleanzone --fan 2 -20,10,40,30
   ```

6. Click **Save schedule** and leave the schedule enabled.

This requests the rectangle at 08:00 on the selected days, with Normal suction (`--fan 2`). **Full clean** starts a whole-house clean; use the custom command for this area example. The coordinates refer to the current map: check them again if the map is rebuilt or its origin changes. A successful command confirms dispatch, so check the robot's activity to confirm that cleaning took place.

This example answers the scheduling question in [Issue #28](https://github.com/bultza/zigma-spark-980-free/issues/28#issuecomment-8092426947).

<p align="center">
  <img src="https://github.com/user-attachments/assets/e8beda7c-e37e-4f3f-b17d-9f20fb96f925" alt="Custom command schedule example shared by bultza in Issue #28" width="360">
</p>

### More schedule examples

![Schedules showing daily cleaning, a weekday breakfast visit, and music during cleaning](images/zigma-free-custom-schedules.png)

### Play a song while cleaning

> [!WARNING]
> ⚠️ The robot has very little free storage. Several full-length MP3s can fill it. Check the available space before copying music and keep only the tracks you need.

Set up a **Full clean** schedule and a separate **Play song** schedule a few minutes later. On Ciccio, cleaning starts at 10:25 every day and the song starts at 10:30. Enter an MP3 or WAV filename from `/root/zigma-free/songs/` (such as `59.mp3`, shown in the screenshot), or enter an absolute path elsewhere on the robot (such as `/tmp/today.mp3`). The file can be copied to that path after saving the schedule, but it must be readable when the job runs. Playback runs at the scheduled time, even if the cleaning job has already stopped.

### Send Rocky to breakfast

On weekdays at 07:30, Ciccio goes over to say hello to our kids at breakfast. It picks one of about 60 audio clips from its songs folder, including greetings in Rocky's voice from *Project Hail Mary*, then returns to the dock. The MP3s are local files on the robot.

In **Schedules → New schedule**, select **Custom command** and enter `/root/zigma-free/rocky_visit.sh`. The script below is the one running on Ciccio. Its destination, `-66 34`, is specific to our map. Choose a point in your own map and verify it with the robot in view before scheduling the visit. The script calls `play_random_song.sh`, which picks one MP3 from the songs folder and plays it with `/root/bin/audio_player`. The robot will make everything in silence except the random salute (that is why we get the volume and set it to zero, we restore the audio level when the script ends after docking).

```sh
#!/bin/sh
# Send Ciccio to a location, play a random sound, and return to dock.
# Assumes: zigmactl getvolume/setvolume/gotoblock/dockblock are available.

set -eu

ZIGMACTL=${ZIGMACTL:-/root/bin/zigmactl}
PLAYER=${PLAYER:-/root/zigma-free/songs/play_random_song.sh}

# Accept e.g. "55", "volume: 55", or "VOLUME=55".
raw_volume=$($ZIGMACTL getvolume)
original_volume=$(printf '%s\n' "$raw_volume" | sed -n 's/.*[^0-9]\([0-9][0-9]*\)[^0-9]*$/\1/p; /^[0-9][0-9]*$/p' | tail -n 1)
case "$original_volume" in
  ''|*[!0-9]*) echo "Cannot parse volume from: $raw_volume" >&2; exit 1 ;;
esac

echo "Original volume: $original_volume"
journey_pending=0
dock_attempted=0
cancelled=0

restore_volume() {
  attempts=0
  while [ "$attempts" -lt 24 ]; do
    if "$ZIGMACTL" setvolume "$original_volume"; then return 0; fi
    attempts=$((attempts + 1))
    [ "$attempts" -lt 24 ] || break
    sleep 5
  done
  echo "WARNING: failed to restore volume" >&2
  return 1
}

recover_dock() {
  attempts=0
  until "$ZIGMACTL" getvolume >/dev/null 2>&1; do
    attempts=$((attempts + 1))
    [ "$attempts" -lt 24 ] || return 1
    sleep 5
  done
  # Allow a requested Pause to settle before asking for the dock.
  sleep 5
  "$ZIGMACTL" dockblock 300
}

finish() {
  result=$1
  trap - EXIT INT TERM
  set +e
  if [ "$journey_pending" -eq 1 ] && [ "$dock_attempted" -eq 0 ] &&
     [ "$cancelled" -eq 0 ]; then
    echo "Visit interrupted; requesting return to dock" >&2
    if ! recover_dock; then
      echo "WARNING: return to dock not confirmed" >&2
      [ "$result" -ne 0 ] || result=1
    fi
  fi
  if ! restore_volume; then [ "$result" -ne 0 ] || result=1; fi
  exit "$result"
}
trap 'finish $?' EXIT
trap 'cancelled=1; exit 130' INT
trap 'cancelled=1; exit 143' TERM

"$ZIGMACTL" setvolume 0
sleep 5
journey_pending=1
"$ZIGMACTL" gotoblock -66 34
echo "Setting volume to loud."
"$ZIGMACTL" setvolume 100
echo "Playing random greetings"
"$PLAYER"
"$ZIGMACTL" setvolume 0
echo "Going back home"
sleep 2
dock_attempted=1
"$ZIGMACTL" dockblock
# Original volume is automatically restored by EXIT trap, even on failure.
```

## Add an SSH key after installation

On your new computer, generate an SSH key pair. ECDSA P-256 works with the Dropbear server used by the installer.

```sh
ssh-keygen -t ecdsa -b 256 -f ~/.ssh/zigma
```

Sign in to the Zigma Free dashboard and open **Settings → SSH public key**. Upload `zigma.pub` and click **Save**. This adds the new key alongside your existing keys. Keep the private key (`zigma`) on your computer.

Test the key by [connecting over SSH](#connect-over-ssh).

## Recover access to your robot

If you have forgotten the web interface password, lost your SSH keys, or changed your Wi-Fi network or password, use the robot's local pairing portal to restore access. You don't need to hack the robot again.

1. Hold the robot's Wi-Fi pairing button.
2. On your phone or computer, join the `ROBOT-XXXXXX` (the suffix is a six-digit hexadecimal value derived from the robot’s Wi-Fi interface) network and stay connected even if it reports no internet access.
3. Open `http://192.168.99.1`. If you have lost the web password, enter a new one in **Web password → New password** and **Repeat password**, then click **Set web password**. Use 12–128 printable ASCII characters without spaces. You do not need the old password. Save the new password before changing Wi-Fi; previous passwords and web sessions immediately lose access.
4. If you need SSH access from a new computer, add its SSH public key under **Manual access (SSH)** and click **Add public key**. The portal shows whether SSH is listening. Adding a key leaves the existing keys in place and does not start SSH if its server is down.
5. If you are changing networks, select your new 2.4 GHz Wi-Fi network, or enter its name manually, and submit its password. The setup network disappears while the robot tries to connect. If the attempt fails, reconnect to the setup network and reload the portal. If you only changed the web password or added an SSH key, click **Cancel and restore previous Wi-Fi** to return to the existing network; your saved password and key remain in place.
6. Rejoin your home Wi-Fi and find the robot's IP address in your router's DHCP leases. Open `http://ROBOT_IP:8765` and sign in with your new web password, or test SSH with the new key, depending on what you changed.

<p align="center">
  <img src="images/zigma-free-pairing-password.png" alt="Pairing portal showing web password recovery and Wi-Fi network setup, including the option to restore the previous Wi-Fi" width="360">
</p>

The pairing portal requires Zigma Free local mode. If the robot opens the factory pairing network instead (ROBOT#####), you will need to go to the [Manual hack](hack/MANUAL-HACK.md) for the factory pairing procedure. If factory pairing is unavailable, the [UART recovery method](hack/HISTORY.md#getting-the-uart-console-back) and the [original SPI flash method](hack/HISTORY.md#we-read-the-flash-and-added-ssh) are documented in the history.
