# Tasks: Claims-versus-code delta audit (RP-168)

**Input**: spec.md, plan.md, research.md, data-model.md, quickstart.md

## Phase 1: Setup

- [X] T001 Run `git fetch origin` and record the full origin/main commit id in docs/lab/eng-support/claims-code-delta.md (header)

## Phase 2: Foundational

- [X] T002 Read docs/lab/round6/paper-code-mismatches.md at the audited commit and list the 17 items of the spec's Clarifications

## Phase 3: User Story 1 - Re-check open mismatch items (P1)

**Independent test**: 17 rows, each with a state in {fixed, partly fixed, open} and path:line evidence.

- [X] T003 [US1] Re-check items 1, 2, 3, 5, 6, 8, 9, 10 with `git show`/`git grep` and write their rows in docs/lab/eng-support/claims-code-delta.md (Part 1)
- [X] T004 [US1] Re-check items 11, 12, 13, 14, 15, 16, 17, 19, 23 and write their rows in docs/lab/eng-support/claims-code-delta.md (Part 1)

## Phase 4: User Story 2 - New findings (P1)

**Independent test**: every finding has Claim, Code, Severity, Fix, Acceptance test; 7 areas reported.

- [X] T005 [P] [US2] Scan README.md and docs outside docs/lab, Round 5 contracts (specs/612..643/contracts), CLI usage strings (src/cli, src/cli_ws), MCP tool descriptions (src/mcp), role profiles (src/orchestration) and count markers; write findings ordered by severity, top 10 first, and the area coverage table in docs/lab/eng-support/claims-code-delta.md (Part 2)

## Phase 5: Polish

- [X] T006 Structure check with an inline `python -I -c` count over docs/lab/eng-support/claims-code-delta.md (17 Part 1 rows, 5 fields per finding, 7 areas) and `git status --short` limited to the two allowed paths
- [X] T007 Write specs/rp-168-claims-code-delta/status.md (commit, counts, checklist state 0 unticked)

## Dependencies

T001 -> T002 -> (T003, T004) ; T001 -> T005 ; all -> T006 -> T007. MVP: US1.
