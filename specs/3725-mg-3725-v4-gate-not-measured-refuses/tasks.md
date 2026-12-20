# Tasks: a v4 gate that cannot measure refuses the edit

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/check-refusal.md
**Tests**: requested (SC-001: analysis.gate_not_measured_refuses).

## Phase 1: Setup

- [X] T001 [P] Register CTest `analysis.gate_not_measured_refuses` (mg_core_tests `v4_target_check not_measured`, PASS_REGULAR_EXPRESSION "v4_target_check not_measured: OK") in tests/analysis/CMakeLists.txt

## Phase 2: Foundational

- [X] T002 Give `gateJson` a refuse-unmeasured switch in src/analysis/v4_target.cpp: a row with status not_measured becomes status "fail", detail "<reason>_not_measured", and "<reason>_not_measured" is added to failed; `songJson` passes it through; only `checkTarget`'s v4 call sets it

## Phase 3: User Story 1 - hook_not_measured (P1)

- [X] T003 [US1] In parentRows (src/analysis/v4_target.cpp) the no-definition hook row becomes status not_measured (so the switch names it hook_not_measured)
- [X] T004 [US1] Update MG-3718 expectations: tests/analysis/v4_target_check.cpp (hook case), tests/cli/fault_check.cmake and tests/cli/occurrences_join_position.cmake read `hook_not_measured`

## Phase 4: User Story 2 - every unmeasured gate refuses (P1)

- [X] T005 [US2] Case `not_measured` in tests/analysis/v4_target_check.cpp: no hook (hook_not_measured), rules without range, parse, gate terms or the four fault_rise families (each its reason), an unknown gate-term value, and a fully measured check with no `_not_measured` reason; code stays chart.gate.<reason>

## Phase 5: User Story 3 - score, v1 and editGates unchanged (P1)

- [X] T006 [US3] In the `not_measured` case: v1 rows keep not_measured; `scoreTarget` keeps not_measured rows; `editGates` keeps not_measured rows
- [X] T007 [US3] v1 165 `target score` before/after identical, in the combined §9 rerun record (MidiGenesis-tmp/chart2/s9-remedy-<sha>.md). Done 2026-12-19 against main's gated drop build-proto-b07ee67c20: 165/165 `target score` outputs byte-equal with lock and lock-r2 RnB rules; v1 165 median 0.870, 114 below 0.90 (MidiGenesis-tmp/relock-3725/identity.json)

## Phase 6: Polish

- [X] T008 [P] Help text in src/cli/target_cli.cpp and one sentence in docs/cli/README.md: an unmeasured gate refuses with `<gate>_not_measured`
- [X] T009 Build mg_core_tests and midigenesis through the build token; run analysis.gate_not_measured_refuses, analysis.fault_hook_measured, cli.fault_check, cli.occurrences_join_position, cli.target_*

## Phase 7: Research §25 update (User Story 2, FR-007, FR-008)

**Goal**: gate terms follow the parent; unknown terms named on both sides; no-op CHART bit-equal.
**Independent test**: `analysis.gate_not_measured_refuses` cases a, b, c and the no-op equality.

- [X] T010 [US2] In src/analysis/v4_target.cpp parentRows, judge each gate term by what the parent and the edit can measure: both unknown → not applied, named; parent known and edit unknown → row status not_measured (refused on the v4 side as `gate_term_not_measured`), named; parent unknown and edit known → edit's own band, outside → moved entry kind "outside the band (not measured in the parent)"; GateRow gains the named list and gateJson writes it as the row's `not_measured` key only when set ({metric, v1}, v1 null when the parent cannot measure it)
- [X] T011 [US2] In src/analysis/v4_target.cpp, songJson names the v1 side's unknown gate terms only when checkTarget asks (target score bytes unchanged)
- [X] T012 [US3] In src/analysis/v4_target.cpp creditFamilies (MG-3724), use the parent's GRADED when every credited family value equals the parent's (FR-008)
- [X] T013 [US2] In tests/analysis/v4_target_check.cpp notMeasuredCase: case a (unknown in both: no refusal, named on v1 and v4, same row status, v4 chart == v1 chart bit for bit, score has no key), case b (lost in the edit: `gate_term_not_measured`, named), case c (unknown in the parent: out of band fails as gate_term, in band passes); hook-before-gate_term order kept
- [X] T014 [US2] Real-title check: a no-op `target check` of a funk title with development.transformation_diversity unknown, with the lock-r2 rules (MidiGenesis-tmp/chart2/lock-r2/chart2-rnb.json, read-only, `--genre funk`), names the term on both sides, has no `_not_measured` reason and v4 chart == v1 chart; output kept outside the repository. Done: 114 and 139 name development.transformation_diversity on both sides, v4 gate_term pass, no refusal, no-op v4 CHART == v1 CHART (139 was 2e-16 apart on the lock-r2 binary); the 165 no-op checks are graded bit-equal 165/165 and name terms identically on both sides (MidiGenesis-tmp/relock-3725/identity.json)

