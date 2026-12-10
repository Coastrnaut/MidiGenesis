# Tasks: Repair inside protected scope refused (MG-1057)

**Input**: `specs/1057-mg-1057-repair-inside-protected-scope-refused/` (plan, spec, research, data-model, contracts/findings-repair.md, quickstart)

**Tests**: requested (SC-001..SC-004); cases written before code.

**Start rule**: implementation starts after MG-1054 is implemented on this branch (finding record with repair
preview from MG-1055's hanging-note check, or a hand-built finding in the test). Builds/tests only through the token
wrappers; targeted tests only.

## Phase 1: Setup

- [X] T001 Create `tests/core_standalone/findings_repair_check.cpp` dispatching on `locked`, `scope`, `codes`, printing `findings_repair_check: OK`
- [X] T002 Create `tests/findings_repair.cmake` (`mg_test_program(mg_core_tests findings_repair_check core_standalone/findings_repair_check.cpp)`, link `mg_core` (src/shell is part of mg_core), `add_test(NAME core.findings_repair ...)`, PASS_REGULAR_EXPRESSION `findings_repair_check: OK`); include from `tests/CMakeLists.txt`

## Phase 2: Foundational

- [X] T003 Create `include/midigenesis/shell/findings_repair.h` per the contract: `songHash` (lowercase sha256 hex of the compact song JSON), `RepairResult {status, code, violated_locks, scope_change, original_hash, repaired_hash, diff, repaired}`, `requestRepair`, `checkRepairScope`, `toJson`
- [X] T004 Create `src/shell/findings_repair.cpp` skeleton; re-run `cmake --preset windows-msvc-ninja`

## Phase 3: US1 - Repair never touches protected material (P1)

- [X] T005 [US1] Write the `locked` cases: hanging-note repair where the note is locked, its track locked, a chord lock covering it, a region lock covering it, a malformed region → each refused `repair.locked` with the violated keys (`note:N`, `track:<name>`, `chord:I`, `region:<id>`, `region:malformed`) and a `scope_change`; `songHash` of the input identical before and after; unlocked repair accepted with diff `note 17: end 3840 -> 1440` and exactly one changed field
- [X] T006 [US1] Implement `requestRepair` in `src/shell/findings_repair.cpp`: order unavailable → no_target → build copy (duration only) → no_change → `orch::lockViolations(before, after, {})` → outside_scope; input never modified

## Phase 4: US2 - Edit outside the finding is caught (P1)

- [X] T007 [US2] Write the `scope` cases: proposed copy with a one-tick change to another note → `repair.outside_scope` naming it; a change on another track → refused; in-scope change accepted by `checkRepairScope`
- [X] T008 [US2] Implement `checkRepairScope` (event diff: only the finding's note ids, only the preview-named field)
- [X] T009 [US2] Write the `codes` cases and implement `toJson`: `repair.unavailable` (no preview), `repair.no_target` (note id absent), `repair.no_change` (proposed end equals current), each carrying `original_hash`

## Phase 5: Polish

- [X] T010 Build through the token; run `-R "^core\.(findings_repair|findings|shell_inspector)$|^(governance|docs)\."`; fix failures
- [X] T011 Tick tasks, commit `MG-1057 implement: ...`, push

## Dependencies

MG-1054 T004/T005 → T003. US1 → US2 (one source file).

## Strategy

MVP = US1 (lock refusal); US2 adds the scope check and remaining codes.
