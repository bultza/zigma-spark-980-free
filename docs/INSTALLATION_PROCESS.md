# How the Zigma Free installation works

This summary is based on the code in `installer/computer/` (wizard, generator), `installer/robot/` (robot scripts) and `src/robot/src/zigma_network.c` / `zigma_pairing.h` (local network manager). It covers a new **Full** installation on firmware 4.5.56 (`spark980-fw4556-overlay20`), but the flow is the same for every profile.

## 1. Big picture

```
 PC (wizard.py)                                    Robot
 ──────────────                                    ─────
 1. verify package, detect IP on computer Wi-Fi [1]
 2. generate SSH key + install.sh + full-install.sh + bundle.tar.gz
 3. start HTTP/HTTPS server :8000
 4. PC joins setup AP [3] "ROBOT###" ─POST pairing JSON─▶ 192.168.99.1:80 (vendor pairing service)
 5. PC returns to [1] (automatic)                    robot joins robot Wi-Fi [2]
                                  ◀──GET /install.sh── factory downloader (MD5 checked)
                                                     install.sh (profile=ssh): firmware check,
                                                     hosts block, authorized_keys, Dropbear
 6. SSH in, pin host key, re-apply hosts guard
 7. upload NOR reader, read 32 MiB twice, compare  ──▶ nor-backup.bin in session folder
 8. upload full-install.sh over SSH, sha256-check, run
                                  ◀──GET /bundle.tar.gz── firmware check again, stage stack
 9. activate start → checks → activate accept        local mode, web on :8765
```

Two scripts are generated from the same template, `installer/robot/install.sh.in`:

| Script | Profile | How it reaches the robot | Purpose |
|---|---|---|---|
| `install.sh` | `ssh` | Downloaded by the **factory** pairing downloader (URL + MD5 in the pairing JSON) | Get persistent SSH only. Small, no payload. |
| `full-install.sh` | `full` | Uploaded by the wizard **over SSH** into `/tmp/zigma-full.XXXXXX/`, SHA-256 verified, then run | Download and stage the full stack. |

Both are saved in the session folder `~/Zigma/<name>-<timestamp>/` with `bundle.tar.gz`, `plan.json`, `zigma_key`, `zigma_key.pub`, `known_hosts`, `connection.txt`, and later `nor-backup.bin/.json`.

## 2. Step by step

