# Feature Specification: Arm D registration check before a paid run (MG-1340)

**Feature Branch**: `feat/spec-ahead-1` (spec directory `1340-mg-1340-privacy-provider-evaluation-metric-catalog-and-calibration-r`)
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-1340 (CAP-0054; unit R-IDEA-11620:res1; researcher guard on the evaluation metric catalog and
calibration, class privacy-provider-consent-spend), started under owner decisions 311 and 323. AC-1: check paid arm D
registration: exactly k plans per brief and matching budget verified. Test
`backlog.cap_0054.ac01_check_paid_arm_d_registration` [fail: k-1 plans for one brief accepted].

## Clarifications

### Session 2026-12-22

Autonomous run (spec-ahead agent): documented reversible defaults under the owner's standing authorization, not owner
approvals.

- Q: Where do k, the brief list and the budget come from: command-line options or a file? → A: One registration file
  that the researcher writes and commits with the protocol (new record `mg.evidence.arm_registration/1`); the command
  takes only the two file paths, so the values checked are the registered ones and cannot be retyped differently.
- Q: How does the check answer? → A: A report on standard output (and to a file when one is named); exit 0 accepted,
  7 refused, 3 unreadable or malformed input, 2 wrong usage. Nothing else is written.
- Q: Does the order of briefs or cells in the dry run matter? → A: No; briefs are compared as sets and cells are counted
  per brief. A brief listed twice in the registration is a malformed registration.
