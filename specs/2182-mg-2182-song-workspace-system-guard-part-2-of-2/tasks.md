# Tasks: Song workspace guards, part 2 (MG-2182)

**Input**: specs/2182-mg-2182-song-workspace-system-guard-part-2-of-2/ (spec.md, plan.md, research.md, data-model.md,
contracts/guards.md, quickstart.md)

**Test regex (feature tests, cycle-time rule 2a)**:
`^backlog\.cap_0544\.ac0[1-4]_(invalidate_confirmation_on_selection_change|timing_lock_allows_velocity|recheck_whole_song_after_merge|refuse_similarity_metric_as_objective)$`

**Area regressions (rule 2b)**:
`^(core\.selective_acceptance_standalone|backlog\.mg_2882\..*|backlog\.cap_0192\.ac06_time_and_edit_locks|core\.region_locks|core\.r6_semantic_merge(_scripted_approval)?|core\.r6_auto_loop|core\.orchestration_standalone|governance\.r6_test_honesty)$`
plus `ctest --preset agent-ninja-product` (tests/ and CMake files change, rule 2c).

Every test is Qt-free, links mg_core only and makes zero outbound connections; refusals are checked to write nothing.

## Phase 1: Setup

- [ ] T001 Merge main into the slot branch and confirm the anchors still match plan.md: `acceptSelection` at src/orchestration/selective_acceptance.cpp:210, the objectives loop at src/orchestration/specialists/revision_specialist.cpp:64-70, the seam rule in `validateLoopOptions` at src/orchestration/autonomy/autonomy_loop.cpp:349-351, and the MG-745 rows at tests/core/CMakeLists.txt:476-485

## Phase 2: Foundational

None (the four stories share no new code).

## Phase 3: User Story 1 - A confirmation covers only what was shown (P1)

**Goal**: a confirmation names its selection; acceptance with another selection is refused.
**Independent test**: `backlog.cap_0544.ac01_invalidate_confirmation_on_selection_change`.

