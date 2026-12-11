# Tasks: CLI backend runbook (MG-1224)

**Input**: spec.md, plan.md, contracts/runbook-check.md
**Tests**: requested (SC-001, SC-002).
**Divergence (pipelined)**: MG-1209 (group A preflight) and MG-1215 (group C `--backend cli`) are not on this branch; the
runbook describes them in prose only. Follow-up when they land: add their command lines and extend the check to
`mg_real_run --help`.

## Phase 1: Setup

- [X] T001 Create tests/evidence/cli_backend/runbook.cmake skeleton (EVIDENCE, REPO_CHECK, RUNBOOK or SRC + SELF_TEST)

## Phase 2: Foundational

- [X] T002 In runbook.cmake: collect help (`mg_evidence --help` usage lines by command name; `mg_repo_check list` names; `mg_repo_check --help` text) and the fenced-block lines with `\` continuations joined and line numbers kept

## Phase 3: User Story 1 - the runbook (P1, MVP)

- [X] T003 [US1] Write docs/lab/engineering/runs/cli-backend-runbook.md: when the CLI is allowed (Q2), auth rules (never --bare, refuse with an API-key variable set, Q6), weekly stop and caps (Q3), switch and guard commands (Q4, MG-1220), cell fields and cannot-match list (Q8, MG-1221), never pooled (Q5, MG-1222), transcripts (Q7), repo check (MG-1223); MG-1209/MG-1215 in prose, pending

## Phase 4: User Story 2 - the drift check (P1)

- [X] T004 [US2] In runbook.cmake: per-line rules of the contract (longest command name, options in that command's usage or `--json`; repo check in list, options in --help; `claude ` lines fail; zero lines fail); print `cli-runbook: OK commands=N` or `DEFECT line <n>: ...`
- [X] T005 [P] [US2] Planted runbooks tests/evidence/cli_backend/fixtures/runbook/: ok.md, bad-command.md, bad-option.md, bad-check.md, claude-line.md, empty.md; SELF_TEST mode runs each and expects pass or the named defect, printing `cli-runbook self-test: OK`
- [X] T006 [US2] Register `docs.r8_cli_runbook` and `docs.r8_cli_runbook_selftest` (LABELS docs) in tests/evidence/cli_backend/cli_backend.cmake

## Phase 5: Polish

- [ ] T007 Run `ctest -R "^docs\.r8_cli_runbook"` through the test token
- [ ] T008 Test-audit rows and governance/docs run at the group end

## Dependencies

T001 -> T002 -> T004 -> T006 -> T007; T003 and T005 parallel with T002.
