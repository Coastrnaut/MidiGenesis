# Feature Specification: Song factory panel in the studio (MG-3661)

**Feature Branch**: `feat/mg-3661-factory-panel`
**Created**: 2026-12-17
**Status**: Draft
**Input**: Owner decision 195 ("make create fully implement the song factory"), eng-song-factory-proposal G-15. Ledger
acceptance: AC-1 a studio panel starts, pauses and stops a factory arm, shows per-song state (pending, sent, delivered,
held with reason), usage and cost, and opens each song's record. AC-2 it uses the same batch runner and records as
`midigenesis factory run`; no second path. AC-3 accessible keyboard equivalents; offscreen tests. Predecessors MG-3656
(the batch runner) and MG-3659 (the per-song record).

## Background

The song factory exists as command-line pieces: brief pools (MG-3653), prompt sheets and twists (MG-3654, MG-3667), the
per-song record (MG-3659), listening notes (MG-3663), rebuild and run decisions (MG-3672), play-first picks (MG-3664) and
the batch runner (MG-3656: plan, approve the plan once, run, pause, resume, stop, status, rerun one cell). A person who
works in the studio has to leave it for a terminal to use any of them. This feature puts one panel in the studio that
drives the same pieces, reads and writes the same files, and adds no rule of its own.

## Clarifications

### Session 2026-12-17

- Q: Does the panel run the batch in the studio process or start the command-line program? → A: In the studio process,
  through the same runner the command line calls, with the same run folder and the same routes (MG-3656 FR-013: the
  route a host lacks is refused as `factory.route_unavailable`). No new program start is added to the studio.
- Q: Where are a run's song records? → A: Any folder under the run folder (at most three levels down) that holds a
  `record.json` of schema `mg.factory.song/1`. The panel lists them; it never creates or moves them.
- Q: The batch runner (MG-3656) and the play-first picks (MG-3664) are not on the integration branch yet. What does the
  panel do before they land? → A: The briefs, sheets and songs views are built and tested first. The run view is built
  last against MG-3656's contract; picks are shown read-only from `picks.json` when the file exists (the panel never
  makes picks itself until MG-3664 lands).
- Q: How does the run view learn each cell's state while the runner works? → A: From the run folder only (the runner's
  status and cell records), re-read after each finished attempt the runner reports and at least once a second while
  the run is going; the panel keeps no state of its own that could disagree with the folder.
- Q: Who is the author of a listening note or a decision added in the panel? → A: The person's name, typed once in the
  panel and kept in the studio's settings; an empty name refuses the action. The author kind is always `person`; the
  panel never writes as a tool or agent.
- Q: Where do the panel's pool and arm files go? → A: The person chooses the arm file and the pool file (a cell list, or a
  brief pool saved on the Briefs page) and a run folder; Plan reads them exactly as `factory plan --arm --pool` does and
  writes nothing else of its own. A folder that already holds another plan is refused by the runner (`factory.mixed`);
  the panel never overwrites a plan. (Revised at implementation, before any gate: the earlier draft had the panel copy
  the files into the run folder, which `factory plan` does not do; parity wins.)
- Q: What happens when the studio is closed during a run? → A: The panel asks first; on yes it writes the stop flag and
  the window stays open until the runner has returned (sends already started finish or reach their wall limit). Nothing
  is resent on reopen.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Prepare a brief pool and see the exact prompt (Priority: P1)

A person opens the Song factory panel, builds a pool of briefs from a profile, a count and a seed (or imports a TSV
list), checks it, and saves it. They pick a prompt sheet and a brief and read the exact text the sheet would send for
that brief, including the twist the sheet assigns.

**Why this priority**: every run starts from a checked pool and a known prompt; nothing is sent here.

**Independent Test**: offscreen, build a pool of 5 from a profile and seed; the saved file is byte-identical to
`midigenesis factory pool` with the same inputs; the prompt shown for brief 1 equals `midigenesis factory prompt` byte
for byte; a planted bad pool shows each problem and cannot be saved as checked.

**Acceptance Scenarios**:

1. **Given** a profile, count 5 and seed 7, **When** the person presses Build, **Then** the panel lists 5 briefs with
   their sha256, and Save writes the same bytes the command line writes.
2. **Given** a pool with a duplicate and an out-of-range value, **When** it is checked, **Then** every problem is listed
   with its code, and the pool is marked not checked.
3. **Given** a sheet with twists and a brief, **When** the person selects them, **Then** the read-only prompt view shows
   the exact outbound text and the variant id and text hash the sheet chose.

---

### User Story 2 - Plan, approve and run a factory arm (Priority: P1)

