# Data model: MG-527

- KeyBinding: id (unique; action objectName or panel `mgKeyId`), label, scope (`window` | `panel:<dock>`), defaultKey, key, critical, accessPath, target (QAction/QShortcut). Invariant: no two bindings with the same non-empty key in overlapping scopes.
- AccessKey: scope (`menubar` or menu title path such as `View/Panels`), id (menu or action), key (one upper-case character).
- KeyConflict: kind (duplicate-key, shadows-menu-access-key, duplicate-menubar-access-key, duplicate-menu-access-key), key, ids, reason.
- Override store: QSettings group `keymap/`, key = binding id, value = PortableText (empty string = deliberately unbound). Load validation order: unknown id, unparsable text, reserved, conflict; failures are skipped with a reason.
- Lifecycle: defaults captured at discovery; assign/clear/reset change `key` and the QAction/QShortcut; every successful change emits bindingsChanged and MainWindow saves.
