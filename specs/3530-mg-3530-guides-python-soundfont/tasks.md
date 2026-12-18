# Tasks: Guides: Python in troubleshooting and SoundFont limits (MG-3530)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [research.md](research.md), [quickstart.md](quickstart.md)

## Phase 1: User Story 1 - no Python asked of a studio user (P1)

- [ ] T001 [US1] Reword the Python item of "Build and test problems" in the short part of
  `docs/guides/troubleshooting.md` (FR-001).
- [ ] T002 [US1] Make the same change in the reference part's copy (FR-001, US1 scenario 2).
- [ ] T003 [US1] Search the troubleshooting guide for other Python instructions; none may remain (FR-002, SC-001).

## Phase 2: User Story 2 - SoundFont limits stay true (P1)

- [ ] T004 [US2] Write `tests/docs/soundfont_limits/soundfont_limits.cmake`: registration block plus script mode that
  compares the guide with `include/midigenesis/export/fluidsynth.h` and runs the 5 planted cases (FR-003, FR-004).
- [ ] T005 [US2] Include it from `tests/repo_check/CMakeLists.txt` and add `soundfont_limits` to `MG_GATE_DOCS` in
  `tests/gate_scope.cmake` (FR-005).

## Phase 3: Polish

- [ ] T006 Reconfigure, build Release and run the quickstart checks through the tokens; record the result in
  quickstart.md (SC-002, SC-003).
- [ ] T007 Confirm the docs count is unchanged and no product source changed (FR-006, SC-004).

## Dependencies

T001-T003 and T004-T005 are independent; T006-T007 follow both.
