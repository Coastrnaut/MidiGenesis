# Feature Specification: MG-314 Usability baseline

**Feature Branch**: `worktree-agent-ae8858f6e6993b9aa` (spec directory `314-mg-314-usability-baseline`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-314 Usability baseline: Measure current task clicks, time, errors and discoverability using scripted journeys. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Record actual measurements and distinguish automation from user research. Preserve existing functionality and approved Round 3 decisions. Context: build on the MG-302 inventory and the MG-303 journeys J1-J6; drive the journeys through the real studio window offscreen, count primary actions, clicks, keystrokes, dialogs, errors and discoverability, time them over N runs on a Release build with host and build recorded, publish docs/round3/ux/usability-baseline.md and .json labelled 'automated measurement - not user research', and keep a test that reruns the measurement and checks the counts."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No owner blocker was found (no network,
spend, credentials or human participants are involved).

- Q: How is a "primary action" counted in a measurement, given that the script decides which steps to run? → A: A step's primary flag is taken from the MG-303 plan table; the measurement counts primary steps that were actually executed through input events, and separately counts raw input events (clicks, command keys, text keys). The check fails if an executed plan's primary count differs from the MG-303 summary, so the analysis and the measurement cannot silently drift apart.
- Q: What interval does the wall-clock time cover? → A: From the first input event of the plan to the moment its post-condition is satisfied, including waits for background jobs; studio window construction is timed separately as `setup_ms`. Waits are polled every 5 ms with a 30 s bound.
- Q: What are the timing ceilings the test enforces? → A: 30 000 ms per plan run (any single run) and 120 000 ms for the whole test; everything below is reported only.
- Q: Which keystroke-level model operator values are used for the predicted human time? → A: K = 0.28 s per keystroke (average non-secretarial typist, 40 wpm), P = 1.10 s per pointing, B = 0.10 s per button press or release (a click is 0.20 s), H = 0.40 s per hand move between mouse and keyboard, M = 1.20 s mental preparation before every primary step (Kieras 1993 values, which refine Card, Moran and Newell 1980; a modifier key such as Ctrl counts as its own keystroke); system response time is taken from the measured software time. Values and sources are printed in the report.
- Q: How are the published report and the check kept consistent? → A: `scripts/ux_baseline.py write --runs 10` regenerates the JSON and renders the Markdown from it; `check` reruns the harness with 3 runs, compares every count, outcome, discoverability flag and probe with the committed JSON, re-renders the Markdown from the committed JSON and requires byte equality (freshness), and only checks timings against the ceilings.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Measured interaction cost of the six core journeys (Priority: P1)

The Round 3 team needs to know what the six core journeys of the current studio (J1 first song, J2 edit, J3
revise, J4 pause and resume, J5 recover, J6 export, defined in MG-303) actually cost to perform: how many
primary actions, mouse clicks, keystrokes and dialogs each takes in its novice plan (menus and visible panels)
and its experienced plan (shortcuts), and whether each plan reaches its goal. The numbers come from replaying
each plan with real input events against the real studio window, not from reading the task analysis.

**Why this priority**: Every later Round 3 usability claim (MG-552..557 and the section 7 targets) needs a
measured "before" value. Without it, improvement cannot be shown.

**Independent Test**: run the measurement once; for every journey and plan the report lists primary actions,
clicks, keystrokes, dialogs opened, outcome (completed / not possible) and the post-condition that proved the
outcome.

**Acceptance Scenarios**:

1. **Given** the current studio, **When** the J1 experienced plan is replayed, **Then** the report shows the counted
   primary actions, clicks, keystrokes and dialogs and states that a song with notes was composed, played and saved
   to a project file.
2. **Given** the J4 plans, **When** they are replayed including a studio restart, **Then** the report records that
   resuming the session is not possible today, proven by an empty session after restart, rather than a success.
3. **Given** a replay whose post-condition fails (for example no file written), **When** the measurement runs,
   **Then** that run is recorded as a script error and the measurement exits non-zero.

---

### User Story 2 - Timing with honest variance and provenance (Priority: P1)

The team needs the wall-clock time each scripted journey takes in the software, measured over several runs,
with minimum, median, maximum and spread, on a named host and build, so that later performance and
responsiveness work has a baseline. Human task time is not measured; a clearly labelled model prediction
(keystroke-level estimate) is reported beside it so the two are never confused.

**Why this priority**: AutoCreator section 7 requires reporting actual hardware and variance; a single number
without host and build would be unusable.

