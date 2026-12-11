# External registration: simple FTP hosting

This experimental responder needs only **two prepared PHP files** uploaded to the website. No database, environment variables, SSH, cron, writable storage, `.htaccess` or URL rewriting is required. Requests are not recorded by this code; ordinary hosting access logs may still exist.

## Upload to HostPapa

1. Use the prepared `installer.php` and `health.php` files supplied separately. The repository's `installer.php` is an unconfigured template and returns 503 until prepared.
2. In FTP, open the document root serving **www.bultza.com** (commonly `public_html`; your FTP account may already start there). Create `free-sigma`.
3. Upload both files into it. They must be alongside each other. Do not upload the JSON credential source, Python scripts, tests or backup copies.
4. Open **https://www.bultza.com/free-sigma/health.php**. Expected:

   ```json
   {"service":"zigma-external-register","protocol":1,"experimental":true}
   ```

5. The wizard can then use **https://www.bultza.com/free-sigma/installer.php** as Register_Url. This plain filename does not require PATH_INFO support. The local script download is unchanged.

PHP 8.x is sufficient (no optional extension required). Normal hosting permissions are directory 755 and PHP files 644; leave working FTP defaults in place and never use 777. The PHP worker only needs to read the files. HTTPS must cover www.bultza.com. The previous direct checks already succeeded with TLS 1.2/1.3 and a valid certificate; that does not prove robot trust-store compatibility.

If PHP needs changing, HostPapa documents **Dashboard → cPanel → Software → Select PHP Version**: https://www.hostpapa.com/knowledgebase/how-to-change-php-version-cpanel/. With FTP-only access, ask the account administrator/support if PHP is not enabled. No PHP change is necessary if health.php returns the expected JSON.

404: check the document root and filenames. 503 with “Upload the prepared…”: upload the configured copy, not the repository template. 500: consult the hosting error log/support. If PHP source is displayed/downloaded, remove these files and ask hosting support to enable PHP before uploading credentials again. Browser challenges/password protection on this folder prevent the robot from accessing it.

## Behavior and limits

Every call to installer.php receives a fixed JSON response with Request_Result="success", Cert_Changed="true", Certificate_Pem, Private_Key, End_Point and Region_Info. Empty, malformed and unexpected bodies are ignored. health.php returns only service status. The previous /health route is retained for compatibility if the host supports PATH_INFO, but new installers do not depend on it.

The configured credentials are intentionally exposed to registration callers, with the owner's explicit authorization. They are cloud client credentials, not SSH or HTTPS server keys. Robots may overwrite vendor cloud configuration with them. Known clients handle registration separately from script download: this remains an experiment, not a proven issue #43 fix or proof that SSH will start. No outbound cloud connection is made by PHP.

The wizard asks Yes/No, default No, and checks health.php before pairing when Yes is selected. There are no statistics or installation IDs in requests now. SSH keys and the SSH script remain on the PC.

## Prepare upload files locally

The project already has a separately prepared copy with the authorized Ciccio credentials. To regenerate from an authorized JSON response:

```sh
python3 installer-external-server/prepare_upload.py --response /private/response.json --output /private/new-upload-folder
```

This produces installer.php with embedded configuration plus health.php. Base64 embedding is encoding, not secrecy. Keep generated copies outside the public repository. FTP upload is manual; the helper never contacts hosting or robots.

## Local tests

```sh
python3 installer-external-server/test_server.py --php /path/to/php
```

Uses synthetic credentials, no environment configuration or SQLite, and verifies health, fixed responses, malformed inputs, methods and absence of generated storage.
