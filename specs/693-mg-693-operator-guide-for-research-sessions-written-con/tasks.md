# Tasks: Operator guide for research sessions (MG-693, R6-181)

**Input**: spec.md, plan.md, data-model.md, contracts/guide-command-table.md, quickstart.md
**Tests**: test-first; named test `docs.r6_operator_guide_commands`.

## Phase 1: Setup

- [X] T001 Create folders docs/lab/engineering/rounds/round6/operator/ and tests/r6/operator/guide/

## Phase 2: Foundational (test first)

- [X] T002 Write the `cmake -P` check tests/r6/operator/guide/check_operator_guide.cmake per contracts/guide-command-table.md: parse the `## Commands this guide names` table (kind in `op.py verb`, `studio command`, `skill`, `file`; status must match `^(exists|planned: MG-[0-9]+[a-z]?)$`), resolve each row against its source (op-cli.md at docs/lab/engineering/rounds/round6/operator/op-cli.md, `## studio <name>` headings of docs/lab/reference/cli/command-catalog.md, `.claude/skills/<name>/SKILL.md`, repository path), scan prose for mentions (`op.py <verb>`, code spans starting `studio `, code spans that are exactly a skill name, `scripts/experiments/<name>.py`) outside fenced blocks and the table, require the seven topic headings of data-model.md and the line `No safety guard is used`; accept `-DREPO=` and optional `-DGUIDE=`
- [X] T003 Add the seven planted self-test cases of the contract to tests/r6/operator/guide/check_operator_guide.cmake (each built in memory from the real guide; each must be rejected) and the pass line `r6_operator_guide_commands: OK <n> rows (<e> exists, <p> planned); self-test 7/7 planted rejected`
- [X] T004 Register `docs.r6_operator_guide_commands` in tests/r6/operator/guide/operator_guide.cmake (TIMEOUT 60, PASS_REGULAR_EXPRESSION on the pass line) and include it from tests/governance/CMakeLists.txt outside the Python3 guard
- [X] T005 Run the check before the guide exists and confirm it fails (guide missing) - red step

## Phase 3: User Story 1 - one written procedure (P1)

**Independent test**: the seven topic headings and the no-guard line are present (the test's topic checks).

- [X] T006 [US1] Write docs/lab/engineering/rounds/round6/operator/operator-contract.md: audience (desktop Code tab or terminal `claude`, no flag/hook/settings), sections 1-7 per data-model.md (offline mock/replay only with `mock:`/`replay:`; docs/lab/** and scratch project `out/r6-operator/<session>/proj`, commit rights; recording client; new-experiment, 23 fields of docs/lab/round6/experiments-r6.md, freeze, never edit frozen; plan then run; verify chain, agent-free replay, report as written; stop rule, no retry with changed arguments), when a result can be cited, `No safety guard is used` statement, at most 150 lines
- [X] T007 [US1] Add the planned-command note naming MG-685, MG-697, MG-729, MG-737, MG-740, MG-752, MG-810 in docs/lab/engineering/rounds/round6/operator/operator-contract.md

## Phase 4: User Story 2 - every named command real or marked planned (P1)

**Independent test**: `docs.r6_operator_guide_commands` passes; planted cases rejected.

- [X] T008 [US2] Add the `## Commands this guide names` table to docs/lab/engineering/rounds/round6/operator/operator-contract.md with one row per mentioned op.py verb, studio command, skill and scripts/experiments file, statuses checked against main
- [X] T009 [US2] Run `cmake -DREPO=<worktree> -P tests/r6/operator/guide/check_operator_guide.cmake`; fix rows until it passes with 7/7 planted rejected

## Phase 5: Polish

- [X] T010 Run `ctest --preset windows-msvc-release -R "^(governance|docs)\."` in the main checkout's existing build (no build; registration needs a reconfigure by the lead) and record results
- [X] T011 Record the divergence notes (D1 cmake -P instead of python -I, D2 planned commands, D3 catalog page) in plan.md and confirm checklists have 0 unchecked items in specs/693-mg-693-operator-guide-for-research-sessions-written-con/checklists/

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006 -> T007 -> T008 -> T009 -> T010 -> T011. US1 and US2 edit the same guide
file, so they run in sequence. No [P] tasks.

## Implementation strategy

MVP is the guide plus its passing check (T001-T009); T010-T011 are verification and records.

## Evidence notes

- T009: `cmake -DREPO=<worktree> -P tests/r6/operator/guide/check_operator_guide.cmake` gives
  `r6_operator_guide_commands: OK 16 rows (2 exists, 14 planned); self-test 7/7 planted rejected` (also after
  `git merge main`). Removing four rows from a copy fails with each untabled mention named.
- T010: `ctest --preset windows-msvc-release -R "^(governance|docs)\."` in the main checkout's existing build (main
  sources, no reconfigure): all pass except `governance.r6_premerge_freshness` (main's own state, unrelated to this
  branch) and 2 skipped corpus tests. The new test needs a reconfigure (`cmake --preset windows-msvc`) by the lead
  before `ctest -N -R "^(docs\.r6_operator_guide_commands)"` shows Total Tests: 1.
