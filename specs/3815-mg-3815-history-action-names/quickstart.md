# Quickstart: MG-3815

Build `mg_studio_tests` through the build token, then:

```text
ctest --preset agent-ninja-release -R "^(backlog\.cap_0614\.ac04_|test_history_action_names$|test_keyboard_action_map$|test_studio_restore$)"
```

Expected: the five history actions share no name and no keys; Undo and Restore version, both used by keyboard, bring back
the music of the version before the last change, and the version list names them "undo" and "restore".
