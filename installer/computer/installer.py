#!/usr/bin/env python3
"""Build and serve a vendor-free, per-user modular installation bundle."""
import argparse
import base64
import hashlib
import gzip
import datetime
import io
import ipaddress
import json
import re
import shlex
import struct
import subprocess
import socket
import ssl
import tarfile
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROBOT = HERE.parent / "robot"
PROFILES = ("ssh", "tools", "full")


def package_version():
    """Package identity for an informational, manually editable robot label."""
    source = HERE.parent / "VERSION"
    value = source.read_text().strip() if source.is_file() else "dev"
    if not re.fullmatch(r"[A-Za-z0-9][A-Za-z0-9._-]{0,63}", value):
        raise ValueError("Invalid package version")
    return value


def digest(data):
    return hashlib.sha256(data).hexdigest()


def public_key(path):
    lines = [x.strip() for x in path.read_text().splitlines() if x.strip()]
    if len(lines) != 1:
        raise ValueError("Provide exactly one OpenSSH public key")
    fields = lines[0].split()
    if len(fields) < 2 or fields[0] not in ("ecdsa-sha2-nistp256", "ssh-rsa"):
        raise ValueError(
            "The original Dropbear requires ECDSA P-256 or RSA; use ssh-keygen -t ecdsa -b 256"
        )
    try:
        raw = base64.b64decode(fields[1], validate=True)
        n = struct.unpack(">I", raw[:4])[0]
        if raw[4 : 4 + n].decode() != fields[0]:
            raise ValueError("Key type mismatch")
    except (ValueError, UnicodeError, struct.error) as exc:
        raise ValueError("Malformed public key") from exc
    subprocess.run(
        ["ssh-keygen", "-l", "-f", str(path)], check=True, capture_output=True
    )
    return " ".join(fields[:2])


