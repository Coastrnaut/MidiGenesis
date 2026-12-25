# Converge: MG-1786 (headless production export of a revision equals the window's)
Date: 2026-12-24. Commit: 9cae07d6ba on feat/group-16-midi-export (group 16, part B). Outcome: PART. The core default and
the headless route are done; the window's own call (T007) and the parity-map gui calls (T011) are split to MG-1786b for the
studio window slot. parity-report.md regeneration (T010) is open.
Logs: C:/GIT/MidiGenesis-tmp/group-logs/g16/t3.log, final.log; planted run
C:/GIT/MidiGenesis-tmp/spec-handover/red-g16-plants.log with planted-1786-studio-default-differs.patch.

| Item | Caller from a product entry point | Registered gate test (ctest name) | Result |
|---|---|---|---|
| FR-001 | `midigenesis_ws studio export --project W --revision R --format production` -> studio_album_export.cpp cmdExport | backlog.cap_0299.ac02_cli_production_midi_equals_studio (trees equal by path and sha256 against export_guard_check window_production) | Passed; red under the plant |
| FR-002 | exporter::defaultProductionOptions (production_midi.cpp) used by the studio export | as FR-001 | partial: the window (mainwindow.cpp) still builds its own options (MG-1786b) |
| FR-003 | production writer | backlog.cap_0299.ac02_cli_production_midi_equals_studio (tempo meta in the first track) | Passed |
| FR-004, FR-005 | tests/cli/studio/parity/parity-map.json reasons corrected; parity-report.md regenerated | core.r6_cli_parity* in final.log | Passed; 0 entries say the CLI has no production MIDI format |
| FR-006 | existing production bytes | cli.studio_export_production; backlog.cap_0172.ac01_studio_export_production_midi | Passed |
| FR-007 | production-drop-conductor only inside export_guard_check | backlog.cap_0299.ac02_cli_production_midi_equals_studio | Passed |
| SC-001, SC-002, SC-004 | as above | as above | Passed |
| SC-003 | parity report | git grep finds 0 "no production-MIDI format" | Met |
