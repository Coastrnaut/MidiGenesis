# Feature Specification: MG-552 Task success harness

**Feature Branch**: `worktree-agent-ad2e94b6b074f298b` (spec directory `552-mg-552-task-success-harness`)

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-552 Task success harness: Script first song, edit, arrangement, compare, restore and resume journeys. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Measure interactions, time and error rates separately from human usability. Preserve existing functionality and approved Round 3 decisions."

**Context**: Round 3 rebuilt the studio around one durable song workspace (Studio 2.0 shell, now the default). The
MG-314 usability baseline replays the MG-303 journeys on the classic studio and only the first-song journey on the
new shell. Nothing yet replays the core Studio 2.0 journeys end to end on a real song workspace and reports, per
journey, how many interactions it took, how long it ran and how often a step failed. MG-553..MG-557 (new user,
professional, guided, collaborative, autonomous) need such a harness to script their own journeys. This feature
builds it and the six base journeys. It is scripted automation of the real application: its numbers describe the UI
as built under synthetic input, never how people perform, and every report says so.

## Clarifications

### Session 2026-12-01

Autonomous run: documented reversible defaults, not owner approvals. No owner blocker identified.

- Q: What counts as one interaction? → A: The MG-303/MG-314 conventions: a click (press and release at one point), a key chord (one per chord, modifiers included in a keystroke count), each typed character, and each modal dialog answered are counted separately; a primary action is a deliberate command, confirmation or choice; revealing a hidden control is its own counted step.
- Q: How are error rates defined? → A: Per journey over all runs: completion rate = runs whose oracle passed / runs; step error rate = steps with outcome `error` / attempted steps (`ok` + `refused_expected` + `error`); expected refusals (error-state probes such as a cancelled dialog that must change nothing) are `refused_expected` and counted apart; `gap` steps are excluded from both rates and listed.
- Q: What exactly is timed and how is load recorded? → A: A monotonic clock from the journey's first counted step to the end of its oracle; preconditions (song creation for later journeys, window opening) are untimed. Before timed runs the harness samples the busy fraction of all processors over one second and records it with the processor name; it refuses to start a timed run while a benchmark or harness process of another checkout runs (`--counts-only` skips timing instead), and each run has a timeout.
- Q: What persistence does a journey run on and how does the oracle check it? → A: A real SQLite song workspace in a temporary folder created by the studio itself; oracles read the document's committed revision token, history entries and song, and the resume journey closes the window through the normal close path and opens a new window on the same folder.
- Q: How does the compare journey get something to compare? → A: Its precondition (untimed) commits the song's plan; the timed steps then use the shell's AI composer workbench (Generate, select, Compare, Approve). Writing a plan is the MGL journey, not comparison; the MG-497..501 candidate panels are a recorded gap (MG-511).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Replay the six base journeys on the real studio (Priority: P1)

The maintainer runs the harness and it opens the real studio (Studio 2.0 shell) on a fresh song workspace folder,
then replays first song, edit, arrangement, compare, restore and resume with synthetic clicks, keys and typed text
delivered to the actual controls; modal dialogs are answered by the harness inside their own event loop. Each journey
ends with an oracle that checks the saved song workspace, not only the screen.

**Why this priority**: Without the scripted journeys there is nothing to measure and nothing for MG-553..557 to
extend.

**Independent Test**: Run the harness offscreen; every base journey reports `completed` with its oracle evidence
(versions committed, notes changed only where intended, restored content equal to the chosen version, resumed song
equal to the song before closing).

**Acceptance Scenarios**:

1. **Given** a fresh song workspace, **When** the first-song journey types a description and creates the song,
   **Then** the song has notes, its version is committed to the workspace and survives a reopen.
2. **Given** a created song, **When** the edit journey changes one note of the active track in the piano roll,
   **Then** exactly one new version is committed and no other track changed.
3. **Given** a created song, **When** the arrangement journey edits a section in the Arrange workspace, **Then** one
   new version is committed with the section change.
4. **Given** a created song, **When** the compare journey generates alternatives, compares one and accepts it,
   **Then** the accepted change is one new version and the compared text named the differences.
5. **Given** several versions, **When** the restore journey restores an earlier version from the menu, **Then** a new
   version equal to the chosen one is appended and no version is lost.
6. **Given** a song with versions, **When** the resume journey closes the studio and opens the workspace again,
   **Then** the same head version and song are shown and nothing was sent anywhere.

---

### User Story 2 - Measure interactions, time and error rates per journey (Priority: P1)

For every journey and run the report lists the steps with the delivered input (clicks, key chords, typed characters,
dialogs answered, primary actions), the elapsed time of the journey, the step outcomes, and per journey the
completion rate and step error rate over all runs, with a separate count of expected refusals (error-state probes).

**Why this priority**: These are the measurements the acceptance asks for.

