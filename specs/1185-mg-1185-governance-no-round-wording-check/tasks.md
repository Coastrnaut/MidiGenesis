# Tasks: governance.no_round_wording check (MG-1185)

**Input**: specs/1185-mg-1185-governance-no-round-wording-check/ (spec.md, plan.md, research.md, data-model.md, contracts/no-round-wording-check.md, quickstart.md)

**Tests**: requested (FR-008, SC-001, SC-005): the planted CTest entry plus the real-tree entry.

**Start condition**: MG-1184 implemented (matcher, allow-list union, `mg_ledger registration-paths`, `--write-baseline`). Builds and tests only through the build token and test pool, `-j 8` below-normal, own PIDs only. Never edit `research-*` files, registration paths or gated specs/ folders; never read holdout paths.

## Phase 1: Setup

- [ ] T001 Add the `--check`, `--lower-ratchet`, `--ratchet FILE` and `--base REV` options to the `round-wording` option parser in tools/repo_check/checks/round_wording.cpp (unknown combination exits 2)

## Phase 2: Foundational

- [ ] T002 Implement the ratchet reader in tools/repo_check/checks/round_wording.cpp: rows `area\tlive_lines\tlive_paths`, `#` lines skipped; "duplicate areas, negative or non-integer values are refused (exit 2)"; an area missing from the file has allowed values 0 (data-model RatchetRow)
- [ ] T003 [P] Write the planted fixture tree tests/governance/r8/round_wording_check/ with its own allow-list, other-meaning list, term lists and ratchet: `live/notes.md` with "see round9 notes" on line 2, the same text under an allow-listed folder, a "a round-trip test" line, and a `tests` area with 5 live lines (FR-008)

## Phase 3: User Story 1 - New round wording fails the build (P1)

**Goal**: live matches above the ratchet fail with file, line and word. **Independent test**: the "round9" fixture fails; the allow-listed copy and the other-meaning line pass.

- [ ] T004 [US1] Implement `--check` (reusing MG-1184's tracked list, which drops holdout paths, FR-010) in tools/repo_check/checks/round_wording.cpp: per area compare live lines and live paths with the ratchet; over prints `area lines=<n> allowed=<m>` / `paths=<n> allowed=<m>` and each live `path:line: term`, lines in files from `git diff --name-only <base>` first; exit 1 (FR-001, FR-004, FR-011)
- [ ] T005 [US1] Print `stale allow-list row: <kind> <value>` for rows covering nothing, exit unaffected (Edge Cases) in tools/repo_check/checks/round_wording.cpp
- [ ] T006 [US1] Register `governance.no_round_wording_planted` in tests/governance/r8/round_wording.cmake: runs `--check --root tests/governance/r8/round_wording_check/...` for the round9 fail case (exit 1, output names `live/notes.md`, line 2, `round9`), the allow-listed pass and the round-trip pass

## Phase 4: User Story 2 - No-growth ratchet down to zero (P1)

**Goal**: the ratchet only goes down. **Independent test**: 6 live lines over 5 fails; 5 passes; 4 passes with the hint; a raised value fails.

- [ ] T007 [US2] Implement the below-value hint `ratchet can be lowered: <area> <old> -> <new>` and `0 live round matches` when all values are 0 and nothing is live (FR-005) in tools/repo_check/checks/round_wording.cpp
- [ ] T008 [US2] Implement the base rule: read `git show <base>:docs/lab/history-words/engineering-ratchet.tsv` (base from `--base`, else `MG_ROUND_RATCHET_BASE`, else `HEAD`); fail with `ratchet values only go down: <area> <old> -> <new>` when a value rose or an added row is above 0; skip when the base lacks the file (FR-003, Edge Cases)
- [ ] T009 [US2] Implement `--lower-ratchet`: rewrite only values measured lower, never raise, never add a non-zero row (FR-003) in tools/repo_check/checks/round_wording.cpp
- [ ] T010 [US2] Extend `governance.no_round_wording_planted` in tests/governance/r8/round_wording.cmake with the 6/5/4 cases, a raised value (the test copies the planted tree into its build folder, runs `git init` and commits it there, raises one ratchet value in the working copy and runs `--check --root <copy> --base HEAD`, expecting exit 1 and `ratchet values only go down`) and a `--lower-ratchet` round trip (SC-005)

## Phase 5: User Story 3 - Research's docs/lab and Python covered (P2)

**Goal**: docs/lab is an area of the same check. **Independent test**: a planted docs/lab match counts in area `docs/lab` and fails above its value; an RP-233-kept path passes.

- [ ] T011 [US3] Add a planted `docs/lab/notes/x.md` live match and a research allow-list row keeping `docs/lab/kept/` to tests/governance/r8/round_wording_check/ and the expected area `docs/lab` cases to tests/governance/r8/round_wording.cmake (FR-007)
- [ ] T012 [US3] Write docs/lab/history-words/engineering-ratchet.tsv from MG-1184's `--write-baseline` on the merge tree (every area, including `docs/lab`, at its measured live values) (SC-002)

## Phase 6: Polish

- [ ] T013 Register `governance.no_round_wording` (real tree, environment `MG_ROUND_RATCHET_BASE` passed through, label governance) in tests/governance/r8/round_wording.cmake; record its run time (FR-012, under 30 s) and pass in specs/1185-mg-1185-governance-no-round-wording-check/evidence.md
- [ ] T014 Confirm the rules files hold no regex or wildcard characters (SC-003) by listing them in evidence.md with a fixed-string search for `*`, `?`, `[`, `^`, `$`
- [ ] T015 Targeted tests through the test pool: `ctest -R "^governance\.no_round_wording"`, `^(governance|docs)\.` and the repo_check suites

## Dependencies

Setup T001 -> Foundational T002-T003 -> US1 T004-T006 -> US2 T007-T010 -> US3 T011-T012 -> Polish. US1..US3 edit the same source file, so they run in sequence; T003 can run beside T002.

## Parallel examples

- T002 (source) and T003 (fixture files).
- T011's fixture files beside T009.

## Implementation strategy

MVP is US1 (the check fails on new wording). US2 makes it usable before the renames finish; US3 brings research's area in. The real-tree entry (T013) is registered last, once the ratchet file holds measured values.
