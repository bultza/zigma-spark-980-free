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

Before sending pairing settings, the wizard displays the reported `ygclient`
variant.

After extracting the deployment archive, open its top-level folder. The Windows and Linux launchers are there.

1. Make sure the computer is on your home Wi-Fi, not on a `ROBOT###` network. On Windows, double-click `install-from-windows.cmd`. On Linux, open a terminal in the extracted folder and run `sh install-from-linux.sh`. Run the wizard as your regular user.
2. Choose **New installation** if the wizard offers a choice.
3. Give your robot a nice name.
4. The wizard shows the Wi-Fi overview. Enter the home Wi-Fi name (2.4 GHz SSID) for the robot, or press Enter to use the computer's current network. Enter its password when prompted. The password is visible while you type.
5. When the wizard prints `NOW: hold the robot POWER button…`, hold the robot's power button for 10 seconds to enter pairing mode.
6. Only now connect the computer to the robot setup AP, named `ROBOT###`. Stay connected even if your system reports no internet access.
7. Don't touch the Wi-Fi now. The wizard sends the pairing settings once and reconnects the computer to home Wi-Fi. The robot's access point disappears as the robot joins home Wi-Fi.
8. Give the robot about a minute to contact the wizard and download the installation files. Leave the wizard running while it waits.

> [!WARNING]
> **Possible ygclient 1.7.1 variant: UART is likely the only installation route.**
> If both `firmware_version` and `firmware_type` appear as `unavailable`, the
> wizard warns about a possible 1.7.1 client. The known affected client accepts
> pairing settings but fails to download the installation script, preventing
> normal Wi-Fi installation. If your robot has this variant, you will most
> likely need to **open the robot and enable SSH through UART** before installing
> Zigma Free. Follow the [manual UART installation guide](uart-only-variant/README.md).
> Board-specific opening and soldering photos are still pending in that guide.
>
> Missing identification fields alone do not confirm this variant. Pairing can
> still be attempted; if the robot never downloads the script, UART is the
> likely next step.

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

The upgrader asks for `SSH port [22]` after the robot IP. Press Enter to use 22, or enter a port from 1 to 65535. Upgrade sessions remember the selected port and offer it on reuse; older sessions default to 22. For a local forward, enter `127.0.0.1` and the forwarded SSH port separately. The HTTP API must also be reachable at `http://127.0.0.1:8765` (forward port 8765 to the robot as needed).

Upgrade needs network access to the selected SSH port and the dashboard on 8765; Ethernet
is fine. It needs neither pairing nor a download server. Keep the robot idle and
powered throughout. The assistant checks firmware, saves and verifies copies of
replaced files in a new private `~/Zigma/upgrade-*` session, and updates compiled
components, managed runtime scripts, Telegram CA/notices and web assets. It retains the original session, private key, maps,
settings, tokens and factory firmware. RC17 also migrates the boot timezone:
it installs `S04zigma-timezone` and adds the selected-zone preamble to `S51hoslam`,
preserving its launch commands, calibrations and permissions. These two files use
the same verified PC backups and rollback transaction as the runtime update.
`S50app`, `S51hoslam` and `S60wifi` must exist for Full installation, but
their hashes do not gate firmware identity. The diagnostic records the hashes
of `S50app` and `S60wifi` for provenance. The updater still verifies the exact
bytes of `S51hoslam` that it changes so it can restore them if needed.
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

## Installer / updater version

Under **Settings → Zigma updates**, next to the version check, select a deployment
ZIP and choose **Upload and install**. This requires an existing full installation
with this feature; install its first version using the PC upgrader. Older archives
without `update-manifest.json` must be rebuilt with the current packaging tool.
No package signature or publisher restriction is required.

Older installations may lack `/root/zigma-free/installer-firmware`. A missing
record is treated as legacy metadata, not as evidence of incompatible firmware.
Before any installed file changes, the updater verifies the actual firmware hashes
and requires the detected profile to appear in the package manifest. Existing
unreadable, empty or nonmatching records are still refused. If RC55 or RC56 rejects
an upload because this record is absent, either use the PC upgrader once to install
the corrected agent or restore the record after the trusted firmware checker has
verified the actual profile and Wi-Fi paths. The record is one line containing
`<firmware-profile> <wifi-bin-directory> <wifi-library-paths>`. Never guess these
values from the robot hostname or select an arbitrary manifest profile; the old
receiver cannot update itself through a rejected upload.

The browser unpacks the ZIP locally and transfers only managed runtime files in
small authenticated fragments. The robot verifies the manifest and every received
file against `SHA256SUMS`, checks the firmware and idle state, and prepares verified
backups before replacing changed files. Maps, settings, credentials and the factory
firmware are preserved. An independent supervisor verifies service health and the
web API; the transaction restores previous files if verification fails within its
240-second acceptance window. Keep the robot powered; no reboot is requested.

