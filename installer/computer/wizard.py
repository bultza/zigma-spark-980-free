#!/usr/bin/env python3
"""Single-computer installation: run on the home Wi-Fi before entering robot AP."""
import argparse
import contextlib
import base64
import datetime
import hashlib
import ipaddress
import json
import os
from pathlib import Path
import queue
import shutil
import socket
import socketserver
import ssl
import subprocess
import sys
import threading
import time
import urllib.request
import webbrowser
from dataclasses import dataclass

import installer
import send_pairing


TRACE_STATE = threading.local()
FIRMWARE_IDENTIFICATION = None


def trace(message):
    if not getattr(TRACE_STATE, 'quiet', False):
        print(message, flush=True)


@contextlib.contextmanager
def quiet_traces(enabled):
    previous = getattr(TRACE_STATE, 'quiet', False)
    TRACE_STATE.quiet = previous or enabled
    try:
        yield
    finally:
        TRACE_STATE.quiet = previous


# Plain ASCII only: Windows consoles may not render box-drawing characters.
# Every console line gets a 32-character timestamp prefix (console_output.py),
# so guide lines stay within 48 columns to fit an 80-column terminal.
WIFI_GUIDE = r'''
================ Wi-Fi overview ================
Home Wi-Fi: {pc_ssid}
  The network both devices will use. The robot
  needs 2.4 GHz; this computer can use either
  band, as long as both devices can reach each
  other on the same home network (LAN).
Your computer ({pc_ip}):
  Starts on home Wi-Fi, joins the robot setup
  AP "ROBOT###" only when the wizard says so,
  then returns to home Wi-Fi by itself.
Your robot:
  Opens the temporary setup AP "ROBOT###" for
  pairing, then joins home Wi-Fi with the name
  and password you enter below.

   Home Wi-Fi             Robot setup AP
   (your router)          "ROBOT###"
   e.g. 192.168.1.x       192.168.99.x
        |                 (temporary)
   +----+------+               |
   |           |          Computer, only
 Computer    Robot        ~10 s during
 (any band)  (2.4 GHz)    pairing

Optional setups (skip if one Wi-Fi name covers
both bands):
- Separate 2.4/5 GHz names on one router, e.g.
  "Home-5G" and "Home-2.4G": the computer may
  stay on "Home-5G"; enter "Home-2.4G" for the
  robot. Same router, same LAN: OK.
- A second router or access point: OK only in
  access-point/bridge mode, so every device
  gets an address in the same range. If it runs
  its own DHCP/NAT (e.g. 192.168.0.x behind
  192.168.1.x), the robot cannot reach this
  computer and the wizard refuses the download.
- Guest networks with client isolation never
  work.
================================================
'''

SWITCH_GUIDE = r'''
============= When to switch Wi-Fi =============
Computer:
 Home ======+            +=====> Home Wi-Fi
            |   ~10 s    |
            += ROBOT### =+
            ^            ^
 YOU switch here         the wizard switches
 (step 2 below)          back BY ITSELF
Robot:
 pairing mode, opens ROBOT###, then joins home
 Wi-Fi and downloads from this computer (~60 s)

1. Hold the robot POWER button for 10 seconds,
   until it enters pairing mode.
2. Connect THIS computer to "ROBOT###". It has
   no internet; stay connected anyway.
3. Do nothing else. The wizard sends the
   pairing request once and reconnects this
   computer to home Wi-Fi by itself:
   {pc_ssid}
================================================
'''

FIVE_GHZ_HINTS = ('5g', '5 g', '6g', '6 g')


def print_wifi_guide(network):
    print(WIFI_GUIDE.format(pc_ssid=repr(network.ssid), pc_ip=network.host), flush=True)


def print_switch_guide(network):
    print(SWITCH_GUIDE.format(pc_ssid=repr(network.ssid)), flush=True)


def choose_robot_wifi(network):
    print_wifi_guide(network)
    print(f'Computer home Wi-Fi: {network.ssid!r}; installer address: {network.host}.')
    print('The robot needs 2.4 GHz. A shared dual-band SSID is OK if 2.4 GHz is enabled.')
    print('The network name alone cannot prove which bands are available.')
    if any(hint in network.ssid.lower() for hint in FIVE_GHZ_HINTS):
        print('WARNING: the current network name suggests 5/6 GHz. Do not send a 5/6-GHz-only SSID to the robot.')
    print('Enter the home Wi-Fi name (2.4 GHz SSID) for the robot, or press Enter to use ' + repr(network.ssid) + ':', flush=True)
    ssid = input().strip() or network.ssid
    if not ssid or any(c in ssid for c in '\"\\\r\n'):
        raise ValueError('SSID cannot be empty or contain quotes, backslashes or newlines.')
    print(f'Robot Wi-Fi selected: {ssid!r}. After pairing, the computer returns to {network.ssid!r}.')
    print('Both devices must share the same LAN, with no guest/client isolation, so the robot can download from this computer.')
    differs = ssid != network.ssid
    if differs:
        print(f'Robot SSID {ssid!r} differs from the computer SSID {network.ssid!r}. On it, the robot must get an '
              f'address in {network.host}/{network.prefix} (same router, or a second one in access-point mode).')
    elif any(hint in ssid.lower() for hint in FIVE_GHZ_HINTS):
        print(f'The robot will use the same SSID as the computer, {ssid!r}, whose name suggests 5/6 GHz.')
    if differs or any(hint in ssid.lower() for hint in FIVE_GHZ_HINTS):
        print('Confirm this SSID has 2.4 GHz enabled and can reach this computer. Type YES to continue:', flush=True)
        if input().strip().upper() != 'YES':
            raise ValueError('Wi-Fi selection cancelled before pairing. Connect the PC to your 2.4 GHz network and restart if unsure.')
    return ssid


def read_wifi_password(ssid):
    print(f'Password for home Wi-Fi {ssid!r}. Characters are VISIBLE while typing; press Enter when finished:', flush=True)
    return input()


def show_sent_wifi(ssid, password):
    # Explicit user request: terminal-only double-check after the single POST.
    print(f'Wi-Fi credentials submitted to robot: SSID={ssid!r}; PASSWORD={password!r}', flush=True)
    print('Check these values. A lost response does not prove rejection; the request will not be repeated. Do not share this screen.', flush=True)


def open_robot_web(url, token):
    print('CHANGE THIS TOKEN IMMEDIATELY in Settings > Web password after signing in.')
    print('Access token (copy this for Robot access): ' + token, flush=True)
    print('COPY THE TOKEN ABOVE, then press Enter to open the web page:', flush=True)
    input()
    trace(f'[BROWSER] Opening {url}; access token is not included in the URL.')
    opened = webbrowser.open(url)
    trace('[BROWSER] Open request sent.' if opened else '[BROWSER] No browser confirmed; open the displayed URL manually.')


def run(args, timeout=20):
    started = time.monotonic()
    trace(f'[SYSTEM] Starting {args[0]}; timeout={timeout}s; arguments/output withheld.')
    try:
        result = subprocess.run(args, check=True, capture_output=True, text=True,
                                encoding='utf-8', errors='replace', timeout=timeout)
    except (OSError, subprocess.SubprocessError) as exc:
        trace(f'[SYSTEM] {args[0]} failed after {time.monotonic() - started:.2f}s: {type(exc).__name__}; exit={getattr(exc, "returncode", "unknown")}.')
        raise
    trace(f'[SYSTEM] {args[0]} completed in {time.monotonic() - started:.2f}s; exit={result.returncode}; stdout={len(result.stdout)} characters.')
    return result.stdout.strip()


def powershell(script):
    return run(['powershell.exe', '-NoProfile', '-NonInteractive', '-Command',
                '[Console]::OutputEncoding=[System.Text.Encoding]::UTF8; ' + script])


