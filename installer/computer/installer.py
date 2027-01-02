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
import runpy
import secrets
import shlex
import struct
import subprocess
import socket
import ssl
import tarfile
import threading
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROBOT = HERE.parent / 'robot'
PROFILES = ('ssh', 'tools', 'full')

def package_version():
    """Package identity for an informational, manually editable robot label."""
    source = HERE.parent/'VERSION'
    value = source.read_text().strip() if source.is_file() else 'dev'
    if not re.fullmatch(r'[A-Za-z0-9][A-Za-z0-9._-]{0,63}', value):
        raise ValueError('Invalid package version')
    return value


def digest(data):
    return hashlib.sha256(data).hexdigest()

def public_key(path):
    lines = [x.strip() for x in path.read_text().splitlines() if x.strip()]
    if len(lines) != 1:
        raise ValueError('Provide exactly one OpenSSH public key')
    fields = lines[0].split()
    if len(fields) < 2 or fields[0] not in ('ecdsa-sha2-nistp256', 'ssh-rsa'):
        raise ValueError('The original Dropbear requires ECDSA P-256 or RSA; use ssh-keygen -t ecdsa -b 256')
    try:
        raw = base64.b64decode(fields[1], validate=True)
        n = struct.unpack('>I', raw[:4])[0]
        if raw[4:4+n].decode() != fields[0]:
            raise ValueError('Key type mismatch')
    except (ValueError, UnicodeError, struct.error) as exc:
        raise ValueError('Malformed public key') from exc
    subprocess.run(['ssh-keygen', '-l', '-f', str(path)], check=True, capture_output=True)
    return ' '.join(fields[:2])

