# Quickstart: check the key-ring lock

All checks use a pretend vault and a record in the test's own folder. Never run `studio keys` on the default record for this.

```powershell
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests mg_studio_tests mg_qt_tests midigenesis_studio_core
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -R "mg_4756|r6_multikey_|r6_keys_panel|us1_key_commands|fsa_other_program" -j 8 --timeout 900
```

| Test | Proves |
|---|---|
| `backlog.mg_4756.update` | the shared function: order, guard, faults, texts, busy lock (FR-001, 003, 005 to 008, 010) |
| `backlog.mg_4756.session` | the paid session on a fresh record (FR-004, SC-002) |
| `backlog.mg_4756.processes` | three processes at once and a killed holder (SC-001, SC-004) |
| `backlog.mg_4756.commands` | the five commands against another writer (FR-001, 002, 005, 006) |
| `fullsong.fsa_other_program` | the real-validation tool under a mock run while another program lowers the cap (SC-002) |
| `gui.r6_keys_panel` | the three panel actions and the fresh table (FR-009) |

Expected: all pass. With the old way of saving planted back, each fails.
