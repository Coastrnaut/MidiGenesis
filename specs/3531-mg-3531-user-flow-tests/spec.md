# Feature Specification: Tests for the user flows that are partly tested or not tested (first slice)

**Feature Branch**: `feat/mg-3531-flow-tests`

**Created**: 2026-12-18

**Status**: Draft

**Input**: MG-3531 (source RP-759). Research's end-user audit of 2026-12-02 (RP-178 area 7, research/paper
`docs/lab/eng-support/bug-audit/area-7-coverage.md`) walked 118 end-user flows and found 15 partly tested and 4 not
tested. Ledger acceptance: AC-1 a table lists the 19 flows with the test that covers each whole flow, and a flow without
a test is named open; AC-2 each new test fails on one planted fault in its flow; AC-3 the in-app `song.propose_change`
path gets random input with a fixed seed, and a bad proposal never changes the song.

## Scope of this slice

The lead bounded this feature to a first slice of about 4-5 hours: the highest-risk open flows first (save, recovery,
cancel, export), the rest listed as follow-up tasks. Tests and guide sections only; no product behaviour changes. A flow
found broken is reported, not fixed.

Re-map before specifying (the audit is older than many later features):

| Flow | State at the audit | State now |
|---|---|---|
| W7-20 approve, then Edit > Undo in the window | partial | covered: gui.r6_end_user_failure_paths (MG-835) |
| W7-44 AI Regenerate / Vary / Revise from the window | partial | covered: gui.r6_end_user_failure_paths (MG-835) |
| W7-58 File > New on an open song workspace | none | covered: test_document_workspace (the window asks; Cancel keeps main) |
| W7-73 close when the final store fails | partial | covered: test_studio_shutdown (the dialog names retry and close anyway) |
| W7-91 CLI exit codes | partial | covered: cli.r6_exit_codes_exact (MG-835) |
| W7-116 extension generates into the selected track | partial | covered: test_studio (proposal beside the notes, nothing written until accepted) |
| W7-36 undo after a refused locked edit | partial | open: **this slice** |
| W7-60 open an existing workspace folder with the studio program | partial | open: **this slice** |
| W7-57 File > New on an unsaved file song | none | open: product gap, backlog MG-1672 AC-1 (reported, not fixed) |
| W7-01, -43, -47, -54, -67, -106, -117 | partial | open: follow-up tasks |
| W7-118 studio does not start (missing DLL or platform plugin) | none | open: follow-up (same path as MG-3532's S-19) |
| W7-29 real providers | partial by policy | open by policy: owner-run real_validation, never a CTest step |
| W7-101 album in the studio | none (feature absent) | open: the feature does not exist |

MG-3532's failure-path table (`tests/docs/failure_paths/failure-paths.tsv`) has three open rows. Two lack only a guide
section (S-18 piano roll drawing fallback, C-06 killed studio script run); this slice writes those sections and closes the
rows. S-19 has no automated test; it is the same path as W7-118 and stays a follow-up.

## Clarifications

### Session 2026-12-18

- Q: How many fuzz cases, with which seed, and which kinds of bad proposal must they include? → A: 512 cases from seed 3531, drawn evenly from six classes: an unknown or empty kind; a change text that is not valid (truncated, random bytes, wrong shape); a change that touches the locked track; an over-limit change or reason; a whole-plan change with lines removed or garbled; and a valid change on the unlocked track (the control class). The invariant holds for every case, valid or not: the song's current version never changes without the person.
- Q: What exactly shows that the studio "let go" of the workspace (W7-60)? → A: After the studio exits, the workspace's lock description reads released (a normal close, not a crash) and a write by the workspace command line to that workspace succeeds. The planted fault leaves the description reading held, as a crashed or still-running studio would, and the test must fail.
- Q: Does the flow table reuse MG-3532's failure-path check or have its own? → A: Its own check beside its own table (tests/docs/user_flows/), written in the same style (registered test names read from the configured build), so MG-3532's check and table change only in the two rows this feature closes.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - One table says which flows are tested (Priority: P1)

A maintainer (or research) opens one table and sees, for each of the 19 flows, the tests that drive the whole flow, or
that the flow is open and why. A check keeps the table honest: a test name that is not registered, a covered row without
a test or an open row without a reason fails the check.

**Why this priority**: AC-1; without the table nobody can tell which gaps remain.

**Independent Test**: run the check on the real table (passes) and on planted copies (each refused).

**Acceptance Scenarios**:

1. **Given** the committed table, **When** the check runs, **Then** it passes and prints the counts of covered and open
   flows.
2. **Given** a copy with a test name that is not registered, **When** the check runs on it, **Then** it is refused.
3. **Given** a copy where a covered row names no test, or an open row gives no reason, or a row has the wrong number of
   fields, or a flow id is repeated or missing, **When** the check runs, **Then** each copy is refused.

---

### User Story 2 - An AI proposal can never change the song by itself (Priority: P1)

The person relies on the rule that an AI role in the studio only proposes; the song changes only when the person
approves. Random, malformed, oversized and lock-breaking proposals sent through the in-app propose tool must never change
the song.

**Why this priority**: AC-3; it guards the person's music against a faulty or hostile model reply.

**Independent Test**: one fixed-seed run of several hundred random proposals against a small song with a locked track.

**Acceptance Scenarios**:

1. **Given** a song with a locked track, **When** each random proposal is sent to the propose tool, **Then** the song's
   current version is unchanged afterwards.
2. **Given** a proposal the tool refuses, **When** it returns, **Then** nothing was staged for the person.
3. **Given** a proposal the tool accepts, **When** the session stages it for review, **Then** the song's current version
   is still unchanged and the staged result keeps the locked track exactly as it was, or the stage is refused.
4. **Given** the planted fault (one staged proposal is approved without the person), **When** the run checks the
   invariant, **Then** the change is detected and reported.

---

### User Story 3 - A refused locked edit leaves no phantom undo step (Priority: P2)

The person tries to drag a locked note, the studio refuses, and then the person presses Undo: the step undone is the
person's previous real edit, not an empty step created by the refusal.

**Why this priority**: W7-36, an undo (recovery) flow the audit found only half asserted.

**Independent Test**: one piano-roll test in a classic song and in a song workspace.

**Acceptance Scenarios**:

1. **Given** one real edit followed by a refused move of a locked note, **When** the undo steps are counted, **Then**
   the count is the same as before the refused move.
2. **Given** the same, **When** the person presses Undo once, **Then** the song is exactly as before the real edit.
3. **Given** the planted fault (an extra undo step recorded after the refusal), **When** the test runs, **Then** it fails.

---

### User Story 4 - The studio program opens an existing song workspace and lets go of it (Priority: P2)

A person starts the studio on a song workspace folder made by the workspace command line (or copied from another PC).
The window opens on that song, the program exits normally, and afterwards the folder is free for other programs.

**Why this priority**: W7-60, the save and recovery path of a workspace opened from outside the studio.

**Independent Test**: start the real studio program offscreen on a fresh workspace, then write to the workspace with the
workspace command line.

**Acceptance Scenarios**:

1. **Given** a workspace made by the workspace command line, **When** the studio program starts on it in its smoke mode,
   **Then** the main window is shown and the program exits 0.
2. **Given** the studio has exited, **When** the workspace command line writes a new version to that workspace, **Then**
   the write succeeds (the studio released the workspace).
3. **Given** the planted fault (the lock description left reading held, as after a crash), **When** the test runs,
   **Then** it fails.

---

### User Story 5 - The guide explains two failure paths (Priority: P3)

A person whose piano roll draws without the graphics card, or whose studio script run was stopped in the middle, finds a
section in the troubleshooting guide that says what happened and what to do.

**Why this priority**: closes MG-3532's S-18 and C-06 rows, which lack only a guide section.

**Independent Test**: the failure-path check passes with both rows marked covered.

**Acceptance Scenarios**:

1. **Given** the two new guide sections, **When** the failure-path check runs, **Then** S-18 and C-06 are covered with
   their tests and sections, and the check passes.

### Edge Cases

- A flow whose covering test is skipped on this platform (for example a Windows-only test): the table names the test; the
  check accepts a test that is registered in the configured build, and a test missing from the build is refused.
- The fuzz run must not depend on the time or the machine: a fixed seed and a fixed case count; a run on any machine gives
  the same cases.
- The fuzz meets a proposal larger than the tool's limits (thousands of operations, or a reason over the 500-byte line
  the tool keeps): whatever the tool does with it (refuses it, or cuts the reason as it documents), the song never changes
  and a staged result keeps the locked track.
