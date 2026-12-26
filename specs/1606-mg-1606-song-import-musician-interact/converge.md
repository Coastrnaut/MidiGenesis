# Converge: MG-1606 (format 0 import, one part per channel; mid-song instrument change named)
Date: 2026-12-24. Commit: 9cae07d6ba on feat/group-16-midi-export (group 16, part A). Outcome: converged for the CLI; the
studio display of the warning is split to the studio window slot (src/gui/mainwindow.cpp, T011).
Logs: C:/GIT/MidiGenesis-tmp/group-logs/g16/t2.log, t3.log, t4.log, area.log, final.log; planted run
C:/GIT/MidiGenesis-tmp/spec-handover/red-g16-plants.log with planted-1606-no-change-warning.patch.

| Item | Caller from a product entry point | Registered gate test (ctest name) | Result |
|---|---|---|---|
| FR-001 | `midigenesis_ws import FILE.mid` -> ws_cli cmdImport -> legacy_import readLegacy -> midi::openSong -> smf.cpp smfToComposition (byChannel) | backlog.cap_0221.ac01_separate_format_0_midi_import_track; cli.g16_midi_import_e2e | Passed |
| FR-002 | as FR-001 | backlog.cap_0221.ac01_separate_format_0_midi_import_track (every written note found once) | Passed |
| FR-003 | smf.cpp byChannel loop, kChannelInstrumentChange | backlog.cap_0221.ac01_separate_format_0_midi_import_track (one warning, place, value; edge cases) | Passed; red under the plant |
| FR-004 | ws_cli import text and --json via isPlacedImportWarning (legacy_import.cpp) | cli.g16_midi_import_e2e (exact line, once, text and --json) | Passed; red under the plant |
| FR-005 | the opened song keeps the reader's notes and controls | backlog.cap_0221.ac01_separate_format_0_midi_import_track (part-for-part compare with smfToComposition) | Passed |
| SC-001..SC-003 | as above | as above | Passed |
| SC-004 | existing import fixtures | the import tests in final.log (`.*import.*`) | Passed |

Stored work: cli.g16_midi_import_e2e kills a real compose (--rounds 3, 2 s) on the imported song and checks that the song
validates, main keeps its versions and exported bytes, and a new compose works.
Clarification R161 (role order) is in spec.md. No golden song or frozen hash changed.
