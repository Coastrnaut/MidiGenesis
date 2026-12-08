# Tasks: Migrate E15 and E26 to the CLI with equivalence proofs (MG-948)

**Input**: specs/948-mg-948-migrate-e15-e26-to-cli/ (spec, plan, research Z1-Z8, data-model, contract)
**Tests**: required by the spec (equivalence harnesses, failing-verdict guards, old tests on the oracle).

## Phase 1: Setup

- [x] T001 Confirm the M7 blocks (entry.h declarations, entry.cpp registrations, tools/evidence/CMakeLists.txt sources) list e15.cpp and e26.cpp and the oracle export `evidence.r7_oracle_wave7` in tests/evidence/entries/m7/CMakeLists.txt covers scripts/experiments at 99dda71f1

## Phase 2: Foundational

- [x] T002 Point tests/r6/e15/test_e15.py and tests/r6/e26/test_e26.py at the oracle export (load path only, B2) and register research.r6_e15, research.r6_e15_entry_1..4 and research.r6_e26 with MG_R7_ORACLE in tests/evidence/entries/m7/CMakeLists.txt

## Phase 3: User Story 1 - E15 canary egress (P1)

**Independent test**: research.r7_equiv_e15 passes (S/P on the old simulated studio, refusals, missing key, describe, real dry run with volatile poll fields excluded).

- [x] T003 [US1] Port E15 to tools/evidence/entries/e15.cpp: constants (FIXTURES, FLOW_ID, COUNTER_KEYS, METHOD, LIMIT, DEVIATIONS, NETWORK_DLLS, DIAGNOSTIC; none overridable), step `plan` (discover, fill, canary, canary_song, brief_text with universal newlines and lower-cased name order), analyze (unit rows from recorded replies, poll records from steps.json and unit output folders, census, PE import diagnostic, outcome texts)
- [x] T004 [US1] Rewrite scripts/experiments/e15/analysis.py as a 50-120 line step list: catalog call, plan step, write song copies, brief JSON (Python key order) and the mock schedule, polled unit calls, poll records into steps.json, entry analyze
- [x] T005 [US1] Write tests/r6/e15/test_e15_entry.py: every old simulated case old vs new (support, endpoint, bound-only socket, leak, no flow, echo, no categories, poller error), pinned zero endpoints, MG-909 refusals, missing-key case, describe and override refusal, source check, not_run, bounded real dry run (one song, one brief) with poll-timing fields excluded, --plant-difference guard; register research.r7_equiv_e15 and _failing_verdict
- [x] T006 [US1] Real-capture key check (condition 9): confirm the catalog and unit reply keys E15 reads appear in the real dry run's recorded replies, or cite the emitter where the product omits them

## Phase 4: User Story 2 - E26 judge (P1)

**Independent test**: research.r7_equiv_e26 passes (planted bundles old judge vs new analysis, dry run).

- [x] T007 [US2] Port E26 to tools/evidence/entries/e26.cpp: constants (CONTROL, ARMS, PAIRS, CENSUS_SCHEMA, ARM_TIMEOUT, DEVIATIONS), dry-run record, bundle refs with sha256 (`kept_file.hash_mismatch`), control verdict from two control bundles, compare_pair with lineage writers, release_problems, not_run_of, stage_times, census.json (LF bytes), judge texts
- [x] T008 [US2] Rewrite scripts/experiments/e26/analysis.py as a 50-120 line step list keeping the arm orchestration through evidence.py (run-all, clean-room worktree and build, bundle, control copies with random tokens) and naming bundles with sha256
- [x] T009 [US2] Write tests/r6/e26/test_e26_entry.py: every old planted case old judge vs new analysis (result and census.json), changed bundle hash, dry run through the runner old vs new, the runner not_run record (entry text planted after the freeze) old vs new (analyze C1), describe and override refusal, source check, --plant-difference guard; register research.r7_equiv_e26 and _failing_verdict

## Phase 5: User Story 3 - Evidence (P2)

- [x] T010 [P] [US3] Write docs/lab/engineering/rounds/round7/equivalence/e15.md (inputs, classes, verdicts, failure paths, constants and key census, volatile fields, declared differences incl. C22 and no-binaries, path-map rows)
- [x] T011 [P] [US3] Write docs/lab/engineering/rounds/round7/equivalence/e26.md (same sections; orchestration kept in the step list)

## Phase 6: Polish

- [x] T012 Run research.r7_equiv_e15|e26 (+ guards), research.r6_e15*, research.r6_e26, `python -I scripts/experiments/freeze.py --check` (frozen: OK)
- [x] T013 After the final main merge run the targeted tests (feature tests, ^(governance|docs)\., ^evidence\.|^research\.r7_) through the test token and record rc and log times (2026-12-08: research.r6_e26 and governance passed at 00:44 EST rc=0; research.r6_e15_entry_1..4 end not_estimable in the slot Ninja build only (toolsafety fuzz stack overflow 3221225725, same on the oracle, passed on the VS gate build CF2), to be rechecked on the batch gate, see equivalence/e15.md)

## Dependencies

T001 → T002 → (US1: T003 → T004 → T005 → T006) and (US2: T007 → T008 → T009); US3 after its story; T012-T013 last.
Parallel: US1 and US2 touch disjoint files; T010/T011 in parallel.

## Implementation strategy

US1 first (the E15 plan step and analysis are the larger port), then US2, then the reports and the final runs.
