# Tasks: Paper v2 claim table with Holm computed once per family

**Input**: Design documents from `specs/820-mg-820-paper-v2-claim-table-with-holm-computed-once-per/`
**Prerequisites**: plan.md, spec.md, data-model.md, contracts/claims.md, research.md, quickstart.md
**Tests**: required (test-first); named tests `governance.r6_family_holm_once`, `governance.r6_claim_table_rules`,
`governance.r6_claim_table_no_instrument_backing`, `governance.r6_claim_table_weights`. No core build (B6).

## Phase 1: Setup

- [ ] T001 Create tests/r6/paper/claims/claims_common.py: planted-root builder (experiments file with entries of every weight, `Support predicate` lines, an Index-free text read by freeze.load; results/E-NN/result.json + manifest.json; a synthetic inventory with `### CNN - title` sections and `| RN |` rows whose column (e) is the gap type; the repository's claim-table-rules.md copied; frozen.json with its LF sha256), run() for `evidence.py claims`, an independent reference Holm
- [ ] T002 Register the four tests in tests/r6/experiments.cmake (PASS_REGULAR_EXPRESSION "r6_<name>: OK", TIMEOUT 300) and add the four test files to tests/r6/end_user_paths/honesty-reasons.json

## Phase 2: Foundational

- [ ] T003 Add the `claims` command (`holm`, `table`, options `--root`, `--out`; anything else exits 2) and the shared refusals (rules missing or hash differs from frozen.json `claim_table_rules.sha256`: exit 5 naming claim-table-rules.md; registry problem: exit 5; experiments file missing: exit 3) to scripts/experiments/evidence.py

## Phase 3: User Story 1 - Holm once per family (P1)

**Goal**: family-table.json with m = preregistered members and one stats.holm call per family plus one round-level call.
**Independent test**: governance.r6_family_holm_once.

- [ ] T004 [US1] Write tests/r6/paper/claims/test_family_holm_once.py: three-member family p 0.01/0.04/0.03 equals the reference (0.03, 0.06, 0.06) to 1e-12, m = 3; a family with not_run and not_estimable members (m = 3, both named, p used 1, run member adjusted = 3 x raw); round-level m = number of contrast entries with a family, census/check/by_construction/reanalysis in no family; stats.holm called once per family plus once (call count via a wrapper run in-process); double write byte-identical; result-file hashes unchanged; see it fail
- [ ] T005 [US1] Implement `claims holm` in scripts/experiments/evidence.py: families from contrast entries with a family, members in entry order, p used = p_raw for run outcomes with a numeric p else None, one `stats.holm` per family, threshold from `holm_p <`/`<=` in the support predicate (default 0.05), `rule_holds` = outcome support and adjusted p < threshold, round level over all members, schema `midigenesis.r6.family_table.v1`, atomic write of OUT/family-table.json (sorted keys, indent 2, LF), stdout summary with `outcome: family_table_written`
- [ ] T006 [US1] Make T004 pass

## Phase 4: User Story 2 - Statuses follow the frozen rules (P1)

**Goal**: claim-table.json/.md with every inventory reason once and the after status by R2, round-level count vs 6.
**Independent test**: governance.r6_claim_table_rules.

- [ ] T007 [US2] Write tests/r6/paper/claims/test_claim_table_rules.py: newly backed, contrary with a holding support, all-null, support failing on the adjusted p (`measured: not backed after Holm`), changed rules file (exit 5, nothing written, for both commands), family table under other rules (exit 5), every reason once (planted and the repository inventory: 80 rows), round-level count with threshold 6 and `met`, a reason in moves but not in the inventory listed under unknown reasons; see it fail
- [ ] T008 [US2] Implement `claims table` in scripts/experiments/evidence.py: read OUT/family-table.json (exit 3 when missing; exit 5 when its rules_sha256 differs from the rules file), parse inventory reasons and column (e), list every entry whose moves name the reason with role `family member` / `description or check`, after status by precedence contrary > newly backed > null (at least one run, all run null) > not backed after Holm > untested, round level (count, threshold 6, met, reasons), unknown reasons, schema `midigenesis.r6.claim_table.v1`, claim-table.json and claim-table.md rendered from the JSON only
- [ ] T009 [US2] Make T007 pass

## Phase 5: User Story 3 - Instruments and descriptions never back a reason (P1)

**Independent test**: governance.r6_claim_table_no_instrument_backing.

- [ ] T010 [US3] Write tests/r6/paper/claims/test_claim_table_no_instrument_backing.py: reanalysis, check, census and by_construction entries with outcome support listing a reason (reason `untested`, entry role `description or check`), a reason no entry targets (`untested`), a family-less contrast support listing a reason in moves (status unchanged), and 0 reasons newly backed without a rule-holding contrast member of the family across all planted cases; make it pass

## Phase 6: User Story 4 - Every row carries its weight and numbers (P2)

**Independent test**: governance.r6_claim_table_weights.

- [ ] T011 [US4] Write tests/r6/paper/claims/test_claim_table_weights.py: every listed entry has weight, family, moves, p_raw, adjusted_p, support_rule and outcome in JSON and in the Markdown row; null, contrary, not_estimable and not_run rows carry the same columns; Markdown and JSON hold the same reasons, statuses and entries; double writes byte-identical; `claims table` without a family table exits 3; make it pass

## Phase 7: Polish

- [ ] T012 Document the command in the evidence.py docstring and scripts/experiments/README.md
- [ ] T013 Regenerate pins (`cmake -DREASON=... -DCLASS=pins -P cmake/goldens_update.cmake`) in tests/fixtures/pins-manifest.json
- [ ] T014 Re-run `cmake --preset windows-msvc-ninja`, count check `ctest --preset agent-ninja-release -N -R "^governance\.r6_(family_holm_once|claim_table_rules|claim_table_no_instrument_backing|claim_table_weights)$"` (Total Tests: 4), run the named tests through the build token
- [ ] T015 Write evidence under .autonomy/evidence/MG-820/ (command, exit code, log sha256, revision); checklist count 0
- [ ] T016 Open task (divergence, after MG-769): the family table and claim table of record in docs/lab/engineering/rounds/round6/evidence-release/ from the committed results of the registered runs, written by MG-826

## Dependencies

T001-T003 before the stories; US1 (family table) before US2 (the table reads it); US3 and US4 use the US2 command;
Polish last.

## Parallel examples

T004, T007, T010 and T011 are separate test files and can be written together; T005 and T008 share evidence.py and run
in order.

## Implementation strategy

MVP = US1 (family table). Then the claim table (US2), then the guard tests (US3, US4). The files of record wait for
MG-769 and MG-826.
