# Web interface

## Map layout while editing

On desktop, the base map panel aligns with **Next routine**. Opening zone,
area, room or floor-switching controls extends the panel downward without
reducing the canvas height. Expanding manual control in the right column still
increases the map height. Mobile keeps its compact canvas and allows controls
to wrap. The no-go editor uses a compact desktop row with an accessible
restriction selector and a **Save** action.
Area cleaning shares that compact layout with **+ Add** and **Clean** actions;
the clean button shows the area count for multiple rectangles and retains its
full accessible label and tooltip.

The map has a distance scale in metres when **Area unit** is m² and in feet
when it is ft². It follows zoom and the reported raster resolution, including
the sampling step of detailed previews. A one-unit reference is preferred;
extreme zoom uses a readable 1/2/5 interval. Legacy native 5-cm map frames use
their known grid size; unknown units have no scale. Live LIDAR uses its metre
coordinate frame and shows imperial rings when feet are selected. The
view captions distinguish the live navigation output from the saved detailed
occupancy; availability, relocation, read-only and demo notices remain visible.

**Detailed Map** and saved-map previews retain one pixel per native cell
(`preview_step: 1`), with no 400-pixel downsampling or averaging. They use
a neutral gray palette in both themes: transparent unobserved cells and a
continuous, higher-contrast gradient from occupied to free space. Detailed-map
colors are independent of the normal map's palette.
Switching themes recolours cached pixels locally. Native format/dimension
validation remains in place; demand-driven preview transfers allow the full
supported raster rather than truncating it at the previous response limit.
When native metadata proves alignment, normal and detailed views use the same
viewport and physical zoom, so larger unobserved saved-grid margins do not
shrink the home. Standalone saved maps retain their own fitted frame.

The selector lists **Live Map**, **Detailed Map** and **Live Lidar**, in that
order. Switching between the two map views preserves the physical zoom and
centre, plus the active tool and draft when the same control frame remains
aligned. Rooms, individual cleaning plans, splitting/merging/renaming, areas,
no-go zones, virtual walls and go-to share the live map's coordinates and
capability checks. Unaligned saved previews remain read-only.

The detailed raster is loaded once per active-map/restoration context and
reused across view switches and polling. A map change, reset or restoration
invalidates it; reloading the page also obtains a new saved snapshot. Position,
path, zones and rooms still use the usual live updates. Thus saved occupancy
can lag changes being reported by navigation; the detailed caption says so.

## Local API documentation

The robot serves `api.html` at `/api` and `/api/`, and `openapi.json` at
`/api/openapi.json`. These fixed documentation files are readable without the
robot access password. Data and command routes still require the Bearer header.
Keep the page and schema aligned with the implemented routes, especially the
`area_clean_max` capability and the absence of persistent named areas.

## Interface languages

The source includes English, Spanish, German, Polish and Russian. All language
files are included automatically in new packages, without release-specific
exclusions. The published v1.2.1 omitted Polish for legacy updater compatibility;
it is included from v1.2.2 onward. New packages require the updater installed by
v1.2.1. The robot lists
language files in its web directory at runtime. To add French, copy a regular
JSON file named `lang-fr.json` to `/root/zigma-free/src/` over SSH, then reload
the web page. The Language selector in Settings shows the new language
automatically. No manifest edit, package rebuild or robot update is needed.
Language files added to this repository with the same filename pattern are
included automatically in subsequent deployment packages and updates.

The filename must be `lang-xx.json`, with a two-letter lowercase language code.
Use the keys in `lang-en.json` and translate only the values. Missing keys fall
back to English; if English also lacks a key, the key is displayed. An explicit
empty value is allowed for suffixes. Keep placeholders such as `{0}` and the
HTML markup in translated values. Preserve command identifiers and other
machine-readable terms. Install the file atomically (copy to a temporary name,
then rename it) so the browser cannot read a partially written dictionary.

The browser stores its choice locally and reloads the interface when it
changes. Updates replace the five built-in packs and leave additional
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

### Maintaining contributor credits

`credits.json` keeps the About page credits in the `code`, `firmware` and `issues` arrays. A person may appear in more than one group; retain previous names and avoid case-insensitive duplicates within a group. Firmware credits include shared dumps and diagnostic firmware data.

`last_reviewed_at` is an ISO 8601 UTC timestamp through which GitHub contributions have been reviewed. For the next update, review issues and pull requests **updated at or after** that timestamp, including new comments, reviews and reopened older discussions. Use the review start time as the next cutoff so changes arriving during the review are picked up next time. Advance the timestamp only after completing the review; it is a review cutoff, not the package build date. The initial dated review covered the full issue and pull request history.

## Room names and experimental clearing

Room names are Zigma Free labels saved on the robot through `PUT /api/rooms/label`.
Empty labels restore the default. Within the current map, names are associated only
with room numbers. Geometry, room signature, dimensions and split/merge operations
do not reset names for numbers that remain present. Only names whose numbers
disappear are removed (and do not return if those numbers are reused later).
Changing or restoring a map resets all names. No name migration is attempted.

