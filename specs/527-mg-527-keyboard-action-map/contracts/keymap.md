# Contract: keyboard action map (GUI layer)

- `KeyActionMap(QMainWindow*)` discovers top-level menus and submenus (access keys from `&`), every QAction in them (window scope, critical) and every QShortcut or QAction with a shortcut inside a QDockWidget (panel scope, id from property `mgKeyId`, else `<dock>/<portable key>`).
- `assign(id, key)` returns `{ok, reason}`; reasons: `unknown command`, `reserved key <k>`, `<k> is already used by <label> (<scope>)`, `<k> opens the <menu> menu`. On refusal nothing changes.
- `clear(id)` always succeeds for a known id. `resetAll()` restores defaults.
- `load(QSettings&)` returns `id: reason` strings for skipped entries; `save(QSettings&)` writes only entries whose key differs from the default and removes the others.
- `findConflicts(bindings, accessKeys)` is a free function with deterministic order (by key, then id).
- Dialog `KeyboardShortcutsDialog` (object name `keyboardShortcutsDialog`): table `keymapTable` (Command, Scope, Shortcut, Keyboard path), `keymapEditor` (QKeySequenceEdit), buttons `keymapAssign`, `keymapClear`, `keymapReset`, status label `keymapStatus`.
