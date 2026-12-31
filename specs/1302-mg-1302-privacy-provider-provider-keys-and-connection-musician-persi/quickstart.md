# Quickstart: MG-1302

Build `mg_qt_tests` and `mg_studio_tests` through the build token, then run:

```text
ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^backlog\.cap_001[46]\.|^test_connect_claude_dialog$|mg1320|^test_claude_connect$|^test_ai_account$|mg4379"
```

Nothing is sent: the keyring and the model list are scripted, and every key is invented.
