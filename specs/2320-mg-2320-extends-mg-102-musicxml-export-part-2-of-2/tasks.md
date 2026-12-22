---
description: "Task list for MG-2320 (MusicXML export, part 2 of 2: proof)"
---

# Tasks: MusicXML export, part 2 of 2 (MG-2320)

**Input**: spec.md, plan.md, research.md, contracts/score-identification.md. **Tests**: requested (backlog.r8_047.ac01..ac04).

## Phase 1: Setup
- [ ] T001 Create tests/core_standalone/mg2320_musicxml_part2_check.cpp with subcommands ac1..ac4 and register backlog.r8_047.ac01..ac04 (PASS_REGULAR_EXPRESSION "mg2320_musicxml_part2_check acN: OK") in tests/core/CMakeLists.txt

## Phase 2: User Story 1 - mark in the score (P1)
- [ ] T002 [US1] ac1: toMusicXml with a mark holds exactly one `midigenesis-ai-provenance` field inside `<identification>` with mark.text(); without a mark none, in tests/core_standalone/mg2320_musicxml_part2_check.cpp

## Phase 3: User Story 2 - mark in the package (P1)
- [ ] T003 [US2] ac2: exportBundle with BundleOptions::aiProvenance; score.musicxml holds the field inside `<identification>`; readMusicXml gives metadata ai_provenance equal byte for byte, in tests/core_standalone/mg2320_musicxml_part2_check.cpp

## Phase 4: User Story 3 - dynamics (P2)
- [ ] T004 [US3] ac3: velocities 30, 30, 100 give `<dynamics><pp/>` then `<dynamics><f/>` (2 marks) with `<sound dynamics=`; the velocities drop item is "changed", no velocities item "dropped", in tests/core_standalone/mg2320_musicxml_part2_check.cpp

## Phase 5: User Story 4 - harmony (P2)
- [ ] T005 [US4] ac4: chords C, Am7, F, G7 (one bar each) with ScoreOptions chordSymbols give 4 `<harmony>`, read back with the same roots and starts; without the option 0, in tests/core_standalone/mg2320_musicxml_part2_check.cpp

## Phase 6: Polish
- [ ] T006 Build mg_core_tests through the token, run `-R "^backlog\.r8_047\."`, and show one planted fault per test (revert the behaviour locally, see the FAIL lines, restore)

## Dependencies
T001 first; T002..T005 independent (same file, written in order); T006 last.

## Implementation strategy
All four tests in one pass; MVP is ac1 and ac2.