def files_for(profile, telegram=False, source_paths=None):
    files = {}
    def add(dest, path, mode=0o700):
        if path.is_symlink() or not path.is_file():
            raise ValueError(f'Missing regular build/source file: {path}')
        files[dest] = (path.read_bytes(), mode)
        if source_paths is not None:
            source_paths.add(path)
    if profile in ('tools', 'full'):
        add('tools/zigmactl', ROBOT/'build/zigmactl')
        add('tools/zigmactl-LICENSE-cJSON.txt', ROBOT/'vendor/cjson/LICENSE',0o644)
    if profile == 'full':
        zone_root = ROBOT/'zoneinfo'
        for line in (zone_root/'SHA256SUMS').read_text().splitlines():
            expected, name = line.split('  ', 1)
            if not re.fullmatch(r'[A-Za-z0-9_+./-]+', name) or '..' in name or name.startswith('/'):
                raise ValueError('Invalid timezone path')
            source = zone_root/name
            if digest(source.read_bytes()) != expected:
                raise ValueError('Timezone checksum mismatch: ' + name)
            add('stack/share/zoneinfo/'+name, source, 0o644)
        for name in ('free-zigma-agent-arm','zigma-observe-arm','zigma-core-arm','zigma-network-arm',
                     'zigma-area-arm','zigma-zones-arm','zigma-maps-arm','zigma-options-arm'):
            add('stack/'+name, ROBOT/'build'/name)
        for name in ('zigma-mode','zigma-mode-backend','zigma-free-service','zigma-cron','zigma-settings'):
            add('stack/'+name, ROBOT/'src'/name)
        add('stack/firmware-profile.sh', ROBOT/'src/firmware-profile.sh',0o644)
        web = HERE.parent/'web/src'
        if not (web/'lang-en.json').is_file():
            raise ValueError('Missing English web language pack')
        for path in sorted(web.rglob('*')):
            if path.is_symlink():
                raise ValueError('Symlink web input')
            if path.is_file():
                add('stack/src/'+path.relative_to(web).as_posix(), path, 0o644)
        extra_record = HERE.parent/'update-files.json'
        if extra_record.is_symlink():
            raise ValueError('Symlink extra update manifest')
        if extra_record.exists():
            contract = runpy.run_path(str(HERE/'update_files.py'))
            extra_lines = []
            for i, row in enumerate(contract['package_entries'](HERE.parent)):
                if row.get('requires') == 'telegram' and not telegram:
                    continue
                source = 'extras/'+str(i)
                add(source, HERE.parent/row['source'], int(row['mode'], 8))
                extra_lines.append(source+' '+contract['target_for'](row['destination'])+' '+row['mode'])
            files['extras.list'] = (('\n'.join(extra_lines)+'\n').encode(), 0o600)
        add('stack/licenses/cJSON.txt',ROBOT/'vendor/cjson/LICENSE',0o644)
        add('stack/licenses/MbedTLS.txt',ROBOT/'vendor/mbedtls/LICENSE',0o644)
        add('init/S98zigma-free',ROBOT/'init/S98zigma-free')
        add('stack/activate', ROBOT/'activate.sh')
        add('init/S02zigma-storage', ROBOT/'storage.sh')
        for name in ('S01time','S03zigma-hostname','S04zigma-timezone','S96ntpsync','S97crond'):
            add('support/'+name, ROBOT/'init'/name)
        add('support/zigma-time-sync', ROBOT/'src/zigma-time-sync')
        add('support/configure-support.sh', ROBOT/'configure-support.sh')
        if telegram:
            add('stack/zigma-curl-arm',ROBOT/'build/zigma-curl-arm')
            add('stack/telegram-ca.pem',ROBOT/'build/telegram-ca.pem',0o644)
            # Packaging cannot silently drop notices for the third-party transport.
            add('stack/licenses/transport.txt',ROBOT/'build/telegram-licenses.txt',0o644)
    for name,(data,_) in files.items():
        if name.endswith('-arm') or name == 'tools/zigmactl':
            if data[:6] != b'\x7fELF\x01\x01' or data[18:20] != b'\x28\x00':
                raise ValueError(f'Expected little-endian ARM ELF: {name}')
    if profile == 'full':
        versions=json.loads((ROBOT/'versions.json').read_text())
        records=[]
        for path,(data,_) in files.items():
            name=path.rsplit('/',1)[-1]
            if name not in versions or name == 'S02zigma-storage': continue
            kind='binary' if data.startswith(b'\x7fELF') else 'script'
            if versions[name].encode() not in data:
                raise ValueError(f'Build does not contain expected version: {name}')
            record={'name':name,'path':('/root/bin/'+name if path.startswith('tools/') or path == 'support/zigma-time-sync' else '/root/zigma-free/'+path[6:]),
                    'kind':kind,'version':versions[name],'sha256':digest(data)}
            if path.startswith('init/'): record['path']='/root/etc/init.d/'+name
            if kind=='binary':
                stamp=re.search(rb'([A-Z][a-z]{2} [ 0-9][0-9] [0-9]{4} [0-9:]{8}) UTC\x00',data)
                if not stamp: raise ValueError(f'Missing build provenance: {name}')
                record['compiled_at']=datetime.datetime.strptime(stamp[1].decode(),'%b %d %Y %H:%M:%S').replace(tzinfo=datetime.timezone.utc).isoformat()
            else:
                stamp=re.search(rb'packaged ([^)]*)',data)
                if stamp: record['packaged_at']=stamp[1].decode()
            records.append(record)
        files['stack/release.json']=((json.dumps({'items':records},indent=2)+'\n').encode(),0o600)
    return files

# Only boot scripts and init configuration are eligible for text diagnostics.
DIAGNOSTIC_SCRIPT_PATH = r'(?:/etc/inittab|/(?:root/)?etc/init\.d/[A-Za-z0-9._-]+|/root/etc/udhcpc\.script)'


def diagnostic_scripts(catalog=None):
    """Informational per-path baselines; never used to recognize firmware."""
    if catalog is None:
        catalog = json.loads((HERE/'known-firmware.json').read_text())
    baselines = {'/etc/init.d/rcS': set()}

    def add(path, hashes):
        if (not isinstance(path, str) or not re.fullmatch(DIAGNOSTIC_SCRIPT_PATH, path)
                or not isinstance(hashes, list)
                or any(not isinstance(value, str) or not re.fullmatch(r'[a-f0-9]{64}', value)
                       for value in hashes)):
            raise ValueError('Invalid diagnostic script baseline')
        baselines.setdefault(path, set()).update(hashes)

    def collect(node):
        if isinstance(node, dict):
            for path, value in node.items():
                if path == 's70yg_alternatives_sha256':
                    add('/root/etc/init.d/S70yg', value)
                elif re.fullmatch(DIAGNOSTIC_SCRIPT_PATH, path):
                    add(path, [value])
                elif isinstance(value, (dict, list)):
                    collect(value)
        elif isinstance(node, list):
            for value in node:
                collect(value)

    collect(catalog['variants'])
    extra = catalog.get('diagnostic_script_hashes', {})
    if not isinstance(extra, dict):
        raise ValueError('Invalid diagnostic script baselines')
    for path, hashes in extra.items():
        add(path, hashes)
    lines = ['diagnostic_script_known() {', ' case "$1:$2" in']
    for path, hashes in sorted(baselines.items()):
        if hashes:
            patterns = '|'.join(shlex.quote(path + ':' + value) for value in sorted(hashes))
            lines.append('  ' + patterns + ') return 0;;')
    lines += [' esac', ' return 1', '}']
    return '\n'.join(lines), ' '.join(shlex.quote(path) for path in sorted(baselines))


