---
description: "Task list for MG-2614 (package export fidelity report, part 2 of 2)"
---

# Tasks: Package export fidelity report, part 2 of 2 (MG-2614)

**Input**: spec.md, plan.md, data-model.md, contracts/fidelity-block.md. **Tests**: requested (backlog.r8_341.ac01..ac05).

## Phase 1: Foundational
- [X] T001 Declare FormatFidelity (target, read_back, files, notes, read, matched_intervals, overlaps, drop_items "int >= 0", losses with all six categories) and exportFidelity() in include/midigenesis/export/roundtrip_report.h

## Phase 2: User Story 1 - every format read back (P1)
- [X] T002 [US1] Implement exportFidelity (counts from the MG-2991 matching, overlaps in the read-back file, score "not written" case) in src/export/roundtrip_report.cpp
- [X] T003 [US1] Keep the written full MIDI and per-track bytes and add rj["fidelity"] after the drop report, with drop_items per format, in src/export/package.cpp
- [X] T004 [US1] ac01 (three formats read back; planted: a format removed is rejected), ac03 (matched intervals and the FR-008 completeness rule; planted: a rewrite item removed is rejected), ac05 (overlap incidence and integer counts in both paths; planted: a count made text is rejected) in tests/core_standalone/mg2614_fidelity_check.cpp

## Phase 3: User Story 2 - dynamics (P1)
- [X] T005 [US2] ac02: dynamics marks in the score, velocities "changed"; planted: a report item set to "dropped" is rejected, in tests/core_standalone/mg2614_fidelity_check.cpp

## Phase 4: User Story 3 - diagnosis in the bundle (P2)
- [X] T006 [US3] ac04: export_report.json holds fidelity, musicxmlStructure and interchange.read_back; planted: each removed is rejected, in tests/core_standalone/mg2614_fidelity_check.cpp

## Phase 5: Polish
- [X] T007 Register backlog.r8_341.ac01..ac05 in tests/core/CMakeLists.txt
- [X] T008 Build, regenerate tests/fixtures/r6_export/planted.export_report.json (old and new hash), run `^(backlog\.r8_341\.|cli\.r6_export_report$|backlog\.cap_export_roundtrip_report\.|backlog\.r8_04[67]\.)`

## Dependencies
T001 -> T002 -> T003 -> T004..T006 -> T007 -> T008.
