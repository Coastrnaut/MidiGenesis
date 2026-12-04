# Tasks: RP-173 Round 5 requirement-to-test traceability

**Input**: specs/rp-173-r5-traceability/ (spec.md, plan.md, research.md, data-model.md, contracts/output-schema.md)

## Phase 1: Setup

- [X] T001 Run `git fetch origin` and record the origin/main commit id in docs/lab/eng-support/r5-traceability.md

## Phase 2: Foundational

- [X] T002 Implement git readers (show, ls-tree, grep at a fixed rev) and spec FR/SC extraction in docs/lab/eng-support/tools/rp173_trace.py
- [X] T003 Implement test-file attribution per feature (MG id in file, CMake comment block, tasks.md/plan.md paths) in docs/lab/eng-support/tools/rp173_trace.py

## Phase 3: User Story 1 - Requirement-to-test table (P1)

**Independent test**: re-run reproduces counts; sampled direct rows confirmed.

- [X] T004 [US1] Implement citation parsing with range expansion and shared-file attribution in docs/lab/eng-support/tools/rp173_trace.py
- [X] T005 [US1] Implement classification (direct = citation + assertion within 40 lines; indirect = term match or citation without assertion; none) with "evidence" path:line in docs/lab/eng-support/tools/rp173_trace.py
- [X] T006 [US1] Write per-feature counts and totals to docs/lab/eng-support/rp173-data.json
- [X] T007 [US1] Hand-verify at least 10 direct rows across at least 5 features and record results in docs/lab/eng-support/r5-traceability.md

## Phase 4: User Story 2 - Untested modules and entry points (P2)

**Independent test**: three listed modules have no include in tests/.

- [X] T008 [US2] Implement include-graph reachability from tests/ over src/ in docs/lab/eng-support/tools/rp173_trace.py
- [X] T009 [US2] Extract CLI command words (src/cli, src/cli_ws) and MCP tool names (src/mcp) and search tests/ in docs/lab/eng-support/tools/rp173_trace.py
- [X] T010 [US2] Assign risk tiers by research.md R5 keywords, review top items by hand, write the tiered list in docs/lab/eng-support/r5-traceability.md

## Phase 5: User Story 3 - Proposed tests (P3)

- [X] T011 [US3] Write the top 10 untested items (ranking per spec Clarifications) in docs/lab/eng-support/r5-traceability.md
- [X] T012 [US3] Write at least 5 proposed tests (name, assertion, fixture, acceptance), at least 3 on "none" or tier-1/2 gaps, in docs/lab/eng-support/r5-traceability.md

## Phase 6: Polish

- [X] T013 Re-run the helper and compare JSON for equality (SC-005); record in docs/lab/eng-support/r5-traceability.md
- [X] T014 Check banned words and AI attribution absence in all outputs; write specs/rp-173-r5-traceability/status.md

## Dependencies

T001 -> T002 -> T003 -> US1 (T004-T007) -> US2 (T008-T010, independent of US1 code but same file) -> US3 (needs US1+US2) -> Polish.
Parallel: T007 hand verification can run while T008-T009 are written. MVP: US1.
