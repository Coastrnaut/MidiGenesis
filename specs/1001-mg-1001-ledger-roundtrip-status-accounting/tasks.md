# Tasks: Ledger roundtrip, stale concurrent allocation refusal, status accounting (MG-1001)

**Input**: specs/1001-mg-1001-ledger-roundtrip-status-accounting/ (spec, plan, research, data-model, contracts/cli.md)
**Tests**: required (FR-012); each driver's planted cases are written before the code they test.

## Phase 1: Setup

- [X] T001 Create tests/ledger_cpp/r8/ with a shared case helper (`_r8_check`, `_r8_run` on ledger/plan copies under SCRATCH, never the repository ledger) in tests/ledger_cpp/r8/common.cmake
- [X] T002 Register governance.r8_ledger_roundtrip, governance.r8_ledger_stale, governance.r8_status_accounting and governance.r8_later_id_ordering in tests/ledger_cpp/CMakeLists.txt (labels governance;ledger_cpp; pass expression `<driver>.cmake: all [0-9]+ cases ok`)

## Phase 2: Foundational

- [X] T003 Repoint the id helpers at tools/ledger/mgid.h: `isMgId` in tools/ledger/round.cpp, `fnum` and `mgIdAtLeast3` in tools/ledger/commands.cpp (canonical form only); add cases for `MG-0042`, `MG-10000`, `MG-1000`, `MG-993` to tests/ledger_cpp/mgid_test.cpp through the exported helpers
- [X] T004 Add the later-id ordering parser (`laterIdOrdering(scope)` -> ids; text `Later-id ordering (kept out of the Dependency line): MG-a[, MG-b]`) to tools/ledger/commands.cpp/commands.h

## Phase 3: User Story 1 - roundtrip (P1)

- [X] T005 [US1] Write tests/ledger_cpp/r8/roundtrip_old.cmake: ledger at round6.baseline_revision (git show) plus the live ledger; roundtrip byte compare; independent string(JSON) compare of id, state, evidence, predecessors for every record; print the canonical SHA-256; planted unknown state (`retired_maybe`) and dangling predecessor on copies refused by validate naming the id

## Phase 4: User Story 2 - stale writes (P1)

- [X] T006 [US2] Write tests/ledger_cpp/r8/stale.cmake: hash H of a copy; writer 1 `set MG-1000 in_progress --note w1` with MG_LEDGER_EXPECT_SHA256=H succeeds; writer 2 `set MG-1001 in_progress` with H refused `stale ledger`, file bytes unchanged; retry with the new hash succeeds and keeps writer 1's note; malformed hash refused; MG_LEDGER_TEST_RACE_FROM planted race refused without a named hash; `validate` with a wrong hash exits 0 and writes nothing (read-only edge case)
- [X] T007 [US2] Implement the refusal in tools/ledger/ledger.cpp: loadLedger remembers the SHA-256 per path; saveLedger compares the on-disk bytes with it and with MG_LEDGER_EXPECT_SHA256 ("64 hex", case-insensitive) before writing; MG_LEDGER_TEST_RACE_FROM copied over the ledger first (tests only); message `stale ledger: expected <h>, found <h>; reload and retry`

## Phase 5: User Story 4 - later-id ordering (P1)

- [X] T008 [US4] Write tests/ledger_cpp/r8/later_id.cmake: the live plan has 17 later-id ordering entries and each parses (ids listed); copy where MG-1005 is pending: `set MG-1004 pass` refused with `MG-1004: pass before later-id ordering predecessor MG-1005 passed`; `premerge check --branch HEAD --base HEAD --ledger <copy> --feature MG-1004` prints `ORDER MG-1004 MG-1005` and exits 1; with MG-1005 set pass in the copy both lines are gone; planted unknown ordering id and a hard-edge cycle refused by validate; a soft edge whose predecessor already depends on the feature is accepted and not enforced (FR-016); `validate` on a copy of the live ledger passes with 16 enforced and 1 soft edge not enforced (SC-004)
- [X] T009 [US4] Implement the validator rules in tools/ledger/validate.cpp (unknown, self, cycle through predecessor and ordering edges, pass before ordering predecessor; soft edges per FR-016) and the ORDER finding in tools/ledger/premerge.cpp for --feature ids

