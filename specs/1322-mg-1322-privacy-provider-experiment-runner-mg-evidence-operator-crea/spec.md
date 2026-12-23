# Feature Specification: Resume a planned campaign without replaying finished cells (MG-1322)

**Feature Branch**: `feat/spec-ahead-1` (spec directory `1322-mg-1322-privacy-provider-experiment-runner-mg-evidence-operator-crea`)
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-1322 (CAP-0036; unit R-IDEA-6302; operator create on the experiment runner, class
privacy-provider-consent-spend; nearest MG-1140, MG-404), started under owner decisions 311 and 323. Acceptance: "Use
multiple mock briefs and seeds, interrupt second, resume without replaying completed first. Assert caps and one output
per planned cell. Plant restart of full campaign." Tests `backlog.cap_0036.acNN`.

## Clarifications

### Session 2026-12-22

Autonomous run (spec-ahead agent): documented reversible defaults under the owner's standing authorization, not owner
approvals.

- Q: Which modes may rerun an interrupted cell? → A: Offline development, mock and replay (the zero-budget modes that
  produce outputs). Dry run never produces an output, so a dry-run cell is never rerun; its one `not_sent` record counts
  as its one result. Paid and local model refuse the option (FR-003).
- Q: How does the operator ask for the rerun? → A: With an explicit option on the existing resume (`--rerun-interrupted`,
  valid only with `--resume`); there is no automatic rerun and no default change.
- Q: How is the rerun recorded? → A: The interrupted attempt keeps its `failed` (interrupted) line; the rerun is a new
  `started` line of the same cell with attempt 2 and a reference to the interrupted line, then its own finish line. Its
  output gets the attempt in its name so it can never be written onto an earlier output.
- Q: What does the campaign check count as "one output" for a dry-run campaign? → A: One `not_sent` record per planned
  cell; for the other no-send modes one accepted output (or one ok finish for an operation without an artifact).
- Q: How does the check signal its verdict? → A: A report on standard output (and to a file when one is named); exit 0
  pass, 7 fail, 3 unreadable or malformed run folder, 2 wrong usage.

### Session 2026-12-23

Autonomous run after an independent reader's findings: documented reversible defaults, not owner approvals.

- Q: How many briefs, seeds and cells does the test campaign have? → A: 3 briefs x 2 seeds x 2 arms = 12 cells (a plan
  needs at least two arms). This replaces the one-seed campaign of 6 cells. After a resume every cell must hold the
  output an uninterrupted run gives that cell, so a mixed-up seed is seen.
- Q: What happens when the preparation of a rerun cell fails before its start? → A: The cell gets one failed finish line
  marked as attempt 2 with its reference to the interrupted line. It is not started, and no later resume starts it.
- Q: Is a cell "replayed" when it is started again after it failed for its own reason? → A: Yes. Any start after a finish
  line other than the interrupted record of a resume counts, not only one after an accepted output.
- Q: How is the zero-budget rule tested, when planning already refuses such a plan? → A: On a planted plan whose hash is
  right; the check must fail with the budget reason. A plan edited without a new hash stays malformed.

## Who runs what

- **Operator only, never an agent**: any campaign in a mode that can send to a real model (paid, local model), and any
  decision to rerun a cell whose request may have reached a provider. Agents never start such a campaign.
- **Agent-doable (this feature)**: the resume behaviour of no-send campaigns (mock, replay, offline development,
  dry run), a read-only campaign check, and tests on planted plans with the mock transport only.

## Background

A campaign is a planned kit run (`mg_evidence kit run`, MG-1043): every planned cell is one brief, one seed and one arm,
and the run journal records each cell's progress. When a run stops part way (a kill, a crash, a closed window), the
operator resumes it. Today a resume keeps every finished cell and does not run it again, but the cell that was running
when the run stopped is recorded as failed (interrupted) and is never run again, so the campaign ends without an output
for that cell. Nothing checks afterwards that a campaign holds exactly one output for every planned cell, or that a
resume did not quietly start the whole campaign again (which would replay finished cells, double the mock calls and,
in a mode that sends, double the spend).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Resume finishes the campaign without replaying finished cells (Priority: P1)

