# Install Zigma Free

Use the installation wizard to set up Zigma Free on a Zigma Spark-980. The wizard checks the installed firmware before proceeding with the full installation. If it does not recognise the firmware, it may stop after setting up SSH.

The old OKAMI U100 Plus firmware from issue #15 has development support for
installation, commands, telemetry and map integration; see [current scope and limitations](../robot-variants/okami-u100-plus-issue15.md).

## Before you start

- The robot needs a 2.4 GHz network and must be able to reach the computer. Allow inbound TCP port 8000 for Python on your home network.
- Download the deployment archive from [GitHub Releases](https://github.com/bultza/zigma-spark-980-free/releases) and extract the entire archive.
- Use a Windows 10/11 or Linux computer with Wi-Fi and Python 3.10 or later. On Linux, you also need NetworkManager (`nmcli`) and Python's `venv` and `pip`. On Debian or Ubuntu, install `python3-venv` if Python cannot create an environment or bootstrap pip.
- If Windows blocks `install-from-windows.cmd`, right-click it, open **Properties → General**, and select **Unblock** under **Security** if that option appears.
- Connect your computer to your home Wi-Fi before starting the wizard. We are going to emulate the Android app's pairing process, so the wizard needs your computer's IP address on that network before we start. The robot will join your Wi-Fi and download the installation files from your computer. Read [Wi-Fi networks during installation](#wi-fi-networks-during-installation) to see when to switch networks, and if your home has separate 2.4 GHz and 5 GHz networks or more than one router.
- The wizard needs internet access on its first run to install Python dependencies. The robot does not need internet access to install Zigma Free. If your router lets you block internet access for the robot while keeping it reachable on your home network, you can do that before installation to avoid contact with the old cloud. The wizard redirects known vendor hostnames in the robot’s `/etc/hosts`. On a robot without SSH, this happens after its first connection to your home Wi-Fi. Direct IP connections are still possible.

## Optional Zigma registration

**Start with N (recommended). Press Enter to use the normal local installation.** Most installations do not need Z. N does not contact a registration service. The wizard offers only **N** and **Z**; the former external-hosting Y option has been removed. Saved-session recovery and upgrades do not ask or register again.

Consider **Z only on a new attempt** if the robot leaves pairing/setup mode but the installer never sees the SSH script download and cannot establish SSH. First check home Wi-Fi, firewall/client isolation and whether SSH already works. If it does, continue the saved session instead of pairing again. Z is experimental, specific to Spark 980, and not a confirmed fix for the unidentified client in Issue #43.

Z generates a new synthetic identity, device name and **random 32-character hexadecimal Batch per session**; it does not reuse the Batch from the owner's QR. A PC probe with a random Batch received success and a matching certificate/key pair. This does not establish how an unknown robot client will handle that Batch, or the meaning of Batch in the vendor service.

While the PC is still online, Z sends one legacy registration test to Zigma. It verifies the returned certificate/key pair and discards both. No app, real account, password or previous robot identity is used. This creates state in the vendor service. `official-registration.json` retains the synthetic pairing fields and test status, never returned keys. **If the PC test fails or its result is uncertain, the wizard displays a WARNING and continues with Z:** it still sends the official `Register_Url` and the same prepared identity, device name and Batch. It does not silently switch to N or retry the PC test. A warning is not confirmation of successful registration.

The robot receives those fields alongside the unchanged local SSH script URL and MD5. It still performs its own registration if its firmware chooses that branch: PC success does not prove robot TLS compatibility or deliver the PC's discarded credentials to it. Registration may replace its vendor cloud configuration. Known clients prioritize the SSH script and may never call the registration URL. No MQTT connection is opened by the PC. The SSH script remains on your PC, and pairing is sent only once. Local session preparation errors and the installer's normal safety checks still apply.

## Wi-Fi networks during installation

Usually only two networks take part in the installation:

- **Home Wi-Fi**: the network both devices will use. The robot requires 2.4 GHz. The computer can use either band, as long as both devices can communicate on the same home network (LAN).
- **Robot setup AP**: `ROBOT###`, a temporary access point the robot opens in pairing mode (`192.168.99.x`, no internet).

Each device moves between them like this:

- **Your computer** starts on home Wi-Fi, connects to the robot setup AP when the wizard asks, and then reconnects to home Wi-Fi automatically.
- **Your robot** opens the `ROBOT###` setup AP for pairing, then joins home Wi-Fi with the name and password you enter in the wizard.

```
   Home Wi-Fi             Robot setup AP
   (your router)          "ROBOT###"
   e.g. 192.168.1.x       192.168.99.x
        |                 (temporary)
   +----+------+               |
   |           |          Computer, only
 Computer    Robot        ~10 s during
 (any band)  (2.4 GHz)    pairing
```

### When to switch Wi-Fi

You change the computer's Wi-Fi **once**, by hand, when the wizard prints `NOW: hold the robot POWER button…` together with the diagram below. The wizard switches it back by itself:

```
Computer:
 Home ======+            +=====> Home Wi-Fi
            |   ~10 s    |
            += ROBOT### =+
            ^            ^
 YOU switch here         the wizard switches
 (step 6 below)          back BY ITSELF
Robot:
 pairing mode, opens ROBOT###, then joins home
 Wi-Fi and downloads from this computer (~60 s)
```

- Do **not** switch to `ROBOT###` earlier: the wizard first needs your computer's home Wi-Fi address and has to start its download server there.
- The wizard reconnects to the saved home Wi-Fi profile and waits for the same IP address. If the automatic reconnect fails, it asks you to select home Wi-Fi by hand. You have 45 seconds.

### Optional configurations

Skip this if one Wi-Fi name covers both bands of your router.

- **Separate 2.4 GHz and 5 GHz names on one router** (for example `Home-5G` and `Home-2.4G`): the computer may stay on `Home-5G`. Enter `Home-2.4G` as the robot's Wi-Fi. Both names belong to the same router and the same LAN, so this works. The wizard asks you to type `YES` to confirm when the robot's SSID differs from the computer's.
- **A second router or access point**: this works only in **access-point (bridge) mode**, so the main router gives every device an address in the same range. If the second router runs its own DHCP/NAT (for example `192.168.0.x` behind `192.168.1.x`), the robot cannot reach your computer, and the wizard refuses downloads from outside the computer's own subnet.
- **Guest networks with client isolation** never work.

## Run the wizard

### Already have SSH in pairing mode (Linux)

If the robot already accepts your SSH key at `192.168.99.1`, use the separate
`uart-only-variant/install-from-linux-step02-ssh.sh` launcher from this package. This path does not
send pairing JSON or rely on the vendor script downloader. Connect the computer
to the robot setup AP and provide the existing private key and its pinned host
key file:

```sh
sh uart-only-variant/install-from-linux-step02-ssh.sh stage --key /path/to/robot_key --known-hosts /path/to/known_hosts --expected-mac AA:BB:CC:DD:EE:FF --check
sh uart-only-variant/install-from-linux-step02-ssh.sh stage --key /path/to/robot_key --known-hosts /path/to/known_hosts --expected-mac AA:BB:CC:DD:EE:FF
```

The first invocation only checks the firmware and stores a private session on
the computer. The second verifies a fresh two-pass NOR backup, installs the Full
stack and leaves local mode inactive. Keep the printed session directory. The
computer must remain connected to the setup AP while the bundle is transferred.

Replace `AA:BB:CC:DD:EE:FF` with the robot's observed `wlan0` MAC. When you can switch the computer promptly
to home Wi-Fi and inspect the router's DHCP leases,
run:

```sh
sh uart-only-variant/install-from-linux-step02-ssh.sh activate --session /path/to/saved/session
```

Activation starts a 240-second trial over pairing SSH and then checks the
home-network SSH and authenticated web service. Switch the computer from the
robot AP to home Wi-Fi immediately after the trial starts, find the lease by MAC,
and enter its IPv4 address. A known or reserved address may be passed with
`--home-ip`. The installer verifies the same pinned SSH host key. If checks fail, the
unaccepted trial recovers automatically. The installer does not change the
vendor cloud `config.json` or copy credentials from another robot.

### First access through UART

For a robot without SSH, run
`uart-only-variant/install-from-linux-step01-uart-ssh.sh` or the matching
Windows launcher while connected to its UART. Step 01 sends the console unlock
automatically, creates a local session and key, and installs only the persistent
Dropbear startup hook and public key. It does not inspect the firmware catalogue,
use Wi-Fi, or connect over SSH. Continue with Step 02 using the saved session
after the robot's pairing network is available.

After extracting the deployment archive, open its top-level folder. The Windows and Linux launchers are there.

1. Make sure the computer is on your home Wi-Fi, not on a `ROBOT###` network. On Windows, double-click `install-from-windows.cmd`. On Linux, open a terminal in the extracted folder and run `sh install-from-linux.sh`. Run the wizard as your regular user.
2. Choose **New installation** if the wizard offers a choice.
3. Give your robot a nice name.
4. The wizard shows the Wi-Fi overview. Enter the home Wi-Fi name (2.4 GHz SSID) for the robot, or press Enter to use the computer's current network. Enter its password when prompted. The password is visible while you type.
5. When the wizard prints `NOW: hold the robot POWER button…`, hold the robot's power button for 10 seconds to enter pairing mode.
6. Only now connect the computer to the robot setup AP, named `ROBOT###`. Stay connected even if your system reports no internet access.
7. Don't touch the Wi-Fi now. The wizard sends the pairing settings once and reconnects the computer to home Wi-Fi. The robot's access point disappears as the robot joins home Wi-Fi.
8. Give the robot about a minute to contact the wizard and download the installation files. Leave the wizard running while it waits.
9. The wizard enables SSH, verifies key-based access, and downloads a backup of the robot's 32 MiB flash. It checks the backup against a second read before installing Zigma Free. This backup already includes the SSH setup. If verification fails, retry or stop and resume later.
10. Wait for the local-mode checks to pass. If the wizard stops, see [Resume an interrupted installation](#resume-an-interrupted-installation).
11. Copy the displayed web access token and press Enter to open the dashboard in your web browser.
12. Sign in, then set a new password under **Settings → Web password**. Check that the dashboard connects and displays the robot's status.

## Upgrade an existing installation

Run `upgrade-from-windows.cmd` or `sh upgrade-from-linux.sh`. Choose a saved
session (or enter its folder path), then confirm the robot's IP. The previous IP
is shown as the default; changing it retains the saved SSH host identity.
Choose **0** without a previous session and enter the IP and private key path.
Encrypted keys prompt for their passphrase. Verify the displayed SSH fingerprint
before trusting a host without a saved pin. An existing working SSH installation
and accepted local mode are required. SSH-only sessions use the install launcher
to finish installation first.

Upgrade needs network access to SSH port 22 and the dashboard on 8765; Ethernet
is fine. It needs neither pairing nor a download server. Keep the robot idle and
powered throughout. The assistant checks firmware, saves and verifies copies of
replaced files in a new private `~/Zigma/upgrade-*` session, and updates compiled
components, managed runtime scripts, Telegram CA/notices and web assets. It retains the original session, private key, maps,
settings, tokens and factory firmware. RC17 also migrates the boot timezone:
it installs `S04zigma-timezone` and adds the selected-zone preamble to `S51hoslam`,
preserving its launch commands, calibrations and permissions. These two files use
the same verified PC backups and rollback transaction as the runtime update.
If the boot hook was absent, rollback removes the newly added copy. Unknown edits
or concurrent changes are refused. Repeating the migration does not duplicate it.

The migration does not run the boot scripts, restart native applications, change
UTC time or shift scheduled jobs. Keep the desired timezone selected in the web;
the correction takes full effect after your next normal robot reboot. The updater
does not reboot the robot automatically.

Changed managed processes restart and the assistant checks their health and
component hashes. If verification fails or the PC disconnects, the robot restores
the previous files after a 240-second acceptance window. Do not power off during
that window: the rollback worker and its working copies are in RAM. PC copies
remain available for recovery after a power interruption. A failed rollback is
reported separately; do not blindly repeat an upgrade. No automatic reboot occurs.
The original installation bundle marker is retained; upgrade provenance is saved
in the new upgrade session and the component inventory.

RC20 also updates the installed mode backend, coordinator, service launcher,
settings/cron/time-sync helpers, activation helper and firmware-path reader.
The pairing DHCP handover fix therefore reaches existing Full installations
through the updater as well as new installations. Script syntax is checked
before any replacement; versioned scripts must pass About hash verification
before acceptance. Backups and rollback include these scripts and their inventory.
Device configuration, credentials, selected firmware record, schedules, maps and
vendor startup wrappers are preserved. Other boot hooks and timezone database
files are not generically replaced; they require a separate migration.
Already-running coordinator code takes effect on its next start; the updater
does not switch operating modes or reboot to force it to reload.



## Installer / updater version

The first card in About shows the last completed installer/updater package label
from `/root/zigma-free/installer-version.txt` (for example, `v1.1-rc20`).
It is plain text and may be edited manually. It is not included in the installed
component inventory or used for integrity checks, compatibility decisions or
upgrade acceptance. Manual edits are displayed without a modified-file warning.
Missing files show `Not recorded`.

A completed Full installation or accepted upgrade writes the current package
label. Running an already-current upgrade refreshes it too. An upgrade that
rolls back before acceptance leaves the previous label untouched. Component
verification in About remains separate and unchanged.

## SSH and session files

The wizard saves the keys and backups in a session folder on your computer.

- **Windows** `%USERPROFILE%\Zigma\<session>`
- **Linux** `~/Zigma/<session>`

Things you will find in the folder:

- `connection.txt` with the SSH address and, after full installation, the dashboard URL.
- `zigma_key` and `zigma_key.pub`, your private and public SSH keys.
- `known_hosts`, the robot's saved SSH host key.
- `nor-backup.bin` and `nor-backup.json` if the flash backup was verified.
- `trial-failure-*.json` if the wizard recorded a failed activation trial.

Keep the private key and flash backup private. The flash backup contains credentials.

## Telegram setup

If you want to look up your robot's IP address when you're away from home, I recommend connecting it to Telegram. You can also get notifications and control the robot from there. The robot needs internet access to reach Telegram. The IP address reported by the bot is the robot’s local address.

1. In Telegram, go to [@BotFather](https://t.me/BotFather) and send `/newbot`, then follow the prompts. Create a separate bot for each robot. Copy the bot token it gives you and open a chat with your new bot.
2. In your robot's web interface, open **Settings → Telegram**, paste the bot token, and click **Save**.
3. When **Link chat** becomes available, click it and copy the command it shows.
4. Paste and send the command in your private chat with the bot. Once the chat is linked, click **Send test** in the web interface.
5. On the robot, enable **Receive commands** and click **Save**. Send `/getip` to look up the robot's local IP address or `/help` to see the available commands.

## Resume an interrupted installation

Run the same launcher and choose **Continue saved session** for your robot. Keep the original session folder. If the wizard asks you to restart the robot, follow its instructions and let it check that the robot is back online.

### If it still does not work

If SSH was already set up, you may still be able to connect. On your home Wi-Fi, use the SSH address in `connection.txt`. If the robot is unreachable there, put it in pairing mode, connect to its `ROBOT###` network, and try the pairing address if SSH is available there.

From inside the session folder, run this command with the appropriate IP address. The example uses the pairing address.

```sh
ssh -i ./zigma_key -o UserKnownHostsFile=./known_hosts -o StrictHostKeyChecking=yes root@192.168.99.1
```

If SSH reports that the host key is unknown or does not match, stop and verify the robot’s identity before connecting. If you still need help, open an issue in this repository with the wizard step and error message. If there is a `trial-failure-*.json` file, attach a copy after removing any private details. Keep your Wi-Fi password, tokens, private key, and flash backup out of the issue.

## Installer internals and build

See [Installer internals and build](BUILD.md) for details on the computer and robot scripts, compilation, and release packaging.

## RC18: OKAMI U100 Plus

RC18 recognizes the original firmware reported in [issue 09](https://github.com/bultza/zigma-spark-980-free/issues/9) with the strict `okami-u100-plus-issue09-kernel23` profile. It preserves native binaries and device calibration. Full installation, web access and native v2 map/zone persistence after reboot were verified on the Ciccia adaptation; original OKAMI hardware and physical cleaning still require owner validation. Existing RC17 profiles and upgrade timezone migration are retained. Full startup also works without the optional Telegram transport files.

## RC20 control and telemetry updates

`zigmactl setfan 1|2|3` selects minimum, medium or maximum suction without
starting/resuming cleaning. `clean` and `resume` retain the initial fan selection,
send the start command once, then repeat the same fan selection after at least
500 ms. Interrupted waits resume for the remaining duration. A nonzero exit can
mean the final fan submission failed after cleaning was already requested; it
does not mean the start was rolled back. This timing workaround still needs
validation on the reporting Puron owner's robot.

`zigmactl status` and `status --json` include a state-based fan estimate.
Outside AutoClean, SpotClean, PlanningRect, SelectClean and DirectionControl,
fan level and percentage are shown as zero; an unknown state stays unknown.
The JSON marks this as `fan.estimated: true` with `source: state_estimate`.
`fan_setting` retains the selected level and the native reported percentage
when validated (otherwise null). This is not a physical motor-running sensor.
For the verified Zigma app profile used by Caccamora and Ciccio, state reporting
uses the separate controller-state cache instead of relying on a system-info
cache that can retain CleanDone. Memory reads do not prove sensor freshness.

### Experimental feature defaults

Tools and Full installations initialize `/root/etc/zigma-experiments.json`
only when absent. Automatic wakeup and web manual control default to enabled on
reviewed Zigma firmware and disabled on other variants, using the native app
hash rather than the device name or cosmetic brand. A previously saved choice
is preserved. The two switches can be changed independently in Settings →
Experimental features; explicit `zigmactl wake` remains available when automatic
wakeup is disabled. Upgrades do not overwrite this user configuration.

RoboJet X-Style (Issue 16) is recognized by its exact firmware profile. The initial
RC24 QEMU trial kept robot commands disabled; current source uses the shared
basic-control policy with legacy spatial restrictions. Successful control execution,
map editing and physical operation remain unverified. Native binaries and calibration
are preserved. See [the support notes](../robot-variants/robojet-x-style-issue16.md)
for the read-only saved-map decoder and native map-reference validation.

### Slow SSH greeting without Internet (Issue 40)

The installer allows 30 seconds for the SSH banner in setup, NOR backup and
upgrade connections. Unreachable DNS servers can delay the vendor Dropbear
banner; the Issue 40 owner measured about 20 seconds. Authentication and host-key
checks remain required. After the first authenticated setup connection, the
wizard saves the host key and SSH connection details before checking installation
completion, so a failed completion probe leaves a resumable session. Downloading
`install.sh` alone does not establish SSH identity or installation success.