@dataclass
class Network:
    interface: str
    profile: str
    ssid: str
    host: str
    prefix: int

    def reconnect(self):
        trace(f'[WIFI] Requesting saved profile {self.profile!r} on {self.interface!r}; expected IPv4={self.host}.')
        if os.name == 'nt':
            run(['netsh', 'wlan', 'connect', 'name=' + self.profile,
                 'interface=' + self.interface], timeout=15)
        else:
            run(['nmcli', '--wait', '15', 'connection', 'up', 'uuid', self.profile,
                 'ifname', self.interface], timeout=20)


def windows_wifi():
    """Read WLAN connection fields through native API, independent of UI language."""
    import ctypes as C
    from ctypes import wintypes as W
    class GUID(C.Structure):
        _fields_ = [('a', W.DWORD), ('b', W.WORD), ('c', W.WORD), ('d', C.c_ubyte * 8)]
    class Interface(C.Structure):
        _fields_ = [('guid', GUID), ('description', W.WCHAR * 256), ('state', W.DWORD)]
    class SSID(C.Structure):
        _fields_ = [('length', W.DWORD), ('data', C.c_ubyte * 32)]
    class Association(C.Structure):
        _fields_ = [('ssid', SSID), ('bss', W.DWORD), ('mac', C.c_ubyte * 6),
                    ('phy', W.DWORD), ('index', W.DWORD), ('quality', W.DWORD),
                    ('rx', W.DWORD), ('tx', W.DWORD)]
    class Security(C.Structure):
        _fields_ = [('enabled', W.BOOL), ('oneX', W.BOOL), ('auth', W.DWORD), ('cipher', W.DWORD)]
    class Connection(C.Structure):
        _fields_ = [('state', W.DWORD), ('mode', W.DWORD), ('profile', W.WCHAR * 256),
                    ('association', Association), ('security', Security)]
    wlan = C.WinDLL('wlanapi')
    wlan.WlanFreeMemory.argtypes = [C.c_void_p]
    wlan.WlanFreeMemory.restype = None
    handle, version = W.HANDLE(), W.DWORD()
    def check(code):
        if code:
            raise OSError(code, 'Windows WLAN API failed. Enable Wi-Fi/location access for desktop apps and WLAN AutoConfig.')
    check(wlan.WlanOpenHandle(2, None, C.byref(version), C.byref(handle)))
    pointer = C.c_void_p()
    result = []
    try:
        check(wlan.WlanEnumInterfaces(handle, None, C.byref(pointer)))
        count = C.cast(pointer, C.POINTER(W.DWORD))[0]
        for i in range(count):
            item = Interface.from_address(pointer.value + 8 + i * C.sizeof(Interface))
            if item.state != 1:
                continue
            data, size, kind = C.c_void_p(), W.DWORD(), W.DWORD()
            check(wlan.WlanQueryInterface(handle, C.byref(item.guid), 7, None,
                                         C.byref(size), C.byref(data), C.byref(kind)))
            try:
                connection = C.cast(data, C.POINTER(Connection)).contents
                import uuid
                guid = str(uuid.UUID(bytes_le=bytes(item.guid)))
                # GUID originates in Windows, never user-supplied script text.
                addresses = json.loads(powershell(
                    "$a=Get-NetAdapter | Where-Object { [guid]$_.InterfaceGuid -eq [guid]'" + guid + "' }; "
                    "@(Get-NetIPAddress -InterfaceIndex $a.ifIndex -AddressFamily IPv4 | "
                    "Where-Object {$_.AddressState -eq 'Preferred'} | "
                    "Select-Object InterfaceAlias,IPAddress,PrefixLength) | ConvertTo-Json -Compress"))
                if isinstance(addresses, dict):
                    addresses = [addresses]
                ssid = connection.association.ssid
                for address in addresses:
                    result.append(Network(address['InterfaceAlias'], connection.profile,
                                          bytes(ssid.data[:ssid.length]).decode('utf-8'),
                                          address['IPAddress'], address['PrefixLength']))
            finally:
                wlan.WlanFreeMemory(data)
    finally:
        if pointer.value:
            wlan.WlanFreeMemory(pointer)
        wlan.WlanCloseHandle(handle, None)
    return result


def networks():
    if os.name == 'nt':
        candidates = windows_wifi()
    else:
        candidates = []
        lines = run(['nmcli', '-t', '--escape', 'no', '-f', 'UUID,TYPE,DEVICE',
                     'connection', 'show', '--active']).splitlines()
        for line in lines:
            profile, kind, interface = line.split(':', 2)
            if kind != '802-11-wireless':
                continue
            ssid = run(['nmcli', '-g', '802-11-wireless.ssid', 'connection', 'show', 'uuid', profile])
            for cidr in run(['nmcli', '-g', 'IP4.ADDRESS', 'device', 'show', interface]).splitlines():
                address = ipaddress.IPv4Interface(cidr)
                candidates.append(Network(interface, profile, ssid, str(address.ip), address.network.prefixlen))
    trace(f'[WIFI] Enumerated {len(candidates)} connected Wi-Fi IPv4 candidate(s).')
    for n in candidates:
        trace(f'[WIFI] Interface={n.interface!r}; profile={n.profile!r}; SSID={n.ssid!r}; IPv4={n.host}/{n.prefix}.')
    return [n for n in candidates if ipaddress.ip_address(n.host).is_private
            and not ipaddress.ip_address(n.host).is_link_local
            and not n.host.startswith('192.168.99.')]


def dependencies():
    trace('[PREFLIGHT] Checking Python libraries and system tools.')
    try:
        import paramiko
        import cryptography
    except ImportError as exc:
        raise ValueError('Missing Python dependencies. While connected to the Internet run:\n'
                         '  "' + sys.executable + '" -m pip install -r "' +
                         str(Path(__file__).with_name('requirements-wizard.txt')) + '"') from exc
    trace(f'[PREFLIGHT] Paramiko={paramiko.__version__}; cryptography={cryptography.__version__}.')
    required = ['netsh', 'powershell.exe', 'icacls'] if os.name == 'nt' else ['nmcli']
    for name in required:
        trace(f'[PREFLIGHT] {name}: {shutil.which(name) or "MISSING"}')
    missing = [name for name in required if not shutil.which(name)]
    if missing:
        raise ValueError('Missing tools: ' + ', '.join(missing) +
                         '. Linux requires NetworkManager (nmcli); Windows requires WLAN AutoConfig/PowerShell.')


def private_directory(path):
    trace(f'[FILES] Creating private session directory: {path}')
    path.mkdir(mode=0o700, parents=True, exist_ok=False)
    if os.name == 'nt':
        sid = powershell('[System.Security.Principal.WindowsIdentity]::GetCurrent().User.Value')
        run(['icacls', str(path), '/inheritance:r', '/grant:r', '*' + sid + ':(OI)(CI)F'])
    else:
        path.chmod(0o700)


def tls_context(directory, host):
    trace(f'[TLS] Generating ephemeral RSA-2048 certificate for {host}; validity=2 days.')
    from cryptography import x509
    from cryptography.hazmat.primitives import hashes, serialization
    from cryptography.hazmat.primitives.asymmetric import rsa
    from cryptography.x509.oid import NameOID
    key = rsa.generate_private_key(public_exponent=65537, key_size=2048)
    name = x509.Name([x509.NameAttribute(NameOID.COMMON_NAME, 'Zigma local installer')])
    now = datetime.datetime.now(datetime.timezone.utc)
    cert = (x509.CertificateBuilder().subject_name(name).issuer_name(name).public_key(key.public_key())
            .serial_number(x509.random_serial_number()).not_valid_before(now - datetime.timedelta(minutes=5))
            .not_valid_after(now + datetime.timedelta(days=2))
            .add_extension(x509.SubjectAlternativeName([x509.IPAddress(ipaddress.ip_address(host))]), False)
            .sign(key, hashes.SHA256()))
    key_path, cert_path = directory/'server-key.pem', directory/'server-cert.pem'
    key_path.write_bytes(key.private_bytes(serialization.Encoding.PEM, serialization.PrivateFormat.PKCS8,
                                           serialization.NoEncryption()))
    key_path.chmod(0o600)
    cert_path.write_bytes(cert.public_bytes(serialization.Encoding.PEM))
    context = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
    context.minimum_version = ssl.TLSVersion.TLSv1_2
    context.load_cert_chain(cert_path, key_path)
    trace('[TLS] Certificate/key loaded; minimum TLS version=1.2; private key contents withheld.')
    return context


