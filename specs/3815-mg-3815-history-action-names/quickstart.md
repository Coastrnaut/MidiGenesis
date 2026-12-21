# Quickstart: MG-3815

Build `mg_studio_tests` through the build token, then:

```text
ctest --preset agent-ninja-release -R "^(backlog\.cap_0614\.ac04_|test_history_action_names$|test_keyboard_action_map$|test_studio_restore$)"
```

Expected: the five history actions share no name and no keys; Undo and Restore version, both used by keyboard, bring back
the music of the version before the last change, and the version list names them "undo" and "restore".

## Fail check (2026-12-21)

Edit > Restore version without its keys: `test_history_action_names` fails in `distinctNamesSameVersion` ("!a->shortcut().isEmpty()", actionRestoreVersion).
The same tests pass with the code restored.
