# Tasks: Metric-falsification residue (RP-211)

**Input**: spec.md, plan.md, research.md, data-model.md, quickstart.md in `specs/rp-211-metric-falsification-residue/`
**Tests**: none requested; hand counts and the repeat-identity rule are the checks.
**Rules for every task**: outcome-blind (no run folder, cells file, entry result of E04/E41/E64 or any other,
rulings-2026-12-10.md); prune the holdout in any find/grep; no build, binary, token, ctest or provider call before T6;
no edit to frozen, registered, product or test files; no commit.

## Phase 1: Setup

- [X] T001 Create `docs/lab/research-review-audit/rp211-metric-falsification-residue.md` skeleton (title, date EST, status "pre-registered, before T6", outcome-blind statement, sections 1-7)

## Phase 2: Foundational

- [X] T002 Write §1 sources (rev12 781f6bced sha256, e64.cpp:57-69 at 3190b5597, OPP-08, steer12-6 row 10) and the residue rule in `docs/lab/research-review-audit/rp211-metric-falsification-residue.md`

## Phase 3: User Story 1 - Residue list fixed before the run (P1)

- [X] T003 [US1] Write §2 the 19-row residue list (R01..R19: name, kind, unit, named by, rev12 section), the 2 excluded named metrics with their E64 coverage, and the out-of-scope count 103 with its reason in `docs/lab/research-review-audit/rp211-metric-falsification-residue.md`

## Phase 4: User Story 2 - One planted falsifying case per residual metric (P1)

- [X] T004 [US2] Write §3 the case table C01..C19 (base A, edit to B, construct change, expected direction, independent check, room in the expected direction, side effects, rev12 blind spot) in `docs/lab/research-review-audit/rp211-metric-falsification-residue.md`
- [X] T005 [US2] Write §4 the scoring rule and command (released bin-root studio analyze, seed 1, twice, identical command for A and B; holds / falsified / undefined; "on this case") in `docs/lab/research-review-audit/rp211-metric-falsification-residue.md`
- [X] T006 [US2] Write engineering asks (released binary path and sha256, exact analyze flags for an MGL file and fixed seed, JSON field per metric, unknown encoding) in `specs/rp-211-metric-falsification-residue/handoff.md`
- [ ] T007 [US2] Write the 38 MGL fixtures in `docs/lab/research-review-audit/rp211-fixtures/` and their sha256 in §5 of `docs/lab/research-review-audit/rp211-metric-falsification-residue.md` (blocked: written together with their validation by the released binary after T6, so that no unvalidated fixture is hashed)

## Phase 5: User Story 3 - Scoring and report after T6 (P2)

- [X] T008 [US3] Write the §6 result table template (19 rows; A, B, B - A, verdict, binary sha256, repeat identical) and §7 verdict slots in `docs/lab/research-review-audit/rp211-metric-falsification-residue.md`
- [ ] T009 [US3] Validate fixtures with the released binary and score each pair twice (blocked: T6, T007)
- [ ] T010 [US3] Fill §6 and §7; hand each falsified metric to engineering with evidence in `specs/rp-211-metric-falsification-residue/handoff.md` (blocked: T009)

## Phase 6: Polish

- [X] T011 Write `specs/rp-211-metric-falsification-residue/status.md`
- [X] T012 Run quickstart steps 1, 2 and 5; counts match

## Dependencies

T001 → T002 → US1 (T003) → US2 (T004..T006 now; T007 at T6) → US3 (T008 now; T009, T010 after T6) → T011, T012.

## Parallel opportunities

T006 (handoff) beside T004/T005; one writer for the record.

## Implementation strategy

MVP = US1 + the case table (list and directions hashed before the run). Fixtures, scoring and verdicts after T6.

## Phase 7: Convergence

- [X] T013 State in record §4 that a metric absent from the released registry is reported "not in released registry" with no substitute, and that a metric named by the 400 USD study's locked design joins only by a dated amendment before the run, per spec Edge Cases (partial)
