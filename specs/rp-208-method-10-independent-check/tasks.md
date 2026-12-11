# Tasks: Method 10 independent check against Newcombe Table III (RP-208)

**Input**: spec.md, plan.md, research.md, data-model.md, quickstart.md in `specs/rp-208-method-10-independent-check/`
**Tests**: none requested; quickstart steps are the checks.
**Rules for every task**: outcome-blind (no run folder, cells file, lane-log result field or rulings-2026-12-10.md);
prune the holdout in any find/grep; no build, binary, token, ctest, provider call or download; no edit to product,
test, frozen, registered or RC1 text files; no commit.

## Phase 1: Setup

- [X] T001 Create `docs/lab/research-review-audit/rp208-method10-table3-check.md` skeleton (title, date EST, status, sources, outcome-blind statement, sections 1-7)

## Phase 2: Foundational

- [X] T002 Write §1 sources and limits (doi, pp. 2639 and 2641-2642, b11 copy sha256, "transcribed in b11; PDF not cached") and §2 the p. 2639 definitions (methods 8 and 10, margin-zero rule, negative phi, z = 1.959964) in `docs/lab/research-review-audit/rp208-method10-table3-check.md`

## Phase 3: User Story 1 - Research reference values fixed before MG-1129 (P1)

**Independent test**: quickstart steps 1-2.

- [X] T003 [US1] Write the reference function into §3 of `docs/lab/research-review-audit/rp208-method10-table3-check.md`, run it with `python -I` on a scratch copy, record its sha256 and the 18 rows x 2 methods (L, U, phi to 6 dp) beside the printed limits
- [X] T004 [US1] Add the b98 `newcombe()` cross-check (748f80a4b, file sha256) to §3 of `docs/lab/research-review-audit/rp208-method10-table3-check.md`: agreement within 0.000001 on 36/36 row-method pairs (arithmetic on a scratch copy of the function only)
- [X] T005 [US1] Write §4 tolerance and slip-row rules and the match counts (m8 18/18, m10 17/18, largest difference, slip row (1, 97, 1, 1) m10 L) in `docs/lab/research-review-audit/rp208-method10-table3-check.md`, with the statement "fixed before any MG-1129 value was read"

## Phase 4: User Story 2 - Row-by-row comparison with MG-1129 (P1)

**Independent test**: quickstart step 4.

- [X] T006 [US2] Write the §5 comparison table template (18 rows; MG-1129 L, U, precision, z, diffs, verdict) with empty slots in `docs/lab/research-review-audit/rp208-method10-table3-check.md`
- [X] T007 [US2] Write engineering asks (golden file path and commit, CTest log, z used, precision, rows to include) in `specs/rp-208-method-10-independent-check/handoff.md`
- [ ] T008 [US2] Fill §5 from MG-1129's committed goldens and CTest log; record the MG-1129 commit (later than the reference commit) (blocked: MG-1129 recorded pass after T6)
- [ ] T009 [US2] Hand any FAIL or missing row to engineering in `specs/rp-208-method-10-independent-check/handoff.md` and write the §7 verdict (blocked: T008)

## Phase 5: User Story 3 - RC1 text still says method 8 (P2)

**Independent test**: quickstart step 3.

- [X] T010 [US3] Write the §6 grep receipt (file:line, short quote, class, verdict) for manuscript.md and technical-report.md as of today in `docs/lab/research-review-audit/rp208-method10-table3-check.md`
- [ ] T011 [US3] Retake the §6 receipt at comparison time and state the count of RC1 intervals labelled method 10 (acceptance 0) (blocked: T008)

## Phase 6: Polish

- [ ] T012 [P] Re-check the §1 transcription against a cached copy of Newcombe 1998 in docs/lab/pdf (blocked: the research lead caches the PDF; no download here)
- [X] T013 Write `specs/rp-208-method-10-independent-check/status.md`
- [X] T014 Run quickstart steps 1-3 and 5; values, hashes and counts match the record

## Dependencies

T001 → T002 → US1 (T003 → T004 → T005) → US2 (T006, T007 now; T008 → T009 after MG-1129) and US3 (T010 now; T011
after T008) → T013 → T014. T012 independent (blocked).

## Parallel opportunities

T007 (handoff) and T010 (receipt) touch different files from §5 and can run beside T006; one writer otherwise.

## Implementation strategy

MVP = US1: the reference values, fixed and hashed now. US2/US3 comparison waits for MG-1129 after T6.