## Phase 6: User Story 3 - status accounting (P2)

- [X] T010 [US3] Write tests/ledger_cpp/r8/status_accounting.cmake: copy with `successor` on a pass feature, `retired` on a pending one, an existing blocked feature; `evidence --stdout` shows the accounting rows (`pass (original)`, successor id and state, `retired: <reason>`), the summary rows `features superseded 1`, `features retired 1`, and the Round 6 row note; `set <retired> pass` refused; unknown successor, self successor, empty reason refused by validate
- [X] T011 [US3] Implement `successor`/`retired` rules in tools/ledger/validate.cpp, the retired refusal in cmdSet (tools/ledger/commands.cpp), the accounting table, summary rows and Round 6 row note in tools/ledger/reports.cpp

## Phase 7: User Story 5 - round8 split (P2)

- [X] T012 [US5] Add planted cases `round8_split_passes`, `round8_below_1000_after_baseline`, `round8_wrong_baseline_count` to selfTest in tools/repo_check/checks/round6_migration.cpp, then the split assertion in auditLedger (records before baseline_count <= MG-993, from it >= round8.first_id, count equals ids <= MG-993)

## Phase 8: Polish

- [X] T013 Configure and build mg_ledger, mg_mgid_test and mg_repo_check through the build token; run the new tests, `^governance\.(round6_migration|owner_review|r6_ledger_cpp|ledger_|round2_audit|r6_mg_ledger|r8_)` and `^(governance|docs)\.` through the test token; record results here
- [X] T014 Regenerate `mg_ledger evidence` and `mg_ledger owner-review --write` with the new tool; commit the reports
- [X] T015 Checklist count is 0 unchecked in specs/1001-mg-1001-ledger-roundtrip-status-accounting/checklists/*.md

## Dependencies

T001-T004 first; then US1, US2, US4, US3, US5 (US3 and US4 both touch validate.cpp: sequential); T013-T015 last.
Tests before implementation within each story (T006 before T007, T008 before T009, T010 before T011).

## Implementation strategy

MVP: US2 and US4 (the concurrency rule and the ordering refusal the lead needs before Round 8 merges); then US1, US3,
US5. One build and one targeted run at the end of the feature.

## Results

- 2026-12-09, slot-1 Ninja Release build through the build token; CTest through the test token (`-j 4 --timeout 900`,
  logs C:\GIT\MidiGenesis-tmp\mg-1000-1004-governance\t4.log, t6.log):
  - passed: governance.r8_ledger_roundtrip, governance.r8_ledger_stale, governance.r8_status_accounting,
    governance.r8_later_id_ordering (16/16 cases, including the planted MG-1004-before-MG-1005 refusal at `set pass` and
    at `premerge check`), governance.r8_ledger_four_digit, governance.r8_mgid_unit,
    governance.r6_ledger_cpp_evidence_diff (fixtures re-recorded for the Round 6 row note, logged in
    tests/ledger_cpp/fixture-changes.md), governance.owner_review, governance.round2_audit.
  - governance.round6_migration fails only on the brief's known `MG-769 notes: ledger value differs from manifest`
    (18 of 23 failing cases name only it; the other 5 are the same live-repository line through the archive cases).
    The planted refusals round8_below_1000_after_baseline and round8_wrong_baseline_count pass; round8_split_passes
    builds on the live ledger and so inherits the MG-769 notes failure until that is resolved on round8/integ.
  - governance.r6_ledger_lint, governance.r6_spec_frozen_at_gate and governance.temp_leak: known failures per the brief.
- Reports regenerated with the branch mg_ledger (`evidence`, `owner-review --write`): Round 6 row note present.
- Two driver defects found by the CTest run and fixed: `_r8_run` split environment and arguments with an empty list
  variable named `env` (so the `--` marker was passed to mg_ledger); the hard-cycle case now uses the live
  MG-1003 -> MG-1001 predecessor.
