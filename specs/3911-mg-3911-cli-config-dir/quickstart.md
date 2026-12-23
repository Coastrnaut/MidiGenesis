# Quickstart: MG-3911

Planted stand-in only, no real Claude Code:

```text
ctest --preset agent-ninja-release -R "^(core|cli)\.factory_config_dir$"
```

Expected: both pass. They plant folder A, folder B, no folder, an empty value and a relative path, and a credentials file
that must stay unread.