**View installer log** and **Download installer log** work on success and failure,
including metadata rejection. Logs are written to
`/tmp/zigma-upgrade.XXXXXX/installer.log`, alongside the transaction backups, and
remain accessible after the web agent restarts. They contain no web passwords or
tokens. Download the log before rebooting: `/tmp` is RAM-backed and a reboot or
power loss removes both logs and rollback copies. As with the SSH transaction,
this is not recovery protection against a power cut during file replacement.
Keep the original PC installation session and flash backup for recovery.

The upload can be cancelled before installation starts. After a reload, an unfinished
upload can be cancelled and sent again. ZIPs are limited to 64 MiB, selected runtime
files to 48 MiB in total and 20 MiB per file; space checks can impose lower limits.

Manifest format 1 lists package-relative sources, logical destinations and octal
permission strings. `destination_roots` defines `runtime`, `web` and `bin`.
`compatible_profiles` uses the firmware catalog identifiers; consumers must still
verify the installed firmware. `SHA256SUMS` covers the manifest and package files
and detects corruption; packages are unsigned and can be rebuilt by anyone.
Consumers should replace only listed files whose content differs (and apply the
declared permissions), preserving unlisted files. `requires: "telegram"` means
the entry applies only to installations with that optional transport enabled;
unknown requirements or format versions must be rejected. `remove` is empty:
absence from the manifest never requests deletion.

The manifest also carries generated `components` metadata. The updater merges it
into the installed component inventory as part of the same rollback transaction.
The file list excludes credentials, maps, settings and firmware-specific boot
migrations. Boot migrations remain the responsibility of the PC upgrader.

You can check the installed version in **About** in the web interface or over
SSH in `/root/zigma-free/installer-version.txt`.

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

## Optional Android app

After installing Zigma Free, you can also control your robot using the community-developed [Zigma Spark Free Android app](https://github.com/zugr09/zigma-spark-free-app) by [zugr09](https://github.com/zugr09). [Download the latest APK](https://github.com/zugr09/zigma-spark-free-app/releases/latest/download/zigma-spark-free-app.apk) and follow the setup instructions in its repository. The app is optional; you can continue using the web interface directly.

## Using your robot

See [Instructions and troubleshooting](../USAGE.md) for everyday use, SSH commands, and help with common problems.

### Robot installation output

The entry script records a short read-only system snapshot before its early
compatibility checks: kernel and OS, flash layout and mounts, free space,
Dropbear and startup-file status, SSH listener, and wlan0 IPv4/default route.
For boot scripts and `/etc/inittab` whose SHA-256 is not documented for that
path, the snapshot also includes their text between `SCRIPT_CONTENT_BEGIN` and
`SCRIPT_CONTENT_END`. Baselines combine the firmware catalog with the
informational `diagnostic_script_hashes` entries copied from the variant
reference sheets; they do not extend firmware compatibility. `rcS` is included
as an undocumented boot script until a baseline is recorded. Documented content,
binaries, symlinks, unreadable files and files over 64 KiB are omitted; their
status or hash is still reported. Scripts are read, never executed by diagnostics.
Credential files, SSH keys, tokens and vendor responses are not read. Script
contents are included verbatim, so keep the resulting reports private.

For the `ssh` profile, an undocumented `inittab` hash is informational and does
not block SSH installation; the existing file is preserved. The executable
Dropbear, reviewed `S70user` and storage checks still apply. The `tools` and
`full` profiles retain the reviewed `inittab` requirement. SSH persistence on a
new init configuration must still be verified after reboot.

Generated `install.sh` captures stdout and stderr, including preflight errors and
transaction rollback output. At completion it prints the captured output and
sends it in numbered GET sections, with `ZIGMA_INSTALL_EXIT_CODE`, to the local installer server. Reporting
never changes the installation exit code. The wizard and CLI save each received
report as `robot-install-*.log` in the private session/output directory and print
its path and exit code. Reports are not available through HTTP GET.

Keep the installer server running and reachable until the report arrives. The
endpoint uses a per-script random token and accepts at most 2 MiB per report.
The robot sends 1 KiB sections with its original BusyBox `wget` GET. The server
checks their order, total size and SHA-256 before saving a complete report.
If sending fails (including an unavailable server), the robot
retains `/tmp/zigma-install-output.*` and prints its path. No final report can be
guaranteed after power loss, SIGKILL, failure to create the initial temporary log,
or a shell parse error. Temporary robot logs do not survive reboot. Output is
shown after completion rather than streamed while the installation runs.
