# Tasks: MG-2723 plan fields survive MIDI, and AI and licence marks read back

**Input**: spec.md, plan.md, data-model.md, contracts/plan-marks.md
**Tests**: requested (test-first): backlog.r8_450.ac01..ac05 in tests/core_standalone/mg2723_plan_marks_check.cpp

## Phase 1: Setup

- [X] T001 Register the driver mg2723_plan_marks_check and tests backlog.r8_450.ac01..ac05 in tests/core/CMakeLists.txt, and add their rows to tests/governance/gate_core_step/core-step-dropped-tests.tsv (sorted)

## Phase 2: Tests first

- [X] T002 [US1] Write cases ac01 (plan round trip with plan and song marks; without plan marks energy/tension 0.5) and ac05 (damaged marks give import.plan_mark_ignored; unmarked file imports as before) in tests/core_standalone/mg2723_plan_marks_check.cpp
- [X] T003 [US2] Write cases ac02 (MIDI and MusicXML read back to the six fields; unmarked reads nothing; licence alone gives marked false), ac03 (the bundle's full_composition.mid and every per-track file carry the mark; the production route takes no mark) and ac04 (text event 0x01 and copyright 0x02 at tick 0 of the first track) in tests/core_standalone/mg2723_plan_marks_check.cpp

## Phase 3: User Story 1 - plan marks (P1)

- [X] T004 [US1] Add addPlanMarks, isPlanMark, readPlanMarks in include/midigenesis/midi/plan_marks.h and src/midi/plan_marks.cpp: section "bars":1..1024, "energy"/"tension":0..1, "label"/"type" up to 64 characters; motif "id" 1..64 characters, "degrees" ints, "durations" above 0, "provenance" up to 256; motif note "pitch" 0..127
- [X] T005 [US1] Skip plan marks in pass 2 and call readPlanMarks after readChordMarks in src/midi/smf.cpp
- [X] T006 [US1] Add BundleOptions::planMarks (include/midigenesis/export/package.h, src/export/package.cpp, full_composition.mid) and ProductionOptions::planMarks (include/midigenesis/export/production_midi.h, src/export/production_midi.cpp, song.mid)
- [X] T007 [US1] Add --plan-marks to export (flag table, usage, --out refusal list) and midi-export in src/cli/main.cpp

## Phase 4: User Story 2 - provenance reader (P2)

- [X] T008 [US2] Add ReadProvenance, readAiProvenance(SmfFile) and readAiProvenanceXml in include/midigenesis/export/ai_provenance.h and src/export/ai_provenance.cpp

## Phase 5: Polish

- [X] T009 Build mg_core_tests and midigenesis, run ^backlog\.r8_450\., the export/song-mark/provenance area tests and ^governance\.(interface_index|r6_test_honesty)$ (regenerate the interface index if the flag needs it); plant faults (plan marks not read; reader always empty) and see them caught
- [X] T010 Tick the tasks, remove RESUME.md, commit

## Dependencies

T001 -> T002/T003 -> T004 -> T005 -> T006 -> T007; T008 after T003; T009 after all; T010 last.
Parallel: T004 and T008 touch disjoint files. MVP: US1 (T001-T007).
