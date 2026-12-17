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

## Opening the robot and connecting UART

Buy these two items before opening the robot:

- A **3.3 V TTL USB-to-UART adapter** with clearly labelled RX, TX and GND
  pins and a selectable voltage jumper (available on Amazon or AliExpress).
- **Three Arduino-style jumper wires:** female-to-female for **V2022**, or
  female-to-male for **V2020**.

Follow the photos in order. At each fork, photos marked **a** show the
**V2022** hardware and photos marked **b** show the **V2020** hardware.
`step09ab` is a close-up of the V2022 header. Use the photo for your own board
revision; do not assume that another revision has the same pinout.

Do not use an RS-232 adapter. The console uses **115200 baud, 8N1, no flow
control**. Connect adapter RX to robot TX, adapter TX to robot RX, and GND to
GND.

### Preparation and opening

**00 — Prepare the USB-to-UART adapter.** Check its printed RX, TX and GND
labels rather than relying on wire colors alone.

![USB-to-UART adapter](img/step00.jpg)

> [!CAUTION]
> **WARNING: Set the adapter's jumper to 3.3 V before connecting it to the
> robot. A 5 V setting could damage the robot.** Check the jumper position
> again before powering the robot. Never connect the adapter's VCC pin.

**01 — Switch the robot off and disconnect the charger.**

![Underside power switch set to off](img/step01.jpg)

**02 — Remove the two battery-cover screws and lift the cover.**

![Battery-cover screw positions](img/step02.jpg)

**03 — Disconnect the battery.** On some units, unplug it at the battery lead;
on the V2020 arrangement shown in 03b, unplug it directly from the bottom PCB.
Pull on the connector bodies, not the wires.

<table width="100%">
  <tr><th width="50%">V2022: battery lead</th><th width="50%">V2020: bottom PCB socket</th></tr>
  <tr>
    <td width="50%"><a href="img/step03.jpg"><img src="img/step03.jpg" alt="Battery lead unplugged on V2022" width="100%"></a></td>
    <td width="50%"><a href="img/step03b.jpg"><img src="img/step03b.jpg" alt="Battery socket on the V2020 bottom PCB" width="100%"></a></td>
  </tr>
</table>

**04 — Remove the dust bin and the eight screws under the front bumper.**

![Dust bin and eight front-bumper screw positions](img/step04.jpg)

**05 — Gently unplug the front-bumper connector.**

![Front-bumper connector](img/step05.jpg)

**06 — Remove only the eight bottom screws marked in this photo.** Leave all
other screws in place.

![Eight bottom screw positions](img/step06.jpg)

### Top shell and boards

**07 — Lift the top shell only far enough to reach its connectors.** On V2022,
disconnect the LIDAR button and LIDAR connectors marked in 07a. On V2020,
disconnect the single LIDAR button connector marked in 07b.

<table width="100%">
  <tr><th width="50%">V2022: two connectors</th><th width="50%">V2020: one connector</th></tr>
  <tr>
    <td width="50%"><a href="img/step07a.jpg"><img src="img/step07a.jpg" alt="V2022 top-shell LIDAR and LIDAR button connectors" width="100%"></a></td>
    <td width="50%"><a href="img/step07b.jpg"><img src="img/step07b.jpg" alt="V2020 top-shell LIDAR button connector" width="100%"></a></td>
  </tr>
</table>

**08 — Locate the UART connection for your board.** In V2022 it is the header
on the chassis board (08a). In V2020 it is on the CPU Linux board; 08b also
identifies the separate chassis board.

<table width="100%">
  <tr><th width="50%">V2022: chassis board</th><th width="50%">V2020: CPU Linux board and chassis board</th></tr>
  <tr>
    <td width="50%"><a href="img/step08a.jpg"><img src="img/step08a.jpg" alt="V2022 chassis board and UART header" width="100%"></a></td>
    <td width="50%"><a href="img/step08b.jpg"><img src="img/step08b.jpg" alt="V2020 CPU Linux board, chassis board and UART connection" width="100%"></a></td>
  </tr>
</table>

### UART wiring and power

**09 — Check the UART pins before connecting leads.** On V2022, the close-up
in 09ab marks robot TX, robot RX and GND. Photo 09a shows the same header:
if three cable plugs do not fit, you may need to trim the surrounding plastic.
Take care not to bend the pins. On V2020, follow the board and connection
photos in 08b and 10b.

![V2022 UART header and surrounding plastic](img/step09a.jpg)

![UART TX, RX and GND pin positions](img/step09ab.jpg)

**10 — Attach only the three UART leads.** In these photos yellow is robot RX,
green is robot TX, and blue is GND. Match the electrical labels on your own
adapter: robot TX → adapter RX; robot RX ← adapter TX.

<table width="100%">
  <tr><th width="50%">V2022: female-to-female leads</th><th width="50%">V2020: female-to-male leads</th></tr>
  <tr>
    <td width="50%"><a href="img/step10a.jpg"><img src="img/step10a.jpg" alt="V2022 UART leads on the header" width="100%"></a></td>
    <td width="50%"><a href="img/step10b.jpg"><img src="img/step10b.jpg" alt="V2020 UART leads on the CPU Linux board" width="100%"></a></td>
  </tr>
</table>

**11 — Reconnect the battery and switch the robot on** only after checking the
wiring and keeping loose boards and leads clear of moving parts.

![Power switch set to on](img/step11.jpg)

**12 — Example of a powered V2020 robot with UART connected.**

![V2020 robot powered with USB-to-UART adapter connected](img/step12.jpg)

## Step 01: enable SSH through UART

Extract the complete [deployment archive](https://github.com/bultza/zigma-spark-980-free/releases)
and open a terminal in its `uart-only-variant` folder. Python 3.10+ and internet
access for the initial dependency installation are required.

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
printed on completion: it contains the SSH key needed by the official wizard.
Do not share that folder or its private keys publicly.

## Continue with the official wizard

Put the robot in pairing mode and connect the computer to its `ROBOT###` setup
AP. Start the normal installer from the archive:

```sh
sh ../computer/install-from-linux.sh
```

The wizard detects completed UART Step 01 sessions, offers “Continue UART
session”, asks for the robot name and Wi-Fi credentials again, and sends one
fresh pairing JSON. It records the registration attempt only to learn the
home-network source IP, then proves identity with the Step 01 SSH key and
continues the normal hosts, NOR backup, Full installation and activation flow.
For scripted use, pass `--uart-session /path/to/uart-ssh-session` to the wizard.

Before pairing, hold POWER for about ten seconds, wait for the `ROBOT###`
access point, and connect the computer to it. The wizard sends the request
once and then returns the computer to home Wi-Fi automatically.

On Windows, run `../computer/install-from-windows.cmd`; the same continuation
selection is available. Preserve the session and backup if any step fails.

See also the [installation guide](../README.md).