def observed_handler(assets, events, network):
    parent = installer.handler_for(assets)
    class Handler(parent):
        def do_GET(self):
            peer = self.client_address[0]
            asset = self.path if self.path in assets else '<not allowlisted>'
            trace(f'[DOWNLOAD] Request from {peer}; asset={asset}; transport={"TLS" if isinstance(self.connection, ssl.SSLSocket) else "HTTP"}.')
            if ipaddress.ip_address(peer) not in network:
                self.send_error(403)
                return
            super().do_GET()
            if self.path in assets:
                trace(f'[DOWNLOAD] Sent {len(assets[self.path])} bytes to {peer}: {self.path}. Transfer alone does not prove installation.')
                events.put((peer, self.path))
    return Handler


def wait_until(action, seconds, description, label=None, quiet=False):
    started = time.monotonic()
    deadline = started + seconds
    label = label or getattr(action, '__name__', 'condition')
    if not quiet:
        trace(f'[WAIT] {label}: starting; budget={seconds}s; retry interval=2s.')
    attempt = 0
    while time.monotonic() < deadline:
        attempt += 1
        if not quiet:
            trace(f'[WAIT] {label}: attempt={attempt}; elapsed={time.monotonic() - started:.1f}s; remaining={max(0, deadline - time.monotonic()):.1f}s.')
        with quiet_traces(quiet):
            result = action()
        if result:
            # Never log the return value: it may be an access token.
            trace(f'[WAIT] {label}: PASS after {attempt} attempt(s), {time.monotonic() - started:.1f}s.')
            return result
        if not quiet:
            trace(f'[WAIT] {label}: not ready; next check in 2s.')
        time.sleep(min(2, max(0, deadline - time.monotonic())))
    trace(f'[WAIT] {label}: TIMEOUT after {time.monotonic() - started:.1f}s. {description}')
    raise TimeoutError(description)


def ready_ap():
    try:
        with socket.create_connection(('192.168.99.1', 80), timeout=1):
            return True
    except OSError as exc:
        trace(f'[AP] TCP 192.168.99.1:80 not ready: {type(exc).__name__}; errno={exc.errno}.')
        return False


def restored(network):
    try:
        return any(n.interface == network.interface and n.profile == network.profile
                   and n.host == network.host for n in networks())
    except (OSError, ValueError, subprocess.SubprocessError) as exc:
        trace(f'[WIFI] Cannot confirm original profile/IP yet: {type(exc).__name__}.')
        return False


UART_INSTALL_GUIDE = 'https://github.com/bultza/zigma-spark-980-free/blob/main/installer/uart-only-variant/README.md'


class _RegistrationProbe(socketserver.BaseRequestHandler):
    """Record a vendor registration attempt without treating it as success."""
    def handle(self):
        probe = self.server
        peer = self.client_address[0]
        probe.events.put(peer)
        trace('[PROBE] Registration connection from ' + peer + '; handshake intentionally not interpreted.')
        try:
            self.request.settimeout(1)
            self.request.recv(1024, socket.MSG_PEEK)
        except OSError:
            pass


class RegistrationProbe(socketserver.ThreadingTCPServer):
    allow_reuse_address = True
    daemon_threads = True
    def __init__(self, address, events):
        self.events = events
        super().__init__(address, _RegistrationProbe)


def uart_sessions():
    roots = (Path.home() / 'Zigma', Path('/tmp'))
    result = []
    paths = []
    for root in roots:
        paths.extend(root.glob('uart-ssh-*'))
        paths.extend(root.glob('zigma-session*'))
    for path in sorted(set(paths)):
        try:
            public = path / 'public_key'
            if not public.is_file():
                public = path / 'zigma_key.pub'
            ready = ((path / 'state').is_file() and
                     (path / 'state').read_text(errors='replace').strip() == 'ssh_bootstrap_ready')
            if ready and (path / 'zigma_key').is_file() and public.is_file():
                result.append(path)
        except OSError:
            continue
    return result


def choose_uart_session(explicit=None):
    if explicit is not None:
        path = explicit.expanduser().resolve()
        if path not in uart_sessions():
            raise ValueError('UART session is not ready or has no SSH key: ' + str(path))
        return path
    choices = uart_sessions()
    if not choices:
        return None
    print('UART Step 01 sessions detected:')
    print('0: Start a normal installation')
    for number, path in enumerate(choices, 1):
        print(f'{number}: Continue UART session {path}')
    print('Choose a number (UART continuation starts a fresh wizard session):', flush=True)
    choice = int(input())
    if choice == 0:
        return None
    if not 1 <= choice <= len(choices):
        raise ValueError('Invalid UART session selection')
    return choices[choice - 1]


def show_pairing_variant(result):
    version = result['firmware_version']
    kind = result['firmware_type']
    if result['status'] == 'query_failed':
        trace('[YGCLIENT] Variant unknown: identification query failed.')
    elif version:
        trace('[YGCLIENT] Reported variant: ' + json.dumps(version, ensure_ascii=True) +
              (' / ' + json.dumps(kind, ensure_ascii=True) if kind else ' (type unavailable)'))
        trace('[YGCLIENT] Reported version is not an exact binary identification.')
    elif kind:
        trace('[YGCLIENT] Reported type: ' + json.dumps(kind, ensure_ascii=True) +
              '; version unknown.')
    else:
        trace('[YGCLIENT] Variant unknown; possible 1.7.1 family (unconfirmed).')
        trace('\n' + '!' * 48)
        trace('!!! WARNING: UART INSTALLATION MAY BE NEEDED !!!')
        trace('Both firmware version and type are unavailable.')
        trace('A known ygclient 1.7.1 variant responds this way')
        trace('and fails to download the installation script.')
        trace('This response alone does not confirm the variant.')
        trace('You may need to open the robot and use UART')
        trace('to enable SSH before installing Zigma Free.')
        trace('Manual guide (hardware photos pending):')
        trace(UART_INSTALL_GUIDE)
        trace('Pairing will continue; UART may be needed if')
        trace('the robot never downloads the script.')
        trace('!' * 48 + '\n')


def log_pairing_firmware():
    """Best-effort identification without submitting pairing configuration."""
    result = {'status': 'unavailable', 'firmware_version': None, 'firmware_type': None}
    trace('[FIRMWARE] Querying robot identification before pairing (GET; timeout=3s).')
    try:
        opener = urllib.request.build_opener(urllib.request.ProxyHandler({}))
        with opener.open('http://192.168.99.1/', timeout=3) as response:
            body = response.read(4097)
        if len(body) > 4096:
            raise ValueError('Identification response too large')
        info = json.loads(body)
        if not isinstance(info, dict):
            raise ValueError('Identification response is not an object')
        # Never log the full vendor response: it may contain private fields.
        for field in ('firmware_version', 'firmware_type'):
            value = info.get(field)
            if isinstance(value, str) and value and len(value) <= 128:
                result[field] = value
                result['status'] = 'identified'
                trace(f'[FIRMWARE] {field}={json.dumps(value, ensure_ascii=True)}')
            else:
                trace(f'[FIRMWARE] {field}=unavailable')
    except (OSError, ValueError) as exc:
        result['status'] = 'query_failed'
        trace(f'[FIRMWARE] Identification unavailable ({type(exc).__name__}); continuing pairing.')
    show_pairing_variant(result)
    return result


