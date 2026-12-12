---
description: "Task list for MG-1050 theory oracle parity and consumers"
---

# Tasks: Independent theory oracle, part b: parity and consumers (MG-1050, F34-b)

**Input**: `specs/1050-mg-1050-theory-oracle-parity-consumers/` (spec, plan, research, data-model, contracts, quickstart)

**Tests**: required (spec FR-001..FR-010). Boundary passages, expected findings and planted stubs come before the
consumer switch (T002-T004 before T008).

**Implement gate**: starts only after MG-1049 is done in this branch (oracle, goldens, `--plant` switches green).
Never edit `src/`, `include/`, `scripts/experiments/**`, `tests/r6/theory/fixtures*/` or `entries.tsv`; never read
`out/`, experiment outputs or the holdout.

## Phase 1: Setup

- [X] T001 Confirm MG-1049 is done in the branch (its tasks.md fully ticked, `oracle.theory_contract` green); create `tests/oracles/theory/parity/` and `tests/oracles/theory/boundary/{passages,expected}/`

## Phase 2: Foundational (test material before code)

- [X] T002 [P] [US3] Write 3 E51-shaped synthetic replay passages `tests/oracles/theory/boundary/passages/e51_{1,2,3}.notes.json` (mg.theory.notes/1, `passage_id` `synthetic-e51-<n>`, hand-built: one parallel fifth, one clean four-voice passage with a PAC, one crossing) and `expected/e51_{1,2,3}.json` (`{"entry":"E51","working":...,"findings":[{rule_id,tick,voices,subtype?}]}`)
- [X] T003 [P] [US3] Write 3 E52-shaped passages `passages/e52_{1,2,3}.notes.json` (clear G major, clear A minor, a tied flat set) and `expected/e52_{1,2,3}.json` (`{"entry":"E52","key":{key,tied,margin,"tol":"abs:0.00005"}}`, hand Pearson working)
- [X] T004 [P] [US3] Write planted failing oracles `tests/oracles/theory/boundary/stub_exit5.cmake` (prints `validation error: planted` and exits 5) and `stub_badjson.cmake` (prints `{not json` and exits 0)

## Phase 3: User Story 1 - whole-set parity (P1)

- [X] T005 [US1] Add the test-only `compare-number A B REL` subcommand to `tests/oracles/theory/main.cpp` and its row in MG-1049's contract cases (`tests/oracles/theory/contract/cases.txt`: equal, within, outside) and regenerate `tests/oracles/theory/contract/manifest.sha256`; `oracle.theory_contract` must stay green
- [X] T006 [US1] Write `tests/oracles/theory/parity/TheoryParity.cmake`: manifest checks (`tests/r6/theory/fixtures/manifest.json`, `fixtures-v2/manifest.json`, `dev.files` sha256), frozen-list check of the reference files against the reference protocol's sha256 block; grid (v1 set x definitions 1, 2; v2 set x definitions 2; x kk, temperley); stdout byte compare; on a difference the masked JSON compare plus `compare-number ... 1e-12` for `evidence.score`, `evidence.margin`, `evidence.runner_up.score` of `key.estimate`; rejection runs compare exit code and first stderr line (the report prints the rejection count, which may be 0 on the development set; the exit-code rows of MG-1049's contract cover refusals); mutation pass (4 switches, v1 set, definitions 1, kk, stop at first difference); cells to `<build>/oracles/theory/parity/cells.tsv`; last line `oracle theory parity: identical <n>, fallback <m>, failures 0; 4/4 mutations disagree`
- [X] T006a [US1] (FR-013, FR-014) In `tests/oracles/theory/parity/TheoryParity.cmake` write the parity log header (`shared-input: development passages from the product fixture generator`, `claim: port fidelity to the frozen Python reference, not correctness`, `frozen-list: <reference protocol path> <n files> ok`) and, for every difference beyond FR-002's fallback, a divergence row `passage | definitions | profile | field | native | reference | proposed_class | ruling: pending` (classes: oracle port defect, Python reference defect, product defect, spec ambiguity); the test fails on any such row; append the same two disclosure sentences to `tests/oracles/theory/PROTOCOL.md` under Shared derivations
- [X] T007 [US1] Register `oracle.theory_parity` in `tests/oracles/theory/Register.cmake` (requires Python3; FATAL message without it; TIMEOUT 1800, PROCESSORS 2, judged by exit code); build and run it through the token wrappers; any failure is fixed in the oracle, never in the reference

