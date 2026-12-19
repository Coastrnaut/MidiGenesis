# Tasks: v4 edit gates match onsets by lane and count notes in the parent's sections (MG-3716)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/edit-gates.md, quickstart.md
**Tests**: requested by the spec (CTest analysis.fault_gate_matching).

## Phase 1: Setup

- [X] T001 Write the four original first-version funk fixtures in tests/fixtures/target/gate-matching/ (v1, repitch, add, thin .mgchart; LF bytes through the existing tests/fixtures/target/** rule in .gitattributes) and confirm with the frozen lock binary that the old gates fail repitch (onset_shift) and add (note_count)

## Phase 2: Foundational

None (no shared prerequisite beyond T001).

## Phase 3: User Story 1 - A re-pitched note is not a moved note (P1)

**Independent test**: repitch fixture gives onset_shift pass; a planted eighth move fails.

- [X] T002 [US1] Pair the left-over notes of each lane by onset within the tolerance (same pitch pass first, then any pitch; nearer onset, then nearer pitch, then index) in noteDiff in src/analysis/v4_target.cpp (FR-001, FR-002)
- [X] T003 [US1] Add the AC-1 checks (repitch fixture, planted re-pitch next to the same pitch, planted eighth move still fails, jittered child passes) to gateMatchingCase in tests/analysis/v4_target_check.cpp

## Phase 4: User Story 2 - Adding or removing a few notes passes (P1)

**Independent test**: add fixture passes note_count and onset_shift; thin fixture fails on 09 Synth bass section 1 only.

- [X] T004 [US2] Count both songs in the parent's section spans in parent ticks, each span starting half the onset tolerance before its section's first tick, in parentRows note_count in src/analysis/v4_target.cpp (FR-003..FR-005; "|v4 - v1| > note_count_share * v1 + note_count_slack" fails)
- [X] T005 [US2] Add the AC-2 checks (add and thin fixtures, planted 2 of 16 and 3 of 16 drops, 2 added, a 3-tick nudge passes and a sixteenth-early note moves sections under a zero band) to gateMatchingCase in tests/analysis/v4_target_check.cpp

## Phase 5: User Story 3 - The parent's section map decides (P1)

- [X] T006 [US3] Add the AC-3 checks (child with a different section map passes; a removal judged in the parent's 2- and 6-bar sections) to gateMatchingCase in tests/analysis/v4_target_check.cpp

## Phase 6: Polish and evidence

- [X] T007 Register analysis.fault_gate_matching (mg_core_tests v4_target_check gate_matching DIR) in tests/analysis/CMakeLists.txt, reconfigure, build midigenesis and mg_core_tests through the build token
- [ ] T008 Run the targeted tests through the test pool: ^analysis\.fault_ and ^cli\.fault_check (tests/ and CMake touched: also the agent-ninja-product preset before the final report)
- [X] T009 Copy the built midigenesis.exe and its Qt DLLs to MidiGenesis-tmp/chart2/lock-fix-<sha>/bin with SHA256SUMS; rescore the 165 v1 parents with lock/chart2-rnb.json through a copy of lock/v1_check.py and compare CHART and graded with lock/v1-check-songs.json (SC-004)
- [X] T010 Re-run the pilot's gate cases (log/<id>/c*.json V1/V4 pairs, read only) with old and new binaries and list the note_count and onset_shift reasons before and after (SC-005, SC-006)

## Dependencies

T001 -> T003, T005; T002 -> T003; T004 -> T005, T006; T002..T006 -> T007 -> T008 -> T009 -> T010.
US1 and US2 touch different functions of one file and can be written in parallel; tests share one file.

## Implementation strategy

US1 and US2 together are the MVP (both pilot false positives); US3 hardens the map rule. Report to the lead right after T010.