def post_pairing(config):
    script_url = config.get('script_url', '<omitted>')
    script_md5 = config.get('script_md5', '<omitted>')
    trace(f'[PAIRING] POST http://192.168.99.1/; App_Type=Redmond; script_url={script_url}; MD5={script_md5}; timeout=6s. Password/body withheld.')
    request = urllib.request.Request('http://192.168.99.1/',
        data=json.dumps(config, ensure_ascii=False).encode(), headers={'Content-Type': 'application/json'})
    opener = urllib.request.build_opener(urllib.request.ProxyHandler({}))
    with opener.open(request, timeout=6) as response:
        send_pairing.check_response(response.read(4097))
        trace(f'[PAIRING] HTTP {response.status}; acceptance JSON validated; response body withheld.')


class Robot:
    def __init__(self, host, key, directory, port=22):
        import uuid
        self.host, self.key, self.directory, self.port = host, key, directory, port
        self.host_key = None
        self.ssh_log_name = 'zigma.wizard.ssh.' + uuid.uuid4().hex

    def ssh_logger(self):
        import logging
        # Transport threads can log after a failed connect has been closed.
        # Keep this session's handler attached; never suppress global Paramiko
        # logging or depend on a temporary catch around connect().
        logger = logging.getLogger(self.ssh_log_name)
        if not logger.handlers:
            handler = logging.FileHandler(self.directory/'ssh-transport.log', encoding='utf-8', delay=True)
            handler.setFormatter(logging.Formatter('%(asctime)s %(levelname)s %(message)s'))
            logger.addHandler(handler)
            logger.setLevel(logging.WARNING)
            logger.propagate = False
        return logger

    def command(self, command, timeout=15, diagnostic=None, script=None):
        import paramiko
        robot = self
        started = time.monotonic()
        trace(f'[SSH] Connecting root@{self.host}:{self.port} with session key; negotiation/banner/auth timeouts=40/30/8s; transport diagnostics: {self.directory / "ssh-transport.log"}.')
        class Pin(paramiko.MissingHostKeyPolicy):
            def missing_host_key(self, client, hostname, key):
                if robot.host_key is not None and robot.host_key != key:
                    raise ValueError('Robot SSH host key changed; stopping.')
                trace('[SSH] Host key ' + ('matches session pin.' if robot.host_key is not None else 'first seen; trusting this local network and pinning for this session.'))
                robot.host_key = key
        with paramiko.SSHClient() as client:
            client.set_log_channel(self.ssh_logger().name)
            client.set_missing_host_key_policy(Pin())
            client.connect(self.host, port=self.port, username='root', pkey=self.key, allow_agent=False,
                           look_for_keys=False, timeout=40, banner_timeout=30, auth_timeout=8)
            # Save only after authentication with this session's fresh private key.
            known_path = self.directory/'known_hosts'
            known = paramiko.HostKeys(str(known_path)) if known_path.is_file() else paramiko.HostKeys()
            known.add(self.host, self.host_key.get_name(), self.host_key)
            known.save(str(known_path))
            # Preserve a resumable SSH session even if the completion probe fails.
            # Upgrade sessions may use an external key; their caller saves that path.
            connection = self.directory/'connection.txt'
            if not connection.exists() and (self.directory/'zigma_key').is_file():
                connection.write_text('SSH: root@' + self.host + '\nPrivate key: ' +
                                      str(self.directory/'zigma_key') + '\n', encoding='utf-8')
            trace(f'[SSH] Public-key authentication succeeded; known_hosts saved. Executing: {command}; timeout={timeout}s.')
            stdin, stdout, stderr = client.exec_command(command, timeout=timeout)
            if script is not None:
                stdin.write(script)
                stdin.flush()
                stdin.channel.shutdown_write()
            else:
                stdin.close()
            from ssh_output import collect, report, redact
            out, error, code, timed_out, counts = collect(stdout.channel, timeout)
            trace(f'[SSH] Command completed in {time.monotonic() - started:.2f}s; exit={code}; stdout={counts[0]} bytes; stderr={counts[1]} bytes; timeout={timed_out}.')
            if diagnostic or code != 0 or timed_out:
                saved = None
                try:
                    saved, details = report(self.directory, command, out, error, code, timed_out, counts, diagnostic,
                                            robot_firmware=getattr(self, 'firmware_identification', None))
                    print('[DIAGNOSTIC] Saved: ' + str(saved))
                except OSError as exc:
                    print('[DIAGNOSTIC] Cannot save report: ' + type(exc).__name__)
                if diagnostic:
                    for line in redact(out.decode('utf-8', 'replace')).splitlines():
                        print('[REMOTE stdout] ' + line)
                for line in redact(error.decode('utf-8', 'replace')).splitlines():
                    print('[REMOTE stderr] ' + line)
                if any(n > 1024*1024 for n in counts):
                    print('[DIAGNOSTIC] Output exceeded the 1 MiB per-stream limit; retained prefix only.')
                if code != 0 or timed_out:
                    reason = 'timed out' if timed_out else f'failed (exit={code})'
                    message = redact(error.decode('utf-8', 'replace')).strip()[-1500:] or 'Remote command returned no stderr.'
                    raise RuntimeError(f'Robot command {reason}: {message}' + (f' Report: {saved}' if saved else ''))
            return out.decode('utf-8').strip()

    def completed_profile(self, bundle_sha):
        import paramiko
        self.completion_probe = {'status': 'checking'}
        try:
            result = self.command('test ! -e /root/.zigma-install/pending && cat /root/.zigma-install/transaction-*/session-result')
            lines = result.splitlines()
            matches = []
            for index in range(0, len(lines) - 2, 3):
                sha, requested, effective = lines[index:index+3]
                if sha == bundle_sha and requested in ('ssh', 'tools', 'full') and effective in ('ssh', 'tools', 'full'):
                    matches.append(effective)
            self.completion_probe = {'status': 'matching_result' if matches else 'no_matching_result'}
            # A previous firmware fallback may share this bundle's hash.
            # Inspect all records before deciding, and verify the installed marker.
            if 'full' in matches:
                verified = self.installed(bundle_sha)
                self.completion_probe = {'status': 'full_verified' if verified else 'full_marker_unverified'}
                return 'full' if verified else False
            return matches[-1] if matches else False
        except (OSError, EOFError, RuntimeError, paramiko.SSHException) as exc:
            self.completion_probe = {'status': 'ssh_check_failed', 'error_type': type(exc).__name__}
        return False

    def completion_diagnostics(self, bundle_sha):
        """One read-only, bounded marker check; return no robot file contents."""
        import paramiko
        import re
        if not re.fullmatch(r'[0-9a-f]{64}', bundle_sha):
            return {'status': 'unavailable'}
        script = (
            'pending=no; test ! -e /root/.zigma-install/pending || pending=yes; '
            'records=0; matches=0; marker=no; '
            'for f in /root/.zigma-install/transaction-*/session-result; do '
            'test -f "$f" || continue; records=$((records+1)); '
            'sha=; requested=; effective=; '
            '{ IFS= read -r sha || :; IFS= read -r requested || :; IFS= read -r effective || :; } < "$f"; '
            f'if test "$sha" = {bundle_sha} && test "$requested" = ssh && test "$effective" = ssh; then '
            'matches=$((matches+1)); '
            'if test -f "${f%/session-result}/completed-profile" && '
            'grep -qx ssh "${f%/session-result}/completed-profile"; then marker=yes; fi; '
            'fi; done; '
            'printf "pending=%s\\nrecords=%s\\nmatches=%s\\nmarker=%s\\n" '
            '"$pending" "$records" "$matches" "$marker"')
        try:
            lines = dict(line.split('=', 1) for line in self.command(script, timeout=10).splitlines())
            if lines.get('pending') not in ('yes', 'no') or lines.get('marker') not in ('yes', 'no'):
                return {'status': 'invalid_response'}
            if not all(lines.get(key, '').isdigit() for key in ('records', 'matches')):
                return {'status': 'invalid_response'}
            return {'status': 'read', 'pending': lines['pending'] == 'yes',
                    'result_files': min(int(lines['records']), 99),
                    'matching_ssh_results': min(int(lines['matches']), 99),
                    'matching_completed_profile': lines['marker'] == 'yes'}
        except (OSError, EOFError, RuntimeError, ValueError, paramiko.SSHException) as exc:
            return {'status': 'unavailable', 'error_type': type(exc).__name__}

    def installed(self, bundle_sha):
        import paramiko
        try:
            result = self.command('test ! -e /root/.zigma-install/pending && '
                'cat /root/zigma-free/installer-bundle.sha256 && '
                'cat /root/.zigma-install/transaction-*/completed-profile')
            lines = result.splitlines()
            match = bool(lines and lines[0] == bundle_sha and 'full' in lines[1:])
            trace(f'[INSTALL] No pending transaction; expected bundle SHA256={bundle_sha}; hash match={bool(lines and lines[0] == bundle_sha)}; full marker={"full" in lines[1:]}; result={"PASS" if match else "NOT READY"}.')
            return match
        except (OSError, EOFError, RuntimeError, paramiko.SSHException) as exc:
            trace(f'[INSTALL] Completion check not ready: {type(exc).__name__}. Will retry read-only checks.')
            return False