def files_for(profile, telegram=False, source_paths=None):
    files = {}

    def add(dest, path, mode=0o700):
        if path.is_symlink() or not path.is_file():
            raise ValueError(f"Missing regular build/source file: {path}")
        files[dest] = (path.read_bytes(), mode)
        if source_paths is not None:
            source_paths.add(path)

    if profile in ("tools", "full"):
        add("tools/zigmactl", ROBOT / "build/zigmactl")
        add("tools/zigmactl-LICENSE-cJSON.txt", ROBOT / "vendor/cjson/LICENSE", 0o644)
    if profile == "full":
        zone_root = ROBOT / "zoneinfo"
        for line in (zone_root / "SHA256SUMS").read_text().splitlines():
            expected, name = line.split("  ", 1)
            if (
                not re.fullmatch(r"[A-Za-z0-9_+./-]+", name)
                or ".." in name
                or name.startswith("/")
            ):
                raise ValueError("Invalid timezone path")
            source = zone_root / name
            if digest(source.read_bytes()) != expected:
                raise ValueError("Timezone checksum mismatch: " + name)
            add("stack/share/zoneinfo/" + name, source, 0o644)
        for name in (
            "free-zigma-agent-arm",
            "zigma-observe-arm",
            "zigma-core-arm",
            "zigma-network-arm",
            "zigma-area-arm",
            "zigma-zones-arm",
            "zigma-maps-arm",
            "zigma-options-arm",
        ):
            add("stack/" + name, ROBOT / "build" / name)
        for name in (
            "zigma-mode",
            "zigma-mode-backend",
            "zigma-free-service",
            "zigma-cron",
            "zigma-settings",
        ):
            add("stack/" + name, ROBOT / "src" / name)
        add("stack/firmware-profile.sh", ROBOT / "src/firmware-profile.sh", 0o644)
        for name in (
            "index.html",
            "app.js",
            "style.css",
            "nor.js",
            "favicon.svg",
            "i18n.js",
            "lang-sources.json",
            "lang-en.json",
            "lang-de.json",
            "lang-es.json",
            "lang-ru.json",
            "credits.json",
        ):
            add("stack/src/" + name, HERE.parent / "web/src" / name, 0o644)
        add("stack/licenses/cJSON.txt", ROBOT / "vendor/cjson/LICENSE", 0o644)
        add("stack/licenses/MbedTLS.txt", ROBOT / "vendor/mbedtls/LICENSE", 0o644)
        add("init/S98zigma-free", ROBOT / "init/S98zigma-free")
        add("stack/activate", ROBOT / "activate.sh")
        add("init/S02zigma-storage", ROBOT / "storage.sh")
        for name in (
            "S01time",
            "S03zigma-hostname",
            "S04zigma-timezone",
            "S96ntpsync",
            "S97crond",
        ):
            add("support/" + name, ROBOT / "init" / name)
        add("support/zigma-time-sync", ROBOT / "src/zigma-time-sync")
        add("support/configure-support.sh", ROBOT / "configure-support.sh")
        if telegram:
            add("stack/zigma-curl-arm", ROBOT / "build/zigma-curl-arm")
            add("stack/telegram-ca.pem", ROBOT / "build/telegram-ca.pem", 0o644)
            # Packaging cannot silently drop notices for the third-party transport.
            add(
                "stack/licenses/transport.txt",
                ROBOT / "build/telegram-licenses.txt",
                0o644,
            )
    for name, (data, _) in files.items():
        if name.endswith("-arm") or name == "tools/zigmactl":
            if data[:6] != b"\x7fELF\x01\x01" or data[18:20] != b"\x28\x00":
                raise ValueError(f"Expected little-endian ARM ELF: {name}")
    if profile == "full":
        versions = json.loads((ROBOT / "versions.json").read_text())
        records = []
        for path, (data, _) in files.items():
            name = path.rsplit("/", 1)[-1]
            if name not in versions or name == "S02zigma-storage":
                continue
            kind = "binary" if data.startswith(b"\x7fELF") else "script"
            if versions[name].encode() not in data:
                raise ValueError(f"Build does not contain expected version: {name}")
            record = {
                "name": name,
                "path": (
                    "/root/bin/" + name
                    if path.startswith("tools/") or path == "support/zigma-time-sync"
                    else "/root/zigma-free/" + path[6:]
                ),
                "kind": kind,
                "version": versions[name],
                "sha256": digest(data),
            }
            if path.startswith("init/"):
                record["path"] = "/root/etc/init.d/" + name
            if kind == "binary":
                stamp = re.search(
                    rb"([A-Z][a-z]{2} [ 0-9][0-9] [0-9]{4} [0-9:]{8}) UTC\x00", data
                )
                if not stamp:
                    raise ValueError(f"Missing build provenance: {name}")
                record["compiled_at"] = (
                    datetime.datetime.strptime(stamp[1].decode(), "%b %d %Y %H:%M:%S")
                    .replace(tzinfo=datetime.timezone.utc)
                    .isoformat()
                )
            else:
                stamp = re.search(rb"packaged ([^)]*)", data)
                if stamp:
                    record["packaged_at"] = stamp[1].decode()
            records.append(record)
        files["stack/release.json"] = (
            (json.dumps({"items": records}, indent=2) + "\n").encode(),
            0o600,
        )
    return files


# --- Firmware recognition -------------------------------------------------
# The static shell (helpers, base dispatch, verdict) lives in
# robot/firmware-checks.sh.in; Python only validates known-firmware.json and
# renders one case arm per reviewed variant into @@FIRMWARE_CASES@@.
#
# Generated shape, per base variant:
#   <layout>:<kernel>:<rootfs>)         base selector
#     [case <component hashes> in       optional strict component profiles
#      <hashes>) verify component ;;
#      *)]
#     verify base files                 ZIGMA_REVIEWED_FIRMWARE heredoc
#     [case <app>:<nav> in ... esac]    optional reviewed native pairs
#     [;; esac]
#    ;;
# upgrade.py patches this text with str.replace: keep the helper bodies stable.

NATIVE_PATHS = ("/root/app_server/wifi_app_server_grit", "/root/hoslam/demo_rplidar")
STARTUP_SCRIPT = "/root/etc/init.d/S51hoslam"
MTD_PATHS = ("/dev/mtd1", "/dev/mtd2", "/dev/mtd3")
_PATH = re.compile(r"/[A-Za-z0-9_./-]+")
_NAME = re.compile(r"[A-Za-z0-9_-]+")
_SHA256 = re.compile(r"[a-f0-9]{64}")
_MODULE = re.compile(r"/root/(?:firmware/arobot/)?modules/[A-Za-z0-9_-]+\.ko")


