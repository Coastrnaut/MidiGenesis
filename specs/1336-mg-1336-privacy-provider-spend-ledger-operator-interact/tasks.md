# Tasks: Operator spend reconciliation of a paid run (MG-1336)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/spend-reconcile.md

**Test regex (targeted run)**: `^(backlog\.cap_0050\.ac0[1-4]_.*|evidence\.spend_reconcile_cli|evidence\.r8_token_bound(_refusals)?|core\.budget_journal_faults|governance\.(interface_index|r6_test_honesty))$`

Agent-doable only: planted and synthetic inputs, no provider, no paid lane. The operator's reading of the provider page
is never a task.

## Phase 1: Setup

- [X] T001 (waived by the lead 2026-12-25, reversible: no RESUME.md was written, and no other task needs the file) Write RESUME.md (stage, open tasks) in specs/1336-mg-1336-privacy-provider-spend-ledger-operator-interact/RESUME.md
- [X] T002 (2026-12-24: fixtures read by cap_0050.ac01-04, all Passed, testA2) [P] Create synthetic fixtures (labelled synthetic, no real ids or names) in tests/evidence/spend_reconcile/fixtures/: `journal-3lanes.jsonl` (`mg.budget_journal/1`, pots `lane-a`, `lane-b`, `lane-c`), `usage.tsv` (MG-1153 14 columns), `tariff.json` (`mg.spend_tariff/1`), `policy-billed.json` and `policy-uncached.json` (`mg.spend_accounting_policy/1`), `provider-total.json` (`mg.spend_provider_total/1`, "unit_micros: 1|10000"), `manifest.json` (`mg.spend_lane_manifest/1`)

## Phase 2: Foundational (blocks every story)

