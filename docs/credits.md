# About credits

`src/web/credits.json` is the release's starting roster. On a robot, About reads
`/root/zigma-free/data/credits.json` if that file exists, otherwise the bundled
`/root/zigma-free/src/credits.json`. To change the roster by hand, copy the
bundled file to the data path and edit that copy. The data copy survives updates
and is not compared with a release hash. The bundled copy is part of the normal
release package integrity checks; only the editable data copy takes precedence.
No robot access is needed to edit the source roster for a future release.

The JSON must contain `version: 1` and three arrays of GitHub usernames:
`code`, `firmware`, and `issues`. Entries must be valid GitHub usernames,
case-insensitively unique within each array, and each array is limited to 64
names. The agent rejects duplicate JSON keys, malformed data, symlinks, and files
larger than 16 KiB. An invalid data copy produces an error in About so it can
be corrected; it is never evaluated as HTML or JavaScript.

## Attribution checked on 20 December 2026

- **Code:** `DoerakkerHA` and `isabekov` appear as authors of merged changes in
  the public Git history. Open pull requests by `isabekov` were not counted as
  merged work.
- **Firmware or firmware data:** `nahmanides` (#1, Puron), `BjornSlip` (#6,
  Zigma), `RomanZw` (#3, #8 and #16, Puron/RoboJet), `hijmekarels-png` (#4,
  Zigma), `SoiledBrush` (#9, OKAMI), `achrneu-dot` (#10, Zigma), and `dedmamn`
  (#15, OKAMI) are linked to received variant images in the private archive.
  `Forfoxy` (#12) shared ABIR X8 firmware data in a public issue comment.
  The label covers both complete images and useful firmware data; it does not
  claim that every person supplied a complete NOR image.
- **Issues:** All 32 public issues were reviewed, including closed issues. The
  `issues` list contains their 23 distinct authors. This category thanks people
  for reports and collaboration without implying that every reporter supplied
  firmware. A GitHub issue alone does not establish a dump contribution.

Issue references: <https://github.com/bultza/zigma-spark-980-free/issues>.