def activate(robot, allow_manual_reboot=True, verify_host=None):
    import paramiko
    boot_before = robot.command('cat /proc/sys/kernel/random/boot_id', timeout=5)
    print('Starting the 240-second local-mode trial; checking SSH and web automatically.')
    # Never repeat a mutating command after an ambiguous network failure.
    try:
        robot.command('/root/zigma-free/activate start', timeout=25)
    except (OSError, EOFError, paramiko.SSHException):
        print('Activation response lost; checking state without sending start again.')
    if callable(verify_host):
        verify_host = verify_host()
    verifier = robot
    if verify_host is not None and verify_host != robot.host:
        verifier = Robot(verify_host, robot.key, robot.directory)
        verifier.host_key = robot.host_key
    opener = urllib.request.build_opener(urllib.request.ProxyHandler({}))
    url = 'http://' + verifier.host + ':8765'
    from ssh_output import redact
    failures = []
    last_reason = None
    connection_lost = False
    def failed(stage, reason):
        nonlocal last_reason
        reason = redact(str(reason))[:1500]
        record = dict(at=datetime.datetime.now().astimezone().isoformat(), stage=stage, reason=reason)
        failures.append(record)
        if (stage, reason) != last_reason:
            print('[TRIAL] ' + stage + ': ' + reason, flush=True)
            last_reason = (stage, reason)
        return False
    def healthy():
        nonlocal connection_lost
        stage = 'SSH / activation state'
        connection_lost = False
        try:
            state = verifier.command('/root/zigma-free/activate status', timeout=5)
            if not state.startswith('Trial pending;'):
                return failed(stage, 'Expected pending trial; received: ' + state)
            stage = 'Local control queue'
            verifier.command('/root/bin/zigmactl check-control', timeout=5)
            stage = 'Web credential'
            token = verifier.command('cat /root/zigma-free/data/access.token', timeout=5)
            if not token or '\n' in token:
                return failed(stage, 'Missing or malformed access token (value withheld)')
            stage = 'Authenticated web HTTP'
            request = urllib.request.Request(url + '/api/status', headers={'Authorization': 'Bearer ' + token})
            with opener.open(request, timeout=4) as response:
                stage = 'Web status JSON'
                status = json.loads(response.read(1024 * 1024))
                if response.status != 200 or not isinstance(status, dict) or not status:
                    return failed(stage, 'Expected HTTP 200 and nonempty JSON object')
            return token
        except (OSError, EOFError, ValueError, RuntimeError, paramiko.SSHException) as exc:
            connection_lost = (stage == 'SSH / activation state' and
                               isinstance(exc, (OSError, EOFError, paramiko.SSHException)) and
                               not isinstance(exc, paramiko.AuthenticationException))
            # Never include response bodies or credential-returning output.
            if stage in ('Web credential', 'Web status JSON'):
                return failed(stage, type(exc).__name__ + '; value/body withheld')
            if isinstance(exc, (OSError, EOFError, paramiko.SSHException)) and not isinstance(exc, paramiko.AuthenticationException):
                return failed(stage, 'Connection interrupted; retrying verification (' + type(exc).__name__ + ').')
            return failed(stage, type(exc).__name__ + ': ' + str(exc))
    try:
        token = wait_until(healthy, 90, 'Local-mode verification failed; keep power on for automatic recovery.', label='Authenticated SSH/web trial', quiet=True)
    except TimeoutError as exc:
        detail = (last_reason[0] + ': ' + last_reason[1]) if last_reason else str(exc)
        saved = None
        try:
            now = datetime.datetime.now().astimezone()
            saved = robot.directory/('trial-failure-' + now.strftime('%Y%m%d-%H%M%S') + '.json')
            with saved.open('w', encoding='utf-8') as f:
                saved.chmod(0o600)
                json.dump(dict(at=now.isoformat(), host=robot.host, failures=failures), f, indent=2)
            print('[DIAGNOSTIC] Trial checks saved: ' + str(saved))
        except (OSError, TypeError) as error:
            print('[DIAGNOSTIC] Cannot save trial checks: ' + type(error).__name__)
        # Best effort, bounded, read-only: preserve the robot's state record too.
        try:
            verifier.command('tail -c 65536 /root/zigma-free/activation/trial-diagnosis.log',
                          timeout=5, diagnostic='trial-state')
        except (OSError, EOFError, ValueError, RuntimeError, paramiko.SSHException) as error:
            print('[DIAGNOSTIC] Robot state capture currently unreachable: ' + type(error).__name__ +
                  '. It remains on the robot for collection after recovery.')
        if connection_lost and allow_manual_reboot:
            print('The robot is unreachable over SSH after 90 seconds. Its Wi-Fi LED does not prove LAN connectivity.')
            print('Restart the robot manually now. Leave this window open; waiting up to 10 minutes for its return. '
                  'The next boot cancels the unaccepted trial. No pairing or reinstall is needed.', flush=True)
            def returned():
                try:
                    value = verifier.command('cat /proc/sys/kernel/random/boot_id; /root/zigma-free/activate status', timeout=5)
                    boot, state = value.split('\n', 1)
                    if state.strip() != 'Local mode not selected.':
                        return False
                    return 'rebooted' if boot != boot_before else 'automatic-recovery'
                except (OSError, EOFError, ValueError, RuntimeError, paramiko.SSHException):
                    return False
            recovery = wait_until(returned, 600, 'Robot did not return. Keep the saved session; do not resend pairing.',
                                  label='Manual reboot / automatic recovery', quiet=True)
            if recovery == 'rebooted':
                try:
                    verifier.command('tail -c 65536 /root/zigma-free/activation/trial-diagnosis.log',
                                  timeout=5, diagnostic='before-retry-state')
                except (OSError, EOFError, ValueError, RuntimeError, paramiko.SSHException):
                    print('[DIAGNOSTIC] Previous robot state record could not be retrieved.')
                print('New boot and SSH verified. Retrying activation once; existing installation and backup retained.')
                return activate(robot, allow_manual_reboot=False, verify_host=verify_host)
            print('The robot recovered automatically without a reboot. Session retained; resume activation when ready.')
        raise TimeoutError('Local-mode verification failed. Last failed check: ' + detail +
                           '. Keep power on: the robot returns to vendor mode after the 240-second trial. '
                           'Do not repeat pairing or reinstall.' + ((' Report: ' + str(saved)) if saved else '')) from exc
    try:
        verifier.command('/root/zigma-free/activate accept', timeout=20)
    except (OSError, EOFError, paramiko.SSHException):
        print('Acceptance response lost; checking status without repeating accept.')
    state = verifier.command('/root/zigma-free/activate status')
    if not state.startswith('Local mode accepted;'):
        raise RuntimeError('Local mode was not confirmed accepted. Keep robot powered for rollback.')
    print('\nInstallation verified and local mode accepted.\nWeb: ' + url)
    open_robot_web(url, token)
    return url