## Dependencies

T002 → T003 → T004, T005, T006; T008 any time; T010 → T011 → T013 (T012 [P] beside T010); T009 after T013; T014 after T009; T007 last (identity against the recorded remedy2 v1 165 outputs).

## Implementation strategy

US1 first (the field case), then the general switch tests, then the unchanged readers.

## Phase 8: Convergence

- [X] T015 State the research §25 gate-term rule (a term the parent cannot measure is named under not_measured and not applied; one lost in the edit refuses as gate_term_not_measured) in the help of src/cli/target_cli.cpp and in docs/cli/README.md per FR-005, FR-007 (partial)

## Phase 9: Research ruling on 9b87a68b48 (2026-12-20; FR-003, FR-009, FR-010, SC-001b)

**Goal**: one case-b behaviour, visible unmeasured terms in text, an all-unmeasured flag.
**Independent test**: `analysis.gate_not_measured_refuses` and `cli.fault_check`.

- [ ] T016 [US2] In src/analysis/v4_target.cpp parentRows, case b (known in the parent, unknown in the edit) fails the gate_term row itself with reason `gate_term_not_measured` (GateRow failAs), so `target check` and editGates behave alike (editGates zeroes the edit)
- [ ] T017 [US2] In src/analysis/v4_target.cpp, write `gate_terms_all_unmeasured: true` on the gate_term row when no gate term is measured in the parent (v1 side of a check: none measured; v4 side: none applied); only when true
- [ ] T018 [P] [US2] In src/cli/target_cli.cpp printText (check only), one line per side whose gate_term row lists terms: `<side> chart.gate.gate_term not measured: <metric> (parent: measured|not measured) ... [gate_terms_all_unmeasured]`; help text names the flag and that editGates fails case b
- [ ] T019 [US2] In tests/analysis/v4_target_check.cpp notMeasuredCase: the flag on both sides when the only gate term is unknown (no refusal), no flag when one gate term is measured, editGates fails case b (`gate_term` status fail, reason `gate_term_not_measured`, zero true), score rows carry no not_measured key
- [ ] T020 [P] [US2] In tests/cli/fault_check.cmake: the edit drops the kit (groove.kick_bass_alignment measured only in v1); case b exits 5 with `gate_term_not_measured` and the text names the term; the reverse pair passes the term in band (no flag); the edit against itself names the term on both sides with the flag and no gate_term refusal
- [ ] T021 Identity record MidiGenesis-tmp/relock-3725/identity.json: label each comparison (vs the main drop build-proto-b07ee67c20, vs the remedy2 binary with the cause, main's direction wording), and add a numeric-field comparison vs b07ee67c20 for the v1 165 (CHART, graded, family values, gate_value, gate statuses) and for the no-op self check
- [ ] T022 Build mg_core_tests and midigenesis through the token; run analysis.gate_not_measured_refuses, analysis.chart_credited_families, analysis.fault_*, cli.target_*, cli.chart_bytes_mg3527, cli.fault_check, cli.occurrences_join_position; push feat/mg-3724-3725-relock

Dependencies: T016 → T017 → T018 → T019, T020 → T022; T021 after T022's build (needs the new binary).
