# Tasks: Draft promotion flags harmonic interference (MG-1240)

**Input**: spec.md, plan.md, data-model.md, contracts/promotion-interference.md
**Tests**: required by the ledger ACs.

## Phase 1: Setup

- [X] T001 Register test program `promotion_interference_check` and CTest `core.promotion_harmonic_interference` (PASS_REGULAR_EXPRESSION "promotion_interference_check: OK") in tests/workspace/CMakeLists.txt

## Phase 2: Foundational

- [X] T002 Declare `struct HarmonicInterference` (kind "harmonic_interference", track id, track name, bars sorted 1-based, draftChords and mainChords per bar, key "harmonic_interference:<track id>"), `harmonicInterference(const Composition& base, const Composition& current, const Composition& incoming)` (pure, never fails, sorted by track id) and `harmonicInterferenceJson` in include/midigenesis/workspace/merge_conflicts.h

## Phase 3: User Story 1 - finding on changed chords (P1)

**Independent test**: `core.promotion_harmonic_interference` case ac1 and planted failure.

- [X] T003 [US1] Implement the check in src/workspace/merge_conflicts.cpp: per bar 0..last bar of the three songs, symbols(song, bar) = chord symbols whose [start, start+duration) intersects [barToTick(bar), barToTick(bar+1)) in start order; changed bar = symbols(base) != symbols(current) and symbols(incoming) == symbols(base); written notes = notes of incoming tracks with channel != 9 that are absent from base by id or differ in pitch/start/duration; a finding per track whose written notes sound in a changed bar
- [X] T004 [US1] Add `PromotionStageOptions { bool checkHarmony = true; }`, `std::vector<HarmonicInterference> interference` on StagedPromotion and an options parameter to stagePromotion in include/midigenesis/workspace/candidate_promotion.h; in src/workspace/candidate_promotion.cpp read the merge base with `service.snapshotAt(merge.baseRevision)` (errors propagate) and fill `interference` when checkHarmony
- [X] T005 [US1] tests/workspace/promotion_interference/promotion_interference_check.cpp case ac1: main with chords C (bar 3), F (bar 4) and a Bass track; draft branch (agent candidate) adds bass notes in bars 3-4; main changes bars 3-4 to Am, Dm; stagePromotion is clean (no conflict rows) and has one finding: Bass, bars [3,4], draft chords [[C],[F]], main chords [[Am],[Dm]]; JSON form checked
- [X] T006 [US1] Planted failure in the same file: checkHarmony=false gives 0 findings for the AC-1 promotion

## Phase 4: User Story 2 - no noise (P1)

- [X] T007 [US2] Case ac2 in tests/workspace/promotion_interference/promotion_interference_check.cpp: draft bass only in bars 1-2 with main changing bars 3-4 -> 0 findings; main unchanged -> 0; draft changed bars 3-4 chords to Am, Dm like main -> 0; drums-only draft on channel 10 -> 0; pure-function cases for a multi-bar note and a removed chord

## Phase 5: Polish

- [X] T008 Update the MG-388 header comment in include/midigenesis/workspace/candidate_promotion.h (advisory MG-1240 findings)
- [X] T009 Build Release through the build token and run `core\.promotion_harmonic_interference` plus the existing promotion/merge checks (run deferred to the final test run) (met: built and run by the gate on 2545c2dbc6, not by a token run: core.promotion_harmonic_interference, cli.r6_ws_promote_merge, core.candidate_branch_promotion_standalone, core.workspace_candidate_promotion_standalone, core.r6_auto_never_promotes, core.r6_semantic_merge, gui.r6_promote_merges_main_edits, mcp.r6_promote_merge, test_studio_promotion passed, judged by the independent reader 2026-12-23)

- [X] T010 Review fix: list only tracks and bars the merge takes (src/workspace/candidate_promotion.cpp); case `scope` in promotion_interference_check.cpp (written, not run)
- [X] T011 Review fix: show one line of findings in the accept prompt (src/gui/mainwindow.cpp, `harmonicInterferencePlaces`)
- [X] T012 Review fix: cap the accept prompt's list and make its words translatable (src/gui/promotion_notice.{h,cpp}); case `changedChordsListIsCapped` in tests/gui/test_studio_promotion.cpp (written, not run)

## Dependencies

T001, T002 -> T003 -> T004 -> T005, T006, T007 -> T008, T009.

## Implementation strategy

MVP = US1; US2 adds false-positive guards in the same test file.
