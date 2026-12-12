# Tasks: Glossary and jargon check for maintained docs (MG-1169)

**Input**: specs/1169-mg-1169-glossary-and-jargon-check-for-maintained-docs/ (spec.md, plan.md, research.md R1-R5, data-model.md, contracts/jargon-check.md, quickstart.md)

**Tests**: requested (FR-010, SC-001, SC-003): `docs.jargon_check` and `docs.jargon_check_negative`.

**Start condition**: builds and tests only through the build token and test pool, `-j 8` below-normal, own PIDs only. Never edit research-owned docs under docs/lab (outside docs/lab/engineering), CLAUDE.md, frozen or dated records, registration paths or `*frozen.json` files (FR-011).

## Phase 1: Setup

- [X] T001 Add `jargon` to tests/governance/repo_structure/repo_check_subcommands.txt and a dispatch entry for tools/repo_check/checks/jargon.cpp in the tool's CMake source list
- [X] T002 [P] Create tests/docs/jargon/allowed-words.txt (README, TODO, OK and similar ordinary capitalised words, one per line, `#` comments) (FR-006)
- [X] T003 [P] Create tests/docs/jargon/planted/ with: a listed doc using `QZX` with no definition and no glossary entry; a README whose first section says `ctest -R "^core\."`; a list file naming a missing path; plus a planted glossary and list (FR-010)

## Phase 2: Foundational

- [X] T004 Implement the readers in tools/repo_check/checks/jargon.cpp: the doc list ("plain repository paths, one per line, no wildcard patterns"; missing path is a finding), the glossary (`## Term` headings, definition of at most 40 words), the allow-list; unreadable file exits 2 (FR-004, FR-008, FR-013)
- [X] T005 Implement the prose scanner skipping fenced code, inline code, link targets, HTML comments and letters-dash-digits ids (FR-006, research R2)

## Phase 3: User Story 1 - Look up any project term in one place (P1)

**Goal**: every abbreviation resolves. **Independent test**: the planted `QZX` doc fails with file, line and term; the real tree passes.

- [X] T006 [US1] Implement the abbreviation rule (two or more characters, starts with a capital, no lower-case letter after removing a trailing `s` or `'s`) and the first-use forms `TERM (expansion)` / `expansion (TERM)`; glossary lookup by exact heading (FR-005) in tools/repo_check/checks/jargon.cpp
- [X] T007 [US1] Check glossary definitions themselves: no regex marker, no abbreviation missing from the glossary, at most 40 words (FR-003, data-model GlossaryEntry)
- [X] T008 [US1] Write docs/glossary.md with entries for X06, T6, EBR, gate, batch gate, slot, build token, test token, ledger, MGL, MCP, Spec Kit (FR-002; no "round" entry)
- [X] T009 [US1] Register `docs.jargon_check` and `docs.jargon_check_negative` in tests/docs/jargon/jargon.cmake (included from tests/CMakeLists.txt), the negative one passing only when each planted case fails naming its file and line (FR-009, FR-010)

## Phase 4: User Story 2 - Every README opens with what it is and how to run it (P1)

**Goal**: README openings. **Independent test**: the planted README with `-R "^core\."` fails; listed READMEs pass.

- [X] T010 [US2] Implement the README rule: first section = text before the second heading; lines starting `What this is:` and `How to run it:`; regex markers (`-R`/`-E` with an argument, `^`, trailing `$`, `\.`, `.*`, `[...]`) found with plain string steps (FR-007, FR-012)
- [X] T011 [US2] Write tests/docs/jargon/maintained-docs.txt by the FR-004 rule (READMEs outside specs/ and docs/lab/, docs/*.md and docs/<folder>/*.md outside docs/lab/, named living docs/lab/engineering files)
- [X] T012 [US2] Edit every listed README to open with `What this is:` and `How to run it:`, naming commands and MG-1164 named test groups instead of patterns

## Phase 5: User Story 3 - The lead keeps the list and glossary current (P2)

**Goal**: cheap upkeep. **Independent test**: adding one listed doc covers it next run; a missing path fails; an unused entry is a note.

- [X] T013 [US3] Print `unused glossary entry: <Term>` notes without failing (FR-014) in tools/repo_check/checks/jargon.cpp
- [X] T014 [US3] Run the real-tree check and fix every finding in the listed engineering docs by adding first-use definitions or glossary entries (SC-001)

## Phase 6: Polish

- [X] T015 Record the real-tree run (0 findings, run time under 10 s, FR-015) and the three planted failures in specs/1169-mg-1169-glossary-and-jargon-check-for-maintained-docs/evidence.md (SC-001, SC-003)
- [X] T016 Targeted tests through the test pool: `^docs\.jargon_check`, `^(governance|docs)\.` and the repo_check suites

## Dependencies

T001-T003 -> T004-T005 -> US1 (T006-T009) -> US2 (T010-T012) -> US3 (T013-T014) -> Polish. T008 and T011 are data files and can run beside T006-T007.

## Parallel examples

- T002 and T003; T008 beside T006; T011 beside T010.

## Implementation strategy

MVP is US1 with the planted test; US2 adds the README rule and the README edits; US3 is upkeep. The doc edits (T012, T014) land in the same feature so the check passes at merge.

## Phase 7: Convergence

- [X] T017 Record in plan.md the registration point actually used (the include at the end of tests/repo_check/CMakeLists.txt, so no other registration line moves and tests/test-audit.tsv gains only three rows) per plan: project structure (contradicts)