def continue_uart_install(source, network, args):
    """Resume the official wizard after UART Step 01.

    The UART key is the only identity carried across the hand-off.  The
    registration probe merely records a source address; SSH authentication
    with that key is the identity check.
    """
    import paramiko
    print('Continuing UART session: ' + str(source))
    print('The Step 01 key will be reused; IP, server and host-key state are new.')
    print('Robot name [Vacuum]:', flush=True)
    name = input().strip() or 'Vacuum'
    if not __import__('re').fullmatch(r'[A-Za-z0-9][A-Za-z0-9_-]{0,39}', name):
        raise ValueError('Name: 1-40 letters, digits, underscores or hyphens; start with a letter/digit.')
    robot_ssid = choose_robot_wifi(network)
    password = read_wifi_password(robot_ssid)
    if any(c in password for c in '\"\\\r\n'):
        raise ValueError('Vendor pairing cannot safely encode quotes, backslashes or newlines in Wi-Fi credentials.')
    directory = Path.home()/'Zigma'/(name + '-uart-' + datetime.datetime.now().strftime('%Y%m%d-%H%M%S'))
    private_directory(directory)
    shutil.copy2(source/'zigma_key', directory/'zigma_key')
    shutil.copy2(source/'zigma_key.pub', directory/'zigma_key.pub')
    (directory/'zigma_key').chmod(0o600)
    source_public = source/'public_key'
    if not source_public.is_file():
        source_public = source/'zigma_key.pub'
    public = source_public.read_text(encoding='ascii').strip()
    (directory/'zigma_key.pub').write_text(public + '\n', encoding='ascii')
    (directory/'uart-parent-session').write_text(str(source) + '\n', encoding='utf-8')
    (directory/'mode').write_text('uart-continuation\n', encoding='ascii')
    key = paramiko.ECDSAKey.from_private_key_file(str(directory/'zigma_key'))
    base = f'http://{network.host}:{args.port}'
    probe_port = args.port + 1
    if probe_port > 65535:
        raise ValueError('The main port leaves no port for the registration probe')
    # The vendor client normally uses TLS for Register_Url.  The probe does
    # not complete that handshake; it only records the TCP source address.
    probe_url = f'https://{network.host}:{probe_port}/register'
    trace(f'[UART] Building normal full bundle; main={base}; registration probe={probe_url}.')
    full_script, bundle, plan = installer.build('full', public, base, name, True)
    script, _, ssh_plan = installer.build('ssh', public, base, name, False)
    (directory/'full-install.sh').write_bytes(full_script)
    (directory/'install.sh').write_bytes(script)
    (directory/'bundle.tar.gz').write_bytes(bundle)
    (directory/'plan.json').write_text(json.dumps(plan, indent=2), encoding='utf-8')
    events = queue.Queue()
    probes = queue.Queue()
    subnet = ipaddress.ip_network(f'{network.host}/{network.prefix}', strict=False)
    handler = observed_handler({'/install.sh': script, '/bundle.tar.gz': bundle}, events, subnet)
    with installer.InstallerServer(('0.0.0.0', args.port), handler, tls_context(directory, network.host)) as server, \
         RegistrationProbe(('0.0.0.0', probe_port), probes) as probe:
        worker = threading.Thread(target=server.serve_forever, daemon=True)
        probe_worker = threading.Thread(target=probe.serve_forever, daemon=True)
        worker.start(); probe_worker.start()
        try:
            print('Server ready. Hold the robot POWER button for 10 seconds, then connect to ROBOT###.')
            print(f'Allow inbound TCP {args.port} and {probe_port} on the home network if your firewall asks.')
            print('The pairing JSON will be sent exactly once; the secondary listener only records the source IP.')
            wait_until(ready_ap, 600, 'Robot setup AP not found. No pairing request sent.', label='Robot AP TCP service', quiet=True)
            from hosts_guard import before_pairing
            before_pairing(directory)
            firmware = log_pairing_firmware()
            config = send_pairing.build_config(robot_ssid, password, 'Redmond', '0086',
                probe_url, base + '/install.sh', hashlib.md5(script).hexdigest())
            # UART already enabled persistent SSH.  Deliberately omit the
            # vendor downloader fields so this continuation tests only the
            # registration callback and then discovers the robot via SSH.
            config.pop('script_url', None)
            config.pop('script_md5', None)
            trace('[UART] Continuation pairing JSON omits script_url and script_md5; full payload will be uploaded over SSH.')
            started = time.monotonic()
            print('Sending pairing ONCE with the registration probe; returning to home Wi-Fi.')
            try:
                post_pairing(config)
                print('Robot accepted pairing.')
            except (OSError, ValueError) as exc:
                print('Pairing response uncertain (' + type(exc).__name__ + '); request will NOT be repeated.')
            finally:
                show_sent_wifi(robot_ssid, password)
                config.clear(); password = None
                try: network.reconnect()
                except (OSError, subprocess.SubprocessError):
                    print(f'Automatic reconnect failed. Select home Wi-Fi {network.ssid!r} in system settings.')
            wait_until(lambda: restored(network), 45, 'Home Wi-Fi/original IP not restored; reconnect manually.',
                       label='Home Wi-Fi and original IPv4', quiet=True)
            print('Home Wi-Fi restored; waiting for the robot registration attempt and SSH.')
            seen = set()
            downloaded = set()
            def probe_ip():
                while True:
                    try: seen.add(probes.get_nowait())
                    except queue.Empty: break
                # Some firmware variants never open Register_Url, but do
                # download the entry script. That request is an equivalent
                # source-IP observation; SSH remains the identity check.
                while True:
                    try:
                        peer, asset = events.get_nowait()
                        if asset == '/install.sh':
                            downloaded.add(peer)
                            trace('[DISCOVERY] Entry script downloaded from ' + peer + '; using as SSH candidate.')
                    except queue.Empty:
                        break
                candidates = [ip for ip in (seen | downloaded)
                              if ip != network.host and ipaddress.ip_address(ip) in subnet]
                if len(candidates) > 1:
                    raise ValueError('Multiple registration clients; cannot safely identify the robot.')
                return candidates[0] if candidates else None
            host = wait_until(probe_ip, 240,
                              'No registration or entry-script connection observed. Check firewall and Wi-Fi.',
                              label='Robot source IP (registration or script download)', quiet=True)
            source_kind = 'registration' if host in seen else 'entry-script download'
            print('Robot IP observed via ' + source_kind + ': ' + host + '; validating it with the Step 01 SSH key.')
            robot = Robot(host, key, directory)
            robot.firmware_identification = firmware
            def ssh_ready():
                try:
                    return robot.command('true', timeout=8) == ''
                except Exception as exc:
                    trace('[SSH] Not ready at observed IP: ' + type(exc).__name__)
                    return False
            wait_until(ssh_ready, 240,
                       'SSH did not become available at the observed IP.',
                       label='SSH public-key authentication', quiet=True)
            print('SSH authentication succeeded; host key pinned in the new session.')
            (directory/'connection.txt').write_text('SSH: root@' + host + '\nPrivate key: ' + str(directory/'zigma_key') + '\n', encoding='utf-8')
            from hosts_guard import apply as apply_hosts
            apply_hosts(robot)
            from nor_backup import download_with_choice, connect, upload
            backup = download_with_choice(robot, installer.ROBOT/'build/free-zigma-agent-arm')
            print(('Verified NOR backup saved. ' if backup else 'NO VERIFIED BACKUP: risk explicitly accepted. ') + 'Installing full stack ...')
            with connect(robot) as client:
                stage = robot.command('mktemp -d /tmp/zigma-full.XXXXXX')
                if not __import__('re').fullmatch(r'/tmp/zigma-full\.[A-Za-z0-9]+', stage):
                    raise ValueError('Invalid temporary installation directory')
                try:
                    upload(client, stage + '/install.sh', full_script)
                    expected = hashlib.sha256(full_script).hexdigest()
                    robot.command('test "$(sha256sum ' + stage + '/install.sh | cut -d " " -f 1)" = ' + expected + ' && sh ' + stage + '/install.sh', timeout=240, diagnostic='full-install')
                finally:
                    try: robot.command('rm -f ' + stage + '/install.sh; rmdir ' + stage)
                    except Exception as exc: print('[CLEANUP] Temporary installer cleanup failed: ' + type(exc).__name__)
            effective = wait_until(lambda: robot.completed_profile(plan['bundle_sha256']), 60,
                'Full completion was not verified; retain SSH session.', label='Full installation result', quiet=True)
            if effective != 'full':
                print('SSH bootstrap is installed, but full Zigma Free was not verified. Session retained: ' + str(directory)); return
            url = activate(robot)
            (directory/'connection.txt').write_text('Web: ' + url + '\nSSH: root@' + host + '\nPrivate key: ' + str(directory/'zigma_key') + '\n', encoding='utf-8')
            print('UART continuation completed. Credentials folder: ' + str(directory))
        finally:
            server.shutdown(); probe.shutdown(); worker.join(timeout=5); probe_worker.join(timeout=5)


