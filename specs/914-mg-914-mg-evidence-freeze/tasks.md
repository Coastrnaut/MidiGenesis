# Tasks: `mg_evidence freeze check/write` (MG-914)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/freeze-cli.md, quickstart.md
**Tests**: required (evidence.r7_freeze, governance.r7_freeze_parity). Implementation waits for MG-903 (G7b) on main.

## Phase 1: Setup

- [X] T001 Merge main once G7b (MG-903..905) is there; reconfigure the slot; note the C++ entry-sizing entry point (size_entry/freeze_problem equivalents) in research.md D4

## Phase 2: Foundational

- [X] T002 Entry model and parser in tools/evidence/freeze.h and tools/evidence/freeze.cpp: Index rows, `## Exx` sections, field lines, weight, family ("first word; none when empty, `none...` or `-`"), moves/methods comma lists, fallback, support rule, configurations ("default [release]") with the manual `(?<![\w-])c(?![\w-])` scan, paper branches, margin (first positive number within 12 characters after `margin`), confirmatory
- [X] T003 Registry build and text (indent 2, sorted keys, final LF) and registry problems (regeneration differs; sha256 vs frozen or last deviation `new`) in tools/evidence/freeze.cpp
- [X] T004 Command file tools/evidence/freeze_commands.cpp, `std::vector<Command> freezeCommands();` in tools/evidence/commands.h, one line in tools/evidence/commands.cpp, sources in tools/evidence/CMakeLists.txt

## Phase 3: User Story 1 - check (P1)

Independent test: repository check prints `frozen: OK`; planted edits give freeze.py's lines and exit 7.

- [X] T005 [US1] check(root) with freeze.py's problem order and text; `freeze check` command (text lines, exit 0/7/3, result schema mg.evidence.freeze/1) in tools/evidence/freeze_commands.cpp

## Phase 4: User Story 2 - write (P1)

Independent test: unchanged copy stays byte-identical; synthetic new entries give freeze.py's messages, refusals and bytes.

- [X] T006 [US2] Family, margin and power refusals of a new entry (power via the MG-903 C++ entry sizing) in tools/evidence/freeze.cpp
- [X] T007 [US2] write(root): add-only entries, rules hash once, registry regeneration with the deviation, row and membership rules, frozen.json text (indent 2, sorted keys, LF), messages; no write on any refusal; `freeze write` command
- [X] T008 [US2] tests/evidence/freeze/freeze.cmake (evidence.r7_freeze): planted roots in WORK from copies (changed byte, removed entry, rules edit, registry edit, deviation entry, synthetic new entries: adequate, underpowered, four family cases, two p-values, no margin); exit, stdout and bytes equal tests/evidence/freeze/expected/ pinned once from freeze.py; registered in tests/evidence/CMakeLists.txt

## Phase 5: User Story 3 - result p rules (P2)

Independent test: planted result objects give freeze.py's problems.

- [X] T009 [US3] resultPProblems(result, entry, registry) with the `catalog:<command>` exemption in tools/evidence/freeze.cpp; cases through `freeze result-p` (the selftest step) in freeze.cmake fed by tests/evidence/freeze/results/*.json with pinned problem lists

## Phase 6: Polish

- [X] T010 docs/cli/schema/evidence-freeze.schema.json; schema validation of the result in freeze.cmake
- [X] T011 governance.r7_freeze_parity (Python found): freeze.py live vs mg_evidence on the repository (check), a copy (write) and the planted roots; registered in tests/evidence/CMakeLists.txt
- [X] T012 specs/914-mg-914-mg-evidence-freeze/equivalence.md: oracle commands, inputs by class (repository read-only, copies, S, P), per-case verdicts, path-map row proposals
- [X] T013 Release build and `ctest -R "^(evidence\.r7_freeze|governance\.r7_freeze_parity)$"` through the build token

## Dependencies

T001 before all; T002-T004 before stories; US2 needs T003; T008/T009 need the commands; T011 after T008.

## Parallel example

T009 (result rules) beside T006-T007 (different functions, same file: sequential edits, independent tests).

## Implementation strategy

MVP: US1 check (needed by the runner and research's merge check). Then US2 write, US3 result rules.