def _is_sha(value):
    return isinstance(value, str) and _SHA256.fullmatch(value) is not None


def _is_path(value):
    return isinstance(value, str) and _PATH.fullmatch(value) is not None


def _is_name(value):
    return isinstance(value, str) and _NAME.fullmatch(value) is not None


def _is_note(value):
    return isinstance(value, str) and bool(value) and all(ord(ch) >= 32 for ch in value)


def _is_hash_map(files):
    return all(_is_path(path) and _is_sha(sha) for path, sha in files.items())


def _optional_template(owner, key, files, message):
    """An optional S51hoslam hash; it only makes sense if S51hoslam is checked."""
    value = owner.get(key, "")
    if value and (not _is_sha(value) or STARTUP_SCRIPT not in files):
        raise ValueError(message)
    return value


def _component_paths(variant):
    """Files whose hashes select a component profile inside one base variant."""
    return (*NATIVE_PATHS, *variant.get("component_selector_files", []))


def _validate_variant(name, variant, catalog):
    """Reject anything in one catalog variant the shell could misinterpret."""
    files = variant["files"]
    if not isinstance(variant.get("strict", False), bool):
        raise ValueError("Invalid firmware strict policy")
    if not _is_hash_map(files):
        raise ValueError("Invalid firmware catalog entry")
    wifi_bin, wifi_libs = variant["wifi_bin"], variant["wifi_libs"]
    if (
        variant["layout"] not in ("direct", "overlay")
        or not _is_name(name)
        or not _is_path(wifi_bin)
        or not all(_is_path(path) for path in wifi_libs.split(":"))
        or wifi_bin + "/wpa_supplicant" not in files
    ):
        raise ValueError("Invalid firmware profile")
    alternatives = variant.get("s70yg_alternatives_sha256", [])
    if not isinstance(alternatives, list) or not all(map(_is_sha, alternatives)):
        raise ValueError("Invalid S70yg alternatives")
    # A base profile may carry its own navigation template when its exact
    # app/navigation pair is part of the base (no separate component).
    _optional_template(
        variant,
        "navigation_calibration_template_sha256",
        files,
        "Invalid navigation calibration template",
    )

    pairs = variant.get("native_pairs", [])
    components = variant.get("component_profiles", [])
    if not isinstance(components, list):
        raise ValueError("Invalid component profiles")
    if components:
        # Some reviewed builds share the native pair but differ in startup.
        # Extra selectors stay scoped to this base; every component hash is
        # still checked strictly after selection.
        extra = variant.get("component_selector_files", [])
        if (
            not isinstance(extra, list)
            or any(
                not isinstance(path, str) or path not in files or path in NATIVE_PATHS
                for path in extra
            )
            or len(set(extra)) != len(extra)
        ):
            raise ValueError("Invalid component selector files")
        selector_paths = _component_paths(variant)
        occupied = {":".join(files[path] for path in selector_paths)}
        occupied.update(
            ":".join({**files, **pair["files"]}[path] for path in selector_paths)
            for pair in pairs
        )
        names = set(catalog["variants"])
        for component in components:
            cf = component["files"]
            _optional_template(
                component,
                "navigation_startup_alternative_sha256",
                cf,
                "Invalid navigation startup alternative",
            )
            _optional_template(
                component,
                "navigation_calibration_template_sha256",
                cf,
                "Invalid navigation calibration template",
            )
            # Hardware alternatives replace hash checks only, never robot files.
            replacements = component.get("replace_module_checks", {})
            if (
                not isinstance(replacements, dict)
                or any(
                    not _MODULE.fullmatch(old)
                    or not _MODULE.fullmatch(new)
                    or old not in files
                    or old in cf
                    or new not in cf
                    for old, new in replacements.items()
                )
                or len(set(replacements.values())) != len(replacements)
            ):
                raise ValueError("Invalid component module replacements")
            if (
                not _is_name(component["name"])
                or component["name"] in names
                or not (set(files) - set(replacements)).issubset(cf)
                or not _is_hash_map(cf)
                or any(cf[path] != files[path] for path in MTD_PATHS)
                or not _is_note(component["note"])
            ):
                raise ValueError("Invalid component profile")
            selector = ":".join(cf[path] for path in selector_paths)
            if selector in occupied:
                raise ValueError("Duplicate component profile selector")
            occupied.add(selector)
            names.add(component["name"])

    if not isinstance(pairs, list):
        raise ValueError("Invalid native firmware pairs")
    seen = {":".join(files[path] for path in NATIVE_PATHS)} if pairs else set()
    names = {"original"}
    for pair in pairs:
        if (
            not _is_name(pair["name"])
            or set(pair["files"]) != set(NATIVE_PATHS)
            or not all(_is_sha(value) for value in pair["files"].values())
            or not _is_note(pair["note"])
        ):
            raise ValueError("Invalid native firmware pair")
        selector = ":".join(pair["files"][path] for path in NATIVE_PATHS)
        if selector in seen or pair["name"] in names:
            raise ValueError("Duplicate native firmware pair")
        seen.add(selector)
        names.add(pair["name"])