def verify_release(root):
    sums = root/'SHA256SUMS'
    if not sums.is_file():
        raise ValueError('Use the extracted deployment package, containing SHA256SUMS.')
    trace(f'[INTEGRITY] Verifying release manifest: {sums}')
    for line in sums.read_text().splitlines():
        expected, name = line.split('  ', 1)
        path = (root/name).resolve()
        if root.resolve() not in path.parents or hashlib.sha256(path.read_bytes()).hexdigest() != expected:
            raise ValueError('Release checksum failed: ' + name)
        trace(f'[INTEGRITY] PASS {name}; SHA256={expected}; bytes={path.stat().st_size}.')


def main():
    global FIRMWARE_IDENTIFICATION
    FIRMWARE_IDENTIFICATION = None
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--upgrade', action='store_true', help='Upgrade an existing installation over SSH')
    parser.add_argument('--check', action='store_true', help='Check prerequisites/network/package only; no robot access')
    parser.add_argument('--session', type=Path, help='Continue this saved session without pairing (otherwise show saved sessions)')
    parser.add_argument('--uart-session', type=Path, help='Continue an SSH bootstrap created by UART Step 01')
    parser.add_argument('--port', type=int, default=8000)
    args = parser.parse_args()
    if not 1 <= args.port <= 65535:
        parser.error('Invalid port')
    if sys.version_info < (3, 10):
        raise ValueError('Python 3.10 or newer is required.')
    trace(f'[START] Verbose installer; Python={sys.version.split()[0]}; platform={sys.platform}; executable={sys.executable}.')
    trace('[START] Every Python output line includes local date/time/timezone. Wi-Fi password is visible while typing and shown after pairing; the web token is shown before opening the browser. Private keys stay hidden.')
    if not args.upgrade:
        dependencies()
    verify_release(Path(__file__).resolve().parents[1])
    if args.upgrade:
        if args.check:
            print('Upgrade package verified. No robot contacted.')
        else:
            from upgrade import upgrade
            upgrade(args.session)
        return
    choices = networks()
    if len(choices) != 1:
        raise ValueError('Start on your HOME Wi-Fi, not the robot setup AP "ROBOT###" (192.168.99.x). We need the computer HOME IP first so the robot knows where to download the files after joining your network. Connect to home Wi-Fi and restart; found ' + str(len(choices)) + ' usable home Wi-Fi addresses (exactly one is required).')
    network = choices[0]
    print('Home Wi-Fi: ' + network.ssid + '; interface: ' + network.interface + '; IPv4: ' + network.host)
    if args.check:
        print('Prerequisites and release checks passed. No robot contacted or Wi-Fi changed.')
        return
    # UART continuation is an explicit, fresh wizard flow.  It reuses only
    # the Step 01 key; Wi-Fi, IP, server and host-key state are recalculated.
    uart_session = (choose_uart_session(args.uart_session)
                    if args.session is None else None)
    if uart_session is not None:
        continue_uart_install(uart_session, network, args)
        return
    session = args.session
    if session is None:
        saved_sessions = sorted(p.parent for p in (Path.home()/'Zigma').glob('*/connection.txt')
                                if (p.parent/'plan.json').is_file() and (p.parent/'zigma_key').is_file())
        if saved_sessions:
            print('0: New installation')
            for number, path in enumerate(saved_sessions, 1):
                print(f'{number}: Continue saved session {path.name}')
            print('Choose a number. Continue an existing robot instead of pairing it again:', flush=True)
            choice = int(input())
            if not 0 <= choice <= len(saved_sessions):
                raise ValueError('Invalid session selection')
            if choice:
                session = saved_sessions[choice - 1]
    if session is not None:
        from session_recovery import continue_session
        continue_session(session, network, args.port)
        return
    print('The saved Wi-Fi profile will be used to reconnect automatically.')
    print('Keep the robot stationary. This installs full Zigma Free and accepts local mode after SSH/web checks.')
    print('First SSH host key is trusted on this local network and pinned for the session.')
    print('Allow Python inbound TCP ' + str(args.port) + ' on your home network in the firewall.')
    print('Private/guest networks with client isolation are not supported.')
    print('Robot name [Vacuum]:', flush=True)
    name = input().strip() or 'Vacuum'
    if not __import__('re').fullmatch(r'[A-Za-z0-9][A-Za-z0-9_-]{0,39}', name):
        raise ValueError('Name: 1-40 letters, digits, underscores or hyphens; start with a letter/digit.')
    robot_ssid = choose_robot_wifi(network)
    password = read_wifi_password(robot_ssid)
    if any(c in password for c in '\"\\\r\n'):
        raise ValueError('Vendor pairing cannot safely encode quotes, backslashes or newlines in Wi-Fi credentials.')
    directory = Path.home()/'Zigma'/(name + '-' + datetime.datetime.now().strftime('%Y%m%d-%H%M%S'))
    private_directory(directory)
    # Firmware requires a nonempty URL even when the local script path skips registration.
    register_url = 'http://127.0.0.1/'
    import paramiko
    trace('[KEYS] Generating ECDSA P-256 SSH key pair; private key will never be printed.')
    key = paramiko.ECDSAKey.generate(bits=256)
    key.write_private_key_file(str(directory/'zigma_key'))
    (directory/'zigma_key').chmod(0o600)
    public = key.get_name() + ' ' + key.get_base64()
    (directory/'zigma_key.pub').write_text(public + '\n', encoding='ascii')
    print('Created your ECDSA P-256 key pair. Keep the PRIVATE file safe; it has no passphrase.')
    print('Private key: ' + str(directory/'zigma_key') + '\nPublic key: ' + str(directory/'zigma_key.pub'))
    print(public)
    base = f'http://{network.host}:{args.port}'
    trace(f'[BUILD] Preparing full profile with Telegram transport; robot={name}; download base={base}.')
    full_script, bundle, plan = installer.build('full', public, base, name, True)
    script, _, ssh_plan = installer.build('ssh', public, base, name, False)
    (directory/'full-install.sh').write_bytes(full_script)
    (directory/'install.sh').write_bytes(script)
    (directory/'bundle.tar.gz').write_bytes(bundle)
    (directory/'plan.json').write_text(json.dumps(plan, indent=2), encoding='utf-8')
    trace(f'[BUILD] Saved script={len(script)} bytes; bundle={len(bundle)} bytes; bundle SHA256={plan["bundle_sha256"]}.')
    events = queue.Queue()
    subnet = ipaddress.ip_network(f'{network.host}/{network.prefix}', strict=False)
    handler = observed_handler({'/install.sh': script, '/bundle.tar.gz': bundle}, events, subnet)
    # Wildcard bind survives losing the home IP during the AP visit.
    with installer.InstallerServer(('0.0.0.0', args.port), handler, tls_context(directory, network.host)) as server:
        worker = threading.Thread(target=server.serve_forever, daemon=True)
        worker.start()
        trace(f'[SERVER] Background listener started on 0.0.0.0:{args.port}; HTTP+TLS; two allowlisted assets; home subnet={subnet}.')
        try:
            local = urllib.request.build_opener(urllib.request.ProxyHandler({}),
                urllib.request.HTTPSHandler(context=ssl._create_unverified_context()))
            for scheme in ('http', 'https'):
                trace(f'[SELFTEST] Requesting exact install.sh bytes over {scheme.upper()}.')
                with local.open(f'{scheme}://{network.host}:{args.port}/install.sh', timeout=5) as response:
                    if response.read() != script:
                        raise ValueError('Local HTTP/TLS server self-test failed')
                trace(f'[SELFTEST] {scheme.upper()} PASS. External firewall reachability still requires robot download.')
            print('Server ready. Waiting up to 10 minutes; the next step starts automatically when the robot setup AP is reachable.')
            print_switch_guide(network)
            print('NOW: hold the robot POWER button for 10 seconds, then connect this computer to the robot setup AP "ROBOT###".', flush=True)
            wait_until(ready_ap, 600, 'Robot setup AP not found. No pairing request sent.', label='Robot AP TCP service', quiet=True)
            print('Robot setup AP found. Do not change Wi-Fi now; the wizard returns to home Wi-Fi by itself.', flush=True)
            from hosts_guard import before_pairing
            before_pairing(directory)
            FIRMWARE_IDENTIFICATION = log_pairing_firmware()
            config = send_pairing.build_config(robot_ssid, password, 'Redmond', '0086',
                register_url, base + '/install.sh', hashlib.md5(script).hexdigest())
            started = time.monotonic()
            print('Sending pairing ONCE (Redmond), then returning to home Wi-Fi immediately.')
            try:
                post_pairing(config)
                print('Robot accepted pairing.')
            except (OSError, ValueError) as exc:
                print('Pairing response uncertain (' + type(exc).__name__ + '); request will NOT be repeated.')
            finally:
                show_sent_wifi(robot_ssid, password)
                config.clear()
                password = None
                try:
                    network.reconnect()
                except (OSError, subprocess.SubprocessError):
                    print(f'Automatic reconnect failed. Select home Wi-Fi {network.ssid!r} NOW in system settings.')
            wait_until(lambda: restored(network), 45,
                'Home Wi-Fi/original IP not restored. Reconnect manually; do not resend pairing blindly. '
                'Session files are saved; see troubleshooting in README.md.', label='Home Wi-Fi and original IPv4', quiet=True)
            print(f'Home Wi-Fi restored after {time.monotonic() - started:.1f}s.')
            print('PLEASE BE PATIENT: allow about 60 seconds for the robot to follow you home and start downloading (63-75s observed after pairing). Keep this window open; no action is needed.', flush=True)
            seen = {}
            def downloads():
                while True:
                    try:
                        peer, asset = events.get_nowait()
                    except queue.Empty:
                        break
                    if peer != network.host:
                        seen.setdefault(peer, set()).add(asset)
                        trace(f'[DISCOVERY] Peer={peer}; completed assets={sorted(seen[peer])}; elapsed since pairing={time.monotonic() - started:.1f}s.')
                candidates = [ip for ip, paths in seen.items() if '/install.sh' in paths]
                if len(candidates) > 1:
                    raise ValueError('Multiple download clients; cannot safely identify the robot.')
                return candidates[0] if candidates else None
            host = wait_until(downloads, 240,
                'No robot script download. Check firewall/client isolation and original PC IP. Check whether SSH already works before trying pairing again. Do not resend blindly.', label='Robot entry-script download', quiet=True)
            print('Robot downloaded the entry script from IP ' + host + '. Waiting for SSH and the actual installation result ...')
            robot = Robot(host, key, directory)
            robot.firmware_identification = FIRMWARE_IDENTIFICATION
            try:
                effective = wait_until(lambda: robot.completed_profile(ssh_plan['bundle_sha256']), 240,
                           'Installation completion not verified. Local mode was NOT activated; retain session for diagnosis.', label='Session installation completion', quiet=True)
            except TimeoutError as exc:
                exc.completion = {'last_probe': robot.completion_probe,
                                  'remote_snapshot': robot.completion_diagnostics(ssh_plan['bundle_sha256'])}
                raise
            fingerprint = base64.b64encode(hashlib.sha256(robot.host_key.asbytes()).digest()).decode().rstrip('=')
            print('Pinned robot SSH fingerprint: SHA256:' + fingerprint)
            (directory/'connection.txt').write_text('SSH: root@' + host + '\nPrivate key: ' + str(directory/'zigma_key') + '\n', encoding='utf-8')
            from hosts_guard import apply as apply_hosts
            apply_hosts(robot)
            from nor_backup import download_with_choice, connect, upload
            backup = download_with_choice(robot, installer.ROBOT/'build/free-zigma-agent-arm')
            print(('Verified NOR backup saved. ' if backup else 'NO VERIFIED BACKUP: risk explicitly accepted. ') +
                  'Checking firmware compatibility and installing full ...')
            with connect(robot) as client:
                stage = robot.command('mktemp -d /tmp/zigma-full.XXXXXX')
                if not __import__('re').fullmatch(r'/tmp/zigma-full\.[A-Za-z0-9]+', stage):
                    raise ValueError('Invalid temporary installation directory')
                try:
                    upload(client, stage + '/install.sh', full_script)
                    expected = hashlib.sha256(full_script).hexdigest()
                    robot.command('test "$(sha256sum ' + stage + '/install.sh | cut -d " " -f 1)" = ' + expected + ' && sh ' + stage + '/install.sh', timeout=240, diagnostic='full-install')
                finally:
                    try:
                        robot.command('rm -f ' + stage + '/install.sh; rmdir ' + stage)
                    except Exception as cleanup_error:
                        print('[CLEANUP] Temporary installer cleanup failed: ' + str(cleanup_error))
            effective = wait_until(lambda: robot.completed_profile(plan['bundle_sha256']), 60,
                'Full completion was not verified; local mode was NOT activated. Backup and SSH are retained.', label='Full installation result', quiet=True)
            if effective != 'full':
                (directory/'connection.txt').write_text('SSH: root@' + host + '\nPrivate key: ' + str(directory/'zigma_key') + '\n', encoding='utf-8')
                print('SSH access installed and boot startup configured. Full Zigma Free was NOT installed or activated because firmware compatibility needs review.')
                print('Your key is saved in ' + str(directory) + '. Check the session backup status before relying on it for recovery. Cold-boot persistence still needs a manual test.')
                return
            url = activate(robot)
            (directory/'connection.txt').write_text('Web: ' + url + '\nSSH: root@' + host +
                '\nPrivate key: ' + str(directory/'zigma_key') + '\n', encoding='utf-8')
            print('Credentials folder: ' + str(directory))
            print('Set your timezone in Settings. After acceptance, test a physical power cycle manually; persistence is not yet verified.')
        finally:
            trace('[SERVER] Stopping listener and joining background thread.')
            server.shutdown()
            worker.join(timeout=5)
            trace('[SERVER] Listener stopped; session files and keys retained.')


if __name__ == '__main__':
    from console_output import configure_output
    configure_output()
    try:
        main()
    except KeyboardInterrupt:
        print('\nStopped. Do not repeat pairing blindly. A pending trial rolls back after 240 seconds; keep robot powered.')
        raise SystemExit(130)
    except Exception as exc:
        from ssh_output import report_exception
        report_exception(exc, robot_firmware=FIRMWARE_IDENTIFICATION,
                         completion=getattr(exc, 'completion', None))
        raise SystemExit(1)