- The workspace smoke run on a machine where the studio program is not built (core-only build): the test is not
  registered there.
- W7-57 is a known product gap (File > New on an unsaved file song does not ask). The table names it open with the
  backlog id; no test is written that would pass on the broken behaviour.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The repository MUST hold one table of the 19 flows of the audit, one row each, keyed by the audit's flow
  id (W7-NN), with the flow in plain words, its state (covered or open), the tests that drive the whole flow, and for an
  open row the reason and the follow-up.
- **FR-002**: A check MUST refuse a table with a malformed row, a repeated or missing flow id (the 19 audit ids exactly),
  an unknown state, a covered row without a test, an open row without a reason, or a test name not registered in the
  configured build; it MUST run on the real table and on one planted copy per refusal rule before printing its OK line.
- **FR-003**: A fixed-seed fuzz test (seed 3531, 512 cases in the six classes of the clarification) MUST send the generated proposals to the in-app propose tool of a
  composer-session role on a song with a locked track, and MUST assert after each: the song's current version is
  unchanged; a refused proposal staged nothing; an accepted proposal, staged through the session review, leaves the
  current version unchanged and its staged result keeps the locked track identical (or the stage is refused).
- **FR-004**: The fuzz test MUST offer a planted mode in which one staged proposal is approved without the person; in
  that mode the run MUST report that it caught the change and fail the invariant.