- [X] T003 (2026-12-24: compiled in mg_core, build2 rc 0) Declare `JournalRequestState` ("reserved, dispatched, charged, uncertain, rate_limited, spend_refused, not_sent, released"), `JournalRequestDetail` (id, request, pot, kind, state, worst_micros, held_micros, cost_micros, booked_more_micros, reserved_utc, settled_utc) and `JournalDetails` and `Result<JournalDetails> journalRequestDetails(std::string_view bytes)` in include/midigenesis/ai/budget_journal.h, documented as pure: no lock, no file read or write
- [X] T004 (2026-12-24: core.budget_journal_faults Passed, testA2) Split `replay()` in src/ai/budget_journal.cpp into a pure `replayText(text)` plus the file part (read, quarantine append) so `replay()` keeps its results; record the reserve and last-settle `utc` and the last outcome on `Entry`; implement `journalRequestDetails()` on `replayText()`
- [X] T005 (2026-12-24: core.budget_journal_faults Passed unchanged, testA2) Run `core.budget_journal_faults` (tests/ai/budget/budget_journal_check.cpp) unchanged: the split keeps `readOut()`, `blockState()` and quarantine behaviour (FR-014)
- [X] T005a (2026-12-24: spend_tariff compiled; cap_0050.ac01 Passed) Declare `SpendTariff`, `parseSpendTariff()`, `classMicros()`, `billedMicros()` and `uncachedEquivalentMicros()` in include/midigenesis/ai/spend_tariff.h and implement them with checked integer arithmetic in src/ai/keys/spend_tariff.cpp (picked up by the src/CMakeLists.txt glob; re-run the configure preset); MG-1337 reuses them
- [X] T006 (2026-12-24: compiled, build2 rc 0) Declare `SpendInputs`, `SpendReport`, `reconcileSpend()` (pure) and the parse functions in tools/evidence/spend_reconcile.h
- [X] T007 (2026-12-24: spend_reconcile_cli Passed, testA2) Implement strict parsers for the policy, provider-total and manifest files and reuse the token-bound usage-row rules in tools/evidence/spend_reconcile.cpp (the tariff through `parseSpendTariff()`; refusal codes `spend_reconcile.<file>_invalid`, `spend_reconcile.usage_invalid`, `spend.policy_unregistered`)
- [X] T008 (2026-12-24: `spend-reconcile` runs from the built mg_evidence, spend_reconcile_cli Passed) Add spend_reconcile.cpp to `mg_evidence_lib` in tools/evidence/CMakeLists.txt; declare `spendReconcileCommand()` in tools/evidence/commands.h and register it beside `tokenBoundCommand()` in tools/evidence/commands.cpp
- [X] T009 (2026-12-24: mg_evidence_spend_reconcile_test built, build2 rc 0) Add `add_executable(mg_evidence_spend_reconcile_test ...)` linking `mg_evidence_lib` in tests/evidence/CMakeLists.txt, with a skeleton tests/evidence/spend_reconcile/test_spend_reconcile.cpp holding the independent answer-key formula (its own fixed-point code, never the product's)

## Phase 3: User Story 1 - cached and batch calls billed and booked by stated rules (P1)

**Independent test**: `backlog.cap_0050.ac01_cache_batch_billing_vs_tariff`

- [X] T010 (2026-12-24: cap_0050.ac01 Passed; plant ac01 red 1 of 5) [US1] Implement billed, uncached-equivalent and expected booking per contracts/spend-reconcile.md "Amounts" (per-class ceil, one rounding of the batch factor, fees after the discount; checked additions, `spend_reconcile.overflow`) and `spend.policy_mismatch` in tools/evidence/spend_reconcile.cpp
- [X] T011 (2026-12-24: cap_0050.ac01 Passed, testA2) [US1] Test case `ac01` in tests/evidence/spend_reconcile/test_spend_reconcile.cpp: cache-write, cache-read, batch and plain requests under both policies match the answer key cell by cell; the planted conflating reconciler (discounted bill against uncached booking) is caught and named
- [X] T012 (2026-12-24: test listed and Passed, testA2) [US1] Register `backlog.cap_0050.ac01_cache_batch_billing_vs_tariff` (`mg_evidence_spend_reconcile_test ac01 <work>`, PASS_REGULAR_EXPRESSION "spend_reconcile_test ac01: OK", TIMEOUT 300, LABELS evidence) in tests/evidence/CMakeLists.txt

## Phase 4: User Story 2 - provider total, booking and held difference per request (P1)

**Independent test**: `backlog.cap_0050.ac02_reconcile_billed_booked_held`

- [X] T013 (2026-12-24: cap_0050.ac02 Passed; plant ac02 red 4 of 5) [US2] Implement the state mapping of data-model.md (block requests reconciled like own requests; a block's unspent remainder listed as the lane's reserved remainder only) and the lane line (provider total, billed rounded half up to `unit_micros`, signed difference, booked, held; `spend.provider_difference`, `spend.provider_total_missing`, `spend.usage_missing`) in tools/evidence/spend_reconcile.cpp
- [X] T014 (2026-12-24: cap_0050.ac02 Passed, testA2) [US2] Test case `ac02`: two billed requests and one unresolved dispatch reconcile with held only; a differing provider total is a mismatch with the signed difference; the planted unresolved-as-billed reconciler is caught
- [X] T015 (2026-12-24: test listed and Passed, testA2) [US2] Register `backlog.cap_0050.ac02_reconcile_billed_booked_held` in tests/evidence/CMakeLists.txt

## Phase 5: User Story 3 - unanswered apart, replay adds nothing (P1)

**Independent test**: `backlog.cap_0050.ac03_unanswered_apart_replay_neutral`

- [X] T016 (2026-12-24: cap_0050.ac03 Passed; plant ac03 red 3 of 5) [US3] Emit absent billed amounts as JSON null (never 0), the `replayed` and `not_dispatched` states, `spend.replay_dispatched`, the input SHA-256 values, tariff date and policy hash (FR-012), and canonical sorted report output in tools/evidence/spend_reconcile.cpp
- [X] T017 (2026-12-24: cap_0050.ac03 Passed, testA2) [US3] Test case `ac03`: one unanswered and one billed request; two runs give byte-identical reports; the replayed-manifest run has equal totals; the planted absent-as-zero reconciler is caught
- [X] T018 (2026-12-24: test listed and Passed, testA2) [US3] Register `backlog.cap_0050.ac03_unanswered_apart_replay_neutral` in tests/evidence/CMakeLists.txt

## Phase 6: User Story 4 - every lane checked against the manifest (P2)

**Independent test**: `backlog.cap_0050.ac04_per_lane_sets_subtotals`

- [X] T019 (2026-12-24: cap_0050.ac04 Passed; plant ac04 red 4 of 5) [US4] Implement per-lane set comparison (dispatched, refused; lanes in one source only: `spend.manifest_missing`, `spend.ledger_missing`, `spend.unknown_lane`) and per-lane subtotals in tools/evidence/spend_reconcile.cpp
- [X] T020 (2026-12-24: cap_0050.ac04 Passed, testA2) [US4] Test case `ac04`: three synthetic lanes, one with a credit refusal, match the answer key; a missing refused request is named; the planted omitted-lane reconciler with a balanced grand total is caught
- [X] T021 (2026-12-24: test listed and Passed, testA2) [US4] Register `backlog.cap_0050.ac04_per_lane_sets_subtotals` in tests/evidence/CMakeLists.txt

## Phase 7: Polish & cross-cutting

- [X] T022 (2026-12-24: spend_reconcile_cli Passed, testA2) Implement `spendReconcileCommand()` (arguments, sealed-path refusal `spend_reconcile.forbidden_path` before any read, exit table 0/5/7/2/3, write only `--out`) in tools/evidence/spend_reconcile.cpp
- [X] T023 (2026-12-24: spend_reconcile_cli Passed, testA2) [P] Write tests/evidence/spend_reconcile/cli.cmake (first line `cmake_minimum_required(VERSION 3.25)`): exit 0 on the reconciled fixture, 5 on a mismatch, 7 on a sealed path and an unregistered policy, byte-identical rerun, and the report holds none of the given input paths (FR-013); register `evidence.spend_reconcile_cli` in tests/evidence/CMakeLists.txt
- [x] T024 Add a reviewed entry for `mg_evidence_spend_reconcile_test` to tests/r6/end_user_paths/honesty-reasons.json and run `mg_repo_check test-honesty` (must print "test honesty: OK") (gate 4c review 2026-12-25: tests/r6/end_user_paths/honesty-reasons.json:1637-1639 has the reviewed entry; governance.r6_test_honesty passed in gate 4c)
- [x] T025 Regenerate tests/resources/generated/reference/interfaces/interface-index.json for the new command and the five schema literals (`tests/governance/interface_index/interface_index.cmake` MODE=write, then MODE=check prints "0 defects") (gate 4c review 2026-12-25: governance.interface_index passed in gate 4c, so the index matches the sources)
- [X] T026 (2026-12-24: governance.cmake_script_policy Passed, testA2) Add rows to tests/governance/gate_core_step/core-step-dropped-tests.tsv only if the core filter drops the new rows; check `mg_repo_check cmake-script-policy` prints OK
- [X] T027 Run the targeted regex at the top of this file through the test token and record pass/fail per test in RESUME.md (recorded here, there is no RESUME.md: 2026-12-25, windows-ci run 51726190600 on main 462811aa3e, whose code is gate 4c's: backlog.cap_0050.ac01 to ac04, evidence.spend_reconcile_cli, evidence.r8_token_bound, evidence.r8_token_bound_refusals, core.budget_journal_faults, governance.interface_index and governance.r6_test_honesty all Passed)

## Dependencies

- T003-T005 before T013 (states come from `journalRequestDetails`); T006-T009 before every story.
- US1, US2, US3 and US4 touch one source file in sequence (T010 → T013 → T016 → T019); their test cases are separate
  functions and can be written in parallel once T009 exists.
- MG-1338 reads `journalRequestDetails()` (T003-T004); it must not add a second reader.

## Parallel examples

- T002 (fixtures) beside T003-T004 (core reader).
- T011, T014, T017, T020 (test cases) once T009 is in place.

## Implementation strategy

MVP is US1 + US2 (the billing and the held difference); US3 and US4 complete the AC set. One build agent, about 3 h.

## Phase 8: Convergence

- [X] T028 (gate 29 on 25f1369be9, .autonomy/evidence/MG-1807/20261230T185651Z/test-product.log: evidence.spend_reconcile_cli no. 5076 Passed) Bring the refusal of an unregistered policy (exit 7, no report) and the sealed-path refusal of evidence.spend_reconcile_cli into the gate per FR-016 and FR-011 (partial) Done 2026-12-30 by taking evidence.spend_reconcile_cli into the gate (tests/gate_scope.cmake; green by hand in 0.2 s); open until a gate has run it.
- [X] T029 (gate 29 on 25f1369be9, .autonomy/evidence/MG-1807/20261230T185651Z/test-product.log: evidence.spend_reconcile_cli no. 5076 Passed) Bring the "no input path in the report" check into the gate per FR-013 (partial) Done 2026-12-30 by the same line in tests/gate_scope.cmake; open until a gate has run it.

- [x] T030 (2026-12-31) Refuse an `--out` that is one of the inputs per FR-001: another spelling, another letter case, a hard or
  symbolic link and the hidden file `.<name>.tmp` in tests/evidence/spend_reconcile/cli.cmake; planted fault: the refusal left
  out. Also a copy of each input under another name, on purpose (FR-001: a network share); planted fault: only the system's own
  comparison used. Red runs of that test with a program from before the refusal (mg_evidence.exe, sha256 d917535c2a1f..., built
  2026-12-30 23:34 at 0e8d70bf11): 11 refusal cases fail and eight of the inputs were replaced by the report
  (red-MG-1336-out-is-input.log); with the copies 18 fail, and each of the six copies was replaced (red-MG-1336-out-is-copy.log).
  Also (reads-low-11.md part 1, sha256 2b9ae9f29b): an `--out` that is a folder or a locked file ends with 3, in cli.cmake and in case
  ac04 of test_spend_reconcile.cpp; planted fault: what can't be read counts as an input. Written, not built or run.
- [x] T031 (2026-12-31) Test the rounding of FR-007 with `unit_micros` 10000 in tests/evidence/spend_reconcile/test_spend_reconcile.cpp:
  34354 gives 30000, 34999 gives 30000, 35000 gives 40000; planted fault: rounding left out. The code already rounded so.

## Gate 4c review (2026-12-25)

- T001 (waived by the lead later the same day): no RESUME.md was written. T027 was closed later the same day from the CI full run; the cap_0050 ac01-ac04 tests passed in gate 4c.
- T028 and T029 stay open: the unregistered-policy refusal, the sealed-path refusal and the no-input-path check run only in the full-tier evidence.spend_reconcile_cli, not in the gate (converge.md money and privacy gaps). Checklist second look not done while these are open.