def firmware_checks(catalog=None):
    """Detect a firmware profile independently of its flash layout."""
    if catalog is None:
        catalog = json.loads((HERE/'known-firmware.json').read_text())
    if catalog['schema'] != 2:
        raise ValueError('Unknown firmware catalog schema')
    path_pattern = r'/[A-Za-z0-9_./-]+'
    startup_paths = ('/root/etc/init.d/S50app', '/root/etc/init.d/S51hoslam',
                     '/root/etc/init.d/S60wifi')
    lines = ["""firmware_bad=0
firmware_variant=unreviewed
firmware_s70yg_alternatives=
firmware_digest() {
 value=$(sha256sum "$1" 2>/dev/null) || return 1
 printf '%s' "${value%% *}"
}
verify_firmware_files() {
 while read -r expected path; do
  case "$path" in
   /dev/mtd2) actual=$kernel_sha;;
   /dev/mtd3) actual=$rootfs_sha;;
   *) actual=$(firmware_digest "$path") || actual=;;
  esac
  if test "$actual" = "$expected"; then
   echo "Firmware PASS: $path SHA256=$actual"
  elif test "$path" = /root/etc/init.d/S70yg && test -n "${firmware_s70yg_alternatives:-}" &&
       printf '%s\n' "$firmware_s70yg_alternatives" | grep -Fqx "$actual"; then
   echo "Firmware PASS: $path reviewed alternative SHA256=$actual"
  elif test "$path" = /root/yg/ygclient && test "${#actual}" -eq 64 &&
       case "$actual" in *[!0-9a-f]*) false;; *) true;; esac; then
   echo "Firmware WARNING: $path has unknown SHA-256 $actual (expected $expected)" >&2
  else
   echo "Firmware UNKNOWN: $path actual=${actual:-UNREADABLE} expected=$expected" >&2
   firmware_bad=1
  fi
 done
}
if test "$layout" != unknown; then
 kernel_sha=$(firmware_digest /dev/mtd2) || kernel_sha=
 rootfs_sha=$(firmware_digest /dev/mtd3) || rootfs_sha=
fi
case "$layout:${kernel_sha:-}:${rootfs_sha:-}" in"""]
    selectors = set()
    for name, variant in catalog['variants'].items():
        layout = variant['layout']
        files = variant['files']
        strict = variant.get('strict', False)
        if not isinstance(strict, bool):
            raise ValueError('Invalid firmware strict policy')
        if (any(path in files for path in startup_paths)
                or 'navigation_calibration_template_sha256' in variant
                or 'navigation_startup_alternative_sha256' in variant):
            raise ValueError('Presence-only startup scripts cannot be firmware identity checks')
        for path, digest in files.items():
            if not re.fullmatch(path_pattern, path) or not re.fullmatch(r'[a-f0-9]{64}', digest):
                raise ValueError('Invalid firmware catalog entry')
        wifi_bin = variant['wifi_bin']
        wifi_libs = variant['wifi_libs']
        if (layout not in ('direct', 'overlay') or not re.fullmatch(r'[A-Za-z0-9_-]+', name)
                or not re.fullmatch(path_pattern, wifi_bin)
                or not all(re.fullmatch(path_pattern, path) for path in wifi_libs.split(':'))
                or wifi_bin + '/wpa_supplicant' not in files):
            raise ValueError('Invalid firmware profile')
        selector = f"{layout}:{files['/dev/mtd2']}:{files['/dev/mtd3']}"
        if selector in selectors:
            raise ValueError('Duplicate firmware profile selector')
        selectors.add(selector)
        lines += [selector + ')', ' firmware_variant=' + shlex.quote(name),
                  ' firmware_wifi_bin=' + shlex.quote(wifi_bin),
                  ' firmware_wifi_libs=' + shlex.quote(wifi_libs),
                  ' firmware_strict=' + ('1' if strict else '0')]
        alternatives = variant.get('s70yg_alternatives_sha256', [])
        if (not isinstance(alternatives, list) or
                any(not isinstance(value, str) or not re.fullmatch(r'[a-f0-9]{64}', value)
                    for value in alternatives)):
            raise ValueError('Invalid S70yg alternatives')
        if alternatives:
            lines += [' firmware_s70yg_alternatives=' + shlex.quote('\n'.join(alternatives))]
        native_paths = ('/root/app_server/wifi_app_server_grit', '/root/hoslam/demo_rplidar')
        component_profiles = variant.get('component_profiles', [])
        if not isinstance(component_profiles, list):
            raise ValueError('Invalid component profiles')
        if component_profiles:
            # Some reviewed builds share the native pair but differ in startup.
            # Extra selectors stay scoped to this base; every component hash is
            # still checked strictly after selection.
            extra_paths = variant.get('component_selector_files', [])
            if (not isinstance(extra_paths, list)
                    or any(not isinstance(path, str) or path not in files
                           or path in native_paths for path in extra_paths)
                    or len(set(extra_paths)) != len(extra_paths)):
                raise ValueError('Invalid component selector files')
            component_paths = (*native_paths, *extra_paths)
            for index, path in enumerate(component_paths):
                lines += [f' component_sha_{index}=$(firmware_digest {path}) || component_sha_{index}=']
            selector_vars = ':'.join(f'$component_sha_{i}' for i in range(len(component_paths)))
            lines += [' case "' + selector_vars + '" in']
            occupied = {':'.join(files[path] for path in component_paths)}
            occupied.update(':'.join({**files, **pair['files']}[path] for path in component_paths)
                            for pair in variant.get('native_pairs', []))
            component_names = set(catalog['variants'])
            for component in component_profiles:
                cf, cn, note = component['files'], component['name'], component['note']
                if (any(path in cf for path in startup_paths)
                        or 'navigation_calibration_template_sha256' in component
                        or 'navigation_startup_alternative_sha256' in component):
                    raise ValueError('Presence-only startup scripts cannot be firmware identity checks')
                # Hardware alternatives replace hash checks only, never robot files.
                replacements = component.get('replace_module_checks', {})
                module_path = r'/root/(?:firmware/arobot/)?modules/[A-Za-z0-9_-]+\.ko'
                if (not isinstance(replacements, dict)
                        or any(not re.fullmatch(module_path, old) or not re.fullmatch(module_path, new)
                               or old not in files or old in cf or new not in cf
                               for old, new in replacements.items())
                        or len(set(replacements.values())) != len(replacements)):
                    raise ValueError('Invalid component module replacements')
                if (not re.fullmatch(r'[A-Za-z0-9_-]+', cn) or cn in component_names
                        or not (set(files) - set(replacements)).issubset(cf)
                        or any(not re.fullmatch(path_pattern, path) or not re.fullmatch(r'[a-f0-9]{64}', digest)
                               for path, digest in cf.items())
                        or any(cf[path] != files[path] for path in ('/dev/mtd1', '/dev/mtd2', '/dev/mtd3'))
                        or not isinstance(note, str) or not note or any(ord(ch) < 32 for ch in note)):
                    raise ValueError('Invalid component profile')
                cs = ':'.join(cf[path] for path in component_paths)
                if cs in occupied:
                    raise ValueError('Duplicate component profile selector')
                occupied.add(cs); component_names.add(cn)
                lines += [' ' + cs + ')', '  firmware_variant=' + shlex.quote(cn),
                          '  firmware_strict=1', "  verify_firmware_files <<'ZIGMA_COMPONENT_FIRMWARE'"]
                lines.extend(f'{digest} {path}' for path, digest in cf.items())
                lines += ['ZIGMA_COMPONENT_FIRMWARE', '  firmware_strict=0',
                          '  echo ' + shlex.quote('Firmware NOTE: ' + note), '  ;;']
            lines += [' *)']
        lines += [" verify_firmware_files <<'ZIGMA_REVIEWED_FIRMWARE'"]
        pairs = variant.get('native_pairs', [])
        if not isinstance(pairs, list):
            raise ValueError('Invalid native firmware pairs')
        # Native exceptions apply only inside this exact base-profile branch.
        # Match complete pairs, never independent per-file allowlists.
        lines.extend(f'{digest} {path}' for path, digest in files.items()
                     if not pairs or path not in native_paths)
        lines += ['ZIGMA_REVIEWED_FIRMWARE']
        if pairs:
            original = ':'.join(files[path] for path in native_paths)
            seen = {original}
            names = {'original'}
            lines += [' native_app_sha=$(firmware_digest ' + native_paths[0] + ') || native_app_sha=',
                      ' native_nav_sha=$(firmware_digest ' + native_paths[1] + ') || native_nav_sha=',
                      ' case "$native_app_sha:$native_nav_sha" in',
                      ' ' + original + ')', '  firmware_native_variant=original', '  ;;']
            for pair in pairs:
                pair_files = pair['files']
                pair_name = pair['name']
                note = pair['note']
                if (not re.fullmatch(r'[A-Za-z0-9_-]+', pair_name)
                        or set(pair_files) != set(native_paths)
                        or not all(isinstance(value, str) and re.fullmatch(r'[a-f0-9]{64}', value)
                                   for value in pair_files.values())
                        or not isinstance(note, str) or not note
                        or any(ord(char) < 32 for char in note)):
                    raise ValueError('Invalid native firmware pair')
                selector = ':'.join(pair_files[path] for path in native_paths)
                if selector in seen or pair_name in names:
                    raise ValueError('Duplicate native firmware pair')
                seen.add(selector)
                names.add(pair_name)
                lines += [' ' + selector + ')',
                          '  firmware_native_variant=' + shlex.quote(pair_name),
                          '  echo ' + shlex.quote('Firmware NOTE: ' + note), '  ;;']
            lines += [' *)', '  firmware_bad=1', '  firmware_native_variant=unreviewed',
                      '  echo "Native firmware UNKNOWN: app-server=${native_app_sha:-UNREADABLE} navigation=${native_nav_sha:-UNREADABLE}" >&2',
                      '  ;;', ' esac',
                      ' echo "Native firmware: $firmware_native_variant"']
        if component_profiles:
            lines += [' ;;', ' esac']
        lines += [' ;;']
    lines += ["""*)
 firmware_bad=1
 echo "Firmware base unreviewed: layout=$layout kernel=${kernel_sha:-UNREADABLE} rootfs=${rootfs_sha:-UNREADABLE}" >&2
 ;;
esac
for startup in /root/etc/init.d/S50app /root/etc/init.d/S51hoslam /root/etc/init.d/S60wifi; do
 if ! test -e "$startup"; then
  firmware_bad=1
  echo "Firmware UNKNOWN: $startup missing" >&2
 fi
 if test "$startup" = /root/etc/init.d/S50app || test "$startup" = /root/etc/init.d/S60wifi; then
  if test -e "$startup"; then
   startup_sha=$(firmware_digest "$startup") || startup_sha=UNREADABLE
  else
   startup_sha=MISSING
  fi
  echo "Firmware INFO: $startup SHA256=$startup_sha (informational only)"
 fi
done
if test "$firmware_bad" = 0; then
 echo "Firmware recognized: $firmware_variant"
else
 echo "Unreviewed firmware: tools/full blocked, compatible persistent SSH remains allowed"
 if test "$profile" != ssh; then
  profile=ssh
  echo "Requested $requested_profile; installing SSH ONLY for investigation"
 fi
fi"""]
    return '\n'.join(lines)


