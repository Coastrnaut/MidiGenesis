# Tasks: An edit isn't rejected only because the key estimate flipped

**Input**: specs/4237-mg-4237-flipped-key-estimate-does-not-reject-an-edit/ (spec.md, plan.md, research.md, data-model.md,
contracts/key-recheck.md, quickstart.md)

**Tests**: requested (test first: the reproducing core test is written before the code). No build or test run in this
round: the build and run tasks are marked **[round 2]** and run in the lead's shared second round.

## Phase 1: Setup

- [X] T001 Bind MG-4237 and set .specify/feature.json to the spec folder (done by `mg_ledger bind`, commit c025fc2f32)

## Phase 2: Foundational

- [X] T002 Add `enum class KeyRecheckRule { EstimateV1, ScaleShareV2 }`, `keyRecheckRuleName()` ("estimate_v1" | "scale_share_v2"), the optional `key_check` Json and `warnings` vector to `RecheckResult`, the rule parameter (default ScaleShareV2) of `recheckBriefConstraints` and `recheckGate`, and `IterationOptions.keyRecheck` in include/midigenesis/orchestration/critique_iteration.h; status list gains `kept_estimate_flipped`
- [X] T003 Add `LoopOptions.keyRecheck` (default ScaleShareV2) and `LoopStep.warning` (string) and `LoopStep.keyCheck` (Json) in include/midigenesis/orchestration/autonomy_loop.h

## Phase 3: User Story 1 - a small edit that keeps the key is kept, with a warning (P1) 🎯 MVP

**Independent test**: core.mg4237_key_flip_recheck, the flip edit: kept_estimate_flipped with one warning under the default,
broken under estimate_v1.

- [X] T004 [US1] Write the reproducing core test tests/orchestration/recheck/key_flip_recheck_check.cpp: a C major song
  (declared C major) that the estimate reads as C major, and a small edit inside the C major scale (same declared key) after
  which the estimate no longer names C major; assert the preconditions (estimate before met, after not met, both scale
  shares 1.0 or the after share not lower), then under the default: key status `kept_estimate_flipped`, not refused, one
  warning ending "the edit is kept"; under estimate_v1: broken [key]; planted: a rule that is today's rule must fail the
  story-1 assertions
- [X] T005 [US1] Register `core.mg4237_key_flip_recheck` (program key_flip_recheck_check in mg_core_tests, PASS "mg4237_key_flip_recheck_check: OK") in tests/task_runs.cmake
- [X] T006 [US1] Implement the scale_share_v2 key rule in recheckBriefConstraints in src/orchestration/critique_iteration.cpp: only when the key field would be "broken" under v1; conditions of FR-002 (both songs declare their key; declared key after equals before, or equals the asked key by tonic and pitch-class set; round6(share after) >= round6(share before)); then status `kept_estimate_flipped` and the warning of contracts/key-recheck.md
- [X] T007 [US1] Pass the rule through recheckGate and iterateCritique (`o.keyRecheck`) in src/orchestration/critique_iteration.cpp; round.recheck keeps toJson()

## Phase 4: User Story 2 - an edit that really leaves the key is still rejected (P1)

**Independent test**: the same core test, edits (a) notes up 5 semitones, declared key unchanged and (b) declared key changed
to G major with the notes of story 1: both broken [key] with key_check outcome "rejected".

- [X] T008 [US2] Add the two rejection cases and the undeclared-key case (`keyDeclared` false before and after) to tests/orchestration/recheck/key_flip_recheck_check.cpp, each asserting broken [key] under both rules
- [X] T009 [US2] Write the reasons `share_lowered`, `declared_key_changed`, `key_not_declared`, `share_not_measurable` into the rejected key_check in src/orchestration/critique_iteration.cpp

## Phase 5: User Story 3 - the record says what the estimate did (P2)

**Independent test**: key_check of each flip case holds rule, asked, estimate_before/after, margin_before/after,
scale_share_before/after, declared_before/after, outcome, reason.

- [X] T010 [US3] Build key_check per data-model.md ("margin_before, margin_after | number or null"; "scale_share_before, scale_share_after | number or null ... 6 decimals"; "declared_before, declared_after | ... or \"not declared\""; outcome `warning` | `rejected`) and write `key_check` and `warnings` in RecheckResult::toJson only when set, in src/orchestration/critique_iteration.cpp
- [X] T011 [US3] Assert every key_check field of the flip, share-lowered and declared-key cases in tests/orchestration/recheck/key_flip_recheck_check.cpp
- [X] T012 [US3] In the loop's recheck step use `o.keyRecheck`, set `s.warning` (warnings joined with "; ") and `s.keyCheck`, keep reason `kept` when nothing broke; write `warning` and `key_check` in LoopStep::toJson only when set, in src/orchestration/autonomy/autonomy_loop.cpp
- [X] T013 [US3] `studio auto run --key-recheck estimate-v1|scale-share-v2`: parameter `key_recheck` (absent: scale-share-v2; other values exit 2 `studio.usage.key_recheck` before anything is written), catalog text in kRunParams, in src/cli/studio/studio_auto.cpp; flag mapping in src/cli/studio/studio_core.cpp
- [X] T014 [US3] Write the CLI test tests/orchestration/recheck/key_flip_auto_run.cmake with the mock script tests/orchestration/recheck/key_flip/flip.json: run, read back with `studio auto log`; default: the recheck step has reason `kept`, a `warning` and `key_check.outcome` "warning"; with `--key-recheck estimate-v1`: code `orch.recheck.broken`, reason containing `brief.key`; `--key-recheck maybe`: exit 2; planted logs (warning removed; step refused) must fail the judge
- [X] T015 [US3] Register `cli.mg4237_key_flip_auto_run` in tests/task_runs.cmake (needs midigenesis_ws, PASS "mg4237_key_flip_auto_run: OK")

