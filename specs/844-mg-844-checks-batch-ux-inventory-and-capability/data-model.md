# Data model: Checks batch: UX inventory and capability (MG-844)

- **Live enumeration** (input, JSON written by `ux_inventory`): platform, qt_version, dialog_discovery, window, menus,
  actions, docks, controls, local_shortcuts, dialogs. Three runs merged: first run wins; dialogs of later runs added
  when neither identical nor same name+entry.
- **Inventory** (output `docs/lab/engineering/rounds/round3/ux/inventory.json`, key order as the Python build):
  schema_version, generator, platform, qt_version, dialog_discovery, window, menus, actions, docks, dialogs, controls,
  local_shortcuts, shortcuts, gaps, counts. Ids: `menu:`, `action:`, `dock:`, `control:<owner>/<key>`, `dialog:`,
  `shortcut:<owner>/<sequence>`.
- **GUI item** (ux-gui-inventory): objectName, kind (action, dock, control, control-family, window), files.
- **Capability row**: object, kind, current, workspace, level, path, steps, notes, line.
- **Catalogue item** (ia-catalogue): id, kind, shells, users, frequency, task, primary, current, home{type,target,
  reason}, panels_group, keys, help, moved_by, covers, reachable_today.
- **Planted case**: name, files of a temporary root, expected exit code and expected line.
- **Parity case** (tests/repo_check/parity/r6-268.json): case, old/new {exit, defects, defects_digest (first 16 hex of
  sha256 of the sorted defect lines)}.
