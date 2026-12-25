# Quickstart

Never use the real key store or the default settings folder for these checks.

```powershell
ctest --preset agent-ninja-release -R "^backlog\.mg_4683\.|^backlog\.mg_4756\.|^gui\.r6_keys_panel$|^core\.r6_multikey_|test_credentials_secret" --timeout 900
```

Expected: all pass. `backlog.mg_4683.store` covers asking, storing and undoing; `.remove` the order of a removal; `.race` two programs and one
label, 20 times; `.commands` the five commands; `gui.r6_keys_panel` the panel.

Plants (each must turn the named test red) are listed in tasks.md.
