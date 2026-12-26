# Web interface

## Local API documentation

The robot serves `api.html` at `/api` and `/api/`, and `openapi.json` at
`/api/openapi.json`. These fixed documentation files are readable without the
robot access password. Data and command routes still require the Bearer header.
Keep the page and schema aligned with the implemented routes, especially the
`area_clean_max` capability and the absence of persistent named areas.

## Interface languages

English, Spanish, German and Russian are installed with the interface. The robot lists
language files in its web directory at runtime. To add French, copy a regular
JSON file named `lang-fr.json` to `/root/zigma-free/src/` over SSH, then reload
the web page. The Language selector in Settings shows the new language
automatically. No manifest edit, package rebuild or robot update is needed.

The filename must be `lang-xx.json`, with a two-letter lowercase language code.
Use the keys in `lang-en.json` and translate only the values. Missing keys fall
back to English; if English also lacks a key, the key is displayed. An explicit
empty value is allowed for suffixes. Keep placeholders such as `{0}` and the
HTML markup in translated values. Preserve command identifiers and other
machine-readable terms. Install the file atomically (copy to a temporary name,
then rename it) so the browser cannot read a partially written dictionary.

The browser stores its choice locally and reloads the interface when it
changes. Updates replace the four built-in packs and leave additional
`lang-xx.json` files in the robot's web directory untouched. A fresh
installation has only the built-in packs.

`lang-sources.json` maps English text in the initial HTML to dictionary keys.
Dynamic messages in `app.js` and `nor.js` use `t(key)` or `tf(key, ...values)`.
The initial German values came from the text changes in PR #44; its application
logic was not incorporated. The Spanish pack is maintained separately.

Web password recovery is also available in the physically activated pairing portal.
Open the robot setup network and use **Web password** to enter and repeat a new
password (12–128 printable ASCII characters without spaces); the old password is
not required there. Save it before changing Wi-Fi. The running web agent reloads
the credential for each authenticated request, so previous passwords and web
sessions immediately lose access. Cancelling Wi-Fi setup does not undo a saved
password. Existing SSH keys remain unchanged. The network service uses
`/root/zigma-free/data/access.token` by default; `--web-access-key` overrides this
path for installations using a different data directory.

Local regression tests: `make -C src/robot test-pairing-password`.
