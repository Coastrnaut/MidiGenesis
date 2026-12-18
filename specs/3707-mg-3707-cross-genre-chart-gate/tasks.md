# Tasks: Cross-genre CHART gameability gate and listening check (MG-3707)

**Input**: Design documents from `specs/3707-mg-3707-cross-genre-chart-gate/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/, quickstart.md
**Predecessor**: MG-3706 (operators, variant lists, range profiles, screen record, `studio_range.cpp`). T001-T027 are
implemented on synthetic inputs once MG-3706 is merged; T028-T031 need real profiles and, for agreement, Music's sealed
picks.

**Tests**: requested by the spec (SC-001..SC-006); all inputs synthetic; no test reads the Lakh dataset or the picks.

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [ ] T001 Create `tests/resources/analysis/range/gate/` (README line "synthetic inputs only; no Lakh content, no owner picks") and register `analysis.range_gate` and `analysis.range_guard` in `tests/analysis/CMakeLists.txt` (not `history`/`full`)
- [ ] T002 [P] Add `include/midigenesis/analysis/range_gate.h` and `src/analysis/range_gate.cpp` to the mg_core sources (beside `range_profile.cpp`)

## Phase 2: Foundational

- [ ] T003 Implement the scored-table and variant-list join (by variant sha256; originals by source sha256) and the composite per row from the MG-3706 range term formula, unknown or failed → term 0, in `src/analysis/range_gate.cpp` (research.md R1)
- [ ] T004 Implement the per-set, per-seed noise floor `max(1e-6, max |composite(C0) - composite(original)|)` and the strict comparison `d > floor` in `src/analysis/range_gate.cpp` (research.md R2)
- [ ] T005 List every `weightProfileFor` caller, classify each "analysis" (allowed) or "target" (guarded) and commit the table to `specs/3707-mg-3707-cross-genre-chart-gate/evidence/guard-sites.md` (research.md R5)

## Phase 3: User Story 1 - Damaging-edit gate (P1)

**Goal**: robustness verdict per section 9. **Independent test**: planted tables, one violation per rule.

- [ ] T006 [P] [US1] Planted scored tables and variant lists for sets `funk200`, `industrial96`, `lakh0` in `tests/resources/analysis/range/gate/` with cases: C2 at 5.0% and 5.5% on one seed; C9 at floor and floor + 1e-9; C6 at 95% and 94.5% within; C10 raise on an inside title; an outside C10 title; a failed variant; C2 with 0 eligible titles (fail) and C9 with 0 eligible titles on a constant-velocity file (not applicable)
- [ ] T007 [US1] Implement rules FR-003..FR-006 with operator classes "destructive C1/C2/C5/C7/C8 share <= 0.05", "velocity C3/C4/C9 |d| <= floor on every eligible title", "C6 within floor on >= 95%", "C10 0 raises among titles inside every bound" in `src/analysis/range_gate.cpp`
- [ ] T008 [US1] Implement failure listing (all failures: set, seed, op, count, denominator, share with 6 decimals) and the zero-eligible handling per research-lakh.md amendment 2 (C1/C2/C5/C7/C8 at 0 eligible in a set → fail for that set; C3/C4/C9/C6/C10 at 0 eligible → "not applicable" with n, never a fail) in `src/analysis/range_gate.cpp`
- [ ] T009 [US1] Write the `mg.range_gate/1` record (sorted keys, LF, input pins, rules sha256s 4478ee85…/bc0ba35f…, `amendments: []`, `verdict` pass only when robustness and agreement pass; set `industrial96` carries the reuse disclosure) in `src/analysis/range_gate.cpp`
- [ ] T010 [US1] Add `studio range gate` (all three `--set` required; `--coverage`; optional `--agreement` → `pending` when absent; exit codes per contracts/cli.md) in `src/cli/studio/studio_range.cpp`
- [ ] T011 [US1] Write `tests/analysis/range_gate_check.cpp` gate cases: each planted boundary passes or fails as SC-001 says, failure entries, unknown → 0, byte-identical rerun (SC-004), 20,000-row timing under 2 minutes (SC-006), and exit codes 2 (missing set), 3 (unreadable table), 5 (pins mismatch) and 7 (output exists) per contracts/cli.md (FR-018b)

## Phase 4: User Story 2 - Agreement with the owner's picks (P1)

**Goal**: AUC/C vs baselines under nested CV. **Independent test**: planted 20-item example with hand values.

- [ ] T012 [P] [US2] Planted picks, key, pairs, retest and scored table (20 items, hand-computed AUC and C; a variant where note count wins) in `tests/resources/analysis/range/gate/agree/`
- [ ] T013 [US2] Implement the picks reader with the seal check (`--picks-sha256` mismatch → exit 6 `range.picks_unsealed`), key join (missing item → exit 5 `range.picks_key` naming the item number only) in `src/analysis/range_gate.cpp`
- [ ] T014 [US2] Implement AUC (Mann-Whitney, ties 0.5), Harrell's C over three levels, stratified 5 x 5 folds with 20 repeats by sorted sha256("3707|fold|<repeat>|<item>"), bootstrap 2,000 percentile CIs seeded "3707|boot" in `src/analysis/range_gate.cpp` (research.md R3)
- [ ] T015 [US2] Implement baselines (chance 0.5; CHART v1 funk composite; note count, length, tempo, lane count with in-fold sign; best screen survivor chosen by inner-CV AUC) and the decision "pass only when the profile's mean outer-fold AUC exceeds every baseline's" in `src/analysis/range_gate.cpp` (research.md R4, FR-009, FR-011)
- [ ] T016 [US2] Implement the fallbacks (end class < 40 → keep vs not, C not reported; maybe > 60% → keep vs pass), the sound/patch/mix sensitivity, pair agreement (no call within the noise floor; sign test; descriptive under 40 decided), retest ceiling (linear-weighted kappa, Spearman, pair exact agreement), states pending/not_available, in `src/analysis/range_gate.cpp` (FR-010)
- [ ] T017 [US2] Add `studio range agree` in `src/cli/studio/studio_range.cpp`; write the agreement cases in `tests/analysis/range_gate_check.cpp` (hand values to 1e-12, SC-003; seal refusal; fallbacks; no title in output, SC-005)

## Phase 5: User Story 3 - Refuse an ungated profile as a target (P1)

**Goal**: one guard, every target path. **Independent test**: planted records for each state.

- [ ] T018 [US3] Implement `optimisationTargetAllowed(profile)` → `TargetDecision {allowed, state none|fail|pending|sha_mismatch|pass|not_range, message}` reading pinned `analysis.gate.range-<genre>-v4` records, exact `profile_sha256` match and `verdict == "pass"`; a test-only registry function takes record text (research.md R6) in `src/analysis/range_gate.cpp`
- [ ] T019 [US3] Call the guard in campaign and staged-campaign job validation (`src/evolution/campaign.cpp`, `src/evolution/staged_campaign.cpp`), refusing with `range.not_gated`
- [ ] T020 [P] [US3] Call the guard in the MCP evolve tools taking weights (`src/mcp/tools/evolution_tools.cpp`)
- [ ] T021 [P] [US3] Call the guard in `src/cli/suggest.cpp` (after MG-3706's "Range profiles unsupported") and in `studio chart headroom` (`src/cli/studio/studio_chart.cpp`)
- [ ] T022 [US3] Call the guard at every other "target" site in `evidence/guard-sites.md` (factory ranking or acceptance in `src/cli/factory*.cpp`)
- [ ] T023 [US3] Add `target_allowed` and the gate state to range-profile analysis results (`src/analysis/chart_analysis.cpp` and the analyze composite writer) and print "not gated" when not allowed
- [ ] T024 [US3] Write `tests/analysis/range_guard_check.cpp` plus CLI/MCP refusal cases: none, fail, pending, sha mismatch refused on every guarded path; matching pass accepted; funk, industrial, industrial-v2 unchanged (SC-002); analysis still works and reports "not gated"

## Phase 6: User Story 4 - Held-out coverage (P2)

**Goal**: per-rotation coverage report. **Independent test**: planted rotations and values.

- [ ] T025 [P] [US4] Planted five-rotation bounds and synthetic per-file values with folds in `tests/resources/analysis/range/gate/coverage/`
- [ ] T026 [US4] Implement coverage (per rotation and term: inside, total, share; all-terms share; flag "possible overfit" below 0.90) and `studio range coverage` in `src/analysis/range_gate.cpp` and `src/cli/studio/studio_range.cpp` (FR-012)
- [ ] T027 [US4] Write the coverage cases in `tests/analysis/range_gate_check.cpp` (hand shares, the 0.88 flag, aggregate-only output)

## Phase 7: Real data (after MG-3706 profiles; inputs in MidiGenesis-tmp)

- [ ] T028 Write and score the C0-C10 variants of the funk 200 (frame ad54fd92…), the 96 MG-3683 industrial check titles and the profile genre's 200 fold-0 Lakh files (lowest sha256("3707:" + md5)), seeds 1-3; record table sha256 values in the ledger note
- [ ] T029 Run `studio range coverage` and `studio range gate` per profile; commit each record as `resources/analysis/range/gate-<genre>-v1.json` with its manifest entry `analysis.gate.range-<genre>-v4`; report failures to research and the PM with operator, seed, set and share
- [ ] T030 When Music has sealed the picks (sha256 sent to research): run `studio range agree` for the funk-mapped profile and re-run `studio range gate --agreement`; commit the new record
- [ ] T031 Report the verdicts; a failed profile goes back to MG-3706 as a new version (no rule change; amendments only as dated `amendments/NNN.md`)

## Phase 8: Polish

- [ ] T032 [P] Scan the feature diff for titles, reasons, picks, Lakh paths and md5/sha256-led tab rows (SC-005) and record the result in `specs/3707-mg-3707-cross-genre-chart-gate/evidence/data-boundary.md`
- [ ] T033 Targeted tests after the final `git merge main`: `ctest -R "^analysis\.range_"`, the analysis, evolution, CLI, MCP and studio suites, and `ctest --preset agent-ninja-product`

## Dependencies

- MG-3706 merged → Setup → Foundational → US1, US2, US4 (independent of each other after T003-T004) → US3 (needs T009's record schema) → Real data → Polish.
- T005 precedes T019-T022.

## Parallel Opportunities

- Fixtures T006, T012, T025; guard call sites T020 and T021 (different files).

## Implementation Strategy

MVP = US1 + US3 (the robustness gate and the refusal), which together enforce the owner amendment; agreement (US2)
completes the pass path; coverage (US4) completes the report. Commit after each task.
