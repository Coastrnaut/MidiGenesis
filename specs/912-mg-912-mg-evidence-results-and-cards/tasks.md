# Tasks: `mg_evidence results write/check` and `cards fold/check` (MG-912)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/results-cards-cli.md, quickstart.md
**Tests**: requested (FR-009): `evidence.r7_results`, `evidence.r7_cards`
**Gate**: start implementation only after `Merge feat/mg-906-909-evidence-core` is on main and merged into this branch.

## Phase 1: Setup

- [x] T001 Add entries.cpp, pyfmt.cpp, results.cpp, results_commands.cpp and cards.cpp to tools/evidence/CMakeLists.txt (the cards commands are registered in results_commands.cpp, no separate cards_commands.cpp); declare resultsCommands() in tools/evidence/commands.h and append them in tools/evidence/commands.cpp
- [x] T002 [P] Add docs/cli/schema/evidence-results.schema.json and evidence-cards.schema.json, one schema per area as G1 did, covering both commands of each (data-model.md fields)
- [x] T003 [P] Write tests/evidence/results/oracle.py and tests/evidence/cards/oracle.py (python -I, about 125 lines each, which keeps every planted step readable; import evidence.py; print canonical JSON or `error <exit> <message>`) (research D7)
- [x] T003a Allowlist tests/evidence/results/oracle.py and tests/evidence/cards/oracle.py in tools/repo_check/checks/no_python_tooling.cpp as Temporary entries with successor MG-962 (the Python removal), as G1 did for tests/evidence/registry/oracle.py
- [x] T003b Register any planted sha256-like literal of the new test scripts as `input` in tests/fixtures/pins-manifest.json when the governance pin check reports it (none needed if the check stays green)

## Phase 2: Foundational

- [x] T004 Add the writer forms Python needs to tools/evidence/canonjson.h/.cpp as additive changes: `pretty-unicode` (indent 2, sort_keys, ensure_ascii=False) and an indent-1 ASCII pretty form (research D2, D6)
- [x] T005 Implement the freeze.py port in tools/evidence/entries.h/.cpp: entries in experiments-file order (first heading position, last text), fields from `- **Name**: value`, weight, family ("None when empty, starting with none, or `-`; else first word"), moves via `_list`, methods, support rule, sha256 of the text, number, title_of; rulesSha256 and readFrozen (research D1 of MG-911)
- [x] T006 [P] Implement tools/evidence/pyfmt.h/.cpp: Python `str()` of JSON values, `_cell`, `round(x, 6)` as strtod(snprintf("%.6f")) (research D5)

## Phase 3: User Story 1 - results registry (P1)

- [x] T007 [US1] Implement resultsBuild (rows in entry order, problems with Python's wording and repr, unknown `E-` folders sorted), resultsMd and the registry.json dump in tools/evidence/results.h/.cpp (FR-001, FR-003, FR-010)
- [x] T008 [US1] Implement resultsWrite (outcome written/written_with_problems) and resultsCheck (outcome ok/failed, failures in Python's order) in tools/evidence/results.cpp (FR-001, FR-002)
- [x] T009 [US1] Register `results write|check [--root DIR]` in tools/evidence/results_commands.cpp (contract)
- [x] T010 [US1] Write tests/evidence/results/results.cmake: plant the Python self-test root (six synthetic entries, each outcome, one missing folder) twice, run write on both sides, compare registry.json and registry.md bytes, then each of the nine planted check breaks (SC-001); register `evidence.r7_results` in tests/evidence/CMakeLists.txt

## Phase 4: User Story 2 - validity card fold (P2)

- [x] T011 [US2] Implement cardRender (argv `studio metrics card --all [--results a,b] [--markdown DIR --overwrite] --json`, cwd root, QT_QPA_PLATFORM=offscreen set once via mg::platform::setEnv, exit 3 on start failure or non-JSON, exit 5 on `ok: false`) in tools/evidence/cards.cpp (FR-004, FR-007, FR-008)
- [x] T012 [US2] Implement support(), foldE41, foldE43 (worst row per metric, SUPPORT_RANK), foldE44 over mg::analysis::clustersAt with round(rho, 6) in tools/evidence/cards.cpp (FR-004, FR-006)
- [x] T013 [US2] Implement validityFold (removes old E-*.json, refusal reasons, card-results files indent 1, index.json, second render into metric-cards/, summary) and the summary Markdown in tools/evidence/cards.cpp (FR-004, FR-010)
- [x] T014 [US2] Implement validityCheck (citation chain, fresh rendering into `<root>/out/validity-check-<pid>` removed on every path, stale pages, extra pages, summary check) and validitySummaryCheck/indexCounts in tools/evidence/cards.cpp (FR-005)
- [x] T015 [US2] Register `cards fold|check --studio EXE [--root DIR]` and `cards check --summary-only` in tools/evidence/results_commands.cpp (FR-005, FR-007)
- [x] T016 [US2] Write tests/evidence/cards/cards.cmake: copy the experiments file and metric cards into two temporary roots, run the no-result fold, the planted fold (E41 contrary, E43 not_estimable and support rows, E44 matrix with a null cell), the four refusals and the six check breaks on both sides with midigenesis_ws (QT_QPA_PLATFORM=offscreen, timeout), compare every file and result (SC-002, SC-003); register `evidence.r7_cards` (needs TARGET midigenesis_ws and Python3)

## Phase 5: Polish

- [x] T017 Run evidence.r7_skeleton to confirm the help listing still passes with the new commands (it checks presence, not an exact list); no other mg_evidence catalog exists
- [x] T018 Run `ctest -R "^(evidence\.r7_results|evidence\.r7_cards)$"` and the full Release suite through the build token; confirm the repository's results, cards and summary are byte-unchanged (SC-004, SC-005)

## Dependencies

- G1 merged (gate) -> T001..T006 -> US1 (T007..T010) -> US2 (T011..T016) -> Polish.
- US2 depends on US1 (the fold reads the registry). MG-911 depends on T005, T006 and US1.

## Parallel examples

- T002, T003 and T006 touch separate files and can run together after T001.

## Implementation strategy

MVP: US1 (the registry MG-911 needs). Then US2.
