# Tasks: One login, one usage record (MG-4944)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/usage-login.md, quickstart.md
**Tests**: required. Plants are patch files outside the repository, named in brackets; each puts one old fault back and must turn its test red.
A box is ticked from a build or test log only.

## Phase 1: Setup

- [ ] T001 `nameLogin` (the variable written as given) in tests/qt/test_claude_cli_usage_reader.cpp; the helpers there ask `claudeLoginFolder` for a login's file name

## Phase 2: Foundational

- [ ] T002 `claudeLoginFolder` and `usageEarlierLoginKeys` in include/midigenesis/qt/cli_studio_route.h and src/qt/cli_studio_route.cpp, by contracts/usage-login.md
- [ ] T003 `oneLoginForEverySpelling` in tests/qt/test_claude_cli_usage_reader.cpp: each row of that contract that this platform has [case-counts, on Windows]

## Phase 3: User Story 1 - A hold counts under every spelling (P1)

**Goal**: one record. **Independent test**: hold under one spelling, send under another: refused.

- [ ] T004 [US1] `aHoldCountsUnderEverySpelling` in tests/qt/test_claude_cli_usage_reader.cpp: four spellings held, another folder not, one record file [text-names-login]
- [ ] T005 [US1] `usageLoginKeyNow()` hashes `claudeLoginFolder` in src/qt/cli_studio_route.cpp

## Phase 4: User Story 2 - Holds already stored under a spelling are kept (P1)

**Goal**: no hold is lost by the update. **Independent test**: record under an earlier name, one look: held.

- [ ] T006 [US2] `holdsUnderAnEarlierSpellingAreTakenOver` in tests/qt/test_claude_cli_usage_reader.cpp: both places, two records, a cleared stop, an unreadable record [own-folder-not-read, one-taken-mark]
- [ ] T007 [US2] `takeOverOldUsage()` goes through the places and keys, `takeOver(place, key)` in src/qt/cli_studio_route.cpp
- [ ] T008 [US2] `aUsedMarkOfAnEarlierSpellingCounts` in tests/qt/test_claude_cli_usage_reader.cpp, `usedBefore()` in src/qt/cli_studio_route.cpp [earlier-mark-ignored]
- [ ] T009 [US2] Batch: an earlier hold under the spelling of the approval, the run under another, in tests/cli/factory/test_factory_hold_before_start.cpp [earlier-names-not-read]

## Phase 5: Polish

- [ ] T010 docs/cli/README.md: the file belongs to the folder, not to its spelling
- [ ] T011 Run quickstart.md and every plant; keep the logs outside the repository

## Dependencies

MG-4858 first. T001, T002 before the rest. US1 before US2.

## Parallel work

T009 is in a file of its own and can be written beside T006 and T008.

## Implementation strategy

US1 with US2 is the smallest safe step: US1 alone would lose the holds stored under a spelling.
