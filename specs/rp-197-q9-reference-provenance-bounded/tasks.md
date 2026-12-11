# Tasks: Q9 reference provenance, bounded domain and uniform fallback (RP-197)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/q9-input-files.md, quickstart.md
**Folder**: `docs/lab/research-review-audit/agents-1210b/q9-q11/` (abbreviated `Q/` below)
**Tests**: none as code; validation by quickstart.md steps.
**Blocked tasks**: marked **BLOCKED** with what they wait on; they stay unticked until it exists.

## Phase 1: Setup

- [X] T001 Create the shared folder `Q/` (docs/lab/research-review-audit/agents-1210b/q9-q11/) with LF files only.

## Phase 2: Foundational

- [X] T002 Re-read b98 part 4 §1, b108 §Q9, b85r6 part 5 §5.1, b76 r19-07 and design v6.5 §5/§8 and list departures (research.md D2) for the rule file's §13.

## Phase 3: User Story 1 - one frozen Q9 rule (P1)

**Goal**: rule file with the 14 sections of contracts/q9-input-files.md. **Independent test**: quickstart steps 3, 5, 6.

- [X] T003 [US1] Write `Q/q9-rule.md` §1-§9 (scope and wording; R inclusion rule with the data-model fields and "flagged ... must be false for every row"; events; matching; filter; 9c fail rule; 9a; 9b; 9d bounded domain per research D3).
- [X] T004 [US1] Write `Q/q9-rule.md` §10-§14 (calibration sets and threshold-move log: k_e, k_n, coverage share only upward; census receipt check; fallback pointer to q9-fallback-record.md; departures from b98; known limits).

## Phase 4: User Story 2 - planted cases (P1)

**Goal**: case table with expected values under primary and fallback. **Independent test**: quickstart step 4.

- [X] T005 [US2] Write `Q/q9-cases.md` rows from b85r6 §5.1 (7 positives, 3 near-misses, 12 common-pattern negatives) with constructions sized so the expected value follows from the rule.
- [X] T006 [US2] Add R7's 10 cases (b98 §1.8), r19-07's 3 Q9 cases and b108's 4 planted negatives to `Q/q9-cases.md`.
- [X] T007 [US2] Add branch cases so each of the 12 branches has >= 1 pass and >= 1 fail; write the branch coverage table and totals in `Q/q9-cases.md`.

## Phase 5: User Story 3 - provenance and census check (P1)

- [X] T008 [US3] Write the engineering handoff `specs/rp-197-q9-reference-provenance-bounded/handoff-engineering.md` (MG-1145 census fields incl. every reference source; q9-reference-list.json; emittability report; calibration runs; oracle and fixtures), naming file hashes.
- [ ] T009 [US3] **BLOCKED (MG-1145 census receipt)** Apply the census receipt check of `Q/q9-rule.md` §11 to the committed receipt and record "0 sources missing" or the missing list in status.md.

## Phase 6: User Story 4 - uniform fallback (P2)

- [X] T010 [US4] Write `Q/q9-fallback-record.md` (state `open`, two branch texts verbatim, exposure field, refusal conditions, blank `(owner)` and `(Q9R)` cells).
- [ ] T011 [US4] **BLOCKED (owner words or Q9R PASS, before registration)** Fill the fallback record with one branch.

## Phase 7: Polish

- [X] T012 Hash `Q/q9-rule.md` and `Q/q9-cases.md` (sha256, LF bytes) and write `specs/rp-197-q9-reference-provenance-bounded/status.md` (hashes, counts, hand recomputation of a 6-case sample, blocked receipts).
- [X] T013 Run quickstart.md steps 1-7 and record results in status.md.
- [ ] T014 **BLOCKED (Q9R, non-writer, blind to arm outcomes)** Q9R PASS record naming the rule and case hashes, calibration report hash and enumeration-bound acceptance.

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005..T007 -> T012 -> T013. T008 after T004. T010 after T004. T009 after MG-1145.
T011 and T014 after calibration receipts (engineering) and the reviewer.

## Parallel opportunities

T008 and T010 can run beside T005-T007 (different files).

## Implementation strategy

MVP = US1 + US2 (rule and cases, hashed). Then handoff and fallback template. Blocked items close outside this run.