The person chooses an arm file (its route, sheet, model, effort and maximum tokens are shown), a pool file, jobs, a cell cap and a pilot, and presses Plan. The
panel shows the recorded plan: the arm label, the number of cells, each cell's title, brief and request hash, the pilot
and the caps, and the plan's sha256. The person approves that exact plan once (owner decision 201). They enter or read
the usage figures, start the run, and watch each cell move from pending to sending to delivered or held. They can
pause, resume and stop.

**Why this priority**: this is the ledger acceptance (AC-1, AC-2).

**Independent Test**: offscreen with the scripted mock route only: plan 6 cells, approve, start; the table ends with
the states the mock script dictates (delivered, held with its code and next action, refused); the run folder equals,
file for file, the folder `midigenesis factory run` makes from the same arm, pool and mock; Pause and Stop write the
same flags and the run ends paused or stopped.

**Acceptance Scenarios**:

1. **Given** a planned run without approval, **When** the person presses Start, **Then** nothing is sent and the panel
   shows `consent.required` with the plan sha256 to approve.
2. **Given** an approved plan, **When** the plan's bytes change (another pool), **Then** Start is refused by the runner
   and the panel shows the refusal; the approval is not carried over.
3. **Given** a running arm, **When** the person presses Pause, **Then** the runner pauses at the next cell boundary and
   the panel shows paused with the reason; Resume continues; Stop ends the run with stopped.
4. **Given** an arm whose route this studio cannot run, **When** the person presses Start, **Then** the panel shows
   `factory.route_unavailable` and nothing else is started in its place.
5. **Given** a held or failed cell, **When** the person presses Rerun on that cell, **Then** one new attempt of that
   same cell is made (attempt 2), the earlier attempt stays, and no other cell is resent.
6. **Given** a subscription (CLI) route, **When** no fresh usage reading exists, **Then** the run pauses with the
   reading code and the panel shows the reading, its source and its age.

---

### User Story 3 - Follow up on the songs (Priority: P2)

After a run the person opens the Songs view: every song record with its state, the notes, and buttons to open the
record folder, add a listening note, record a run decision, and rebuild the MIDI from the recorded chart. When the
run has play-first picks, they are listed in order.

**Why this priority**: picks and notes are how a person works through hundreds of songs.

**Independent Test**: offscreen on a planted run folder of dev records: the list shows each state; notes say "not
listened to yet" until a listen note is added, then the note appears; the events log grows by exactly one checked
event per action; a decision appears in the run's decision log.

**Acceptance Scenarios**:

1. **Given** a run folder with 3 song records (delivered, held, planned), **When** the Songs view opens, **Then** it
   lists 3 rows with those states and each record's check result.
2. **Given** a delivered song, **When** the person adds a listening note, **Then** one `listen` event by the person is
   appended, the record still checks clean and the notes now show the note.
3. **Given** a run decision typed by the person, **When** they record it, **Then** the run's decision log has one more
   checked decision with the person as author and the reason given.
4. **Given** a run folder with `picks.json`, **When** the Songs view opens, **Then** the picks are listed in pick order
   read-only; without the file the picks section says none yet.

---

### User Story 4 - Keyboard and assistive technology (Priority: P2)

Every action has a keyboard path and every control has an accessible name; state changes reach assistive technology.

**Independent Test**: offscreen, each button is reachable by Tab, has an Alt mnemonic and a non-empty accessible name;
Space on a focused button does what a click does.

**Acceptance Scenarios**:

1. **Given** the panel, **When** the person uses only the keyboard, **Then** they can build a pool, plan, approve,
   start, pause, stop, and add a note.
2. **Given** a cell changes state, **When** the table updates, **Then** a polite status message names the cell and its
   new state.

### Edge Cases

- The run folder already holds a different plan: the runner refuses (`factory.mixed`) and the panel shows it.
- The studio is closed while a run is going: after the person confirms, the stop flag is written and the window waits
  for the runner to return; a cell left sending is shown as uncertain on reopen and never resent automatically.
- A spend refusal or a weekly stop ends the run with its code; the panel does not switch route or key.
- A song record that does not check clean is shown with its problem and its actions are disabled except Open folder.
- The pool or arm file is unreadable: the code is shown and nothing is planned.
- A run folder with no song records: the Songs view says "no song records in this folder" and its song actions are
  disabled.
- The same run folder is being run by the command line too: the panel adds no lock of its own; whatever the runner
  refuses is shown with its code, and the table keeps showing the folder's state.
