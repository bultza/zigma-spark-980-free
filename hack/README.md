# Hacking the Zigma Spark-980

This directory documents how we gained access to the robot and includes the
UART tool and original boot capture used in that investigation. For the regular
Zigma Free setup, follow the [installation guide](../installer/README.md).

## Suggested reading order

1. [How we hacked it](HISTORY.md): the investigation, from the UART console and
   SPI flash to SSH through Wi-Fi pairing, the cloud Wi-Fi shutdown command,
   and local control, maps and LiDAR.
2. [Manual SSH access](MANUAL-HACK.md): the software-only pairing procedure for
   compatible factory firmware, plus a pointer to UART recovery. This guide
   stops at SSH access.
3. [UART console tool](zigma_uart_console.py): an interactive host-side terminal
   at 115200 baud, 8N1. The first Enter sends the unlock frame once; subsequent
   input passes through to the robot. See the
   [UART instructions](HISTORY.md#getting-the-uart-console-back) before use.
4. [Original UART boot capture](uart-boot-original.txt): the stock boot output
   referenced by the history, including U-Boot, kernel startup and native
   services. It is a historical capture, not a log of your current installation.
5. [The amazing recovery of a corrupted executable from issue #15](ISSUE15-EXECUTABLE-RECOVERY.md):
   reconstructing a missing 4-KiB Ceres page from another firmware build, with
   exact offsets, pointer translation and the owner-confirmed return to cleaning.

## Shared UART console

`zigma_uart_console_shared.py` keeps the interactive UART view open while one
local controller uses a private Unix socket. Close other serial terminals first:

```sh
python3 hack/zigma_uart_console_shared.py /dev/ttyUSB0 --already-unlocked
```

Use `--already-unlocked` only when continuing an existing shell. Otherwise omit
it and press Enter after `uart debug server start`, as with the original tool.
Connecting a controller sends no automatic commands or unlock frames.

The default socket is `/tmp/zigma-uart-<uid>.sock`, with mode `0600`; `--socket`
selects another path. A controller connects using `socket.AF_UNIX` and
`socket.SOCK_STREAM`: sent bytes go to UART, received bytes are the raw UART
output. Console notices are local only. There is no network listener, history
replay, or automatic transcript file. Treat any separately saved transcript as
private. Existing socket paths are never overwritten.

While a controller is connected, local typing is blocked to prevent mixed
commands. Input lines are displayed locally with `LOCAL TX` / `REMOTE TX` labels,
even if the robot disables echo. **Ctrl+T** disconnects the controller, discards
unsent input, and disables remote access; press it again to enable access.
This does not cancel commands already running on the robot. **Ctrl+]** exits.
**Ctrl+[** resends the binary unlock frame (the same frame as the first Enter),
including when the console was started with `--already-unlocked`. It disconnects
an active remote controller and discards queued input before sending the frame.
Escape is the same key byte: the console waits 150 ms to distinguish a standalone
Escape from an arrow/function-key sequence. This shortcut unlocks UART debug;
it does not send the shell command `exit` or close the console.
If the USB UART disconnects, the console exits with status 1, restores the local
terminal, closes the controller and removes its own socket. Failure to restore
the disconnected serial port does not interrupt cleanup. The serial lock is
released when its file descriptor closes; another console's socket is preserved.
A slow controller is disconnected if its queue exceeds 1 MiB, rather than
silently losing received data. Terminal output must remain actively consumed.

The display uses bright ANSI colors: **white** for completed local input lines,
**yellow** for remote input lines, **red** for bridge notices, and **green** for
robot output. Input lines appear when Enter/newline arrives; control keys appear
immediately, and partial lines are flushed on disconnect/exit or at the display
buffer limit. The robot's own live echo is still robot output and therefore
green. Firmware color codes are filtered from the local view, including codes
split across reads, and split UTF-8 characters are retained. The UART and remote
socket bytes are unchanged. Notices use explicit CRLF to avoid staggered lines
in raw terminal mode. Restart the console program to load display changes;
restarting the robot is unnecessary.

For live NOR capture, remember that the firmware's interactive shell may save
UART commands in `.ash_history`, changing the writable data partition. On the
tested kernel #34 variant, a fresh shell with
`HISTFILE=/dev/null; export HISTFILE; exec /bin/sh -i` stopped those history
changes; assigning HISTFILE in the existing shell alone did not establish
stability. This is a manual shell operation, not something the console sends
automatically. Repeated source reads and host-side hashes are still necessary.

PTY integration tests (no physical serial device):

```sh
python3 -m unittest discover -s hack -p test_zigma_uart_console_shared.py -v
```

## Cloud command capture

[Capturing the Wi-Fi shutdown command](WIFI-SHUTDOWN-CAPTURE.md) explains the
PC reproduction script, its editable fictitious connection settings and how to
interpret the result without executing the received command.

**Verified on 3 December 2026:** the service returned the exact Wi-Fi deletion
command using `region: eu-central-1`, `App_Type: Zigma`, a completely fictitious
`spark-980-…` device name and a fictitious 64-character hexadecimal token.
No genuine robot credentials were used, no physical robot was accessed, and
the received command was never executed. The
[Python script](capture_wifi_shutdown.py) includes the tested public defaults;
see the [dated results](WIFI-SHUTDOWN-CAPTURE.md#live-verification--2026-12-03)
for the response comparison and limits of this check. It does not establish
that tokens must be hexadecimal or that the service will keep behaving this way.

## Related technical documentation

- [Firmware variant dossiers](../robot-variants/README.md): exact firmware
  identities, hardware layouts, supported features and known limitations.
- [Wake implementation and limits](../src/robot/WAKE.md): the experimental
  clean/pause sequence, recovery, concurrency and exit codes.
- [Saved-map decoding and restoration](../src/README.md#saved-map-decoder-v113),
  including the [pending-restoration guard](../src/README.md#pending-map-restoration-guard).
- [Pairing DHCP handover](../installer/PAIRING_DHCP_HANDOVER.md): how the
  installer transitions from native pairing networking to local mode.
