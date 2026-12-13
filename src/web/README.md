# Interface languages

English is the base language. The browser stores its language choice locally;
changing it in Settings reloads the interface. A missing translation
uses the English value. An explicit empty string is allowed for suffixes. A key absent from the English dictionary displays the
key itself.

Each language is one independent `lang-xx.json` file, where `xx` is a lowercase
two letter code. To add a language, create that file with the same keys as
`lang-en.json` and add its code and display name to `lang-manifest.json`.
Missing keys may be left out while a translation is in progress. Keep
placeholders such as `{0}` in translated values. The package builder, installer,
updater and robot web server accept these files without another source change.

`lang-sources.json` maps English text in the initial HTML to dictionary keys.
Dynamic messages in `app.js` and `nor.js` use `t(key)` or `tf(key, ...values)`.
The initial German values were extracted from the text changes in PR #44; its
application logic was not incorporated. The Spanish pack is maintained separately.