**Independent Test**: the report states the run count, the host (CPU, logical cores, operating system), the
build type, compiler and Qt version and the source revision, and for each journey and plan gives min/median/
max/standard deviation of the software time and a separately labelled predicted human time.

**Acceptance Scenarios**:

1. **Given** N runs, **When** the report is written, **Then** each journey shows N timing samples summarised as min,
   median, max and standard deviation in milliseconds.
2. **Given** the report, **When** it is read, **Then** the predicted human time is labelled as a model estimate with
   its operator values and source, and the software time is labelled as automation timing without human think time.

---

### User Story 3 - Discoverability and observed failure points (Priority: P2)

For every step, the team needs to know whether the control the step uses was reachable when the step began:
visible on screen, reachable through a top-level menu, hidden in an unraised tab or closed panel, and whether
it has an accessible name and a shortcut. The MG-303 failure points that can be provoked by automation (for
example cancelling the save dialog, answering No at the recovery prompt, a wizard song having no stored plan)
are replayed and their observed effect recorded.

**Why this priority**: The task analysis predicted where users would get lost; this measures which targets are
actually hidden and which failure points actually occur, without claiming anything about real users.

**Independent Test**: the report has a per-step discoverability table and a failure-probe table; each probe
states the MG-303 failure id, what was done and what was observed.

**Acceptance Scenarios**:

1. **Given** the J3 novice plan, **When** the workbench step runs, **Then** the report records whether the workbench
   panel was visible before the View menu step.
2. **Given** probe J5-F1, **When** No is answered at the recovery prompt, **Then** the report records whether the
   recovery journal still exists afterwards.

---

### User Story 4 - Repeatable check that the baseline is still true (Priority: P2)

A test reruns the measurement and fails if any count (actions, clicks, keystrokes, dialogs, outcomes,
discoverability flags, probe results) differs from the committed baseline, if the published report is stale or
is not labelled as automated measurement, or if any timing exceeds a generous ceiling. Timings themselves are
reported, not asserted.

**Why this priority**: The baseline is only useful while it matches the product; later features that change a
journey must update it deliberately.

**Independent Test**: change one count in a copy of the baseline; the check fails naming the journey and field.

**Acceptance Scenarios**:

1. **Given** the committed baseline, **When** the check reruns the harness on an unchanged studio, **Then** it passes.
2. **Given** a baseline missing the "automated measurement - not user research" label, **When** checked, **Then** it fails.

### Edge Cases

- A background compose job does not finish: the journey times out at a bounded wait and is recorded as a script
  error, never as a completed journey.
- A modal dialog that the script did not expect appears: it is recorded, rejected (never accepted) and the run
  is a script error.
- The studio is started on a real desktop instead of the offscreen platform: the measurement refuses to run, so
  no windows or dialogs appear to the user.
- A network object would be created: the run fails; the measurement is offline.
- Typed text length changes keystroke counts: typed-text keystrokes are counted separately from command
  keystrokes so a longer sample prompt does not look like a harder command path.
- Timing noise from a loaded host: only ceilings are enforced; spread is reported.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The measurement MUST replay the novice and experienced plans of J1..J6 from MG-303 against the real
  studio main window using synthetic mouse and keyboard input on its menus, shortcuts, panels and dialogs.
- **FR-002**: For each journey, plan and run it MUST count: primary actions (as defined in MG-303), mouse clicks,
  command keystrokes (shortcuts, Enter, Delete, arrows and mnemonics), text keystrokes (characters typed),
  dialogs opened, and steps. The primary-action count of an executed plan MUST equal the MG-303 summary for that
  plan, otherwise the check fails.
- **FR-003**: Each plan MUST end with an explicit post-condition (for example notes present, project file written
  and loadable, export files present, recovered score equal to the journaled one, session empty after restart),
  and the outcome MUST be one of `completed`, `not_possible` (the post-condition proves the goal cannot be reached
  today) or `script_error`. Journey preconditions (initial song, stored plan, running session, written journal)
  are prepared by the harness before timing starts and are not counted as user work; each plan lists them.
- **FR-004**: Every step MUST reference an MG-302 inventory id; the check MUST verify every referenced id exists in
  `docs/round3/ux/inventory.json`.
- **FR-005**: For each step the measurement MUST record discoverability at the moment the step starts: target
  visible, reached through a top-level menu, hidden (closed panel or unraised tab), has an accessible name, has a
  shortcut. When a target is hidden, the harness may raise its panel so the step can run; every such assist MUST
  be recorded per step and counted per plan, never folded into the user counts.