def build(profile, key, base_url, name='Vacuum', telegram=False):
    if profile not in PROFILES or not re.fullmatch(r'[A-Za-z0-9_-]{1,40}', name):
        raise ValueError('Invalid profile or robot name')
    if telegram and profile != 'full':
        raise ValueError('Telegram requires full profile')
    if not re.fullmatch(r'http://[0-9.]+:[0-9]+(?:/[a-f0-9]{32})?',base_url):
        raise ValueError('Invalid server URL')
    hostname=re.sub(r'-+', '-', name.lower().replace('_','-')).strip('-')
    if not hostname:
        raise ValueError('Robot name must contain a letter or digit')
    files=files_for(profile,telegram)
    manifest={n:{'sha256':digest(d),'bytes':len(d),'mode':oct(m)} for n,(d,m) in files.items()}
    # Exact per-file checks before any installation; no device data in the bundle.
    sums=''.join(f'{v["sha256"]}  {n}\n' for n,v in sorted(manifest.items())).encode()
    files['SHA256SUMS']=(sums,0o600)
    archive=io.BytesIO()
    with tarfile.open(fileobj=archive,mode='w') as tar:
        for n,(data,mode) in sorted(files.items()):
            info=tarfile.TarInfo(n);info.size=len(data);info.mode=mode;info.mtime=0
            tar.addfile(info,io.BytesIO(data))
    bundle=gzip.compress(archive.getvalue(),mtime=0)
    substitutions={'REPORT_TOKEN':secrets.token_hex(16),'REPORT_SERVER':re.match(r'http://[0-9.]+:[0-9]+', base_url).group(),
        'PROFILE':profile,'PUBLIC_KEY':key,'SERVER_BASE':base_url,
        'BUNDLE_SHA':digest(bundle),'BUNDLE_KIB':str((len(bundle)+1023)//1024),
        'PAYLOAD_KIB':str(sum((len(d)+1023)//1024 for d,_ in files.values())+128),
        'STACK_KIB':str(sum((len(d)+1023)//1024 for n,(d,_) in files.items() if n.startswith('stack/'))+128),
        'ROBOT_NAME':name,'HOSTNAME':hostname,'INSTALLER_VERSION':package_version()}
    script=(ROBOT/'install.sh.in').read_text().replace('@@FIRMWARE_CHECKS@@', firmware_checks())
    diagnostic_hashes, diagnostic_paths = diagnostic_scripts()
    script = script.replace('@@DIAGNOSTIC_SCRIPT_HASHES@@', diagnostic_hashes)
    script = script.replace('@@DIAGNOSTIC_SCRIPT_PATHS@@', diagnostic_paths)
    hosts_script = (ROBOT/'vendor-hosts.sh').read_text()
    if 'ZIGMA_EMBEDDED_VENDOR_HOSTS' in hosts_script.splitlines():
        raise ValueError('Hosts script conflicts with embedding delimiter')
    script = script.replace('@@VENDOR_HOSTS_SCRIPT@@', hosts_script.rstrip('\n'))
    for k,v in substitutions.items():script=script.replace('@@'+k+'@@',shlex.quote(v))
    if '@@' in script:raise ValueError('Unresolved template marker')
    plan={'profile':profile,'telegram':telegram,'robot_name':name,'files':manifest,
          'bundle_bytes':len(bundle),'bundle_sha256':digest(bundle),
          'activation':'SSH immediately; full local mode requires activate start then accept',
          'vendor_binaries_distributed':False}
    return script.encode(),bundle,plan

def handler_for(assets, report_directory=None, report_scripts=()):
    tokens = set()
    for script in (*assets.values(), *report_scripts):
        match = re.search(rb'^report_token=([a-f0-9]{32})$', script, re.MULTILINE)
        if match:
            tokens.add('/install-report/' + match[1].decode())
    uploads = {}
    upload_lock = threading.Lock()

    class Handler(BaseHTTPRequestHandler):
        def report_reply(self, code):
            self.send_response(code)
            self.send_header('Content-Length', '0')
            self.send_header('Cache-Control', 'no-store')
            self.end_headers()

        def receive_report_get(self):
            path = self.path.split('/')
            prefix = '/'.join(path[:3])
            if prefix not in tokens or report_directory is None:
                self.send_error(404); return
            action = path[3] if len(path) > 3 else ''
            with upload_lock:
                if action == 'begin' and len(path) == 6:
                    size, expected_hash = path[4:]
                    if not re.fullmatch(r'[0-9]{1,7}', size) or not 0 < int(size) <= 2 * 1024 * 1024 or not re.fullmatch(r'[0-9a-f]{64}', expected_hash):
                        self.report_reply(400); return
                    uploads[prefix] = {'size': int(size), 'sha256': expected_hash, 'data': bytearray(), 'next': 0}
                    self.report_reply(200); return
                state = uploads.get(prefix)
                if state is None:
                    self.report_reply(409); return
                if action == 'piece' and len(path) == 6:
                    index, hex_data = path[4:]
                    if not re.fullmatch(r'[0-9]{1,5}', index) or int(index) != state['next'] or not re.fullmatch(r'(?:[0-9a-f]{2}){1,1024}', hex_data):
                        self.report_reply(400); return
                    data = bytes.fromhex(hex_data)
                    if len(state['data']) + len(data) > state['size']:
                        self.report_reply(413); return
                    state['data'].extend(data)
                    state['next'] += 1
                    self.report_reply(200); return
                if action == 'end' and len(path) == 4:
                    data = bytes(state['data'])
                    if len(data) != state['size'] or digest(data) != state['sha256']:
                        self.report_reply(409); return
                    try:
                        destination = Path(report_directory) / ('robot-install-' + secrets.token_hex(8) + '.log')
                        with destination.open('xb') as output:
                            destination.chmod(0o600)
                            output.write(data)
                    except OSError:
                        self.report_reply(500); return
                    del uploads[prefix]
                    status = re.search(rb'ZIGMA_INSTALL_EXIT_CODE=([0-9]{1,3})\n$', data)
                    print('Robot installer output saved:', destination, 'exit code:',
                          status[1].decode() if status else 'unknown', flush=True)
                    self.report_reply(200); return
                self.report_reply(400)

        def do_POST(self):
            if self.path not in tokens or report_directory is None:
                self.send_error(404); return
            length = self.headers.get('Content-Length', '')
            if self.headers.get('Transfer-Encoding') or not re.fullmatch(r'[0-9]{1,10}', length):
                self.send_error(400); return
            length = int(length)
            if not 0 < length <= 2 * 1024 * 1024:
                self.send_error(413); return
            self.connection.settimeout(10)
            try:
                data = self.rfile.read(length)
                if len(data) != length:
                    self.send_error(400); return
                # Unique private files; never use client-controlled paths or print raw output.
                path = Path(report_directory) / ('robot-install-' + secrets.token_hex(8) + '.log')
                with path.open('xb') as output:
                    path.chmod(0o600)
                    output.write(data)
            except OSError:
                self.send_error(500); return
            status = re.search(rb'ZIGMA_INSTALL_EXIT_CODE=([0-9]{1,3})\n$', data)
            code = status[1].decode() if status else 'unknown'
            print('Robot installer output saved:', path, 'exit code:', code, flush=True)
            self.send_response(200)
            self.send_header('Content-Length', '0')
            self.end_headers()

        def do_GET(self):
            if self.path.startswith('/install-report/'):
                self.receive_report_get(); return
            content=assets.get(self.path)
            if content is None:self.send_error(404);return
            self.send_response(200);self.send_header('Content-Length',str(len(content)))
            self.send_header('Content-Type','application/octet-stream')
            self.send_header('Cache-Control','no-store');self.end_headers();self.wfile.write(content)
        def log_message(self,format,*args):
            # Log asset names only; never reflect arbitrary request contents.
            path = getattr(self, 'path', '')
            asset = ('install-report' if any(path == token or path.startswith(token+'/') for token in tokens) else
                     path.rsplit('/', 1)[-1] if path in assets else 'rejected')
            print('Installer request:', self.client_address[0],
                  getattr(self, 'command', None) or 'invalid', asset,
                  'TLS' if isinstance(self.connection, ssl.SSLSocket) else 'HTTP', flush=True)
    return Handler

def session_tls(directory, host):
    """Ephemeral local TLS compatibility for the original WeBack downloader."""
    cert, key = directory/'server-cert.pem', directory/'server-key.pem'
    # Reserve private files before openssl writes them, independent of caller umask.
    for path in (cert, key):
        with path.open('xb'):
            path.chmod(0o600)
    subprocess.run(['openssl', 'req', '-x509', '-newkey', 'rsa:2048', '-nodes',
                    '-keyout', str(key), '-out', str(cert), '-days', '2',
                    '-subj', '/CN=Zigma local installer', '-addext', f'subjectAltName=IP:{host}'],
                   check=True, capture_output=True)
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
            if request.recv(1, socket.MSG_PEEK) == b'\x16':
                with self.tls_context.wrap_socket(request, server_side=True) as secure:
                    self.RequestHandlerClass(secure, client_address, self)
            else:
                self.RequestHandlerClass(request, client_address, self)
        except (OSError, ssl.SSLError):
            print('Installer connection:', client_address[0], 'closed or handshake failed', flush=True)


def usable_host(value):
    ip = ipaddress.IPv4Address(value)
    if ip.is_unspecified or ip.is_multicast or ip.is_loopback or ip.is_link_local or ip.is_reserved:
        raise ValueError('Use a unicast LAN IPv4 address reachable by the robot')
    return str(ip)

def discover_hosts():
    """Read local Linux interface state; no outbound connection or route guess."""
    try:
        result = subprocess.run(['ip', '-j', '-4', 'address', 'show', 'up'],
                                capture_output=True, text=True, check=True, timeout=5)
        interfaces = json.loads(result.stdout)
    except (OSError, subprocess.SubprocessError, ValueError) as exc:
        raise ValueError('Cannot detect local IPv4 addresses (requires Linux iproute2). '
                         'Specify --host with the computer address reachable by the robot.') from exc
    candidates = set()
    for interface in interfaces:
        flags = interface.get('flags', [])
        if 'UP' not in flags or 'LOOPBACK' in flags or interface.get('operstate') == 'DOWN':
            continue
        for address in interface.get('addr_info', []):
            if address.get('family') != 'inet' or address.get('scope') != 'global':
                continue
            try:
                host = usable_host(address['local'])
            except (KeyError, ValueError):
                continue
            candidates.add((interface['ifname'], host, address['prefixlen']))
    return sorted(candidates)

def select_host(explicit=None):
    if explicit is not None:
        host = usable_host(explicit)
        print(f'Server address: {host} (explicit --host selection).')
        return host
    candidates = discover_hosts()
    if not candidates:
        raise ValueError('No usable IPv4 address found on an active interface. '
                         'Connect to the robot’s destination network or specify --host.')
    if len(candidates) != 1:
        choices = '\n'.join(f'  {name}: {host}/{prefix}  (--host {host})'
                            for name, host, prefix in candidates)
        raise ValueError('Multiple active interface/address candidates found:\n' + choices +
                         '\nSpecify --host for the network the robot will join after pairing. '
                         'The server must remain reachable there; do not select the robot AP '
                         'or a VPN/container network unless the robot can reach that address.')
    name, host, prefix = candidates[0]
    print(f'Server address: {host} ({name}, {host}/{prefix}); '
          'automatically selected because it is the only usable active IPv4 address.')
    print('The robot must be able to reach this address after joining its destination Wi-Fi.')
    return host

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--profile',choices=PROFILES,default='ssh')
    p.add_argument('--pubkey',required=True,type=Path)
    p.add_argument('--host',help='Server LAN IPv4; auto-detected when exactly one active address is available')
    p.add_argument('--port',type=int,default=8000)
    p.add_argument('--name',default='Vacuum')
    p.add_argument('--telegram',action='store_true')
    p.add_argument('--output',required=True,type=Path,help='New private output directory')
    p.add_argument('--serve',action='store_true',help='Serve only this generated bundle')
    a=p.parse_args()
    try:
        ip=select_host(a.host)
        if not 1<=a.port<=65535:raise ValueError('Invalid listener port')
        base=f'http://{ip}:{a.port}'
        script,bundle,plan=build(a.profile,public_key(a.pubkey),base,a.name,a.telegram)
        a.output.mkdir(mode=0o700,parents=False,exist_ok=False)
        for name,data in [('install.sh',script),('bundle.tar.gz',bundle),('plan.json',(json.dumps(plan,indent=2)+'\n').encode())]:
            path=a.output/name;path.write_bytes(data);path.chmod(0o600)
        subprocess.run(['sh','-n',str(a.output/'install.sh')],check=True)
        print(json.dumps({k:v for k,v in plan.items() if k!='files'},indent=2))
        print('script_url:',base+'/install.sh')
        print('script_md5:',hashlib.md5(script).hexdigest())
        if a.serve:
            context = session_tls(a.output, str(ip))
            with InstallerServer((str(ip),a.port),handler_for({'/install.sh':script,'/bundle.tar.gz':bundle}, a.output), context) as server:
                print('Serving two allowlisted files over HTTP and legacy TLS. Stop with Ctrl+C after verifying SSH.',flush=True)
                try:server.serve_forever()
                except KeyboardInterrupt:pass
    except (OSError,ValueError,subprocess.CalledProcessError) as exc:p.error(str(exc))
if __name__=='__main__':
    from console_output import configure_output
    configure_output()
    main()