`room_clear` is separate from split/merge/clean. Its experimental button is shown
only when `/api/rooms` advertises `clear_available`: currently the exact Zigma
Issue04 app/navigation pair (also used by the documented FW4.5.56/Issue34 cases).
Original Caccamora/Ciccio, UART, Puron, RoboJet and X-Style are not enabled for
clearing by analogy. Their native clear handlers still require direct review.
The server requires an idle robot, current map context and `confirm:true`.
An uncertain attempt is persisted before dispatch to prevent duplicate retries.
It remains `clear_unconfirmed` until a later layout change; even `clear_changed`
is not a claim that the result survives reboot. The browser asks for confirmation.
No map reset or binary map-file editing is used to emulate deleting rooms.


## Manual room cleaning

Select one or more rooms on the map, then choose 1–3 passes independently for
each selected room. Each room also has a power selector: **Saved**, **1 · Quiet**,
**2 · Normal** or **3 · Strong**. Saved omits `fan_power` from that room's request
and keeps its native policy; when known, the UI shows that policy beside Saved.
Explicit power changes remain saved on the robot. Up to 16 selected rooms are
sent together through the existing `room_clean` command, each with its own
`times` and optional `fan_power`. Unselected rooms are not included.
Selected rooms appear in cleaning order, with numbered positions, a drag handle
and up/down buttons for touch or keyboard use. Moving a room keeps its passes
and power. Map labels follow the same sequence. This order applies only to the
current request; it does not overwrite the robot's saved native `clean_order`.

Power controls require `power_available`. If support disappears after an
explicit choice, cleaning is blocked until that choice is reset to Saved or
the selection is cleared. Map/layout changes clear the draft; unchanged polling
preserves controls and focus. A bounded list keeps all selected rooms accessible
without growing the panel indefinitely. The existing split/merge/rename actions
and typed map-restoration confirmations are unchanged.

Room schedules
--------------

In **New schedule**, **Full clean by rooms** cleans every current room. Each
room shows its current name and numeric ID, with 0–3 passes and optional native
power (1 Quiet, 2 Normal, 3 Strong). Defaults are one pass and the saved native
power. Set passes to **0** to skip a room; its power is not changed. The UI
requires at least one included room, and an empty runtime plan never dispatches
a cleaning command. Changing power persists that setting on the robot. Firmware without
per-room power can still schedule passes; its power controls are disabled.
The list has its own bounded scroll area, with compact desktop rows and a
sticky save/cancel footer on small screens. All 16 supported rooms remain
editable without making the dialog grow with the number of rooms.
The existing **Full clean** action and its global fan setting are unchanged.

Move rooms with the drag handles or up/down buttons to save an independent
cleaning order for each schedule. Editing, enabling or renaming a schedule
preserves its order and per-room settings; skipped rooms remain excluded.

The `clean_rooms` schedule stores `room_map_id`, `room_overrides` and optional
`room_order` (numeric IDs), not room names or geometry. At execution the agent builds a
single `room_clean` request from the current rooms and current map context.
New rooms get defaults and are appended after explicitly ordered rooms. Older
schedules without an order use the current reported order. A missing ordered
or custom room ID, different map, pending room
edit, unsupported explicit power, unavailable rooms, or more than 16 rooms
skips the whole run. Edit the schedule to review/reset settings; there is no
partial clean, fallback to global cleaning, or automatic retry that day.
An idle/docked robot without errors needs a fresh report or a recent cache
with an active local link, matching the interactive rooms API. Cron calls the
agent for this action so these checks and the daily duplicate guard apply.

## Floor-switching shortcuts

The home map has a **Switch floor** disclosure at the bottom, closed by default.
Under **Settings → General**, **Enable floor switching** is marked
**Experimental** and is disabled by default. It controls the shortcut on both
the home page and **Saved maps**: when off, neither page shows it or loads its
shortcut data. The choice is saved on the robot and applies across browsers;
enabling it does not restore a map. Both locations share selection and
pending-operation state and use the existing typed restoration confirmation.
The API keeps the historical `show_floor_switch_home` name for compatibility;
it now gates both locations. Previously saved explicit `true` choices stay
enabled, while an absent setting defaults to `false`.

## Automatic restoration backups

Restoring a map protects the native files that may be replaced (all native
slots on the legacy clear-all-on-import profile). New automatic restoration
backups have kind `restoration_backup`, distinct from `reset_backup` created
before clearing maps. The library reuses a byte-identical verified restoration
backup of the same native slot and retains at most two eligible live, verified
restoration backups per slot: the current bytes and the newest other revision.
A selected restoration source is protected until native completion. The new
backup must be durably published and verified before older eligible backups
are removed; a full library or failed publication can still block restoration
without removing earlier backups to make room. Manual master copies, deletion
backups, legacy reset backups of unknown origin, trashed and unverifiable
copies are never automatically pruned. Backups are visible separately in
Saved maps. No migration or retroactive deletion is performed.
