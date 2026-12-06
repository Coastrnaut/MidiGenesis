# Tasks: Prompt key-parser fix merge (pre-freeze parser input)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/parser-inputs.md, quickstart.md
**Tests**: the four named tests already exist (written red-first on fix/r5-prompt-key-parser); no new test.

## Phase 1: Setup

- [X] T001 Log `git merge-base --is-ancestor` results for 4effd7d0, e0ccb5c0, 68d69280 and 1fe09d72 against HEAD to .autonomy/evidence/MG-744/prompt-key-merge.log (FR-001, FR-004)

## Phase 2: User Story 1 - key read by the evidence build (P1)

- [X] T002 [US1] Run ctest `-R "^(core\.prompt_key|cli\.prompt_key_bare|cli\.prompt_key_default|cli\.prompt_key_flat)"` on the Release build; append to the log (SC-001, US1 AC2-4)
- [X] T003 [US1] Run ctest `-R "^(core\.prompt_|cli\.prompt_|benchmark\.comparative_)"`; append to the log (FR-002, US1 AC5)
- [X] T004 [US1] Record `git diff main -- src/evolution/comparative_benchmark.cpp tests/evaluation/CMakeLists.txt` is empty in the log (SC-003)

## Phase 3: User Story 2 - parser inputs recorded (P1)

- [X] T005 [US2] Write docs/lab/engineering/rounds/round6/parser-inputs.json per data-model.md with full shas from `git rev-parse` (FR-003)
- [X] T006 [US2] Parse the record (cmake string(JSON)) and confirm each named commit is an ancestor; append to the log (SC-002, US2 AC1-2)

## Phase 4: Polish

- [X] T007 Run `ctest -R "^(governance|docs)\."` to confirm the new docs file breaks no docs check
- [X] T008 Write .autonomy/evidence/MG-744/evidence.txt (tests, counts, decisions)

## Dependencies

T001 first; T002-T004 independent; T005 before T006; T007-T008 last.
