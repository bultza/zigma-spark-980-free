# Optional external registration (experimental)

The installation wizard asks **Use the external registration server? [y/N]**, default **No**, before pairing. Try Yes on a new attempt if the initial phase failed, after checking whether SSH already works. The normal choice retains the loopback Register_Url. Yes uses:

`https://www.bultza.com/free-sigma/installer.php/register/<random-installation-id>`

The wizard checks `/health` over verified HTTPS before switching Wi-Fi or sending pairing. This confirms PC connectivity, not acceptance by the robot's CA store. No automatic pairing retry occurs. The script and bundle remain on the PC; SSH keys stay local. The existing SSH-first, backup, full-install and activation flow remains in place. The former external script-upload/session tool is replaced by this registration-only service.

## Response and limits

Every request reaching `/register` or `/register/<32-lowercase-hex-id>` gets HTTP 200 with the same configured response, regardless of method, query parameters, body or JSON validity:

```json
{
  "Request_Result": "success",
  "Cert_Changed": "true",
  "Certificate_Pem": "<configured cloud client certificate PEM>",
  "Private_Key": "<matching cloud client private key PEM>",
  "End_Point": "<configured cloud endpoint>",
  "Region_Info": "<configured region>"
}
```

This intentionally exposes the configured cloud credentials to callers and can overwrite the robot's vendor cloud credentials/configuration. Use only a credential set its owner has explicitly authorized for this purpose. These are not SSH or HTTPS server keys. Do not mix a key and a certificate from different devices.

Known clients treat registration separately from script download. A success response **does not establish that SSH installation will follow**, and old/revoked cloud credentials may fail subsequent cloud authentication. This is an opt-in diagnostic experiment for unknown clients, not a confirmed issue #43 fix. Public traffic can also fabricate these requests; statistics are not proof of users or installations.

## Deploy

Requires PHP 8.1+, the **SQLite3 extension**, TLS 1.2 support and `PATH_INFO` routing. Deploy only `installer.php` at the URL above. Configure:

```text
ZIGMA_REGISTER_DIR=/absolute/private/path/zigma-register
```

Create this directory outside **all** web document roots, owned by PHP, mode 0700. Put `response.json` there, mode 0600, containing the four configured fields `Certificate_Pem`, `Private_Key`, `End_Point`, `Region_Info`. The authorized recovered credential file is prepared separately in the private project; no real keys are committed here. PHP creates `requests.sqlite` with restrictive permissions in the same directory. Back up these files separately from the public code.

Apache needs `AcceptPathInfo On`. For nginx/PHP-FPM configure `fastcgi_split_path_info`, `PATH_INFO` and the real script filename. Do not redirect these endpoints or apply browser-only challenges/caching. Avoid recording request bodies, URL installation IDs or source addresses in hosting/access logs if retaining them is not intended. PHP itself does not store raw bodies or source IPs.

`/health` returns the service name and protocol version, without credentials or statistics. Missing configuration/storage or SQLite support makes health fail. A configured registration response remains available if a database write fails; PHP emits a generic error log message, without request data. Unknown paths return 404. Hosting-layer failures or request-size limits can still prevent a response.

## Statistics

SQLite stores UTC time, random installation ID (if supplied), HTTP method, bounded body byte count, truncation flag, JSON-object validity and allowlisted firmware version / thing type (max 80 simple characters). No raw JSON, Wi-Fi credentials, account IDs, device identifiers or source IPs are stored. Bodies over 16 KiB are marked truncated and their fields are not parsed. The wizard discloses this collection before the opt-in.

```sql
SELECT COUNT(*) AS requests,
       COUNT(DISTINCT session_id) AS installation_attempts
FROM requests;

SELECT firmware_version, thing_type, COUNT(*) AS requests
FROM requests GROUP BY firmware_version, thing_type;
```

Repeated requests with the same installation ID count as one attempt. A restarted wizard creates a new ID; neither count measures unique people or successful installations. Calls without an ID count only as requests. No public statistics endpoint is exposed; query the database on the server. Retention is controlled by its operator, for example deleting rows older than 90 days:

```sql
DELETE FROM requests WHERE received_at < strftime('%Y-%m-%dT%H:%M:%SZ', 'now', '-90 days');
```

## Local verification

```sh
php -l installer-external-server/installer.php
python3 installer-external-server/test_server.py --php /path/to/php
python3 -m unittest discover -s installer/tests -p test_external_registration.py
```

Tests use temporary synthetic credentials and localhost, without contacting robots, bultza.com or the vendor cloud. They verify fixed responses, malformed/large inputs, retries, concurrent requests, SQLite contents/privacy, configuration errors and the wizard's default/opt-in behavior.