- Q: Can one registration cover several arms (for example A and B together)? → A: No; a registration names one arm, and
  any cell of another arm in the dry run refuses the check (arm D's dry run is its own bench line).
- Q: Must the registered worst equal the dry run's total, or only be at least as large? → A: Equal within the rounding
  allowance; the registration is written from the accepted dry run, so any later change (a new price, k or brief) needs
  a new dry run and a new registration.

## Who runs what

- **Researcher/operator only, never an agent**: writing the arm D registration, running the frozen tool's no-send dry
  run on the frozen build, and every paid call of arm D. No agent, test or check ever makes a paid or live call.
- **Agent-doable (this feature)**: an offline check that reads the registration and the dry-run record and accepts or
  refuses them, plus planted-record tests. The check sends nothing, reads no credential and contacts no provider.

## Background

Arm D of the paid supplement (RP-031) asks the model for k one-shot plans per brief with no repair turn
(docs/lab/paper/v2/rp031-stage1-commands.md: k = 10, six briefs, 60 cells). The plans are candidates for the offline
composite ranking, so the comparison with the other arms is only fair if every brief got exactly k plans. Before any
paid call the operator runs the paid tool's no-send dry run, which lists every planned cell (arm, brief, seed), the
requests per cell and each cell's worst-case cost, and the run's total worst case. Today nothing checks that list
against what was registered: a dry run with k-1 seeds for one brief, a second arm mixed in, a repair turn left on, or a
total that does not match the registered budget would be accepted and spend money on a study that no longer matches
its registration.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The plan count per brief matches the registration (Priority: P1)

Before the first paid call of arm D, the researcher runs the registration check on the registration record and the dry
run. It confirms that every registered brief has exactly k planned cells with k different seeds, that no unregistered
brief appears, and that every cell belongs to the registered arm with no repair turn. Any difference refuses the
registration, names the brief and the count found, and the paid run is not started.

**Why this priority**: AC-1; a brief with k-1 plans silently biases the best-of-k ranking.

**Independent Test**: `backlog.cap_0054.ac01_check_paid_arm_d_registration` on planted records: the matching record is
accepted; the planted record with k-1 plans for one brief is refused.

**Acceptance Scenarios**:

1. **Given** a registration of k = 10 plans for briefs P001..P006 and a dry run with 60 cells, 10 distinct seeds per
   brief, **When** the check runs, **Then** it is accepted and reports 6 briefs x 10 plans.
2. **Given** the same registration and a dry run where P004 has 9 cells, **When** the check runs, **Then** it is refused
   with the plan-count reason naming P004, 9 found, 10 registered.
3. **Given** a dry run where one brief has 10 cells but two share a seed, **When** the check runs, **Then** it is refused
   (a repeated seed is not a separate plan).
4. **Given** a dry run with a cell of another arm, a brief not in the registration, or a repair count above 0, **When**
   the check runs, **Then** it is refused with the matching reason.

---

### User Story 2 - The budget matches the registration (Priority: P1)

The same check confirms the money side: the dry run's total worst case equals the sum of its cells' worst cases, equals
the worst case written in the registration, and fits the registered cap; the dry run itself sent nothing and was
accepted by the paid tool. Any mismatch refuses the registration.

**Why this priority**: AC-1 "matching budget verified"; a total that does not match the cells or the registration means
the registered spend no longer describes the run.

**Independent Test**: the same test program on planted records with a changed total, a changed cell cost, a registered
worst that differs, and a total above the cap.

**Acceptance Scenarios**:

1. **Given** cells whose worst cases add up to the dry run's total and the registered worst, below the cap, **When** the
   check runs, **Then** the budget part is accepted and reports the total and the cap.
2. **Given** a dry run whose total differs from the sum of its cells by more than the rounding allowance, **When** the
   check runs, **Then** it is refused with the budget-sum reason.
3. **Given** a registered worst that differs from the dry run's total, **When** the check runs, **Then** it is refused
   with the budget-registration reason.
4. **Given** a total above the registered cap, a dry run with a non-zero sent count, or a dry run whose own verdict was
   refused, **When** the check runs, **Then** it is refused.

### Edge Cases

- k outside 1..100 or an empty brief list in the registration: the registration itself is refused as malformed.
- A dry-run file that is not the paid tool's dry-run record (wrong schema), unreadable, or holds no cells: refused as an
  input error; nothing is accepted by default.
- A mock dry run (`mock: true`): refused, because a paid registration needs the real price table's worst cases.
- A dry run of another command than the bench (for example a full-song or song-route dry run): refused, arm D is a bench
  arm.
- The model or effort in the dry run differs from the registration: refused.
- Rounding: costs are compared in whole micro-dollars; the run total may differ from the cell sum by at most one
  micro-dollar per cell (each cell is rounded up once); a larger gap is a mismatch.
- Several reasons at once: all are listed, in a fixed order, and the result is refused.
- The check never edits either file and writes only its own report when asked.
- A brief listed twice in the registration, or a registration naming more than one arm: malformed (exit 3).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The check MUST read a registration record (arm, k, the registered brief list, repairs 0, model, effort,
  registered worst-case total and cap) and the paid tool's no-send dry-run record, and MUST refuse a malformed or
  unreadable input. Allowed values: k 1..100; 1..200 brief ids, each unique; repairs 0; model, effort and arm
  non-empty; registered worst a finite number of at least 0; cap a finite number above 0.
- **FR-002**: The check MUST accept only when every registered brief has exactly k cells, the k cells of a brief have k
  distinct seeds, every cell is of the registered arm, and no cell names an unregistered brief.
- **FR-003**: The check MUST refuse when the dry run's repair count is not 0, its model or effort differs from the
  registration, its command is not the bench, or it is a mock dry run.
- **FR-004**: The check MUST verify, in whole micro-dollars, that the dry run's total worst case equals the sum of the
  cells' worst cases within one micro-dollar per cell, equals the registered worst within the same allowance, and is
  at most the registered cap.
- **FR-005**: The check MUST refuse when the dry run's sent count is not 0, its verdict is not accepted, or its transport
  spy shows any send.
- **FR-009**: The check MUST take exactly two inputs, the registration file and the dry-run file, and MUST exit 0 when
  accepted, 7 when refused, 3 on an unreadable or malformed input and 2 on wrong usage; brief order and cell order MUST
  not matter.
- **FR-006**: A refusal MUST list every failed rule with its reason code and the brief or value it concerns; an
  acceptance MUST report the brief count, k, the total worst case and the cap.
- **FR-007**: The check MUST be offline and read-only: it starts no program, makes no network connection, reads no
  environment variable or credential and changes neither input.
- **FR-008**: Tests MUST use planted records only (no real dry run, no paid call); the planted fault "k-1 plans for one
  brief" MUST be refused.

### Key Entities

- **Arm D registration**: arm name, k, brief ids in order, repairs, model, effort, registered worst-case total, cap.
- **Dry-run record**: the paid tool's no-send plan: command, model, effort, repairs, mock flag, sent count, transport spy,
  cells (arm, brief, seed, requests, worst case), run total, verdict.
- **Check report**: accepted or refused, the per-rule reasons, the counts and totals.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The planted record with k-1 plans for one brief is refused in 100% of runs, naming the brief.
- **SC-002**: The matching planted record (6 briefs x 10 plans, matching budget) is accepted.
- **SC-003**: Each of the planted budget faults (sum, registration, cap, sent, verdict) is refused with its own reason.
- **SC-004**: The check makes zero network connections and starts zero programs in every test.

## Traceability

- AC-1 plan count → User Story 1, FR-001..FR-003, SC-001, SC-002. AC-1 budget → User Story 2, FR-004..FR-006, SC-003.
  Offline rule → FR-007, FR-008, SC-004.

## Assumptions

- The dry-run record is the one the paid tool already writes for `bench --dry-run yes` (cells with arm, prompt id, seed,
  requests and worst case; run total; caps; sent; verdict); no change to the paid tool is needed.
- The registration record is a small file the researcher writes next to the protocol; its format is new and owned by
  this feature.
- "Plan" means one planned cell of arm D (one brief, one seed, one one-shot request); a repair turn would make it more
  than one plan attempt, so repairs must be 0.