- **FR-005**: A piano-roll test MUST show that a refused move of a locked note adds no undo step and that one Undo
  afterwards restores the song before the last real edit, in a classic song and in a song workspace, with a planted mode
  that records an extra undo step after the refusal and must fail.
- **FR-006**: A test MUST start the real studio program offscreen on a workspace made by the workspace command line,
  require the window shown and exit code 0, and then require the lock description to read released and a successful
  write to that workspace by the workspace command line; a planted mode that leaves the description reading held MUST
  make it fail.
- **FR-007**: The troubleshooting guide MUST gain one section on the piano roll's drawing fallback and one on a studio
  script run that was stopped in the middle, each saying what the person sees, why it happens, whether any music is
  lost and what to do; MG-3532's rows S-18 and C-06 MUST then name those sections and be marked
  covered.
- **FR-008**: The flows not handled in this slice MUST be listed as follow-up tasks in tasks.md and as open rows of the
  table with that reason.
- **FR-009**: No product source file changes; every new test uses dev or synthetic fixtures and contacts no provider.
- **FR-010**: A flow found broken while writing its test MUST be reported in the feature's evidence and to the lead, and
  left open in the table; it is not fixed here.

### Key Entities

- **Flow row**: flow id (W7-NN), flow, state, covering tests, reason and follow-up.
- **Planted fault**: a named switch in a test harness that breaks exactly one step of the flow; the test must fail
  under it.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The table has exactly 19 rows, one per audit flow, and the check passes on it and refuses each planted copy.
- **SC-002**: The fuzz run sends 512 proposals from seed 3531, at least 80 in each of the six classes; 0 change the song's current version; 0 refused
  proposals stage anything; 0 staged results change the locked track; the planted mode is caught.
- **SC-003**: Each new flow test passes on the current build and fails under its planted fault (3 tests, 3 planted
  faults recorded).
- **SC-004**: After this slice the table shows 8 flows covered and 11 open, each open row with a reason; MG-3532's table
  shows 32 of 33 paths covered.
- **SC-005**: No file under src/ or include/ changes.

## Assumptions

- The audit file lives only on the research branch (it left main with MG-1099); the table quotes the flow ids and plain
  descriptions, not the audit text.
- "Covered" follows the audit's meaning: an automated test drives the flow through the person's entry point and checks
  the promised outcome. The re-map checked each covered test's body, not only its name.
- The fuzz drives the in-app path (the composer session's propose tool and its review staging), not the MCP server path,
  which other tests already fuzz.
- MG-3532's table is on the local proto branch (not yet on GitHub); this branch merged it in to close its two rows.
- Divergence note: no predecessor; MG-3532 is a sibling whose two rows this feature closes. Besides those two rows, one
  planted case of MG-3532's check quoted S-18's open reason; it now quotes S-19's, so the check keeps six planted
  refusals. No other MG-3532 file changes.