def validate_firmware_catalog(catalog):
    if catalog["schema"] != 2:
        raise ValueError("Unknown firmware catalog schema")
    selectors = set()
    for name, variant in catalog["variants"].items():
        _validate_variant(name, variant, catalog)
        selector = _base_selector(variant)
        if selector in selectors:
            raise ValueError("Duplicate firmware profile selector")
        selectors.add(selector)


# Rendering assumes a validated catalog. Each helper returns shell text that
# reads top to bottom like the generated script; q() is shell quoting.
q = shlex.quote


def _base_selector(variant):
    files = variant["files"]
    return f"{variant['layout']}:{files['/dev/mtd2']}:{files['/dev/mtd3']}"


def _verify_heredoc(indent, delimiter, files):
    """verify_firmware_files fed by '<sha> <path>' lines on stdin."""
    lines = "\n".join(f"{sha} {path}" for path, sha in files)
    return f"{indent}verify_firmware_files <<'{delimiter}'\n{lines}\n{delimiter}"


def _render_component(component, selector_paths):
    cf = component["files"]
    selector = ":".join(cf[path] for path in selector_paths)
    startup = component.get("navigation_startup_alternative_sha256", "")
    calibration = component.get("navigation_calibration_template_sha256", "")
    return f"""\
 {selector})
  firmware_variant={q(component['name'])}
  firmware_strict=1
  firmware_startup_alternative={q(startup)}
  firmware_calibration_template={q(calibration)}
{_verify_heredoc('  ', 'ZIGMA_COMPONENT_FIRMWARE', cf.items())}
  firmware_strict=0
  firmware_startup_alternative=
  firmware_calibration_template=
  echo {q('Firmware NOTE: ' + component['note'])}
  ;;"""


def _render_components_open(variant):
    """Open a nested case that picks a strict component profile, if any."""
    paths = _component_paths(variant)
    digests = "\n".join(
        f" component_sha_{i}=$(firmware_digest {path}) || component_sha_{i}="
        for i, path in enumerate(paths)
    )
    selector = ":".join(f"$component_sha_{i}" for i in range(len(paths)))
    arms = "\n".join(_render_component(c, paths) for c in variant["component_profiles"])
    return f'{digests}\n case "{selector}" in\n{arms}\n *)'


_NATIVE_UNKNOWN = (
    '  echo "Native firmware UNKNOWN: app-server=${native_app_sha:-UNREADABLE}'
    ' navigation=${native_nav_sha:-UNREADABLE}" >&2'
)


def _render_native_pairs(variant):
    """Accept only complete reviewed app/navigation pairs, never single files."""
    app, nav = NATIVE_PATHS
    original = ":".join(variant["files"][path] for path in NATIVE_PATHS)
    arms = "".join(
        f"""
 {':'.join(pair['files'][path] for path in NATIVE_PATHS)})
  firmware_native_variant={q(pair['name'])}
  echo {q('Firmware NOTE: ' + pair['note'])}
  ;;"""
        for pair in variant["native_pairs"]
    )
    return f"""\
 native_app_sha=$(firmware_digest {app}) || native_app_sha=
 native_nav_sha=$(firmware_digest {nav}) || native_nav_sha=
 case "$native_app_sha:$native_nav_sha" in
 {original})
  firmware_native_variant=original
  ;;{arms}
 *)
  firmware_bad=1
  firmware_native_variant=unreviewed
{_NATIVE_UNKNOWN}
  ;;
 esac
 echo "Native firmware: $firmware_native_variant\""""


