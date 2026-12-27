# Converge: MG-1391 (2026-12-24)

Code read at 92af56082b (feat/group-5-midi-export). This is the first look by the group 5 agent (step 5); the counting
converge is another agent's. Test results: governance.daw_checklist_record Passed in
C:/GIT/MidiGenesis-tmp/group-logs/g5/t2.log. No planted fault of this id is in plants-results.txt. Outcome: gaps listed
(T009: governance.r8_dispositions is not registered; FR-007 has no byte pin for stems; amendment 001 T012 is still unticked).

Entry point: `midigenesis midi-export SONG --dir DIR` is dispatched at src/cli/main.cpp:3928 to cmdMidiExport (:3199), which
calls exporter::exportProductionMidi (:3249; src/export/production_midi.cpp:1108). That writes stems.json, then
daw_import_checklist.md from dawImportChecklist (production_midi.cpp:1337-1338). The text: the status line (:759), the
record paragraph built from recordedDawImport() (:748-751, :773-782), the boxes (:784 on) and the result line (:861). Other
callers of the same writer: the window (src/gui/mainwindow.cpp:2903), lanes (src/cli/lanes_cli.cpp:336) and the studio album
export (src/cli/studio/studio_album_export.cpp:431).

Test: governance.daw_checklist_record (tests/daw/CMakeLists.txt:20-24, tier_fast and tier_gate; named in the gate's
governance list, tests/gate_scope.cmake:92), program tests/core_standalone/daw_checklist_record_check.cpp (below "check").
It makes a real export through exportProductionMidi (check:147), the function midi-export calls, not through the binary.
Record summary: tests/daw/records/reaper-import-2026-12-01.json. cli.midi_export (tests/generators/CMakeLists.txt:115-118,
script tests/cmake/midi_export_test.cmake) runs the binary; it did not run in the group logs.

| Item | Entry point (file:line) | Registered test, assertion (file:line) | Result |
|---|---|---|---|
| FR-001 / US1 AC-1 program, version, date, method, file version, checks | midi-export, path above, production_midi.cpp:773-782 | governance.daw_checklist_record, check:154 (every field agrees with the summary), :155 (five lines, nothing extra) | met |
| FR-002 / US1 AC-1 record is about other files; this export pending | production_midi.cpp:774 ("not of this export"), :778-779 (this export's version), :782 | check:154 (the "this export has version N" tail, compareTwo), :167 | met |
| FR-003 / US1 AC-2 every box empty, result pending | production_midi.cpp:759, :784 on, :861 | check:158-163 (every "- [" line is "- [ ] "), :165, :166 | met |
| FR-004 / US1 AC-3 no result for another program | production_midi.cpp:782 | check:168-173 (eight other DAW names absent from the record paragraph) | met; only the paragraph is searched, which FR-004 allows (Ableton may appear in instructions) |
| FR-005 summary with source | tests/daw/records/reaper-import-2026-12-01.json | check:177 (source is docs/guides/professional.md), :178-180 (the guide's REAPER row, professional.md:306, agrees) | met |
| FR-006 / US2 AC-1, AC-2 drift fails and names the field | the test itself | check:154 with the field name printed at :153; planted changes :204-208 (daw, version, date, files, export version, in checklist and guide), :209-211, :223-229 (a check added, a check removed) | met |
| FR-007 song, stems, stems.json byte-identical | midi-export | cli.midi_export, midi_export_test.cmake:58-62 (song equals the generate bytes); :23-32 only shows a re-export is the same as itself | gap: no pinned bytes for stems/ or stems.json |
| SC-001 every paragraph fact in the summary and back | as FR-001 | check:154-155 | met |
| SC-002 0 boxes ticked, 0 other programs | as FR-003, FR-004 | check:162, :173 | met |
| SC-003 four planted changes found | the test itself | check:204 (version, date), :223-229 (added, removed) | met |
| T009 run governance.r8_dispositions | the script tests/governance/repo_structure/dispositions_list.cmake exists | no add_test registers governance.r8_dispositions | gap: not in the gate |
| Amendment 001 T012 run governance.daw_checklist_record | as above | passed in t2.log | gap in the record only: the box is still unticked |

User-path block (the export stores a folder):

```
PATH   command: midigenesis midi-export SONG.mgproj --dir DIR --name piece
INPUT  any song; cli.midi_export uses a generated synthwave piece
SEES   exit 0 and the midi-export summary line; the person reads DIR/piece/daw_import_checklist.md
STORED DIR/piece/ with piece.mid, stems/, stems.json, daw_import_checklist.md, written in a staging folder
       (production_midi.cpp:1131-1143) and renamed into place (:1339-1344)
KILL   not tested; cli.group5_midi_export_e2e step 6 kills part-clip only, not midi-export
NOT    an existing DIR/piece is refused with exit 3 and production.exists (midi_export_test.cmake:64-68)
TEST   governance.daw_checklist_record (gate) checks the text, but through exportProductionMidi, not the binary;
       cli.midi_export (gate) runs the binary but checks only the qualified-hosts line of the checklist (:35-44)
```

Gap in that block: no test reads the record paragraph from a checklist that the midi-export binary wrote.
The checklists of this id were not judged in this look.