**Independent Test**: The report checker accepts a valid report and rejects reports with inconsistent totals, a
missing journey, a missing label, a usability claim, timing without host load, or a personal path.

**Acceptance Scenarios**:

1. **Given** three runs, **When** the report is written, **Then** interaction counts per journey are identical across
   runs (the script is deterministic) and times are reported as median and spread with the host load.
2. **Given** a step whose oracle fails, **When** the run ends, **Then** the step is `error`, the journey is not
   `completed`, and the error rate counts it.

---

### User Story 3 - Keep scripted results apart from human usability (Priority: P1)

Every report, document and checker output labels the results as scripted automation of the UI; none claims a
usability, satisfaction or learnability result and none compares the numbers with people.

**Independent Test**: The checker rejects a report whose label or method is missing or whose text claims a usability
result.

---

### User Story 4 - Gaps and extension points for later journeys (Priority: P2)

A journey step whose control is not reachable in the shell is recorded as a `gap` with what is missing and the
feature expected to provide it; it is never faked and never counted as completed or as an error. Later features add
their journeys to the same harness and report.

**Independent Test**: A report with a gap step keeps the journey `completed_with_gaps`; the checker rejects a gap
without a reason or owning feature.

### Edge Cases

- A modal dialog that the script did not expect opens: the step fails (`error`) and the dialog is rejected.
- A control is hidden behind a tab or folded panel: the harness reveals it as a counted step, not silently.
- Asynchronous composing does not finish in time: the step is `error` (timeout), not waited on forever.
- Another benchmark process of a different checkout is running: the timed run refuses to start (exit code) unless
  told to only count interactions.
- A network object is created during a journey: the run fails.
- The run is started on a visible desktop platform: refused (offscreen only).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The harness MUST open the real studio in the Studio 2.0 shell on a fresh song workspace folder per
  journey run, with temporary settings, an empty credential store, no audio device and no network.
- **FR-002**: It MUST deliver input as synthetic mouse and keyboard events to the real controls and answer modal
  dialogs within their own event loop; direct calls into the studio are allowed only for preconditions prepared
  before timing starts and for oracles.
- **FR-003**: It MUST replay six base journeys: first song, edit, arrangement, compare, restore and resume.
- **FR-004**: Each journey MUST end with an oracle over the song workspace (committed versions, song content, history)
  deciding `completed`, `completed_with_gaps` or `failed`.
- **FR-005**: For each step it MUST record id, method, primary flag, counts (clicks, key chords, typed characters,
  dialogs answered), outcome (`ok`, `refused_expected`, `error`, `gap`) and a detail text.
- **FR-006**: It MUST time each journey (from its first step to its oracle) and report per journey the median and
  range over runs, plus the host load measured before the timed runs.
- **FR-007**: It MUST compute per journey: completion rate (completed runs / runs), step error rate (error steps /
  attempted steps) and the count of expected refusals; gap steps are excluded from both rates and counted apart.
- **FR-008**: It MUST check that interaction counts are identical across runs and fail otherwise.
- **FR-009**: Every report MUST carry the label "scripted automation of the UI; not a usability result" and a method
  field; no report states human usability, satisfaction or learnability.
- **FR-010**: A report checker MUST validate structure, totals, rates, labels, gaps, host load and the absence of
  personal paths, with negative fixtures.
- **FR-011**: The harness MUST refuse a visible platform and refuse a timed run while another checkout's benchmark or
  harness process runs, with a run timeout.
- **FR-012**: The harness MUST let later features add journeys and select journeys by id.

### Key Entities

- **Journey**: id, title, goal, steps, oracle; outcome per run.
- **Step record**: id, method, primary, counts, outcome, detail, owning feature for gaps.
- **Report**: schema id, label, method, build configuration, source revision, host and load, journeys with runs,
  per-journey statistics.

## Success Criteria *(mandatory)*

- **SC-001**: All six base journeys complete (with at most recorded gaps) in 100% of runs of the recorded report.
- **SC-002**: Interaction counts are identical in every run of each journey.
- **SC-003**: The checker rejects 100% of its negative fixtures and accepts the recorded report.
- **SC-004**: Zero network objects and zero provider requests in every run.
- **SC-005**: Every report and document states that the results are scripted and not a usability result.

## Assumptions

- The harness is a test tool next to the existing measurement tools; it links the studio GUI library and uses the
  offscreen platform only.
- The compare journey uses the controls reachable in the shell today (AI composer workbench: generate, compare,
  approve); the MG-497..501 candidate panels are recorded as a gap until MG-511 places them in the shell.
- Three runs per journey for the recorded report; timing is secondary to counts and error rates.
- Non-goals: participant studies, satisfaction scores, learnability claims, comparing with MG-314 classic numbers
  beyond reporting both, docking panels, changing studio behaviour.