The operator starts a no-send campaign of several briefs and seeds. The run is stopped while the second cell is in
progress. The operator resumes it and asks for interrupted cells to be rerun. The first cell, already finished, is not
run again; the second cell runs once more as its second attempt; the remaining cells run; the campaign ends with one
output per planned cell.

**Why this priority**: the core of the acceptance ("interrupt second, resume without replaying completed first").

**Independent Test**: `backlog.cap_0036.ac01` on a planted mock plan of 3 briefs x 2 seeds x 2 arms, stopped at the
second cell's write point, and `evidence.campaign_seeds` on the same plan, stopped once at each seed.

**Acceptance Scenarios**:

1. **Given** a mock campaign of 12 cells stopped during cell 2, **When** it is resumed with interrupted cells rerun,
   **Then** cell 1 has exactly one start and one output, cell 2 has two attempts (the first interrupted, the second
   finished) and one output, cells 3..12 have one output each, and each output is the one an uninterrupted run gives
   that cell.
2. **Given** the same stopped campaign, **When** it is resumed without asking for reruns, **Then** it behaves exactly as
   before this feature: cell 2 stays failed (interrupted) and the rest finish.
3. **Given** a campaign in a mode that can send (paid or local model), **When** a rerun of interrupted cells is asked
   for, **Then** the resume is refused before any cell runs, and nothing is sent or resent.
4. **Given** a stopped campaign whose interrupted cell can no longer be prepared, **When** it is resumed with interrupted
   cells rerun, once or again, **Then** that cell is not started; it has one failed second attempt that names the
   interrupted line.

---

### User Story 2 - The campaign stays inside its caps (Priority: P1)

Every campaign has caps: at most two attempts per cell (the first and one rerun), each attempt's calls within its
operation's declared call limit, each output within its declared size, and a zero budget in no-send modes. After the
resume, the campaign check confirms every cap held.

**Why this priority**: "Assert caps"; a resume that loops or replays would show up first as a broken cap.

**Independent Test**: `backlog.cap_0036.ac02`: the campaign check on the resumed run of US1 and on planted runs that
break one cap each.

**Acceptance Scenarios**:

1. **Given** the resumed campaign of US1, **When** the campaign check runs, **Then** it reports 12 planned cells, 12 with
   exactly one output, 0 with none or more than one, 0 finished cells started again, the attempts per cell, the mock
   calls against their limit, and passes.
2. **Given** a planted run with a cell started a third time, a cell whose mock calls exceed its limit, or a plan with a
   non-zero budget in a no-send mode, **When** the check runs, **Then** it fails naming the cap and the cell (for the budget, the plan).

---

### User Story 3 - A full restart is caught (Priority: P1)

A planted run looks as if the resume had started the whole campaign again: finished cells were started again after
their output was accepted. The campaign check refuses it and names the replayed cells.

**Why this priority**: "Plant restart of full campaign"; the planted fault proves the check would catch the bug.

**Independent Test**: `backlog.cap_0036.ac03` on a planted run folder built from the US1 run with every finished cell
started again.

**Acceptance Scenarios**:

1. **Given** the planted full-restart run, **When** the campaign check runs, **Then** it fails with the replay reason
   and lists every cell started again after its finish (cell 1 included).
2. **Given** a planted run in which one cell holds two outputs, **When** the check runs, **Then** it fails with the
   more-than-one-output reason for that cell.

### Edge Cases

- The stop happened after the interrupted cell's output was written but before its finish line: the resume does not run
  it again (an output already exists) and the check reports the cell as "output without a finish line" and fails;
  nothing is overwritten.
- A cell that failed for its own reason (not an interruption) is never rerun by this option, and the check calls it
  replayed when it was started again anyway.
- The preparation of a rerun cell fails before its start: recorded as its failed second attempt, never started (FR-010).
- A cell interrupted twice (its rerun also stopped): a further resume does not run it a third time; the check reports
  the cell without an output and fails.
- A resume with a different plan than the run folder's: refused as today (plan mismatch), before any cell runs.
- A run folder with a torn last journal line from the kill: read as today (the torn line is ignored).
- The check on a folder that is not a run folder, or a journal line that is not readable: an input error, not a pass.
- An environment mismatch or a refused paid/local-model run (every cell not run): the check reports 0 outputs and fails
  with the no-output reason, never a pass.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A resumed no-send campaign MUST never start a cell again once its output was accepted or it finished for
  its own reason (any finish line other than the interrupted record written by a resume).
