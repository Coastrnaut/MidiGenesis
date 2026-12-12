# Tasks: Round wording inventory and allow-list (MG-1184)

**Input**: specs/1184-mg-1184-round-wording-inventory-and-allow-list/ (spec.md, plan.md, research.md, data-model.md, contracts/round-wording-inventory.md, quickstart.md)

**Tests**: requested (spec Independent Tests, SC-001..SC-004): a planted tree under CTest plus the real-tree recount.

**Start condition**: builds and tests only through the build token and test pool (`cmake -P cmake/build_token.cmake`, `-DPOOL=test`), `-j 8` below-normal, own PIDs only. Never edit `research-*` files, the 23 registration paths or gated specs/ folders. No path containing the holdout folder name is listed or opened.

## Phase 1: Setup

- [X] T001 Add `round-wording` to tests/governance/r8/repo_check_subcommands.txt and a stub dispatch entry in tools/repo_check (file tools/repo_check/checks/round_wording.cpp, registered in the tool's CMake source list)
- [X] T002 [P] Create docs/lab/history-words/engineering-joined-terms.txt with `r5_ r6_ r7_ r8_ round_ rounds_ round3_ round4_ round5_ round6_ round7_ round8_ r8f`, one per line (spec FR-002 b)
- [X] T003 [P] Create docs/lab/history-words/engineering-other-meanings.txt with the Edge Cases phrases (`round(`, `math.round`, `[math]::round(`, `round trip`, `round-trip`, `round-robin`, `round robin`, `round number`, `round up`, `round down`, `rounds to`), one per line (FR-004)

## Phase 2: Foundational

- [X] T004 Add read-only `mg_ledger registration-paths` (prints `registrationPaths(repo, "HEAD")`, one per line; exit 2 when empty) in tools/ledger/main.cpp using tools/ledger/repath.h (FR-006)
- [X] T005 Write the planted tree tests/governance/r8/round_wording/ (live "Round 6" on line 3, a `tests/r6_x.cmake` path, a `round-trip` line, an allow-listed folder, a `name` row, joined `r6_stats`, a binary file, a two-word line) and its expected inventory tests/governance/r8/round_wording/expected.tsv (SC-004)
- [X] T006 Write planted bad allow-lists in tests/governance/r8/round_wording/bad/ (empty reason, unknown reason, unknown kind, duplicate row, orphan `name` row, missing file) with the expected messages (FR-005, FR-011)

## Phase 3: User Story 1 - List every live round mention (P1)

**Goal**: the inventory table. **Independent test**: the planted tree gives exactly expected.tsv.

- [X] T007 [US1] Implement the tracked list (`git ls-files -z`), holdout-name drop and binary skip (NUL in the first 8,000 bytes) in tools/repo_check/checks/round_wording.cpp (Edge Cases)
- [X] T008 [US1] Implement the matcher with `std::string::find` on the lowercased line: whole words need a non letter/digit/underscore on both sides; joined prefixes need a non letter/digit before (FR-002); the same rules on the path string for path rows, `folder` or `file-name` by the part matched (FR-001, FR-003), in tools/repo_check/checks/round_wording.cpp
- [X] T009 [US1] Implement the area and kind rules exactly as FR-003 (first match wins) and the other-meaning span rule (FR-004) in tools/repo_check/checks/round_wording.cpp
- [X] T010 [US1] Implement `--inventory [--out FILE]`: header `area\tpath\tline\tkind\tterm\tclass\treason`, rows sorted by path, line, term (FR-001, FR-009) in tools/repo_check/checks/round_wording.cpp
- [X] T011 [US1] Register CTest `governance.round_wording_inventory` in tests/governance/r8/round_wording.cmake (included from tests/governance/CMakeLists.txt), comparing the planted run with expected.tsv byte for byte and passing `--ledger-tool $<TARGET_FILE:mg_ledger>`

## Phase 4: User Story 2 - One shared allow-list with a reason on every row (P1)

**Goal**: the union allow-list and registration paths. **Independent test**: bad lists are refused with one message each; a valid list marks exactly the covered matches `kept`.

- [X] T012 [US2] Implement the allow-list reader (kinds `file`, `folder` ending in `/`, `name`; `#` lines and the header skipped; reasons = the FR-005 published list including research's spellings; errors exit 2 with one message per problem) and the union of the default `research-allow-list.tsv` and `engineering-allow-list.tsv`, with `--allow-list` repeatable and replacing them, in tools/repo_check/checks/round_wording.cpp
- [X] T013 [US2] Run `--ledger-tool` `registration-paths` and class those paths `kept` with reason `registration`; exit 2 on failure or empty output (FR-006) in tools/repo_check/checks/round_wording.cpp
- [X] T014 [US2] Write docs/lab/history-words/engineering-allow-list.tsv with the FR-007 rows: `.autonomy/ledger.json` dated-block, `specs/` gated-spec, frozen records and every tracked `*frozen.json` frozen-record, docs/lab/engineering/rounds/ dated-record, the inventory's own data files this-inventory, `round-wording` and `no_round_wording` check-name (name rows paired with their file rows); no registration path copied
- [X] T015 [US2] Extend tests/governance/r8/round_wording.cmake to run each planted bad list from T006 and require exit 2 and its expected message

## Phase 5: User Story 3 - A recorded baseline per area (P2)

**Goal**: the per-area summary and baseline file for MG-1185. **Independent test**: the planted summary equals the planted live rows per area.

- [X] T016 [US3] Implement `--summary` (`area live_lines= live_files= live_paths= distinct_lines=` per area, then `total`) and `--write-baseline FILE` (`# commit <sha>` line, then `area\tlive_lines\tlive_files\tlive_paths`) in tools/repo_check/checks/round_wording.cpp (FR-008)
- [X] T017 [US3] Add the planted summary expectation tests/governance/r8/round_wording/expected-summary.txt and its comparison in tests/governance/r8/round_wording.cmake

## Phase 6: Polish

- [X] T018 Run the real-tree inventory and the quickstart recounts; record distinct lines, path rows, live counts per area, the run time (FR-012, under 30 s) and a second run's byte-equality in specs/1184-mg-1184-round-wording-inventory-and-allow-list/evidence.md (SC-001, FR-009)
- [X] T019 Run `mg_ledger registration-unchanged --base origin/main` and record the result in evidence.md (SC-003)
- [X] T020 Targeted tests through the test pool: `ctest -R "^governance\.round_wording_inventory$"`, `^(governance|docs)\.` and the repo_check suites

## Dependencies

Setup (T001-T003) -> Foundational (T004-T006) -> US1 (T007-T011) -> US2 (T012-T015; T013 needs T004) -> US3 (T016-T017) -> Polish. US2 and US3 reuse the US1 matcher in the same file, so they run in sequence.

## Parallel examples

- T002 and T003 (separate data files).
- T005 and T006 (separate planted folders) once T001 lands.

## Implementation strategy

MVP is US1 with the planted test; then US2 (needed before any count is trusted, since `kept` changes live counts); then US3's baseline, which MG-1185 consumes.