def _render_variant(name, variant):
    files = variant["files"]
    pairs = variant.get("native_pairs", [])
    components = variant.get("component_profiles", [])
    calibration = variant.get("navigation_calibration_template_sha256", "")
    # With native pairs, the app/navigation hashes are checked as a pair below.
    base_files = [
        (path, sha)
        for path, sha in files.items()
        if not pairs or path not in NATIVE_PATHS
    ]
    parts = [
        f"""\
{_base_selector(variant)})
 firmware_variant={q(name)}
 firmware_wifi_bin={q(variant['wifi_bin'])}
 firmware_wifi_libs={q(variant['wifi_libs'])}
 firmware_strict={1 if variant.get('strict', False) else 0}"""
    ]
    alternatives = variant.get("s70yg_alternatives_sha256", [])
    if alternatives:
        parts.append(f" firmware_s70yg_alternatives={q(chr(10).join(alternatives))}")
    if components:
        parts.append(_render_components_open(variant))
    if calibration:
        parts.append(f" firmware_calibration_template={q(calibration)}")
    parts.append(_verify_heredoc(" ", "ZIGMA_REVIEWED_FIRMWARE", base_files))
    if calibration:
        parts.append(" firmware_calibration_template=")
    if pairs:
        parts.append(_render_native_pairs(variant))
    if components:
        parts.append(" ;;\n esac")
    parts.append(" ;;")
    return "\n".join(parts)


def firmware_checks(catalog=None):
    """Detect a firmware profile independently of its flash layout."""
    if catalog is None:
        catalog = json.loads((HERE / "known-firmware.json").read_text())
    validate_firmware_catalog(catalog)
    cases = "\n".join(
        _render_variant(name, variant) for name, variant in catalog["variants"].items()
    )
    template = (ROBOT / "firmware-checks.sh.in").read_text()
    return template.replace("@@FIRMWARE_CASES@@", cases).rstrip("\n")


