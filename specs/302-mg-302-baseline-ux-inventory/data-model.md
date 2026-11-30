# Data model: MG-302 Baseline UX inventory

## Inventory (docs/round3/ux/inventory.json)
Top-level keys (sorted output, 2-space indent, UTF-8, LF):
- `schema_version` (1), `generator` ("ux_inventory + scripts/ux_inventory.py"), `platform` (QPA name used for the structural run), `window` {`objectName`, `title`, `accessibleName`, `central`: [ids]}.
- `menus`: [{`id` "menu:<Title>", `title`, `actions`: [action ids]}] in menu-bar order.
- `actions`: [{`id` "action:<objectName>", `menu`, `text`, `objectName`, `shortcut` (portable), `shortcut_native`, `mnemonic` (letter or ""), `checkable`, `status_tip`, `shows_dock` (dock id or "")}].
- `docks`: [{`id` "dock:<objectName>", `title`, `objectName`, `area` (left/right/top/bottom), `tab_group` (sorted ids of docks tabified with it), `visible`, `raised` (front tab), `panel_type` (class name), `menu_action` ("" if none), `controls`: [control ids]}].
- `controls`: [{`id` "control:<owner>/<key>", `owner`, `type` (class), `text`, `accessible_name`, `has_object_name`, `has_accessible_name`, `enabled`}].
- `shortcuts`: [{`sequence`, `ids`: [...]}] including widget-local `QAction`/`QShortcut`.
- `dialogs`: [{`id` "dialog:<name>", `kind` ("live" | "source-scan"), `class`, `title`, `entry` (action/control/dock id or "startup"/"close"), `file` (source-scan only, repo-relative), `controls`: [...] (live only)}].
- `gaps`: {`docks_without_menu_action`, `actions_without_shortcut`, `controls_without_accessible_name`, `controls_without_object_name`, `duplicate_shortcuts`, `modal_dialog_sites`} lists of ids.
- `counts`: {menus, actions, docks, controls, dialogs}.

Validation: ids unique; every referenced id exists; no string contains a drive-letter path, `\Users\`, or the temp directory.

## Screenshot manifest (screenshots/manifest.json)
[{`file`, `label` "actual", `method` "QWidget::grab() of the live widget, window not shown", `platform`, `theme`, `subject` (window or dock id), `width`, `height`, `bytes`, `sha256`, `location` ("docs/round3/ux/screenshots" | ".autonomy/evidence/MG-302/screenshots")}]

## Review (baseline-review.md)
Hand-written; references are backticked ids with a known prefix; checked by `ux_inventory.py check`.
