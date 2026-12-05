# Tasks: Checks batch: handoffs and the evaluation protocol (MG-851, R6-275)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/cli.md, quickstart.md in this folder.
**Tests**: required (test-first per preamble S5). Named tests: governance.handoff, governance.handoff_negative,
docs.round5_handoff, docs.round5_handoff_negative, governance.evaluation_protocol, governance.r6_repo_check_batch_parity
(plus the seventh batch test governance.evaluation_protocol_negative).

## Phase 1: Setup

- [X] T001 Run `cmake --preset windows-msvc` in the slot and record the baseline `ctest --preset windows-msvc-release -N` names in .autonomy/evidence/MG-851/ctest-names-before.txt
- [X] T002 Record the old verdicts of the three Python checks and the harness on the current tree (exit codes, output) for later comparison, under out/mg851/ (not committed)

## Phase 2: Foundational

- [X] T003 Move the research register loader (port of source_register.load_register) from tools/repo_check/checks/provider_privacy.cpp into tools/repo_check/checks/source_register.h as `gov::loadSources`, unchanged; provider_privacy.cpp includes it (governance.provider_privacy and governance.provider_privacy_negative stay green)

## Phase 3: User Story 1 + 2 (P1) - handoff subcommand

**Goal**: `mg_repo_check handoff` with H0..H12, `--ledger`, `--plant`, `--self-test` (28 cases).
**Independent test**: governance.handoff and governance.handoff_negative pass; parity cases equal.

- [X] T004 [US2] Red step: write the planted cases first in tools/repo_check/checks/handoff.cpp (gov::Plant list of the 17 Round 3, 9 Round 4, info-only and missing-handoff cases) with a stub run that reports no defect; confirm `mg_repo_check handoff --self-test` fails (every defect case missed), log in .autonomy/evidence/MG-851/red-planted.log
- [X] T005 [US1] Implement the H0..H12 rules, information lines, summary and exit codes in tools/repo_check/checks/handoff.cpp (verbatim REAL_GATES keys, ATTRIBUTION patterns, ROUND4_OWNER_CHECKS keys with source comments); `--ledger PATH` override
- [X] T006 [US1] Self-test passes: `handoff selftest: all 28 defects detected`; live run prints `handoff: OK (...)`

## Phase 4: User Story 1 + 2 (P1) - round5-handoff subcommand

**Goal**: `mg_repo_check round5-handoff` with R5H1..R5H8, `--ledger`, `--plant`, `--self-test` (18 defect cases plus clean, stale-info, no-round5).
**Independent test**: docs.round5_handoff and docs.round5_handoff_negative pass.

- [X] T007 [P] [US2] Red step: synthetic 32-ID fixture and the 18 planted cases in tools/repo_check/checks/round5_handoff.cpp with a stub run; self-test fails before the rules exist (red-planted.log)
- [X] T008 [US1] Implement R5H1..R5H8, info lines, counts summary, not-checked case and missing-input exit 2 in tools/repo_check/checks/round5_handoff.cpp (ROUND5_OWNER_CHECKS keys copied verbatim)
- [X] T009 [US1] Self-test passes: `round5 handoff selftest: all 18 defects detected`; live run `round5 handoff: OK (IDs: 32; pass: 32)`

## Phase 5: User Story 1 + 2 (P1) - evaluation-protocol subcommand

**Goal**: `mg_repo_check evaluation-protocol` with the protocol and record rules; harness folded in (27 planted roots).
**Independent test**: governance.evaluation_protocol and governance.evaluation_protocol_negative pass.

- [X] T010 [P] [US2] Red step: the 25 harness cases plus clean and goodrecord roots in tools/repo_check/checks/evaluation_protocol.cpp with a stub run; self-test fails before the rules exist (red-planted.log)
- [X] T011 [US1] Implement the protocol rules (sections, marker, walkthroughs, record form, accessibility table, owner decisions, sources against the register, wording, participant counts) and record rules in tools/repo_check/checks/evaluation_protocol.cpp
- [X] T012 [US1] Self-test passes: `evaluation protocol selftest: all 25 defects detected`; live run `evaluation protocol: OK (8 walkthroughs, 0 records, 8 accessibility checks)`

## Phase 6: User Story 3 (P1) - parity, switch, deletion

**Goal**: parity recorded, registrations switched, old files deleted, names unchanged.
**Independent test**: governance.r6_repo_check_batch_parity passes; ctest -N diff empty; git ls-files lists none of the 4 files.

- [X] T013 [US3] Write .autonomy/evidence/MG-851/parity_run.py (pattern of MG-848) and run it with the scripts present: writes .autonomy/evidence/MG-851/parity.md and tests/repo_check/parity/r6-275.json; every case equal
- [X] T014 [US3] Switch commit: add tests/repo_check/batches/r6-275.cmake (7 registrations, same names, pass expressions and timeouts); replace the old lines in tests/governance/CMakeLists.txt and tests/round5_handoff.cmake with pointer comments; delete scripts/handoff_check.py, scripts/round5_handoff_check.py, scripts/evaluation_protocol_check.py, tests/scripts/test_evaluation_protocol_check.py; in the same commit switch tests/scripts/test_ledger_extend.py, tests/scripts/test_ledger_extend_round5.py and tests/scripts/test_reconcile_no_side_effects.py to the subcommands (MG_REPO_CHECK_EXE environment on governance.ledger_extend_negative, governance.ledger_extend_round5_negative, governance.reconcile_no_side_effects in tests/governance/CMakeLists.txt)
- [X] T015 [US3] Re-run `cmake --preset windows-msvc`; record ctest-names-after.txt and ctest-names.diff (must be empty) under .autonomy/evidence/MG-851/
- [X] T016 [US3] Run governance.r6_repo_check_batch_parity, governance.ledger_extend_negative, governance.ledger_extend_round5_negative, governance.reconcile_no_side_effects and the 7 batch tests; log named-tests.log

## Phase 7: Polish

- [X] T017 Portability scan of the new files (no windows.h, Win32, cmd, powershell, socket or process API) -> .autonomy/evidence/MG-851/portability.log
- [X] T018 Test-count check: `ctest --preset windows-msvc-release -N -R "^(governance\.handoff|governance\.handoff_negative|docs\.round5_handoff|docs\.round5_handoff_negative|governance\.evaluation_protocol|governance\.r6_repo_check_batch_parity)"` gives Total Tests: 6 (regex prefixes also match the seventh batch test; record the actual listing)
- [X] T019 Merge main (commit at once), configure, Release build, full Release ctest `-j 8` below normal; rerun load-related timeouts alone; logs under .autonomy/evidence/MG-851/
- [X] T020 Core-release build and tests: skipped in the slot (B6, gate covers); note in summary
- [X] T021 Write .autonomy/evidence/MG-851/summary.md (command, exit code, log sha256, revision); scan evidence for user home paths and e-mail addresses
- [X] T022 Checklist count 0 (`grep -c "\- \[ \]" checklists/*.md`), final P9 report

## Dependencies

T001-T003 before story phases. Phases 3, 4, 5 are independent (different files) after T003. Phase 6 needs 3-5.
Phase 7 last.

## Parallel examples

T007 and T010 (different files) can be written beside T004; T005/T008/T011 likewise.

## Implementation strategy

MVP: handoff subcommand (Phase 3). Then round5-handoff and evaluation-protocol, then parity and the single switch
commit, then polish.
