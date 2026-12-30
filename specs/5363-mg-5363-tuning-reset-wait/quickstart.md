# Quickstart: MG-5363

From a built tree:

```text
ctest --preset agent-ninja-release -R "backlog.cap_0501.ac01_fix_remaining_midi_export_drop|mgl.tuning_table"
```

Expected: all pass. The first test prints one line per new case with the counts of the spec's scenarios (SC-001 to SC-003) and ends with
`tuning_gap_kept_check: OK`; `mgl.tuning_table.*` shows that songs without the fault keep their bytes (SC-004).
