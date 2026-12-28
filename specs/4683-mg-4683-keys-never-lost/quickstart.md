# Quickstart

Never use the real key store or the default settings folder for these checks.

```powershell
ctest --preset agent-ninja-release -R "^backlog\.mg_4683\.|^backlog\.mg_4756\.|^gui\.r6_keys_panel$|^core\.r6_multikey_|^backlog\.cap_0014\.ac01" --timeout 900
```

Expected: all pass. `backlog.mg_4683.store` covers asking, storing and undoing, and a removal; `.race` two programs and one
label, 20 times; `.commands` the five commands; `gui.r6_keys_panel` the panel; `backlog.cap_0014.ac01_*` the answers of the desktop keyring and Keychain stores.

Only `real.windows_credential_store` (MG-4831) uses the Windows Credential Manager, below `MidiGenesis/test/real-store/`: the gate and CI run it;
anywhere else it is reported as skipped (tasks.md, T019; amendments/001.md). `test_credentials_multikey` and `cli.r6_studio_keys` no longer use it.

Plants (each must turn the named test red) are listed in tasks.md.