- **FR-002**: On request (an explicit resume option), a resumed no-send campaign MUST rerun each interrupted cell once,
  as the second attempt of the same cell (same brief, seed, arm and plan position), recorded as a rerun of the
  interrupted attempt; without the option the resume MUST behave exactly as before this feature.
- **FR-003**: The rerun option MUST be refused, before any cell runs, for a campaign in a mode that can send (paid,
  local model); in those modes an interrupted cell stays failed and is never resent automatically.
- **FR-004**: A cell MUST have at most two attempts (the first and one rerun); a cell whose output exists without a
  finish line MUST NOT be rerun.
- **FR-005**: A read-only campaign check MUST report, for a run folder: planned cells, cells with exactly one output,
  cells with none, cells with more than one, finished cells started again, attempts per cell, calls per attempt against
  the operation's limit, output sizes against the declared maximum, and the plan's budget in no-send modes; it MUST pass
  only when every planned cell has exactly one output and no cap is broken.
- **FR-006**: The check MUST fail, naming every cell concerned, on a planted full restart (finished cells started
  again), on more than one output for a cell, and on any broken cap.
- **FR-008**: The rerun MUST be requested with an explicit resume option, valid only together with resume, in offline
  development, mock or replay mode; a dry-run cell is never rerun. The rerun MUST keep the interrupted attempt's record,
  be recorded as attempt 2 of the same cell with a reference to it, and name its output with the attempt so it can never
  overwrite an earlier output.
- **FR-009**: The check MUST exit 0 on pass, 7 on fail, 3 on an unreadable or malformed run folder and 2 on wrong usage;
  in a dry-run campaign one `not_sent` record per planned cell counts as that cell's one result.
- **FR-010**: A rerun whose preparation fails before its start MUST be recorded as the cell's failed second attempt with
  the reference to the interrupted attempt, and MUST NOT be started by this resume or a later one.
- **FR-007**: The check MUST change nothing in the run folder and MUST start no program and make no network connection;
  tests MUST use planted plans with the mock transport only (zero outbound connections).

### Key Entities

- **Campaign**: a planned kit run; its plan lists cells in order; its folder holds the journal, the outputs and the
  output index.
- **Cell attempt**: one start of a cell; first attempt or rerun of an interrupted attempt; ends with a finish status.
- **Campaign check report**: counts per category, per-cell rows (attempts, outputs, calls, sizes) and the failing reasons.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: After the stop-and-resume of a 12-cell mock campaign with 2 seeds, 12 of 12 cells have exactly one output,
  byte-identical to that of an uninterrupted run, and cell 1 has exactly one start.
- **SC-002**: The mock calls recorded on the finish lines of the resumed campaign equal those of an uninterrupted run of
  the same plan (12 cells, each cell's calls counted once; the killed attempt has no finish line and records none), so no
  finished cell was replayed.
- **SC-003**: The planted full restart and each planted broken cap (attempts, calls, output size, budget) are refused in
  100% of runs, naming the cells (the budget belongs to the plan, not to a cell).
- **SC-004**: A resume without the rerun option gives the same journal outcome as before this feature; the existing kit
  resume tests pass unchanged.

## Traceability

- Acceptance "interrupt second, resume without replaying completed first" → US1, FR-001..FR-004, SC-001, SC-002.
- "Assert caps and one output per planned cell" → US2, FR-004, FR-005, SC-001.
- "Plant restart of full campaign" → US3, FR-006, SC-003. Old route → FR-002, SC-004.
- "Multiple mock briefs and seeds" → US1, SC-001. Failed preparation of a rerun → US1 scenario 4, FR-010.

## Assumptions

- "Output" means an accepted artifact of a cell listed in the run's output index; an operation without an artifact
  counts as one output when its finish status is ok.
- The stop is the existing test pause point of the kit run (the write points used by the MG-1043 cancel test); no new
  kill mechanism is needed.
- No-send modes are the ones whose plan budget must be zero (offline development, mock, replay, dry run).
