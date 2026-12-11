# Tasks: RC1 stage 2 registered analysis and report (RP-031, rescoped)

**Input**: spec.md, plan.md, research.md, data-model.md, quickstart.md in `specs/rp-031-rc1-stage2-report/`
**Tests**: none requested; quickstart recounts are the checks.
**Rules for every task**: outcome-blind before T6 (no run folder, MidiGenesis-out content, cells file, lane-log result
field or rulings-2026-12-10.md); prune the holdout in any find/grep; 0 USD; no build, binary run, token, ctest or send
before T6; no edit to registered or frozen texts or RP-031's ledger history; no commit (the research lead commits).
FR = spec functional requirement; R = `fill-record.md` = `docs/lab/research-review-audit/rp-031/fill-record.md`.

## Phase 1: Setup

- [X] T001 Create R skeleton (title, date EST, sources with shas, outcome-blind statement, sections 1-6) in `docs/lab/research-review-audit/rp-031/fill-record.md`

## Phase 2: Foundational

- [X] T002 Pin the skeleton: sha256 and last commit of `docs/lab/paper/v2/rp031-report.md` and of the three registered texts in §1 of R (FR-002)

## Phase 3: User Story 1 - Outcome-blind fill preparation (P1)

**Independent test**: quickstart steps 1-3.

- [X] T003 [US1] Write the slot inventory per table (§3, §4, §4 totals, T1-T8, §7): empty-cell count by the research D3 rule ("pre-filled design cells count as filled"), filling §5 step, source type, and the recount command, in §2 of R (FR-002)
- [X] T004 [US1] Write the method-8 pins (freeze-blob sha256 of `scripts/experiments/stats.py` and `src/analysis/experiment_stats_proportion.cpp` at 3190b5597; manifest sha256 of `midigenesis_ws.exe`) with the recompute commands and the FR-012 stop rule in §3 of R (FR-003, FR-012)
- [X] T005 [US1] Write the empty trace table (slot id, value, file, out-repo commit, sha256, step) and the fill order (§5 steps 1-17, then FR-013 status line) in §4 of R (FR-004, FR-005, FR-013)

## Phase 4: User Story 2 - Post-T6 fill and trace (P1)

**Independent test**: quickstart step 4.

- [ ] T006 [US2] Run §5 steps 1-17 offline on the frozen binaries and fill each empty slot of `docs/lab/paper/v2/rp031-report.md` (blocked: T6 and the last paid line)
- [ ] T007 [US2] Write one trace row per filled number in §4 of R; "unknown (reason)" where no released source exists (blocked: T006)
- [ ] T008 [US2] Recompute the method-8 pins and the skeleton-section diff (SC-004, SC-007); set the report status line (blocked: T006)

## Phase 5: User Story 3 - Non-writer review (P2)

- [X] T009 [US3] Write the empty non-writer review sheet (reviewer id, time EST, items: all of T3, T4, §7 plus every third filled T7 cell from P001; verdict; findings) in §5 of R (FR-008)
- [ ] T010 [US3] Non-writer review PASS with citations, fixes re-checked (blocked: T007, T008; reviewer must not be the filler)

## Phase 6: Polish

- [X] T011 Write `specs/rp-031-rc1-stage2-report/status.md` (files, tasks done/blocked, checklist counts)
- [X] T012 Run quickstart steps 1-3 and 5; values match R

## Dependencies

T001 → T002 → US1 (T003-T005) → T009 → T011 → T012 now. After T6: T006 → T007 → T008 → T010. Parallel: T003, T004, T005
touch different sections of one file; run in sequence.

## Implementation strategy

MVP = US1 (preparation) now; US2/US3 only after T6 by the research lead's release.

## Phase 7: Convergence

- [ ] T013 Record the FR-006 (method-8 label on every paired interval, no method-10 number) and FR-007 (no pooled statement) checks on the filled report in §4 of `docs/lab/research-review-audit/rp-031/fill-record.md` per FR-006, FR-007 (missing; blocked: T006)
- [X] T014 Replace "recompute at fill time" with the git-blob sha256 of `rp031-stage1-commands.md` in §1 of `docs/lab/research-review-audit/rp-031/fill-record.md` per FR-002 / T002 (partial)