- [ ] T002 [US1] Declare `std::string selectionKey(const AcceptanceSelection&)`, `struct PartialConfirmation { std::string previewHash; std::string selectionKey; }`, `PartialConfirmation confirmPreview(const SelectivePreview&)` and the overload `acceptSelection(ws::DocumentBridge&, const SelectivePreview&, const PartialConfirmation&, std::string label)` in include/midigenesis/orchestration/selective_acceptance.h, with the comment naming the refusal order of contracts/guards.md; keep the `std::string_view confirmedHash` overload unchanged
- [ ] T003 [US1] Implement them in src/orchestration/selective_acceptance.cpp: key format "tracks=<ids ascending, unique, comma-separated, or \"all\">;bars=<from>-<to>;chords=<0|1>;sections=<0|1>" (data-model.md); the overload refuses `cand.partial.unsafe` as today, then `cand.partial.selection_changed` with "the selection changed since you confirmed (<confirmed key> -> <current key>); confirm the new preview" when `confirmed.selectionKey != selectionKey(preview.selection)`, then delegates to the existing overload with `confirmed.previewHash`
- [ ] T004 [US1] Write tests/core_standalone/confirmation_scope_check.cpp (in-memory song folder as in tests/core_standalone/selective_acceptance_check.cpp): confirm Lead bars 5-8; re-preview Lead+Bass and accept with the old confirmation -> `cand.partial.selection_changed`, head and version count unchanged; same for bars 5-9 and 5-7; tracks given as {bass, lead} and {lead, bass, lead} give equal keys; a selection changed to Lead+Bass and back to Lead bars 5-8 is accepted with the first confirmation; confirm the new preview and accept -> one version whose hash is the preview hash; an unchanged selection commits; planted (the AC's failure mode): on a copy of the song the old hash-only overload, given the fresh Lead+Bass preview's own hash, commits the Bass notes, which the check asserts so that the difference between the two paths is shown; a mutation that drops the key comparison makes the new-overload case commit and the check fail; prints "confirmation_scope_check: OK"
- [ ] T005 [US1] Register in tests/candidate_decisions.cmake after line 23: `mg_test_program(mg_core_tests confirmation_scope_check core_standalone/confirmation_scope_check.cpp)`, link mg_core, `mg_apply_flags`, `add_test(NAME backlog.cap_0544.ac01_invalidate_confirmation_on_selection_change COMMAND mg_core_tests confirmation_scope_check)` with PASS_REGULAR_EXPRESSION "confirmation_scope_check: OK" and TIMEOUT 300

## Phase 4: User Story 2 - A timing lock keeps the groove (P1)

**Goal**: prove the MG-1559 time lock under the ledger name with the timbre cases. No product code.
**Independent test**: `backlog.cap_0544.ac02_timing_lock_allows_velocity`.

- [ ] T006 [P] [US2] Write tests/core_standalone/timing_lock_timbre_check.cpp: a song with drums notes in bars 1-8 and controller events (ControlChange 74) in bars 1-2, a region lock aspect "time", kinds notes, bars 1-2, reason "groove approved"; `regionLockViolations` is empty for a velocity change, an articulation change and a controller value change in range, and names `region:<id>` for a start move, a length change, an added note and a removed note; `describeLockViolations` contains "time lock" and "groove approved"; through a song-folder `DocumentBridge` commit (temporary folder, removed at the end) the velocity change commits and the move is refused `ws.service.locked` with nothing written; planted: an aspect "all" lock of the same range refuses the velocity change (the "blocks velocity too" failure) and the check states it; prints "timing_lock_timbre_check: OK"
- [ ] T007 [US2] Register in tests/arrangement.cmake after line 89: `mg_test_program(mg_core_tests timing_lock_timbre_check core_standalone/timing_lock_timbre_check.cpp)`, link mg_core, `mg_apply_flags`, `add_test(NAME backlog.cap_0544.ac02_timing_lock_allows_velocity COMMAND mg_core_tests timing_lock_timbre_check)` with PASS_REGULAR_EXPRESSION "timing_lock_timbre_check: OK" and TIMEOUT 300; a comment names the song kinds (song folders and every versioned path; classic .mgproj roll edits until MG-3928)

## Phase 5: User Story 3 - A merge checks the merged song as a whole (P2)

**Goal**: prove MG-745's whole-song recheck catches write skew. No product code.
**Independent test**: `backlog.cap_0544.ac03_recheck_whole_song_after_merge`.

- [ ] T008 [P] [US3] Write tests/workspace/semantic_merge/write_skew_merge_check.cpp (in-memory store as in tests/workspace/semantic_merge/semantic_merge_approval_check.cpp): main holds a melody and a chord map; branch "target" adds part A, branch "incoming" adds part B, pitched so A and B move in parallel fifths over two chord changes while neither makes a finding with the melody; `semanticFindings` of a merge of each side alone onto the base is empty; staging incoming into target gives exactly one `parallel_fifths` finding whose tracks are A and B with bar and beat; `commitMerge` without `acceptSemantic` -> `ws.merge.semantic`, head and version count unchanged; with it -> one version whose scope names the key; a fifths finding already in the target plus an unrelated incoming change gives none; planted: the per-side result (findings of each side against the base) is empty, so a per-branch check would pass the merge, which the check states; prints "write_skew_merge_check: OK"
- [ ] T009 [US3] Register in tests/core/CMakeLists.txt after line 485: `mg_test_program(mg_core_tests write_skew_merge_check ${PROJECT_SOURCE_DIR}/tests/workspace/semantic_merge/write_skew_merge_check.cpp)`, link mg_core, `mg_apply_flags`, `add_test(NAME backlog.cap_0544.ac03_recheck_whole_song_after_merge COMMAND mg_core_tests write_skew_merge_check)` with PASS_REGULAR_EXPRESSION "write_skew_merge_check: OK" and TIMEOUT 300

## Phase 6: User Story 4 - A similarity screen is never a target (P2)

**Goal**: one shared screen-measure list; both loops refuse it.
**Independent test**: `backlog.cap_0544.ac04_refuse_similarity_metric_as_objective`.

- [ ] T010 [US4] Declare `inline constexpr const char* kScreenObjectiveCode = "orch.revision.screen_objective";` and `bool isSimilarityScreenMeasure(std::string_view id);` in include/midigenesis/analysis/originality_screen.h (comment: screens are guards against copying, never optimised; list in data-model.md)
- [ ] T011 [US4] Implement `isSimilarityScreenMeasure` in src/analysis/originality_screen.cpp: true for ids starting "originality.", "screen." or "reference_guard." and for exactly "max_overlap" or "weighted_overlap"; case-sensitive; false otherwise
- [ ] T012 [US4] In src/orchestration/specialists/revision_specialist.cpp, inside the given-objectives loop and before the `findMetricSpec` check, fail with `analysis::kScreenObjectiveCode` and "objective '<id>' is a similarity screen; screens are guards against copying and are never optimised"; also skip screen ids when objectives are taken from the critique metrics
- [ ] T013 [US4] In `validateLoopOptions` (src/orchestration/autonomy/autonomy_loop.cpp, beside the seam rule) return "located constraint <kind> names a similarity screen; screens are guards against copying and are never optimised" when `analysis::isSimilarityScreenMeasure(lc.kind)`
- [ ] T014 [US4] Write tests/core_standalone/screen_objective_check.cpp: `proposeRevisions` with objective `originality.max_overlap` (sense Less) and with a Target objective `reference_guard.closeness` -> error code `orch.revision.screen_objective` naming the id and no candidates; objective `form.self_similarity_mean` -> no screen refusal; an unregistered non-screen id still gives `orch.revision.bad_request`; the autonomous loop with a located constraint kind `screen.near_literal` -> `orch.auto.loop.options` whose message names it, before any iteration; `isSimilarityScreenMeasure` false for `rhythm.pattern_similarity`, `texture.sustained_overlap`, `cp.similar_run`; planted: the screen check removed gives `orch.revision.bad_request`, which the test rejects; prints "screen_objective_check: OK"
- [ ] T015 [US4] Register in tests/core/CMakeLists.txt after the `core.r6_auto_loop` block (~line 1170): `mg_test_program(mg_core_tests screen_objective_check ${PROJECT_SOURCE_DIR}/tests/core_standalone/screen_objective_check.cpp)`, link mg_core, `mg_apply_flags`, `add_test(NAME backlog.cap_0544.ac04_refuse_similarity_metric_as_objective COMMAND mg_core_tests screen_objective_check)` with PASS_REGULAR_EXPRESSION "screen_objective_check: OK" and TIMEOUT 300

## Phase 7: Polish & Cross-Cutting

- [ ] T016 Re-run `cmake --preset windows-msvc-ninja` (CMake files changed), build Release through the build token, run the feature regex, the area regressions and `ctest --preset agent-ninja-product` (`--timeout 900`), and record the logs in the report
- [ ] T017 Report per AC to the lead: AC-2 and AC-3 are proofs over MG-1559 and MG-745 (no product code); the studio window split (confirmation held and cleared in src/gui/candidate_decisions_panel.cpp and src/gui/compare_dock.cpp) needs a new id; the minor-second merge finding is a ruling item

## Dependencies

- T001 first. US1 (T002-T005), US2 (T006-T007), US3 (T008-T009) and US4 (T010-T015) are independent; within a story the
  order is header, implementation, test, registration. T016-T017 last.
- T009 and T015 both append to tests/core/CMakeLists.txt at different places: do them in one sitting.

## Parallel Examples

- T006 and T008 (test-only, different files) can be written beside T002-T003.
- T010-T011 (analysis) beside T002-T003 (orchestration).

## Implementation Strategy

MVP: US1 (the only change of behaviour a person meets), then US4 (the other product change), then the two proofs US2
and US3. Each story is complete when its own test passes with the planted case reported.
