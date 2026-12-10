# Tasks: Exploratory lane closeout reports (RP-207)

**Input**: spec.md, plan.md, research.md, data-model.md, quickstart.md in `specs/rp-207-exploratory-lane-closeout-reports/`
**Tests**: none requested; quickstart counts and greps are the checks.
**Rules for every task**: outcome blind (no run folder, MidiGenesis-out content, cells file, lane-log result field or
rulings-2026-12-10.md); prune the holdout in any find/grep; no musical metric; no money, provider call, build or token;
no commit; no edit to lead-owned or frozen files. C = `docs/lab/research-review-audit/lanes/exploratory-closeouts.md`;
F = `docs/lab/research-review-audit/lanes/p1-scale-reference-fields.md`.

## Phase 1: Setup

- [X] T001 Create C with header (date EST, b134 path, commit f9c846471 and blob sha256, outcome-blind statement, common rules from b134 §0 and the common forbidden wording, placeholder-count command) in `docs/lab/research-review-audit/lanes/exploratory-closeouts.md`

## Phase 2: Foundational

- [X] T002 Record each lane's protocol path and last commit (t1b-protocol.md, rr-replication-protocol.md, surplus-options/p2, p3; O and P5 protocols as b134 names them) in the C header

## Phase 3: User Story 1 - Shells and P1 field list (P1)

**Independent test**: quickstart steps 1-4.

- [X] T003 [P] [US1] Write the frozen-ring section (b134 §1, §1a, §1b verbatim; label; status open; per-line instance list RR-1, RR-2..RR-5, T1b L1-L6, P3; template count 48) in C
- [X] T004 [P] [US1] Write the T1b L2 section (b134 §6 verbatim; label; status open; count 16) in C
- [X] T005 [P] [US1] Write the O (§2, 25), P5 (§4, 10) and P2 (§5, 9) sections verbatim with label, status open, count, and an empty "facts received" table each in C
- [X] T006 [US1] Write F: allowed P1 cost/process fields (research D3) each with definition and source type, the label "P1 scale reference, exploratory, not evidence, optimised build", the excluded kinds, and the citation rule (field-list commit sha) in `docs/lab/research-review-audit/lanes/p1-scale-reference-fields.md`
- [X] T007 [US1] Write lead asks (ENDED references, process facts per field, the F commit) in `specs/rp-207-exploratory-lane-closeout-reports/handoff.md`
- [x] T008 [US1] Record F's commit sha in C and F once the research lead commits it (blocked: research lead commit)

## Phase 4: User Story 2 - Fill each lane after it ends (P1)

- [ ] T009 [US2] Fill the frozen-ring instances from the lead's facts, with the FR-010 wording check line (blocked: each line's ENDED reference and facts)
- [ ] T010 [US2] Fill T1b L2 (blocked: lead facts; T1b analysis stays separate)
- [ ] T011 [US2] Fill O (blocked: O ENDED and facts)
- [ ] T012 [US2] Fill P5 (blocked: P5 ENDED and facts)
- [ ] T013 [US2] Fill P2 (blocked: P2 ENDED and facts)

## Phase 5: Polish

- [X] T014 Write `specs/rp-207-exploratory-lane-closeout-reports/status.md`
- [X] T015 Run quickstart steps 1-3 and 5; counts match b134

## Dependencies

T001 → T002 → T003-T006 (same file C for T003-T005: write in sequence) → T007 → T014 → T015. T008 after the lead's
commit. T009-T013 each after its lane ends, independent of each other.

## Implementation strategy

MVP = US1 now; US2 per lane as lanes end.

## Phase 6: Convergence

- [ ] T016 Add the FR-010 wording check line to the O, P5, P2 and T1b L2 sections when each is filled (T010-T013) in `docs/lab/research-review-audit/lanes/exploratory-closeouts.md` per FR-010 (missing; blocked: each lane's fill)
- [X] T017 Add an empty wording-check line template (date EST, checker, "all sentences allowed / list of removed sentences") to the end of each lane section in `docs/lab/research-review-audit/lanes/exploratory-closeouts.md` per FR-010, SC-006 (partial)