def build(profile, key, base_url, name="Vacuum", telegram=False):
    if profile not in PROFILES or not re.fullmatch(r"[A-Za-z0-9_-]{1,40}", name):
        raise ValueError("Invalid profile or robot name")
    if telegram and profile != "full":
        raise ValueError("Telegram requires full profile")
    if not re.fullmatch(r"http://[0-9.]+:[0-9]+(?:/[a-f0-9]{32})?", base_url):
        raise ValueError("Invalid server URL")
    hostname = re.sub(r"-+", "-", name.lower().replace("_", "-")).strip("-")
    if not hostname:
        raise ValueError("Robot name must contain a letter or digit")
    files = files_for(profile, telegram)
    manifest = {
        n: {"sha256": digest(d), "bytes": len(d), "mode": oct(m)}
        for n, (d, m) in files.items()
    }
    # Exact per-file checks before any installation; no device data in the bundle.
    sums = "".join(
        f'{v["sha256"]}  {n}\n' for n, v in sorted(manifest.items())
    ).encode()
    files["SHA256SUMS"] = (sums, 0o600)
    archive = io.BytesIO()
    with tarfile.open(fileobj=archive, mode="w") as tar:
        for n, (data, mode) in sorted(files.items()):
            info = tarfile.TarInfo(n)
            info.size = len(data)
            info.mode = mode
            info.mtime = 0
            tar.addfile(info, io.BytesIO(data))
    bundle = gzip.compress(archive.getvalue(), mtime=0)
    substitutions = {
        "PROFILE": profile,
        "PUBLIC_KEY": key,
        "SERVER_BASE": base_url,
        "BUNDLE_SHA": digest(bundle),
        "BUNDLE_KIB": str((len(bundle) + 1023) // 1024),
        "PAYLOAD_KIB": str(
            sum((len(d) + 1023) // 1024 for d, _ in files.values()) + 128
        ),
        "STACK_KIB": str(
            sum(
                (len(d) + 1023) // 1024
                for n, (d, _) in files.items()
                if n.startswith("stack/")
            )
            + 128
        ),
        "ROBOT_NAME": name,
        "HOSTNAME": hostname,
        "INSTALLER_VERSION": package_version(),
    }
    script = (
        (ROBOT / "install.sh.in")
        .read_text()
        .replace("@@FIRMWARE_CHECKS@@", firmware_checks())
    )
    hosts_script = (ROBOT / "vendor-hosts.sh").read_text()
    if "ZIGMA_EMBEDDED_VENDOR_HOSTS" in hosts_script.splitlines():
        raise ValueError("Hosts script conflicts with embedding delimiter")
    script = script.replace("@@VENDOR_HOSTS_SCRIPT@@", hosts_script.rstrip("\n"))
    for k, v in substitutions.items():
        script = script.replace("@@" + k + "@@", shlex.quote(v))
    if "@@" in script:
        raise ValueError("Unresolved template marker")
    plan = {
        "profile": profile,
        "telegram": telegram,
        "robot_name": name,
        "files": manifest,
        "bundle_bytes": len(bundle),
        "bundle_sha256": digest(bundle),
        "activation": "SSH immediately; full local mode requires activate start then accept",
        "vendor_binaries_distributed": False,
    }
    return script.encode(), bundle, plan


def handler_for(assets):
    class Handler(BaseHTTPRequestHandler):
        def do_GET(self):
            content = assets.get(self.path)
            if content is None:
                self.send_error(404)
                return
            self.send_response(200)
            self.send_header("Content-Length", str(len(content)))
            self.send_header("Content-Type", "application/octet-stream")
            self.send_header("Cache-Control", "no-store")
            self.end_headers()
            self.wfile.write(content)

        def log_message(self, format, *args):
            # Log asset names only; never reflect arbitrary request contents.
            path = getattr(self, "path", "")
            asset = path.rsplit("/", 1)[-1] if path in assets else "rejected"
            print(
                "Installer request:",
                self.client_address[0],
                getattr(self, "command", None) or "invalid",
                asset,
                "TLS" if isinstance(self.connection, ssl.SSLSocket) else "HTTP",
                flush=True,
            )

    return Handler


def session_tls(directory, host):
    """Ephemeral local TLS compatibility for the original WeBack downloader."""
    cert, key = directory / "server-cert.pem", directory / "server-key.pem"
    # Reserve private files before openssl writes them, independent of caller umask.
    for path in (cert, key):
        with path.open("xb"):
            path.chmod(0o600)
    subprocess.run(
        [
            "openssl",
            "req",
            "-x509",
            "-newkey",
            "rsa:2048",
            "-nodes",
            "-keyout",
            str(key),
            "-out",
            str(cert),
            "-days",
            "2",
            "-subj",
            "/CN=Zigma local installer",
            "-addext",
            f"subjectAltName=IP:{host}",
        ],
        check=True,
        capture_output=True,
    )
    context = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
    context.minimum_version = ssl.TLSVersion.TLSv1_2
    context.load_cert_chain(cert, key)
    return context


class InstallerServer(ThreadingHTTPServer):
    """HTTP and legacy TLS on one port, with handshake timeouts per worker."""

    def __init__(self, address, handler, tls_context):
        self.tls_context = tls_context
        super().__init__(address, handler)

    def finish_request(self, request, client_address):
        request.settimeout(10)
        try:
            if request.recv(1, socket.MSG_PEEK) == b"\x16":
                with self.tls_context.wrap_socket(request, server_side=True) as secure:
                    self.RequestHandlerClass(secure, client_address, self)
            else:
                self.RequestHandlerClass(request, client_address, self)
        except (OSError, ssl.SSLError):
            print(
                "Installer connection:",
                client_address[0],
                "closed or handshake failed",
                flush=True,
            )


def usable_host(value):
    ip = ipaddress.IPv4Address(value)
    if (
        ip.is_unspecified
        or ip.is_multicast
        or ip.is_loopback
        or ip.is_link_local
        or ip.is_reserved
    ):
        raise ValueError("Use a unicast LAN IPv4 address reachable by the robot")
    return str(ip)


def discover_hosts():
    """Read local Linux interface state; no outbound connection or route guess."""
    try:
        result = subprocess.run(
            ["ip", "-j", "-4", "address", "show", "up"],
            capture_output=True,
            text=True,
            check=True,
            timeout=5,
        )
        interfaces = json.loads(result.stdout)
    except (OSError, subprocess.SubprocessError, ValueError) as exc:
        raise ValueError(
            "Cannot detect local IPv4 addresses (requires Linux iproute2). "
            "Specify --host with the computer address reachable by the robot."
        ) from exc
    candidates = set()
    for interface in interfaces:
        flags = interface.get("flags", [])
        if (
            "UP" not in flags
            or "LOOPBACK" in flags
            or interface.get("operstate") == "DOWN"
        ):
            continue
        for address in interface.get("addr_info", []):
            if address.get("family") != "inet" or address.get("scope") != "global":
                continue
            try:
                host = usable_host(address["local"])
            except (KeyError, ValueError):
                continue
            candidates.add((interface["ifname"], host, address["prefixlen"]))
    return sorted(candidates)


def select_host(explicit=None):
    if explicit is not None:
        host = usable_host(explicit)
        print(f"Server address: {host} (explicit --host selection).")
        return host
    candidates = discover_hosts()
    if not candidates:
        raise ValueError(
            "No usable IPv4 address found on an active interface. "
            "Connect to the robot’s destination network or specify --host."
        )
    if len(candidates) != 1:
        choices = "\n".join(
            f"  {name}: {host}/{prefix}  (--host {host})"
            for name, host, prefix in candidates
        )
        raise ValueError(
            "Multiple active interface/address candidates found:\n"
            + choices
            + "\nSpecify --host for the network the robot will join after pairing. "
            "The server must remain reachable there; do not select the robot AP "
            "or a VPN/container network unless the robot can reach that address."
        )
    name, host, prefix = candidates[0]
    print(
        f"Server address: {host} ({name}, {host}/{prefix}); "
        "automatically selected because it is the only usable active IPv4 address."
    )
    print(
        "The robot must be able to reach this address after joining its destination Wi-Fi."
    )
    return host


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--profile", choices=PROFILES, default="ssh")
    p.add_argument("--pubkey", required=True, type=Path)
    p.add_argument(
        "--host",
        help="Server LAN IPv4; auto-detected when exactly one active address is available",
    )
    p.add_argument("--port", type=int, default=8000)
    p.add_argument("--name", default="Vacuum")
    p.add_argument("--telegram", action="store_true")
    p.add_argument(
        "--output", required=True, type=Path, help="New private output directory"
    )
    p.add_argument(
        "--serve", action="store_true", help="Serve only this generated bundle"
    )
    a = p.parse_args()
    try:
        ip = select_host(a.host)
        if not 1 <= a.port <= 65535:
            raise ValueError("Invalid listener port")
        base = f"http://{ip}:{a.port}"
        script, bundle, plan = build(
            a.profile, public_key(a.pubkey), base, a.name, a.telegram
        )
        a.output.mkdir(mode=0o700, parents=False, exist_ok=False)
        for name, data in [
            ("install.sh", script),
            ("bundle.tar.gz", bundle),
            ("plan.json", (json.dumps(plan, indent=2) + "\n").encode()),
        ]:
            path = a.output / name
            path.write_bytes(data)
            path.chmod(0o600)
        subprocess.run(["sh", "-n", str(a.output / "install.sh")], check=True)
        print(json.dumps({k: v for k, v in plan.items() if k != "files"}, indent=2))
        print("script_url:", base + "/install.sh")
        print("script_md5:", hashlib.md5(script).hexdigest())
        if a.serve:
            context = session_tls(a.output, str(ip))
            with InstallerServer(
                (str(ip), a.port),
                handler_for({"/install.sh": script, "/bundle.tar.gz": bundle}),
                context,
            ) as server:
                print(
                    "Serving two allowlisted files over HTTP and legacy TLS. Stop with Ctrl+C after verifying SSH.",
                    flush=True,
                )
                try:
                    server.serve_forever()
                except KeyboardInterrupt:
                    pass
    except (OSError, ValueError, subprocess.CalledProcessError) as exc:
        p.error(str(exc))


if __name__ == "__main__":
    from console_output import configure_output

    configure_output()
    main()
