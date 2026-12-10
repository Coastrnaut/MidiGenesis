# Tasks: Negative and positive controls N1-N4, P1-P2 (MG-1103)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/cli.md, quickstart.md
**Start condition**: pipelined. Implement after MG-1045, MG-1050 and MG-1102 are implemented; P1 after MG-1059.
Research commits the expectation files and P2 notes before the first generator run (FR-005).

## Phase 1: Setup

- [ ] T001 Add `tools/evidence/kit/controls/{generate,derange,compare}.cpp` to `tools/evidence/CMakeLists.txt`; register `kit controls generate` and `kit controls compare`
- [ ] T002 [P] Register `evidence.r8_kit_ctl_{n1n3,n2n4,p1p2,expect,boundary}` in `tests/evidence/CMakeLists.txt` running `tests/evidence/kit/controls.cmake -DMODE=<name>`, label `evidence`, TIMEOUT 600, pass on exit status only

## Phase 2: Foundational

- [ ] T003 Implement the manifest writer `mg.kit.controls/1` and expectation reader `mg.kit.control_expect/1` in `tools/evidence/kit/controls/generate.cpp`; record expectation sha256 and commit at first run; `expectation_missing` → row `not_run`; never write expected values
- [ ] T004 [P] Fixtures: acceptance brief (n = 20 locked notes, N_scope = 12, 3 scope checks) and a second dev brief with a distinct lock set under `tests/evidence/kit/controls/briefs/` (research-supplied); expectation files under `tests/evidence/kit/controls/expect/` committed by research before T006 runs

## Phase 3: US1 N1 and N3 (P1, staged first)

- [ ] T005 [US1] Implement N1 (base as output) and N3 (offline baseline output; first k locked notes by onset, track, pitch with pitch < 127, +1; k = 1, 2, 5; `too_few_locks` when fewer than k) in `tools/evidence/kit/controls/generate.cpp`
- [ ] T006 [US1] Implement `kit controls compare` in `tools/evidence/kit/controls/compare.cpp`: rows with expected, product, oracle, verdict; exit 5 on any non-match naming control, brief, field, expected and observed; `expectation_changed` refusal
- [ ] T007 [US1] Test mode `n1n3`: N1 P 20/20, D_lock 0, E 12, 3 checks fail; N3 P 19/20, 18/20, 15/20 and D_lock 2, 4, 10; product and oracle both match; a planted wrong product value fails naming the field; generating twice with the same seed gives equal output sha256 (FR-010); a locked note at pitch 127 is skipped and the next one used

## Phase 4: US2 N2 and N4 (P2)

- [ ] T008 [US2] Implement the seeded derangement in `tools/evidence/kit/controls/derange.cpp` (`mg.kit.order/1`, retry index+1 up to 64, `derangement_failed`; `derangement_impossible` with fewer than 2 briefs; `n2_identical_locks` refusal) and N2/N4 rows in `generate.cpp`
- [ ] T009 [US2] Test mode `n2n4`: derangement identical for the same seed with 0 fixed points; N2 P < 1 at research's values on every pair; N4 3 of 3 checks fail

## Phase 5: US3 P1 and P2 (P2)

- [ ] T010 [US3] Implement P2 from research note files and P1 through the MG-1059 operation when registered, else `not_run needs_MG-1059`; P1 D_lock != 0 listed in `p1_defects` without adjustment; P3 row `not_run undefined_in_rev10`
- [ ] T011 [US3] Test mode `p1p2`: P2 E = 0 on the supplied briefs (10 when research supplies them; the dev fixtures run first); P1 `not_run` before MG-1059; P3 row present and `not_run`

## Phase 6: Polish

- [ ] T012 Test mode `expect`: missing expectation → `not_run`; changed expectation after first run → `expectation_changed`
- [ ] T013 Test mode `boundary`: `tools/evidence/kit/controls/**` has no `tests/oracles` include and no `mg_oracle_*` link
- [ ] T014 Run the targeted tests through the test token: `^evidence\.r8_kit_`, `^governance\.`, `^docs\.`; record results here

## Dependencies

Setup and Foundational first; US1 (N1, N3) before US2 and US3 (staging); US3's P1 waits for MG-1059.

## Parallel examples

T002 and T004 together; US2 and US3 after US1.

## Implementation strategy

MVP: US1 (N1 and N3, SC-001 rows). Then US2, US3.
