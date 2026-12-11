# Tasks: Quiet-window readiness check (RP-206, CR-23)

**Input**: spec.md, plan.md, research.md, data-model.md, quickstart.md in `specs/rp-206-quiet-window-readiness/`
**Tests**: none requested; quickstart greps are the checks.
**Rules for every task**: outcome-blind (no run folder, index, cells file, run-log result field or
rulings-2026-12-10.md); prune the holdout in any find/grep; no marker created or removed; no build, binary, token,
ctest, send or driver run; no edit to lead-owned or frozen files; no commit.

## Phase 1: Setup

- [X] T001 Create `docs/lab/research-review-audit/lanes/quiet-window-readiness.md` skeleton (title, date EST, sources, outcome-blind statement, sections 1-5)

## Phase 2: Foundational

- [X] T002 Write the candidate driver list ("candidate, lead to confirm") from the CR-23 README, b148 A2-3 and the driver files in §1 of `docs/lab/research-review-audit/lanes/quiet-window-readiness.md`

## Phase 3: User Story 1 - Static readiness of every driver (P1)

**Independent test**: quickstart steps 1-3.

- [X] T003 [US1] Write the static driver table (path, sha256, mtime EST, markers, position, wording, verdict "checks / no check / helper") in §2 of `docs/lab/research-review-audit/lanes/quiet-window-readiness.md`
- [X] T004 [US1] Write the marker set and the accepted pause wording per family ("a line matching no family does not count") in §3 of `docs/lab/research-review-audit/lanes/quiet-window-readiness.md`
- [X] T005 [US1] Write lead asks (lane-to-wrapper list, marker checks for the no-check drivers, wording, helper scripts, P5 protocol marker text) in `specs/rp-206-quiet-window-readiness/handoff.md`
- [ ] T006 [US1] Mark the static check confirmed against the lead's lane-to-wrapper list in §1-§2 (blocked: the lead's list)

## Phase 4: User Story 2 - Window start record (P1)

**Independent test**: quickstart step 4.

- [X] T007 [US2] Write the window table template (one row per lane/driver; paused line or ENDED reference; time; verdict) and the window record fields (marker set, start, end, resume, builds/gates/tokens, overall "not ready") in §4-§5 of `docs/lab/research-review-audit/lanes/quiet-window-readiness.md`
- [ ] T008 [US2] Fill each lane's paused line or ENDED reference from the lead's reports (blocked: window time)
- [ ] T009 [US2] Record the window start time after the latest paused line (blocked: T008)
- [ ] T010 [US2] Record end and resume times and the builds/gates/token holds count in the window from the lead's process log (blocked: window end)

## Phase 5: Polish

- [X] T011 Write `specs/rp-206-quiet-window-readiness/status.md`
- [X] T012 Run quickstart steps 1-3 and 5; hashes and counts match the record

## Dependencies

T001 → T002 → US1 (T003..T006) → US2 (T007 now; T008..T010 at window time) → T011 → T012. Parallel: none (one file).

## Implementation strategy

Static check and templates now; the window record is filled only from the lead's reports at window time.

## Phase 6: Convergence

- [X] T013 Add the marker check position per driver (row, segment, line, block or step boundary) to §2 of `docs/lab/research-review-audit/lanes/quiet-window-readiness.md` per FR-002 (partial)