## Phase 4: User Story 2 - product check test uses the native oracle (P1)

- [X] T008 [US2] Add `--oracle <exe>` to `tests/r6/theory/voice/voice_checkers_check.cpp` (run `<exe> check <notes> --definitions 1` through the existing command runner, same comparison, `kind=native`/`kind=python` in the OK line, `oracle error: <path>: <reason>` on a missing or failing oracle)
- [X] T009 [US2] In `tests/core/CMakeLists.txt` theory block: when `TARGET mg_oracle_theory`, pass `--oracle $<TARGET_FILE:mg_oracle_theory>` and no Python options; keep the Python path otherwise; PASS regex `r6_theory_voice_checkers_check: OK .* oracle=ran`; run `core.r6_theory_voice_checkers`

## Phase 5: User Story 3 - E51/E52 boundary (P2)

- [X] T010 [US3] Write `tests/oracles/theory/boundary/EntryBoundary.cmake` per contracts/oracle-flag-and-boundary.md (one separate `check` process per passage; E51 compare (rule_id, tick, voices, subtype); E52 compare key, tied, margin at abs 0.00005; FATAL_ERROR `boundary: <passage>: oracle failed: <reason>` on exit != 0 or invalid JSON; `-DSTUB=` runs the stub instead)
- [X] T011 [US3] Register `oracle.theory_entry_boundary` and the two planted cases `oracle.theory_entry_boundary_planted_exit5`, `..._planted_badjson` (WILL_FAIL) in `tests/oracles/theory/Register.cmake`; run them

## Phase 6: Polish

- [X] T012 Update the two E51/E52 `pending` rows of `tests/evidence/entries/minv/invariants.tsv` to kind `native-new`, test `oracle.theory_entry_boundary`, successor `MG-1050 (call-site switch after the run window)`; run the map check and its self-test
- [X] T013 Run `oracle.theory_parity`, `^oracle\.theory`, `core.r6_theory_voice_checkers`, `governance.oracle_independence`, the invariant-map tests and `^(governance|docs)\.` through the test token (-j 4 --timeout 1800); logs to `specs/1050-mg-1050-theory-oracle-parity-consumers/evidence/`
- [X] T013a Report every divergence row from T013 to the lead with its proposed class for research's ruling; never edit the oracle, goldens or tolerances to remove one (an oracle defect is fixed only under a dated deviation entry with the grid rerun)
- [X] T014 Scope check: no diff under `src/`, `include/`, `scripts/experiments/`, `tests/r6/theory/fixtures*/`, `tests/evidence/entries/crosswalk/entries.tsv`; record `evidence/scope.txt`

## Dependencies

MG-1049 done -> T001. T002-T004 before T010-T011. T005 before T006. US1, US2, US3 are independent after T001
(US2 needs only the oracle). T012 after T011. T013 needs all.

## Parallel examples

T002, T003, T004 are disjoint files; T008 (check program) can be written beside T006 (parity driver).

## Implementation strategy

MVP = US1 (parity proves the oracle); then US2 (first consumer), US3 (entry boundary), map rows last.

Implementation notes (2026-12-10): T013 ran through the test token. Logs are in `evidence/tests-feature.log`, `evidence/tests-gov.log`, `evidence/parity.log` and `evidence/targeted-tests.txt`. Every feature test passed. Parity: identical 1976, fallback 0, divergences 0, 4/4 mutations disagree. T013a: there are no divergence rows, so nothing went to research. The 179 governance/docs failures are all "blocked: integ link fix MG-1006/MG-1026", because mg_repo_check.exe is not linked on this branch. The E51/E52 invariant notes initially had a semicolon, which the map check forbids; it was reworded and the map and self-test passed on the rerun.