- **FR-006**: The measurement MUST record per-run wall-clock time of each plan (first input event to satisfied
  post-condition, including background-job waits; window setup timed separately) and summarise min, median, max and
  standard deviation over N runs (default 10 for the published report, at least 3 in the test).
- **FR-007**: The report MUST record host (CPU name, logical cores, OS version), build type, compiler, Qt version,
  source revision, run count, date and platform plugin.
- **FR-008**: The report MUST include a predicted human time per plan from a keystroke-level model with the
  operator values and their source shown (K 0.28 s, P 1.10 s, B 0.10 s, H 0.40 s, M 1.20 s before each primary
  step), labelled as a model prediction and never as a measurement.
- **FR-009**: The measurement MUST replay the automatable MG-303 failure points as probes and record the observed
  effect: J1-F5 (cancelled save), J3-F1 (no stored plan for a wizard song), J4-F2 (session lost on restart),
  J5-F1 (No at the recovery prompt) and J6-F3 (export name not editable in the dialog).
- **FR-010**: The published report (`docs/round3/ux/usability-baseline.md` and `.json`) MUST carry the label
  "automated measurement - not user research" and a section stating what automation cannot show (learnability,
  think time, satisfaction, real errors by people).
- **FR-011**: A test MUST rerun the measurement and fail on any count, outcome, discoverability or probe
  difference from the committed JSON, on a stale Markdown rendering, on a missing label, or on any timing above
  its ceiling (30 000 ms per plan run, 120 000 ms for the test); it MUST NOT fail on timing differences below
  the ceiling.
- **FR-012**: The measurement MUST use isolated temporary settings, journal, library and output folders, an empty
  in-memory credential store, no audio device and no network; it MUST refuse to run on a non-offscreen platform.
- **FR-013**: The measurement MUST NOT change studio behaviour; it only drives the existing window.
- **FR-014**: Generated outputs MUST NOT contain user-profile paths, temporary folder names or secrets.

### Non-functional requirements

- **NFR-001**: One full measurement of 3 runs completes in under 120 seconds on the reference host.
- **NFR-002**: Counts are deterministic: two runs on the same build produce identical counts.
- **NFR-003**: The Qt-free core build is unaffected (the harness is a GUI test tool only).

### Key Entities

- **Journey plan**: journey id (J1..J6), level (novice/experienced), ordered steps, post-condition.
- **Step**: MG-303 step id, inventory references, method (menu, shortcut, button, dialog, typing, selection, view),
  primary flag, counted events, discoverability record.
- **Run**: per-plan counts, outcome, elapsed milliseconds.
- **Probe**: MG-303 failure id, action, observed effect, reproduced yes/no.
- **Baseline**: environment, plans with counts and timing summaries, probes, model predictions, label.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: All 12 plans (6 journeys x 2 levels) have measured counts and an outcome; 0 script errors on the
  reference host.
- **SC-002**: Each plan has at least 10 timing samples in the published report with min/median/max/standard deviation.
- **SC-003**: At least 5 MG-303 failure points are replayed as probes with their observed effect recorded.
- **SC-004**: The check detects a single changed count, a missing label and a stale rendering (negative tests).
- **SC-005**: 100% of steps resolve to an MG-302 inventory id.
- **SC-006**: The report shows, for each section 7 target that has a baseline journey, the measured primary-action
  count next to the target.

## Assumptions

- Scripted journeys stand in for no one: no participant study exists or is required (owner decision); the report
  only measures the software under synthetic input.
- Release build on the developer host is the reference; Debug timings are not reported.
- Sample inputs (prompt text, file name, chord) are fixed short strings defined with the harness.
- Folders in file dialogs are pre-selected by the harness to the temporary output folder, modelling a user whose
  dialog already opens in the right folder; only the file name is typed.
- Playback is exercised without an audio device; "heard" means the transport started, not that sound was heard.
- The composer session runs offline (no provider), so J4 measures the offline session.
- Temporary state (settings, journal, library, projects, exports) belongs to the run and is deleted when it ends;
  only the committed JSON and Markdown report persist, and they belong to the repository.

## Non-goals

- No user research, participant study, satisfaction scale or claim about real users.
- No redesign or behaviour change of the studio.
- No timing assertions beyond generous ceilings; no Debug timing.
- No network, provider, model or audio-device measurement.
