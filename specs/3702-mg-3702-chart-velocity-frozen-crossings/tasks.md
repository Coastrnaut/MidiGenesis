# Tasks: CHART crossings read with velocity_range held at O (official reading)

**Input**: Design documents from `specs/3702-mg-3702-chart-velocity-frozen-crossings/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/official-reading.md

## Phase 1: Setup

- [x] T001 Confirm the slot-2 Release build has midigenesis.exe and mg_evidence.exe (build/windows-msvc-ninja/Release). No product change is planned.

## Phase 2: Foundational

- [x] T002 Add `official_reading(final_doc, o_doc, step_id=None, o_scorer_sha256=None)` to scripts/experiments/review/accept.py. It is a pure function over the two suggest documents and returns the data-model `official` block:
  - vr_eff = min(vr_step, vr_o) and chart = raw - w*(vr_step - vr_eff);
  - status is "held at O", "not widened" or "velocity_range absent";
  - record_only.decision_184 and record_only.cap05 each carry `label: "record-only"`;
  - a weight mismatch above 1e-12 raises Error.

## Phase 3: User Story 1 - The verdict uses the official reading (P1)

**Goal**: The goal cause and the witness goal margin read the official CHART.
**Independent test**: Planted widened, equal and narrowed cases (T008).

- [x] T003 [US1] Wire verdict() in scripts/experiments/review/accept.py:
  - set out["official"] = official_reading(s["final"], s["original"], c["final"].get("id"), out["reader_sha256"]);
  - the goal cause compares official.chart > GOAL, with the text from contracts/official-reading.md item 3 (today's text when official == raw);
  - an O that cannot be scored stays an "error" verdict, as today;
  - the gain records keep raw scores.
- [x] T004 [US1] In witness(), make the goal margin read v["official"]["chart"] (observed, slack, passes). The file is scripts/experiments/review/accept.py.
- [x] T005 [US1] Add rule id "VRO_242" to rule_modes() (enabled, blocking) and to rule_table() (function official_reading) in scripts/experiments/review/accept.py.

## Phase 4: User Story 2 - Record-only readings labelled (P2)

- [x] T006 [US2] Make the decision_184 line flag "grandfathered (decision 184)" for the GRANDFATHERED ids, or for a registration status of grandfathered. cap05 = raw - max(0, w*(vr_step - vr_o) - 0.005). The file is scripts/experiments/review/accept.py.

## Phase 5: User Story 3 - Profiles without the term (P2)

- [x] T007 [US3] Handle the absent term in official_reading(): when the term record or its weight is missing on either side, official = raw, status is "velocity_range absent", cap05 = raw, and there is no error. The file is scripts/experiments/review/accept.py.

## Phase 6: Tests (requested by FR-009)

- [x] T008 Create scripts/experiments/review/tests/velocity_official_test.py with synthetic suggest documents:
  - widened step: raw 0.905 and vr 0.70 vs O vr 0.55. Official is below 0.90, and decision_184 is above goal;
  - planted velocity-only widening of a step: 20 widenings, vr_step from vr_O up to 1.0 with raw = base + w*(vr_step - vr_O). The official verdict is unchanged, with 0 flips;
  - equal case: official == raw;
  - narrowed case: official == raw;
  - absent term: "velocity_range absent";
  - weight mismatch: Error.
  It also runs accept.verdict() end to end on the funk fixture pair, with injected synthetic `scored` documents whose raw CHART crosses only through widening. The verdict cause names the official reading, witness goal passes is false, VRO_242 is in rule_hashes, and scores.final.chart equals the injected raw value.
- [x] T009 Register cli.chart_velocity_official in tests/cli/CMakeLists.txt with the test-file argument `$<TARGET_FILE_DIR:midigenesis>` and MG_BIN_DIR in the environment list. The exit status decides; there is no pass regex.

## Phase 7: User Story 4 - Batch and runner rows (P3)

- [x] T010 [US4] In batch() in scripts/experiments/review/accept.py, give each scored row `official` (from its strict verdict). In experiment.py's acceptance row, add official {chart, raw_chart, above_goal, status} beside the verdict.

- [x] T013 [US1] Add `--parents` (load_parents, registered_o) to scripts/experiments/review/accept.py, after research's correction of item 3: O is the title's registered parent in parents.json (v2). A mismatch or a missing title is an error; without --parents, o_registered reads "not checked". Thread it through accept(), verdict() and batch(), and test it in velocity_official_test.py.

- [x] T014 [US1] Apply research's two acceptance conditions in scripts/experiments/review/accept.py:
  - (1) the VRO_242 row is always written with an official block;
  - (2) without --parents, status is "not computed (O not checked)" and the run is never an official crossing.
  The experiment plan gains an optional pinned `parents` file, passed to accept (scripts/experiments/review/experiment.py, docs/cli/README.md). accept_test's strict-pass edge case gains a planted parents list. A planted case for each condition is in velocity_official_test.py.

- [x] T015 [US1] Handle an O the scorer refuses (decision 243 check) in scripts/experiments/review/accept.py: o_reason, o_unscorable and o_unscorable_batch give "not computed (O not scorable: <reason>)" and never an error or an aborted batch. Add planted range-gate and parse cases, single and --batch, in velocity_official_test.py.

## Phase 8: Polish and verification

- [x] T011 Re-run cmake configure, then build Release through the build token. Run the targeted tests through the test token: `^cli\.chart_(velocity_official|accept|score_batch)$|^core\.experiment_(witness|runner_fixes|arm)$`, plus `ctest --preset agent-ninja-product` because tests/ CMake changed.
- [x] T012 Run the real-case check locally, outside the repository: re-score research's 13 steps and their Os with scorer-f19 (sha256 57375d3d...). Compare with velterm/scores.json (sha256 0a420b4c...) to 1e-6, then apply official_reading. Record only the hash and the counts here (official 0/13, cap05 5).

## Dependencies

T002 → T003..T007 → T008/T009 → T010 → T011 → T012. T008 and T009 are different files and can run in parallel [P].

## Implementation strategy

MVP is US1 (T002-T005, T008). US2/US3 sit in the same helper; US4 is two small wiring edits.

## Evidence (2026-12-18)

- T011: agent-ninja-product passed 2394/2395. core.experiment_arm failed three times on the runner's memory-pressure guard (it needs at least 10 GB free while the suite runs). It does not use acceptance, and it passed alone (65.5 s).
- T008/T009: cli.chart_velocity_official passed. cli.chart_accept, cli.chart_score_batch, cli.morph_score_batch, core.experiment_witness, core.experiment_contract, core.experiment_runner_fixes and core.experiment_entry_points also passed. Scores and stamp are unchanged.
- T012 (local only, nothing copied into the repository): scorer sha256 57375d3d4f5848f67f3ae0dbf2d24756a998ac74a944edc25f3e20abebd58e9a; velterm scores.json sha256 0a420b4cf71d444822db90487b38eb282e8ceef38835ad00c967592c0f437cb0.
  - Every O matches the title's registered parent in research's r7 parents.json.
  - The maximum difference from scores.json is 0.0, within 1e-6.
  - Official crossings: 0 of 13. cap05 crossings: 5. The raw (decision 184) reading has 13.
- T014: 23 of the 24 tests matching cli.chart_* / cli.morph_score_batch / cli.experiment_* / core.experiment_* passed, including velocity_official, accept, score_batch, runner_fixes, arm and atomic_bundles. core.experiment_entry_points was refused by register_queue's memory-pressure guard: about 3.5 GB was free, and the guard needs at least 10 GB. That module is unchanged, and the test passed in the earlier T011 run.
- T015: cli.chart_velocity_official passed, covering planted range-gate (gate.range) and parse ("Chart check failed") O cases, both single and --batch. cli.chart_accept and cli.chart_score_batch also passed.