### 2.1 PC preparation (`wizard.py`)
1. Verify all package files against `SHA256SUMS`.
2. Find **exactly one** Wi-Fi IPv4 address that is not `192.168.99.x` (via `nmcli` on Linux, WLAN API on Windows). That IP becomes the download URL `http://<PC-IP>:8000`. The current NetworkManager/netsh profile is remembered for the automatic reconnect.
3. Print the Wi-Fi overview (`WIFI_GUIDE`: networks [1]/[2]/[3] and setups A/B/C, see [installer/README.md](../installer/README.md#wi-fi-networks-during-installation)), then ask for robot name, the robot Wi-Fi [2] 2.4 GHz SSID (default = [1]) and password. If [2] differs from [1], print the required subnet and ask for `YES`.
4. Generate an ECDSA P-256 key pair (`paramiko`).
5. `installer.build('full', …)` and `installer.build('ssh', …)` fill the template placeholders (`@@PROFILE@@`, `@@PUBLIC_KEY@@`, `@@SERVER_BASE@@`, `@@BUNDLE_SHA@@`, sizes, hostname, `@@FIRMWARE_CHECKS@@`, `@@VENDOR_HOSTS_SCRIPT@@`).
6. Start a server on `0.0.0.0:8000` that serves only two allowlisted paths: `/install.sh` and `/bundle.tar.gz` (HTTP and HTTPS), and self-tests it.

### 2.2 Pairing (`send_pairing.build_config`, `wizard.post_pairing`)
- After the server self-test the wizard prints `SWITCH_GUIDE` (timeline of when to switch). This is the **only** moment the user changes Wi-Fi by hand: hold the power button 10 s, the robot opens its factory access point [3], and the user joins it. The wizard waits up to 10 min until TCP `192.168.99.1:80` answers.
- If a saved session with a pinned key already has SSH, the hosts guard is applied **before** pairing (`hosts_guard.before_pairing`).
- One POST (never repeated) with the vendor pairing JSON, emulating the Android app, `App_Type=Redmond`:
  ```json
  {"Version":"1.0","Identity_Id":"local","timestamp_s":…,
   "WiFi_Name":"<home SSID>","WiFi_Password":"<…>",
   "App_Type":"Redmond","Region_Info":"0086",
   "Register_Url":"http://127.0.0.1/",
   "script_url":"http://<PC-IP>:8000/install.sh","script_md5":"<md5 of install.sh>"}
  ```
  The vendor handler writes `/root/yg/etc/wpa_supplicant.conf`, joins the home network, then downloads `script_url`, checks the MD5 and runs it. `Register_Url` is a dummy, so no cloud registration happens.
- The PC immediately reconnects to the saved home profile and waits for the original IP.
- The robot is identified as the **single** LAN peer that downloads `/install.sh` (if two peers download it, the wizard aborts).

### 2.3 SSH bootstrap (`install.sh`, profile `ssh`)
Run by the factory downloader as root:
1. Tool check, `root`, `uname -m = arm*`.
2. **Layout detection** from `/proc/mtd` (see §3).
3. SSH prerequisites: `/usr/sbin/dropbear` executable; `/etc/init.d/S70user` and `/etc/inittab` must match the reviewed hashes (`dcfe47f7…`, `1fa0bd98…`). Unknown Dropbear builds are accepted if they support `-R -s -g -j -k -p`.
4. **Firmware checks** (generated from `known-firmware.json`). For the SSH profile the result is only informational.
5. Space checks (`/root` ≥ 256 KiB, `/tmp`, RAM).
6. `flock` on `/root/.zigma-install/lock`, refuse if `/root/.zigma-install/pending` exists.
7. Apply the embedded `vendor-hosts.sh` (16 vendor domains → loopback). A failure only warns.
8. Open a transaction `/root/.zigma-install/transaction-<epoch>-<pid>/` with `paths` and `rollback.sh`; every file replaced via `replace()` is backed up first.
9. Append the public key to `/root/.ssh/authorized_keys`, install `/root/etc/init.d/S98dropbear` (`# zigma-modular-ssh-v1`), start Dropbear.
10. Write `completed-profile`, remove `pending`. On any error the EXIT trap runs `rollback.sh`.

### 2.4 Post-SSH (PC)
- Poll `completed-profile` via SSH (240 s), pin the host key, write `connection.txt`.
- `hosts_guard.apply`: upload and verify `vendor-hosts.sh` again over SSH.

### 2.5 NOR backup (`nor_backup.py` + `zigma-nor-backup-arm`)
- Upload the ARM reader, verify its SHA-256, stream all six `/dev/mtdN` (32 MiB) twice, compare. It only accepts the reviewed geometries (Ciccia overlay 8+16 MiB, fw 4.5.56 overlay 4+20 MiB, direct). Saves `nor-backup.bin` + `nor-backup.json`.
- If verification fails: retry, stop, or explicitly accept continuing without a backup.

### 2.6 Full install (`full-install.sh`, profile `full`)
Uploaded over SSH, SHA-256 verified, executed. It repeats all checks from §2.3 **plus**:
- Firmware must be recognised (`firmware_bad=0`), otherwise `profile` is downgraded to `ssh` and the wizard reports "firmware compatibility needs review".
- Overlay layout: `/dev/mtdblock5` must be mounted as JFFS2 on `/root/firmware/arobot`; the stack goes there (`store=/root/firmware/arobot/zigma-free`).
- Dependencies: `$firmware_wifi_bin/wpa_supplicant`, `$firmware_wifi_bin/wpa_cli`, `/usr/bin/crontab`, `/usr/sbin/crond`, and `ntpdate` in `/usr/bin` **or** `/root/bin` (needed for 4.5.56).
- Space: `/root` ≥ 2304 KiB; on the stack partition `stack_kib + 2048` KiB reserve.
- Download `bundle.tar.gz` with `wget`, check SHA-256, `gzip -d` + `tar -xf` (BusyBox tar may lack `-z`), `sha256sum -c SHA256SUMS`.
- Remount the firmware partition `rw`, copy the stack, save originals, write records, run `configure-support.sh` (see §4).

### 2.7 Activation (`activate`)
- `activate start`: record boot ID, start a **240 s** rollback timer, switch to local mode: wrappers stop `ygclient` (cloud client) and the factory `daemon` (supervisor), `zigma-network-arm` takes over Wi-Fi, `free-zigma-agent-arm` starts the web on **:8765**. `wifi_app_server_grit` (app server) and `demo_rplidar` (navigation/SLAM) keep running unchanged.
- The PC has 90 s to verify SSH, the trial state, the control queue and an authenticated `/api/status`. No cleaning command is sent.
- `activate accept` makes it permanent; otherwise the timer (or the next boot) rolls back to vendor mode.
- The wizard prints the web access token and opens the dashboard.

## 3. How the firmware version is checked

The installer **never reads a version string** (`/root/fwversion` and `/root/version` are ignored, and the latter is empty on 4.5.56). Identification is done purely by SHA-256 in three layers.

### 3.1 Layout (partition geometry)
```sh
layout=$(awk 'NR>1 {gsub(/"/,"",$4); printf "%s:%s;",$4,$2}' /proc/mtd)
```
| `/proc/mtd` signature | Layout |
|---|---|
| uboot 100000, dtb 10000, kernel 300000, rootfs 600000, data 15f0000 | `direct` (5 partitions, `/root` on JFFS2 mtdblock4) |
| uboot 50000, dtb 10000, kernel 300000, rootfs **800000**, data 4a0000, firmware **1000000** | `overlay` (Ciccia, 8 + 16 MiB) |
| uboot 50000, dtb 10000, kernel 300000, rootfs **400000**, data 4a0000, firmware **1400000** | `overlay` (fw 4.5.56, 4 + 20 MiB) |
| anything else | `unknown` → kernel/rootfs not even hashed, SSH only if persistent storage can be proven |

The same table exists in `upgrade.py` (`firmware_gate`), `storage.sh` (S02zigma-storage V1.1) and `zigma_nor_backup.c`.

### 3.2 Base profile selector
`installer.py:firmware_checks()` turns `known-firmware.json` (schema 2) into a shell `case`:
```sh
case "$layout:$(sha256 /dev/mtd2):$(sha256 /dev/mtd3)" in
 overlay:8b7e32c3…:b3e2dc6a…)            # kernel + squashfs rootfs
   firmware_variant=spark980-fw4556-overlay20
   firmware_wifi_bin=/root/bin
   firmware_wifi_libs=/root/lib:/lib:/usr/lib
   firmware_calibration_template=ae34c42e…
   verify_firmware_files <<EOF ... 21 "sha path" lines ... EOF
 ;;
 *) firmware_bad=1; echo "Firmware base unreviewed: …";;
esac
```
The kernel + rootfs hash pair plus the layout picks exactly one profile (duplicates are rejected when generating).

### 3.3 Per-file verification (`verify_firmware_files`)
Every listed file must match exactly. Exceptions:
- **`S51hoslam`**: if the profile has `navigation_calibration_template_sha256`, the numeric values of `HOSLAM_LASER_ANGLE`, `GYRO_KGTG`, `TOF_OFFSET`, `TOF_XTALK`, `GYRO_[XYZ]_OFFSET`, `ACC_[XYZ]_OFFSET` are replaced by `CALIBRATION` with `sed` before hashing. This lets per-robot factory calibration differ (as confirmed for issue #13).
- **`/root/yg/ygclient`**: an unknown hash only warns when `firmware_strict=0` (it is disabled in local mode anyway).
- **Component profiles / native pairs** (other bases only): alternative app-server/navigation pairs scoped to one base. Components are told apart by the app-server and navigation hashes. When two reviewed builds share that pair and differ only in startup files, the base lists those files in `component_selector_files` and they join the selector. The German Issue20 firmware on the Ciccio kernel20 base is told apart by its `S70yg` this way. Every component file is still checked strictly after selection.

Files checked for `spark980-fw4556-overlay20`: `/dev/mtd1-3`, dropbear, busybox, `S70user`, `inittab`, ygclient, daemon, `wifi_app_server_grit`, `demo_rplidar`, wpa_supplicant, `8723ds.ko`, `libnl.so.1`, hold380, `S35prepare`, `S50app`, `S51hoslam`, `S60wifi`, `S70yg`, `S99daemon`.

Result: `Firmware recognized: <name>` → Full allowed. Otherwise `Unreviewed firmware: tools/full blocked, compatible persistent SSH remains allowed`, and the profile becomes `ssh`.

### 3.4 Why binaries must match exactly
The agent and observer read native process memory (status, map, zones) at **fixed offsets**. They select the offset table by the SHA-256 of the running `wifi_app_server_grit` / `demo_rplidar`. 4.5.56 ships the same pair as issue #4 (`8084…` / `1b2751…`), so the existing `zigma-issue04` memory profile is reused. The firmware profile name itself is only a label: it is stored in `installer-firmware` and validated for allowed characters, never compared.

## 4. Which files are copied

### 4.1 Payload (`bundle.tar.gz`)
```
SHA256SUMS
tools/zigmactl, tools/zigmactl-LICENSE-cJSON.txt
stack/   free-zigma-agent-arm, zigma-*-arm (network, observer, core …),
         activate, zigma-mode, zigma-mode-backend, zigma-free-service,
         zigma-settings, zigma-cron, firmware-profile.sh, release.json,
         src/ (web assets), share/zoneinfo/, licenses/,
         zigma-curl-arm + telegram-ca.pem (Telegram transport)
init/    S98zigma-free, S02zigma-storage
support/ configure-support.sh, zigma-time-sync, S01time, S03zigma-hostname,
         S04zigma-timezone, S96ntpsync, S97crond
```

### 4.2 On the robot (overlay layout)
| Where | What | Stage |
|---|---|---|
| `/root/yg/etc/wpa_supplicant.conf` | Home Wi-Fi (written by the **vendor** pairing handler) | pairing |
| `/root/.zigma-hosts/hosts`, `hosts.original`, `/root/etc/init.d/S03zigma-hosts` | Vendor domain block, bind-mounted over `/etc/hosts` | ssh |
| `/root/.ssh/authorized_keys`, `/root/etc/init.d/S98dropbear` | SSH | ssh |
| `/root/.zigma-install/lock`, `transaction-*/` (`paths`, `old/…`, `rollback.sh`, `completed-profile`, `session-result`) | Transaction and rollback journal | ssh + full |
| `/root/bin/zigmactl`, licence, `/root/bin/zigma-time-sync` | Control CLI, NTP helper | full |
| `/root/firmware/arobot/zigma-free/` → bind-mounted to `/root/zigma-free/` | Whole stack, `vendor-init/` (original `S70yg`, `S99daemon`, `inittab.original`), `install-init/S98zigma-free`, `device.conf`, `installer-bundle.sha256`, `installer-layout`, `installer-firmware`, `installer-version.txt`, `data/`, `songs/` | full |
| `/root/etc/init.d/S02zigma-storage` | Mount hook for the bind mounts above (overlay only) | full |
| `/root/hostname`, `/root/.profile`, `/root/etc/crontabs/root`, `S01time`, `S03zigma-hostname`, `S04zigma-timezone`, `S96ntpsync`, `S97crond`, timezone preamble in `S51hoslam` | Time, hostname, cron | full |
| `S70yg`, `S99daemon` replaced by mode-aware wrappers; `S98zigma-mode`, `S98zigma-free`; `/etc/inittab` bind-mounted to `inittab.local` | Local-mode switch | activation |
| `local-mode.lock`, `activation/`, `data/access.token` | Trial state, web token | activation |

No vendor executable is deleted or modified. Removing the wrappers and `local-mode.lock` brings back vendor mode, and the NOR backup restores everything.

## 5. Why there are two (or more) Wi-Fi networks

During and after installation you will see several networks. Each has a separate role. Numbers [1]–[3] are the ones the wizard prints; the user-facing diagrams of one router, separate 2.4/5 GHz SSIDs and two routers are in [installer/README.md](../installer/README.md#wi-fi-networks-during-installation).

| # | Network | Who creates it | Address | When / why |
|---|---|---|---|---|
| [1] | **Computer Wi-Fi** (your router) | you | DHCP, e.g. `192.168.1.x` | The PC must be on it **before** start, so its IP can be put into `script_url`. The NetworkManager/netsh profile is saved for the automatic return. Can be 5 GHz. |
| [2] | **Robot Wi-Fi** (2.4 GHz SSID) | you | same subnet as [1] | The SSID/password sent in the pairing JSON. The robot joins it and downloads `install.sh` from the PC. Either equal to [1] or another SSID bridged into the **same subnet**: the download server answers 403 to peers outside the PC's subnet (`observed_handler`), so a second router running its own DHCP/NAT does not work, only one in access-point/bridge mode. No client isolation. |
| [3] | **Robot factory setup AP `ROBOT###`** | vendor firmware after a 10 s button press | robot = `192.168.99.1`, open AP | The only way to hand Wi-Fi credentials and the script URL to a robot without SSH (it emulates the phone app). The PC visits it for a few seconds to POST the pairing JSON, then returns to [1] by itself (`Network.reconnect`, 45 s to restore the same IP). The robot drops the AP when it joins [2]. |
| 4 | **Zigma local pairing AP `ROBOT-XXXXXX`** | `zigma-network-arm` after installation, on a physical request | `192.168.99.1`, DHCP `.100–.199`, open, 300 s timeout | In local mode the vendor `ygclient`/`daemon` are stopped, so the factory pairing no longer runs. Zigma brings its own SoftAP + captive form (`zigma_pairing.h`) to change Wi-Fi later. It tests the new credentials for up to 60 s, needs a stable IP for 3 s, then commits to `/root/yg/etc/wpa_supplicant.conf`. On failure it reopens the AP. |

Also present in the firmware, but **not** used by the installer:
- `/root/etc/hostapd_ty.conf` (`SmartLife-XXXX`, `udhcpd.conf` on `wlan1`, `192.168.101.x`): a Tuya/SmartLife provisioning AP template from the vendor's other app path.
- `/root/etc/wpa_supplicant.conf` with `ssid="demo"`: a factory template on the read-only rootfs. The live configuration is `/root/yg/etc/wpa_supplicant.conf`.

Only one Wi-Fi owner runs at a time: in vendor mode the vendor scripts (`S60wifi`, `S61network`, `S63ap`, `ygclient`); in local mode `zigma-network-arm`. The mode backend (V1.3) stops a leftover vendor pairing `udhcpd` before taking over; otherwise the result is an `ownership_conflict`.

## 6. Safety properties
- Pairing is sent **once**. A lost response is not retried, so a robot is never paired twice.
- Every executed script is integrity-checked: MD5 by the vendor downloader, SHA-256 for the uploaded full script, bundle and every payload file.
- The host key is pinned on the first connection (`known_hosts`).
- Install transactions roll back automatically on failure. Activation rolls back after 240 s unless accepted.
- Unknown firmware never gets Full, only SSH (if persistent storage is provable).
- The Wi-Fi password is not stored on the PC, but it is shown on screen once after pairing. The NOR backup contains it in plain text: keep `nor-backup.bin` private.