- A cell whose record has no usage or cost: the columns stay blank (never zero).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The studio MUST offer a Song factory panel with four views: Briefs, Sheets, Run, Songs.
- **FR-002**: Briefs MUST build a pool from profile, count and seed, import a TSV pool, check a pool and list every
  problem with its code, and save a pool, using the same rules as `midigenesis factory pool|import|check-pool`; a saved
  pool MUST be byte-identical to the command line's output for the same inputs.
- **FR-003**: Sheets MUST list the built-in prompt sheets and show, read-only, the exact outbound prompt for a chosen
  sheet and brief, with the chosen twist variant id and text hash, byte-identical to `midigenesis factory prompt`.
- **FR-004**: Run MUST plan with the same runner as `midigenesis factory plan` and show the arm label, cell count, each
  cell's title, brief and request hash, the pilot, the caps and the plan sha256; the person MUST be able to open any
  cell's exact outbound request text (read only) before approving.
- **FR-005**: Run MUST record the person's approval of the exact plan sha256 (owner decision 201) only after showing the
  plan, and MUST NOT start any send without a matching approval; the runner's refusal is shown as it is.
- **FR-006**: Run MUST start, pause, resume and stop through the same runner, run folder and pause/stop flags as the
  command line; it MUST NOT have its own send loop, retry or resend.
- **FR-007**: Run MUST show per cell the latest attempt's state (pending, sending/uncertain, delivered/replied, held,
  refused, failed), its attempt number, its code and next action, and its usage (tokens) and cost when the record has
  them, and the run's state and reason.
- **FR-008**: Run MUST show the usage readings the guard uses with source and age, and let the person enter them; on a
  subscription route a missing or stale reading pauses the run with its code.
- **FR-009**: Rerun MUST be an explicit person action on one cell and go through the runner's rerun (a new attempt of
  the same cell); the panel MUST NOT resend any cell by itself.
- **FR-010**: A route the studio cannot run MUST be shown as `factory.route_unavailable`; the panel MUST NOT switch to
  another route, provider or offline generation.
- **FR-011**: Songs MUST list the run's song records with state and check result, open a record folder, show notes,
  append a person's listening note, record a run decision and rebuild a song's MIDI, each through the same record rules
  as the command line (one checked event per action).
- **FR-012**: Songs MUST show play-first picks read-only from `picks.json` when present.
- **FR-013**: Every action MUST have a keyboard path; every control MUST have an accessible name; state changes MUST be
  posted as polite status messages.
- **FR-014**: In tests the panel MUST use only the scripted mock route and make zero outbound connections; mock results
  never count as real models.
- **FR-016**: The run view MUST take every state it shows from the run folder, re-read after each finished attempt and
  at least once a second while running, and MUST show a cell's new state within 2 seconds of its record being written.
- **FR-017**: Notes and decisions added in the panel MUST name the person (typed once, kept in the studio settings) as
  author with kind `person`; an empty name MUST refuse the action.
- **FR-018**: Plan MUST read the chosen arm and pool files as `factory plan --arm --pool` does (a cell list or an MG-3653
  brief pool) and plan in the chosen run folder; it MUST write no copy of its own and MUST NOT overwrite another plan.
- **FR-015**: The panel MUST write no credential or secret to any file, and MUST show the outbound text it plans only
  from the recorded plan.

### Key Entities

- **Pool**: the brief pool file (`mg.factory.pool/1`).
- **Arm**: the factory arm file (`mg.factory.arm/1`): route, sheet, model, effort, maximum tokens, caps.
- **Run folder**: run.json (the plan), consent.json (the approval), usage.json, status.json, the pause and stop flags,
  and one folder per cell attempt with its record.
- **Song record**: record.json and events.jsonl (MG-3659), notes.txt (MG-3663).
- **Decision log**: the run's decisions.jsonl (MG-3672).
- **Picks**: picks.json (MG-3664), read only.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: A person can go from an empty panel to an approved, running arm using only the keyboard.
- **SC-002**: For the same arm, pool and mock script, the run folder the panel makes is identical, file for file, to the
  one the command line makes (timestamps aside).
- **SC-003**: 0 sends start without an approval of the shown plan sha256; 0 automatic resends; 0 route switches.
- **SC-004**: Every listed song action adds exactly one checked event and leaves the record checking clean.
- **SC-005**: Tests make 0 outbound connections.

## Assumptions

- MG-3656 lands on the integration branch before the run view is merged; until then the run view is specified against
  its contract on `feat/mg-3651-factory-batch` and built last.
- The studio's CLI route is the one `midigenesis_ws` uses (MG-3656's host route); the API route is MG-3655's. A route
  whose host piece is missing in the studio is refused, not imitated.
- MG-3664 picks are read only here; making picks stays a command-line step until it lands.
- Cost is shown only when a record carries it (API route); the CLI route shows tokens and usage percentages.
