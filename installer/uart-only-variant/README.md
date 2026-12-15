# Manual installation through UART

Use this route when the robot cannot download the installation script through
normal Wi-Fi pairing. UART provides a serial console to enable SSH; the rest of
the installation runs over Wi-Fi using SSH.

## When this may be needed

The normal installer displays the reported `ygclient` version and type. If both
are unavailable, it shows a prominent UART warning. A known 1.7.1 client responds
without these fields and fails to download the script, even after accepting the
pairing JSON. Missing identification alone does **not** prove that your robot
has this client. A timeout or invalid response also cannot identify the variant.

## Opening the robot and soldering the UART wires

**Photo guide pending.** This section will contain the disassembly sequence,
board identification, labelled UART pads, and close-up photos of soldered wires
and cable routing. Store the images in `images/` beside this guide.

Do not use an assumed pad layout from another board revision. Disconnect the
battery and charger before opening or soldering. Use a **3.3 V TTL** USB-to-UART
adapter, not RS-232 or 5 V signalling. The console uses **115200 baud, 8N1, no
flow control**. Once the pads have been verified, connect adapter RX to robot TX,
adapter TX to robot RX, and GND to GND; do not connect adapter VCC.

The board-specific opening and soldering procedure is not yet documented here;
wait for the labelled photos if you cannot identify these connections safely.

## Step 01: enable SSH through UART

Extract the complete [deployment archive](https://github.com/bultza/zigma-spark-980-free/releases)
and open a terminal in its `uart-only-variant` folder. Use an archive containing
both Step 01 and Step 02 launchers. Python 3.10+ and internet access for the
initial dependency installation are required.

Close other serial-console programs. With the verified UART wiring connected
and the robot powered, run the launcher with your adapter's device name:

```sh
# Linux example; replace the device with your adapter's port.
sh install-from-linux-step01-uart-ssh.sh /dev/ttyUSB0
```

```bat
rem Windows example; replace COM3 with your adapter's port.
install-from-windows-step01-uart-ssh.cmd COM3
```

Step 01 unlocks the console and enables persistent SSH. Keep the session folder
printed on completion: it contains the SSH key needed by Step 02. Do not share
that folder or its private keys publicly.

## Step 02: install over SSH

Put the robot in pairing mode and connect the computer to its `ROBOT###` setup
AP. From the same `uart-only-variant` folder, run:

```sh
sh install-from-linux-step02-ssh.sh
```

The guided launcher prints the package version, lists completed Step 01 sessions
from `~/Zigma/` and `/tmp/zigma-session*`, and lets you choose one or enter a
session path manually. It then asks for the pairing host, SSH port, robot name
and installer address. For scripts or QEMU, the explicit form remains
`install-from-linux-step02-ssh.sh stage ...`.

For a physical robot, the guide pauses before SSH: hold POWER for about ten
seconds, wait for the `ROBOT###` pairing access point, connect the computer to
it, and then press Enter. A QEMU session is different: the QEMU runner must be
alive and its lab overlay creates the pairing AP; Step 02 does not create it by
itself.

On Windows, use `install-from-windows-step02-ssh.cmd stage`.
Select the completed Step 01 session when prompted. The installer checks the
firmware, saves and verifies a NOR backup, and stages the Full installation.
Unsupported firmware must pass the installer's checks before Full can proceed.

Then start activation using the session path printed by the installer:

```sh
sh install-from-linux-step02-ssh.sh activate --session /path/to/session
```

On Windows, use `install-from-windows-step02-ssh.cmd activate --session "C:\path\to\session"`.
Follow the prompts to move the computer to home Wi-Fi and supply the robot's
home-network IP. Activation checks SSH, control and the web interface before
accepting local mode. Preserve the session and backup if any step fails.

See also the [installation guide](../README.md).
