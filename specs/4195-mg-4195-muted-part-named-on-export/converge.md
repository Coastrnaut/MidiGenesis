# Converge: MG-4195 (fix/export-key-muted, written 2026-12-23, not yet built or run)

Outcome: converged on the written code; no task appended. Updated 2026-12-23 after the independent reading
(`export SONG --out`, T012-T014). Still open:
- Gate 1 (336579c95f, 4,764 of 4,764 passed) has since run the named tests of this feature, all green (ticks in tasks.md); what is still open stands open in tasks.md with its reason. T001-T013 are ticked from that run.
- T010 (the run from the drop, naming any other test that compares the whole output) and T011 are open.
- Checklists export.md (20 items) and requirements.md (16 items) are open for the reviewer.

What changes for a person: songs with muted parts get one `muted_part:` line per muted part in the output of `export`
(also through `batch`) and `midi-export`. No written file changes.

| Item | Where it is met | Test (planted fault) |
|---|---|---|
| FR-001 one line per muted part, song order, number, name or role name | src/export/package.cpp:1386 mutedPartLines; include/midigenesis/export/package.h; src/cli/main.cpp:1252 (export --dir), :1393 (export --out), :3245 (midi-export) | core.mg4195.muted_part inFiles(), leftOut() (unnamed part named by its role; three parts in order); cli.mg4195.muted_part (both commands) |
| FR-002 in the files or left out, count wording, a part with no notes not said to play | src/export/package.cpp:1388-1389 | inFiles() and leftOut() exact lines; cli driver exact lines in both states |
| FR-003 files unchanged | no writer change (only printing lines added) | cli driver: without the option every .mid equals the song with nothing muted, PF-2 a changed file refused (:121, :129); with the option it rests on the unchanged writer and the existing `--exclude-muted` tests |
| FR-004 no line without muted parts | the loop gives nothing when no track is muted | none() (solo not read); cli driver "plain" (:119). Other lines unchanged: only additions in main.cpp (diff), no comparison against the earlier output |
| SC-001 exactly two lines, both commands, both states | as FR-001/002 | cli driver lines_ok (count 2, order, place) |
| SC-002 0 differing bytes | as FR-003 | cli driver same_midi |
| SC-003 the check fails on the earlier output | - | cli driver PF-1 (:113); core check count 2 (:56) |
| SC-004 export --out: the lines without the hint, before `wrote`; OUT.mid unchanged | src/cli/main.cpp:1393; optionHint in src/export/package.cpp:1386 | core noHint() (:80); cli driver `--out` case (PF-1 :147, --exclude-muted refused, same_midi); planted-4195-out-silent.patch |
| AC-1 export and midi-export name each muted part and whether it is in the file [planted: silent] | as FR-001/002, SC-004 | PF-1 in the cli driver (bundle, midi-export, --out) and the core check; planted patches planted-4195-out-silent.patch and planted-4195-bundle-midi-export-silent.patch |
| AC-2 bytes as today unless the person asks to leave muted parts out | as FR-003 | same_midi and PF-2 |
| Edge: --preview, refused export, .mid input | lines are printed after a successful write only; a .mid has no mute flag | not tested separately: --preview returns before the print, and a refused export returns before its lines |

## Regex

`^core\.mg4195\.|^cli\.mg4195\.|^cli\.midi_export|^cli\.export|^governance\.r6_test_honesty$|^docs\.jargon_check$|^governance\.r6_cli_docs$|^docs\.r6_cli_cookbook_runs$|^cli\.export_ports$|^backlog\.cap_0564\.ac01_|^cli\.midi_value_limits$|^cli\.midi_checks_seen$`

A new configure is needed (two new tests in tests/core/CMakeLists.txt and tests/generators/CMakeLists.txt).

Other MIDI writers that write a muted part and name nothing (outside AC-1): research.md R4.