## Phase 6: User Story 4 - what was not affected is judged as today (P2)

- [X] T016 [US4] In tests/orchestration/recheck/key_flip_recheck_check.cpp: for the baseline, the velocity edit, the tempo edit and a brief without key, toJson().dump() under the default equals the dump under estimate_v1, and no key_check or warnings key appears

## Phase 7: Polish

- [X] T017 Read-through: no file of another agent edited (revision_arms.cpp), mg_core still Qt-free, no MGL schema change, the estimate code untouched
- [X] T018 [round 2] Configure (new test files), build mg_core_tests and midigenesis_ws, run `ctest -N` then the regex of quickstart.md and the related tests listed there
- [X] T019 (Closed: not asked for: governance.test_audit_complete isn't a registered test.) [round 2] tests/test-audit.tsv census rows for the two new tests (`-DBLESS=ON` of governance.test_audit_complete) if CI asks for them

## Phase 8: Lead and research changes (2026-12-22)

- [X] T020 Give `studio auto album` and `studio auto revise` the `--key-recheck` option (one parameter helper in src/cli/studio/studio_auto.cpp, flag mapping in src/cli/studio/studio_core.cpp, catalog entries); `AlbumRunOptions.keyRecheck` to every track loop in src/composer/autonomous_album.cpp; `ArmOptions.keyRecheck` to every round's re-check in src/orchestration/revision_arms.cpp; the rule enum in include/midigenesis/orchestration/key_recheck_rule.h
- [X] T021 Make `estimate_v1` the default everywhere (core options and parameters, the three commands' absent value); the studio window's album loop panel (src/gui/album_loop_panel.cpp) names `ScaleShareV2`
- [X] T022 FR-012: `RecheckResult.hint` (never serialised) when the key field alone broke under estimate_v1 and scale_share_v2 would keep it; carried by `LoopStep.hint`, `ArmRound.hint` and `AlbumRun.keyHints`; the three commands put each hint into the command's warnings
- [X] T023 Tests: core test names scale_share_v2 for the kept cases, checks the default equals estimate_v1 byte for byte (flip and story 4), the hint and its absence, and the revise arm's rule and default; CLI test runs scale-share-v2 by name, estimate-v1 with the hint in the warnings (planted envelope without warnings), no option = estimate-v1 on two fresh copies, and the option on album and revise
- [X] T024 Spec, contract, research, plan, data model and quickstart follow the new default, FR-007/FR-009/FR-012 and the known limit of the loop's own `brief.key` check

- [X] T025 FR-012 changed (research's check): the hint goes to standard error only (`keyHint` in src/cli/studio/studio_auto.cpp), never into `warnings`; fixtures key_flip/base.mgl, flip.mgl, revise-constraint.json, revise-brief.json, album.json, album.scripts.json; the CLI test's `old_rule_case` checks run, revise and album (refusal for the key alone, answer equal without the option and with estimate-v1, and with OLD_WS when given; stderr names the option once; planted hint in `warnings` fails)
- [X] T026 [round 2] Run the CLI test once with `-DOLD_WS=` set to a midigenesis_ws built before MG-4237 (for example the integ/w1-batch-q base build) and confirm the album fixture refuses t2's repair for the key alone (its hint on standard error)

## Dependencies

T002-T003 before every story; T004-T005 (test) before T006; US2 and US3 extend the same files after US1; T012-T015 need T003;
T018 last.

## Parallel examples

T004 and T003 touch different files; T013 and T010 too.

## Implementation strategy

MVP is US1 (T002, T004-T007). Then US2/US3 in the same files, the loop and the CLI, then US4.

## Phase 9: Convergence

Written on 2026-12-23 after an independent reader's finding (no test noticed when the studio window fell back to the old
rule); not compiled, so every box stays open until the build has run.

- [X] T027 Keep the options of the album loop panel's last run readable (`AlbumLoopPanel::runOptions()` in src/gui/album_loop_panel.h and src/gui/album_loop_panel.cpp) per FR-013 (partial: written)
- [X] T028 Test slot `keyFlipIsKeptAsInThisWindow` in tests/gui/test_album_loop_panel.cpp: a run with the window's options refuses no repair only for the flipped key, the same run under estimate_v1 does, per FR-013 and SC-006 (partial: written)
- [X] T029 Build, run the regex of quickstart.md, then apply C:/GIT/MidiGenesis-tmp/spec-handover/planted-4237-window-old-rule.patch and see `test_album_loop_panel` fail per SC-006 (missing)

T018, T019 and T026 to T029 run on 2026-12-23 in trial/reader-fixes-1 (4b33fa6408): converge.md, "Run". T019 needed no
rows: no test asks for them (governance.test_audit_complete is not registered). The fixture key_flip/base.mgl of T025 is
now flip.mgl with revise-ops.json.
