# Tasks: MG-1209 CLI auth preflight

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/preflight.md
**Tests**: required (planted environments, fake claude only, mocks).

## Phase 1: Setup

- [X] T001 Declare isApiKeyVariable, apiKeyVariables, CliPreflight and cliAuthPreflight in include/midigenesis/ai/claude_cli.h; add authMode, binarySha256, preflightLog to CliRunResult and cliBinarySha256() in include/midigenesis/qt/claude_cli.h

## Phase 2: Foundational

- [X] T002 Implement the Qt-free rules (variable list and ANTHROPIC_*_KEY / ANTHROPIC_*_TOKEN pattern, case-insensitive, sorted names, auth mode "subscription (no API-key variables set)", log line) in src/ai/provider/claude_cli_preflight.cpp

## Phase 3: User Story 1 - refuse when an API-key variable is set (P1)

- [X] T003 [US1] Tests: each of the 11 named variables and one pattern case refused with cli.api_key_env naming it (no value), several sorted, empty value counts, no fake record written, in tests/qt/test_claude_cli_preflight.cpp
- [X] T004 [US1] Run the preflight in runClaudeCli after the argument checks and before the cell folder (contract order) in src/qt/claude_cli.cpp; split the MG-1206 planted-variable test so API-key variables are refused and other credential names are still filtered in tests/qt/test_claude_cli_invoker.cpp

## Phase 4: User Story 2 - log the auth mode when clean (P1)

- [X] T005 [US2] Implement cliBinarySha256 with the path/size/mtime cache and cli.binary_unreadable; return authMode, binarySha256, preflightLog in CliRunResult in src/qt/claude_cli.cpp
- [X] T006 [US2] Cell record falls back to the run's auth mode and binary hash in src/qt/claude_cli_provider.cpp; tests for the clean pass, log line and record in tests/qt/test_claude_cli_preflight.cpp

## Phase 5: User Story 3 - never touch stored credentials (P1)

- [X] T007 [US3] Source-scan test over the CLI backend files (no `.credentials.json`, `.claude.json`, `claude-api.txt`, credential-store calls) and a no-value check on refusal messages in tests/qt/test_claude_cli_preflight.cpp

## Phase 6: Polish

- [X] T008 Build through the build token (configure: new source); run `^test_claude_cli_` and `^(governance|docs)\.` through the test token

## Dependencies

T001 -> T002 -> US1 -> US2 -> US3 (same files); T008 last.

## Strategy

MVP is US1 (the billing guard); US2 records the auth mode (Q2); US3 guards Q6.

## Phase 7: Convergence

- [X] T009 Add a provider case with empty configured auth mode and binary hash: the cell record carries the run's auth mode and the fake's SHA-256 in tests/qt/test_claude_cli_provider.cpp per US2/AC2, FR-006 (partial)
