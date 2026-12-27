# Quickstart: check that it works

```powershell
cmake --build --preset agent-ninja-release --target mg_core_tests
ctest --preset agent-ninja-release -R "^backlog\.r8_225\.ac01$"
```

Expected: 1 of 1 passes. The rules are in [contracts/refusals.md](contracts/refusals.md).

Planted faults, taken back afterwards:

- 4203a: the service does not compare locked notes → the case "changes locked notes" fails.
- 4203b: the check of the accepted part does not compare locks → the case "some accepted, locked" fails.
- 4203c: the service does not ask whether the song is read-only, and does not translate the store's refusal → the read-only case fails.

The table: its note and the two rows named `governance.r8_dispositions…` say that the check is retired. The comparison is in
`C:/GIT/MidiGenesis-tmp/spec6-logs/gate-1-clean/MG-4203/dispositions-comparison.md`.
