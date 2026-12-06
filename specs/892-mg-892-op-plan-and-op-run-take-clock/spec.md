# Feature Specification: `op plan` and `op run` take `--clock`

**Feature Branch**: `feat/mg-887-893-amend1206b` (group branch, slot 2)

**Created**: 2026-12-06

**Status**: Draft

**Input**: MG-892 (engineering amendment followups1206b; no research id). Finding of the slot-8 MG-740 replay work: the
operator wrapper's `op studio` passes `--clock` to the studio host, but `op plan` and `op run` do not accept it, so the
drafts and records they write carry the wall clock and a replay cannot pin them. Dependencies MG-729, MG-737, MG-651,
MG-652.

## Clarifications

### Session 2026-12-06

- Q: Does `op run` without `--clock` use the clock its plan was made with? → A: No. Each verb uses only its own
  `--clock`; a plan never sets a hidden default for the run (autonomous default: explicit and unchanged behaviour
  without the option, FR-004).
- Q: What does the plan draft record when `op plan` is given a clock? → A: The plan's planned runner argv carries
  `--clock T` (it describes the run the plan pins, and it is covered by `plan_sha256`); without the option the plan is
  byte-identical to before.
- Q: Does `op studio` change? → A: No. It already passes `--clock` through to the studio host, which validates it
  itself (`studio.usage.clock`); this feature adds the wrapper-side validation only to `op plan` and `op run`, whose
  runner does not validate the value.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Pin the clock of a planned and run experiment (Priority: P1)

An engineer or agent plans and runs an experiment entry through the operator wrapper with a fixed clock, so the plan,
the runner's records (result, deviations) and the session transcript come out the same every time and an agent-free
replay of the session can match them.

**Why this priority**: without it every `op plan`/`op run` session differs in its wall-clock fields, so no replay of a
runner session can be identical (MG-740 reports a mismatch on the runner's deviations file).

**Independent Test**: `governance.r6_operator_clock`.

**Acceptance Scenarios**:

1. **Given** two fresh sessions of the same name in two session folders, **When** `op plan <entry> --clock T` and then
   `op run --clock T` run in each, **Then** the plans, the runner's output files and the transcripts are byte-identical
   between the two.
2. **Given** a session planned and run with `--clock T`, **When** the runner's records are read, **Then** every
   wall-clock field (the result's start and end times and the deviations file's start time) equals T.
3. **Given** a session planned and run with `--clock T`, **When** it is replayed agent-free, **Then** the replay outcome
   is `replayed` (no mismatch on the runner's files).

---

### User Story 2 - Refuse an invalid clock before anything runs (Priority: P1)

**Why this priority**: a malformed clock must not reach the runner or leave a half-created session.

**Independent Test**: `governance.r6_operator_clock` (negative cases).

**Acceptance Scenarios**:

1. **Given** `op plan <entry> --clock 2026-13-01T00:00:00Z` (or any value that is not a UTC time), **When** it runs,
   **Then** it exits 5 with a validation error naming `field clock`, no child process starts and no session is created.
2. **Given** an existing planned session, **When** `op run --clock yesterday` runs, **Then** it exits 5 naming
   `field clock` and no child record is appended to the transcript.

---

### User Story 3 - Unchanged without the option (Priority: P1)

**Independent Test**: `cli.r6_operator_wrapper_smoke` (unchanged: it plans and runs without `--clock` and still sees the
wall-clock mismatch on replay), `governance.r6_operator_wrapper_table`, `governance.r6_operator_wrapper_schema`.

**Acceptance Scenarios**:

1. **Given** `op plan` and `op run` without `--clock`, **When** they run, **Then** the runner's argv and outputs are as
   before this feature (no clock argument is added).

### Edge Cases

- `--clock` given to `op plan` but not to `op run` (or the reverse): each verb uses only its own option; the plan does
  not carry a clock into the run (no hidden default), and the guide says so.
- Fractional seconds: the studio host's form `YYYY-MM-DDTHH:MM:SS.mmmZ` is accepted as well as whole seconds.
- A clock is not a secret: it is recorded in the anchored argv of the child record like any other argument.
- `--clock` without a value: usage error (exit 2, `op.usage.missing_value`), as for every value option.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `op plan` and `op run` MUST accept `--clock T`, where T is a UTC time `YYYY-MM-DDTHH:MM:SSZ` or
  `YYYY-MM-DDTHH:MM:SS.mmmZ` naming a real calendar date and time (the same format the studio host's `--clock` accepts).
- **FR-002**: With `--clock T`, the verb MUST pass T to the experiment runner, so every wall-clock field the runner
  writes (result start and end, deviations start) equals T.
- **FR-003**: An invalid T MUST be refused with exit 5 (validation), error code `op.validation.clock` and message naming
  `field clock`, before any child process starts and before a session is created or appended to.
- **FR-004**: Without `--clock`, the verbs MUST behave exactly as before (no clock argument is passed; outputs unchanged).
- **FR-005**: The option MUST be declared in the wrapper's verb option table and documented in the operator guide
  (op-cli.md Verbs table and the runner templates), including that each verb uses only its own `--clock`.
- **FR-006**: A new test `governance.r6_operator_clock` MUST cover FR-001..FR-004: byte-identical plans, runner outputs
  and transcripts across two pinned sessions, wall-clock fields equal to T, a `replayed` agent-free replay, and the two
  invalid-clock refusals with no child started.

### Key Entities

- **Plan draft** (plan.json): entry, runner exit, planned runner argv, steps, binaries; with `--clock` the planned
  runner argv carries the clock.
- **Runner records**: manifest.json (`started_utc`, `ended_utc`) and deviations.md in the session scratch.
- **Session transcript**: child records hash the runner's output files, so pinned runner files give identical records.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 2 of 2 pinned sessions of the same entry give byte-identical plans, runner outputs and transcripts.
- **SC-002**: 100% of the runner's wall-clock fields in a pinned session equal the pinned clock.
- **SC-003**: 2 of 2 invalid-clock cases exit 5 naming the field with 0 child processes started.
- **SC-004**: The three existing wrapper tests pass unchanged.

## Assumptions

- The experiment runner already accepts `--clock` and writes it verbatim into its wall-clock fields; this feature only
  validates and passes it.
- The planted runner root (MG-666, entry E93) is the test entry; it needs no provider and no budget (offline).
- Byte-identical transcripts across two session folders rely on the MG-737 anchors (paths recorded as anchors, not
  absolute paths).
