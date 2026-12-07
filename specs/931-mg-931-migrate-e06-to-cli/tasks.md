# Tasks: Migrate E06 edit contracts to the CLI with its equivalence proof (MG-931)

**Input**: `specs/931-mg-931-migrate-e06-to-cli/` (plan.md, spec.md, research.md E1-E4, data-model.md,
contracts/entry-e06.md, quickstart.md); shared design specs/930-mg-930-migrate-e02-to-cli/research.md D1-D9
**Prerequisites**: MG-909, MG-907, MG-922, MG-900 on main; MG-930 T003-T006 (shared entry command) done
**Tests**: required (FR-010, FR-013, FR-015)

## Phase 1: Setup

- [ ] T001 After the predecessors are on main and the group branch has merged main, record the E06 oracle revision in specs/931-mg-931-migrate-e06-to-cli/quickstart.md (the export of MG-930 T002 is reused)

## Phase 2: Foundational

- [ ] T002 Add `entry step --entry Exx --step NAME --run DIR [--case ID|--unit ID|--tag T]` and the step-file reader (listed in steps.json with sha256 and producer; refusals `recorded.unlisted` when the file or its producer call/attempt is absent, `recorded.other_run`, `recorded.missing`, `recorded.hash_mismatch`) in tools/evidence/entries/entry.cpp and recorded.cpp (shared with MG-932, MG-933)

## Phase 3: User Story 1 - short step list (P1)

- [ ] T003 [US1] Port the E06 geometry and decisions literally to tools/evidence/entries/e06.cpp: bar_ticks (metre changes, 4096 cap), end, sounds_in, geometry, windows, lock_window, far, pick, concurrent_target, note_change, new_velocity, case_changes, rt_setup, present, locked_material, lock_id_of, refusal_class, with the old `not_observed: ...` texts
- [ ] T004 [US1] Implement steps `plan` (pair plan, data-model.md), `propose` (MCP score text as compact `json.dumps(score, separators=(",", ":"))`) and `row` (pair row, status values `observed`, `excluded: <step>`, `not_observed: <reason>`) in tools/evidence/entries/e06.cpp
- [ ] T005 [US1] Implement the final E06 analysis in tools/evidence/entries/e06.cpp: case-set check against cases.json (old not_estimable text), catalog check, cases-result.json (indent 1, sorted keys), rate/false_refusal/summarize, binomial p, Wilson, binomial MDE and note, outcome rule and lock-leak note; constants table for describe
- [ ] T006 [US1] Rewrite scripts/experiments/e06/analysis.py as the step list (50-120 lines): `--help`, `lab lock-cases --mode e06`, per pair import, snapshot, step plan, lock add (and remove for locks off), concurrent change by the other principal, proposal (CLI `edit apply` with the ops file from the plan, or MCP read/propose/promote preview+apply with the score from step propose), final snapshot, step row; step files copied to `steps/`; final `entry analyze`
- [ ] T007 [US1] Source check in tests/evidence/entries/test_entries.cpp: the E06 script is 50-120 lines with no geometry, matching, classification or statistics function

## Phase 4: User Story 2 - equivalence proof (P1)

- [ ] T008 [P] [US2] Synthetic planted root generator (seeds 9100..9123, never a registered seed) and real captures of studio and MCP outputs on it into tests/evidence/entries/e06/real/ with a sha256 manifest; key-presence test over contracts/entry-e06.md
- [ ] T009 [US2] Point tests/r6/e06/test_e06.py `ANALYSIS` at the oracle export (load path only)
- [ ] T010 [US2] Equivalence in tests/evidence/entries/equiv_entry.cmake: `mg_evidence equiv run --entry E06 --inputs synthetic|planted` at most 8 pairs; 0 different fields
- [ ] T011 [US2] Failure paths and planted cases in tests/evidence/entries/test_entries.cpp and equiv_entry.cmake: technical failure, not_estimable, not_run; the 7 old planted cases; the five refusals including step files; planted extra and reordered calls
- [ ] T012 [US2] Register CTest `research.r7_equiv_e06` (label research, timeout 900) in tests/evidence/entries/CMakeLists.txt
- [ ] T013 [US2] Write docs/lab/engineering/rounds/round7/equivalence/e06.md (inputs, classes, per-field verdicts, failure records, constants census, code-identity fields, proposed path-map rows)

## Phase 5: User Story 3 - constants and pinned behaviours (P2)

- [ ] T014 [US3] Tests: describe equals the old constants; overrides visible and refused in registered mode; result check rejects `overrides`
- [ ] T015 [US3] Pinned tests: lab lock-cases equals cases.json byte for byte and the pair plans equal the old geometry; both principals exercised; refusal classes (lock_scope, stale, other, named merge-conflict reasons) equal the old classification

## Phase 6: Polish

- [ ] T016 `freeze --check` OK, frozen text byte-unchanged; final merge main, full Release ctest through the token, governance/docs ctest, checklists 0 unchecked; evidence notes in quickstart.md

## Phase 7: Lead and research rulings of 2026-12-07 (new tasks; relayed by the lead)

- [ ] T017 Condition 9/10: classify every studio key the entry reads from its emitter (src file:line) as required or optional; required missing -> exit 5 plus technical-failure record, optional keeps the old default exactly; one planted missing-key case; old silent defaults listed in the entry's equivalence report

## Dependencies

Setup -> T002 -> T003 -> T004 -> T005 -> T006 -> US2; US3 after T005. T008 parallel to T003-T005.

## Implementation strategy

MVP: T002-T006 with the S equivalence of T010; then failure paths, constants, report.
