# Tasks: Holdout-pruned repository search helper

**Input**: Design documents from `specs/3448-mg-3448-safe-search/`
**Prerequisites**: plan.md, spec.md, research.md, contracts/search.md, quickstart.md
**Tests**: planted cases first (constitution Principle V).

## Phase 1: Setup

- [X] T001 Create `tools/repo_check/checks/repo_search.cpp` with the `search` subcommand, the argument rules and usage of contracts/search.md, and an empty search that fails its self-test; add `search` to `tests/governance/repo_structure/repo_check_subcommands.txt`.

## Phase 2: User Story 1 - Search without ever touching a holdout path (P1)

**Goal**: excluded names are never listed, opened or printed. **Independent Test**: `mg_repo_check search --self-test`.

- [X] T002 [US1] In the self-test of `tools/repo_check/checks/repo_search.cpp`, plant in a TempTree `docs/a.txt`, `docs/holdout/b.txt`, `out/r6-holdout/c.txt`, `out/run-holdout-2/d.txt`, `tests/fixtures/r6/holdout/e.txt`, `x/HOLDOUT/f.txt`, `prompts/holdout.json`, `specs/1-convert-holdout/g.txt`, all holding the same text. Expect by text and by name only `docs/a.txt` and `specs/1-convert-holdout/g.txt` (and nothing from `out` when the start folder is `out`), and a record of listed folders and opened files without any excluded path. Add refusals: start folder `docs/holdout`, `docs/holdout/sub`, `../other`, and a root inside a planted `holdout` folder; each exits 2 with an empty record below the excluded folder. (written, not run)
- [X] T003 [US1] Implement in the same file the name rule, the walk from the root to the start folder, the walk below it (no links, default left-out folders of plan.md design 3), the text and name match, `--ignore-case`, the binary rule and the sorted output with counts (FR-001..FR-008). (written, not run)

## Phase 3: User Story 2 - An empty result is trustworthy (P1)

**Goal**: "no match" always names the number of files searched. **Independent Test**: the same self-test.

- [X] T004 [US2] Add planted cases: `src/sub/h.txt` is found from start folders `src`, `src/sub` and `SRC/sub`; a text that occurs nowhere gives `0 matches in <n> files` with n above 0 and exit 0; a missing start folder and an empty one give `nothing searched` and exit 2; a binary file is counted as skipped but found by name; a file whose opening fails (the test's replaced open function says so) gives a warning and the search goes on; a link to a folder is not followed (case left out with a note where the system does not let the test create a link); an ignored-case match. Implement what is missing (FR-009). (written, not run)

## Phase 4: Registration and evidence

- [X] T005 Register `governance.repo_search_selftest` in `tests/repo_check/batches/repo-search.cmake`, add `tests/repo_check/parity/repo-search.json`, and the rows in `tests/governance/dispositions.json` and `tests/test-audit.tsv` (same form as the neighbouring mg_repo_check rows). (written, not run)
- [X] T006 Run quickstart.md steps 1-5 and `^(governance|docs)\.` in the slot; note the time of step 5 in `specs/3448-mg-3448-safe-search/quickstart.md`. (run deferred to the final test run)

## Phase 5: Code review fixes (replace the behaviour of T002-T004 where they differ)

- [X] T007 [US1] [US2] Rewrite the planted cases in `tools/repo_check/checks/repo_search.cpp` for spec FR-001..FR-011: untracked file, ignored and force-added key file with made-up content, the `.gitignore` comparison, holdout spellings and copies, the three exceptions, `no match` with exit 1, the `not searched:` line, `--name` with a folder, unresolvable and foreign roots, and one real temporary git repository. (compiled; written, not run)
- [X] T008 [US1] [US2] Search only git's list of tracked files with the two name rules and the root checks of plan.md design 1-6 in the same file. (compiled; written, not run)

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006. One source file, so nothing runs in parallel. MVP: T001-T003. T007 -> T008 -> T006.
