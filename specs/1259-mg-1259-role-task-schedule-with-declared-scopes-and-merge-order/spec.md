# Feature Specification: Role-task schedule with declared scopes and merge order (MG-1259)

**Feature Branch**: `feat/mg-1237-1276-parallel-roles`

**Created**: 2026-12-12

**Status**: Draft

**Input**: User description: "MG-1259 Role-task schedule with declared scopes and merge order. A role-task schedule assigns each concurrent role a declared track/bar scope and merge order before work starts and refuses overlapping assignments before any provider call."

Ledger acceptance (verbatim):
- AC-1: Two roles assigned the chorus melody bars are refused before any provider call. [pass: mock provider counting calls (0 expected) / fail: refusal after the paid call]
- AC-2: Disjoint assignments run and the plan card lists scope and merge position. [pass: two disjoint roles / fail: no merge order shown]

## Clarifications

### Session 2026-12-12

- Q: When does the overlap refusal happen: when the schedule is built, or when the batch starts? → A: Both: validation is a pure function the plan card can call, and starting a scheduled batch always validates first, before any job's work (so 0 provider calls on refusal). FR-002, FR-003.
- Q: Does an empty track list mean "no tracks" or "all tracks"? → A: All tracks; it intersects every other entry's tracks. FR-001, US1 scenario 3.
- Q: What decides merge order when results are combined? → A: The declared merge position (1 = first merged); jobs are passed to the parallel batch in that order, and the batch's single writer merges in that order. FR-004.
- Q: Is a result outside its declared scope merged? → A: No; the declared tracks and bars become the result scope, so ingestion quarantines anything outside it (MG-362). US2 scenario 3.
- Q: Which refusal is reported first when a schedule has several problems? → A: In order: duplicate keys, bar ranges, merge positions, overlaps (first pair in merge order), then unscheduled jobs; one error per refusal.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Overlapping assignments are refused before anything is spent (Priority: P1)

A person (or the lead role) plans several roles to work at the same time. Each role gets a declared scope (tracks and
bars) and a merge position. If two roles are assigned the same melody bars of the chorus, the schedule is refused at
once, naming both roles, the shared track and the shared bars, before any provider is called, so no paid call is
wasted on work that would conflict at merge time.

**Why this priority**: refusing after the calls (MG-373 reports conflicts only after the work) spends budget for
nothing.

**Independent Test**: CTest `core.role_task_schedule`, case `ac1`: two roles on Lead bars 9-16 with a mock provider
that counts calls; the refusal code is `orch.schedule.overlap` and the count is 0.

**Acceptance Scenarios**:

1. **Given** a schedule where `melody_specialist` and `lead_composer` both declare track Lead, bars 9-16, **When** the
   scheduled batch is started, **Then** it is refused with `orch.schedule.overlap` naming both roles, track Lead and
   bars 9-16, and the mock provider was called 0 times.
2. **Given** the planted failure (the same jobs run straight through the MG-373 batch without the schedule), **When**
   they run, **Then** the provider is called twice and only then a conflict appears; the test asserts this to show
   the schedule is what saves the calls.
3. **Given** one role declares all tracks (no track list) for bars 9-16 and another declares Bass bars 12-13,
   **When** started, **Then** it is refused (all tracks overlap every track).

---

### User Story 2 - Disjoint assignments run and the plan card shows scope and merge position (Priority: P1)

**Why this priority**: the person needs to see who works where and in which order the results are merged.

**Independent Test**: `core.role_task_schedule`, case `ac2`.

**Acceptance Scenarios**:

1. **Given** `melody_specialist` on Lead bars 9-16 (merge position 2) and `bass_specialist` on Bass bars 9-16 (merge
   position 1), **When** the scheduled batch runs with the mock provider, **Then** both results merge, the provider is
   called twice, and the batch merges them in merge-position order (bass first).
2. **Given** the same schedule, **When** the plan card is rendered, **Then** it has one line per role, in merge order,
   showing merge position, role, tracks and bars, e.g. `1. bass_specialist: Bass, bars 9-16`.
3. **Given** a role's result writes outside its declared scope, **When** the batch runs, **Then** that result is
   quarantined (declared scope is enforced on the result).

### Edge Cases

- Merge positions must be 1..n with no repeats or gaps: otherwise `orch.schedule.merge_order` before any call.
- A bar range with first bar < 1 or last < first: `orch.schedule.scope` before any call.
- A job with no schedule entry, or an entry with no job: `orch.schedule.unscheduled` before any call.
- Two roles on the same bars of different tracks are not an overlap.
- An empty schedule with no jobs runs nothing and is not an error.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A role-task schedule entry has a job key, a role, a declared track list (empty = all tracks), a bar
  range (first and last bar, 1-based inclusive) and a merge position.
- **FR-002**: Validating a schedule refuses: two entries whose track sets intersect (an empty list intersects all) and
  whose bar ranges intersect (`orch.schedule.overlap`, naming both roles, the shared tracks and the shared bars);
  invalid bar ranges (`orch.schedule.scope`); merge positions that are not exactly 1..n (`orch.schedule.merge_order`);
  duplicate keys (`orch.schedule.duplicate`).
- **FR-003**: Starting a scheduled batch validates the schedule and matches every job to exactly one entry
  (`orch.schedule.unscheduled`) before any job's work starts, so a refusal makes no provider call.
- **FR-004**: A scheduled batch runs the jobs in merge-position order through the MG-373 parallel batch, with each
  job's result scope set to its declared tracks and bars.
- **FR-005**: The plan card lists every entry in merge order as `<position>. <role>: <tracks>, bars <first>-<last>`
  (`all tracks` when the list is empty), and the card is also available as JSON.
- **FR-006**: Nothing is sent to any provider by validation or the card; tests use mock providers only.

### Key Entities

- **Schedule entry**: key, role, tracks, first bar, last bar, merge position.
- **Plan card**: ordered lines of schedule entries.

## Success Criteria *(mandatory)*

- **SC-001**: In the AC-1 case the provider call count is 0 and the refusal names both roles and bars 9-16.
- **SC-002**: In the AC-2 case both results merge and the card shows both merge positions.
- **SC-003**: The planted failure spends 2 calls, proving the check runs before the calls.

## Assumptions

- The declared scope is checked as track/bar rectangles; finer note-level locks (MG-655) stay in force at commit.
- The card is the text and JSON form; GUI panels can show the same lines later (not in this feature).
