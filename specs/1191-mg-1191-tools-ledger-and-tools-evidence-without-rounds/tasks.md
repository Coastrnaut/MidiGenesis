# Tasks: tools/ledger and tools/evidence without rounds (MG-1191)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [research.md](research.md), [data-model.md](data-model.md), [contracts/command-aliases.md](contracts/command-aliases.md), [quickstart.md](quickstart.md)

Evidence folder: `specs/1191-mg-1191-tools-ledger-and-tools-evidence-without-rounds/evidence/` (called `evidence/` below).
Builds and tests run through the build and test tokens at below-normal priority (CLAUDE.md slot rules).

## Phase 1: Setup (before captures)

- [ ] T001 Build Release once and write the before captures into `evidence/`: `ctest-before.txt` (sorted test names from `ctest --preset windows-msvc-release -N`), `validate-before.txt` (stdout, stderr and exit code of `mg_ledger validate`), `help-before.txt` (usage of `mg_ledger` with no arguments and of `round`, `amend-round6`, `extend`), `summary-before.txt` (`mg_repo_check round-wording --summary`)
- [ ] T002 Write `evidence/bind-before.txt`: for every feature id in `.autonomy/ledger.json`, the plan file and first row line the bind lookup finds; run `mg_ledger --root <temporary copy> bind` against a temporary copy of the repository files the lookup reads, so no scaffold or started.json lands in this checkout (the id list is the ledger order)
- [ ] T003 Write `evidence/reports-before/`: `mg_ledger evidence` and `mg_ledger owner-review` written to a temporary output folder (never over the committed pages)

## Phase 2: Foundational

- [ ] T004 Write `evidence/aliases.tsv` (columns `program old new`; rows `mg_ledger round plan-block`, `mg_ledger amend-round6 amend-block6`, `mg_ledger --round --block`) and add `roundtrip`, the e02 `round` value key and `round-numeric` to `docs/lab/history-words/engineering-other-meanings.txt`

## Phase 3: User Story 1 - plain command and option names (P1)

**Independent test**: each alias row gives identical stdout, stderr and exit code for old and new spelling.

- [ ] T005 [US1] Add `plan-block` and `amend-block6` to the command dispatch in `tools/ledger/part4_cli.cpp`, keeping `round` and `amend-round6` as silent aliases that call the same functions
- [ ] T006 [US1] Add `--block` to `extend` in `tools/ledger/main.cpp`, keeping `--round` as a silent alias; the value stays a plain number and the ledger key read stays `roundN`
- [ ] T007 [US1] Change usage text in `tools/ledger/main.cpp`, `tools/ledger/round.cpp` and `tools/ledger/round_amend6.cpp` to list the new spelling with "(old name: <old>)", except any text a test case matches (FR-007: kept byte for byte, listed in `evidence/kept-lines.tsv`)
- [ ] T008 [US1] Run each `evidence/aliases.tsv` row with old and new spelling on the same input in a temporary copy of the ledger; write `evidence/alias-check.txt` with the two outputs' hashes and exit codes (must be equal); leave `tests/ledger_cpp/cases/**` unchanged as alias proof

## Phase 4: User Story 2 - plan lookup from the backlog view (P1)

**Independent test**: `bind-after.txt` equals `bind-before.txt`; reports equal.

- [ ] T009 [US2] In `tools/ledger/bind.cpp` replace the folder walk that matches "round" names with one named, ordered list of the dated plan files found today, followed by `docs/lab/engineering/backlog/plan.md`; same search order (research R2); mark the list as a kept `dated-path` line (owner MG-1195)
- [ ] T010 [US2] Leave the order and paths of the ledger's plan reader in `tools/ledger/ledger.cpp` unchanged; list its archive, Round 8 plan and id-map paths in `evidence/kept-lines.tsv` (`dated-path`, MG-1195) and the Round 6 plan-section file name (`persisted`)
- [ ] T011 [US2] Write `evidence/bind-after.txt` and `evidence/reports-after/` as in T002 and T003 and compare byte for byte with the before files

## Phase 5: User Story 3 - plain files and comments (P2)

**Independent test**: inventory live lines in the area equal the non-other-meaning kept-lines rows; evidence and ledger tests pass with no expected file changed.

- [ ] T012 [US3] Rename with `git mv`: `tools/ledger/round.cpp` to `tools/ledger/plan_block.cpp`, `tools/ledger/round.h` to `tools/ledger/plan_block.h`, `tools/ledger/round_amend6.cpp` to `tools/ledger/plan_block_amend6.cpp`; update `tools/ledger/CMakeLists.txt` and every `#include "round.h"`; append the three moves to `docs/lab/history-words/engineering-path-map.tsv` (feature MG-1191)
- [ ] T013 [P] [US3] Reword comments and person-only messages in `tools/ledger/**` by MG-1189's comment rules; ledger keys, compared strings and dated paths stay and are listed in `evidence/kept-lines.tsv` (columns `path line reason owner`; reasons `persisted`, `ledger-key`, `test-name`, `dated-path`, `other-meaning`, `plan-id`)
- [ ] T014 [P] [US3] Reword comments in `tools/evidence/**` the same way: drop round history, drop `R6-NNN` beside an MG id, keep it as `plan-id` otherwise; never change a string that reaches an entry output or a registered file
- [ ] T015 [US3] Build Release; run targeted tests through the test token: `ctest -R "^(ledger_cpp|evidence)\."` and `^(governance|docs)\.`; all pass with no expected file changed

## Phase 6: Polish

- [ ] T016 Write the after captures (`ctest-after.txt`, `validate-after.txt`, `help-after.txt`, `summary-after.txt`); `ctest` and `validate` equal their before files; help differs only by the new names; `mg_ledger registration-unchanged --base <before commit>` passes
- [ ] T017 Lower the area rows with `mg_repo_check round-wording --lower-ratchet` in `docs/lab/history-words/engineering-ratchet.tsv`; check that area live lines equal the non-other-meaning rows of `evidence/kept-lines.tsv` (SC-005); run quickstart.md steps 1-5

## Dependencies

T001-T003 before any edit. T004 before US1. US1 and US2 are independent; US3's rename (T012) goes after T005-T007 so the edits land in one file each. T015-T017 last.

## Parallel examples

T013 and T014 touch different folders and can run together. T009 and T005 touch different files.

## Implementation strategy

MVP: US1 plus US2 (commands and lookup, the two P1 stories). Then US3. One commit per user story phase.
