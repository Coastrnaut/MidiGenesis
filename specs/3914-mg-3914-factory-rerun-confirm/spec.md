# Feature Specification: Factory page asks before rerunning an uncertain cell (MG-3914)

**Feature Branch**: `feat/recovery-and-rerun-confirm`
**Created**: 2026-12-22
**Status**: Draft
**Input**: RP-283 failure and recovery map: the studio factory page reruns an uncertain cell without warning, and shows a
cell that a live runner is sending as uncertain with rerun advice (the command line was fixed in MG-3772).

## Clarifications

### Session 2026-12-22

- Q: What exact words does the question use? → A: Title "Rerun an uncertain cell?"; text "Cell N started a send and has
  no outcome. The first try may already have been sent and used allowance; check the account before you rerun. Rerun
  cell N now?" with Yes and No, No the default.
- Q: How does a live cell show in the cell table? → A: state column "sending" (class live, as the command line reads it), next action "the live runner is sending this
  cell; wait for its outcome (do not rerun)", the same words as the command line (MG-3772).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - An uncertain cell is rerun only after the person confirms (Priority: P1)

A cell is uncertain when its send started and no outcome was recorded: the first try may already have reached Claude and
used allowance. On the studio factory page the person selects such a cell and presses Rerun. The page asks first; it
sends nothing until the person says yes, and then sends exactly once.

**Why this priority**: an unasked rerun can spend allowance twice for one song.

**Independent Test**: a planted run with one uncertain cell and a counting mock route.

**Acceptance Scenarios**:

1. **Given** an uncertain cell is selected, **When** the person presses Rerun, **Then** a question appears saying the
   first try may already have been sent and used allowance and to check the account, and nothing has been sent.
2. **Given** the question, **When** the person confirms, **Then** the cell is sent exactly once, as its next attempt.
3. **Given** the question, **When** the person cancels, **Then** nothing is sent and no attempt folder is added.
4. **Given** a held, failed or refused cell, **When** the person presses Rerun, **Then** it reruns at once, as today.

### User Story 2 - A cell a live runner is sending is not shown as uncertain (Priority: P2)

While a runner is alive and sending a cell, the page and the ask view show that cell as live, advise waiting, and keep
Rerun off; only once the runner is gone does an unfinished send show as uncertain.

**Independent Test**: a planted run folder with a send and no outcome, with and without a live runner mark.

**Acceptance Scenarios**:

1. **Given** a live runner and a cell in mid-send, **When** the page refreshes, **Then** the cell reads sending (class live), its advice
   says to wait, and Rerun is off for it.
2. **Given** no live runner and the same cell, **When** the page refreshes, **Then** it reads uncertain with rerun advice.
3. **Given** a live runner and a cell in mid-send, **When** the ask view's song list refreshes, **Then** that song's line
   reads "sending", not "uncertain"; with no live runner it reads "uncertain".

### Edge Cases

- A live cell cannot be rerun even by calling the action directly: it is refused as not a held, failed, refused or
  uncertain cell.
- The question is asked once per press; a second press asks again.

## Requirements *(mandatory)*

- **FR-001**: Rerunning an uncertain cell MUST ask the person first; nothing is sent before a yes.
- **FR-002**: The question (default answer No) MUST say that the first try may already have been sent and used allowance, and to check the
  account before rerunning.
- **FR-003**: A yes MUST send the cell exactly once as its next attempt; a cancel MUST send nothing and add no attempt.
- **FR-004**: Held, failed and refused cells MUST rerun without a question, as today.
- **FR-005**: The factory page and the ask view MUST read cell states with the runner liveness rule of MG-3772: a cell a
  live runner is sending shows as sending (class live), with wait advice and no rerun on the page, and as "sending" in
  the ask view's song list.

## Success Criteria *(mandatory)*

- **SC-001**: In planted runs, 0 sends happen before a yes or after a cancel; exactly 1 after a yes.
- **SC-002**: Held, failed and refused reruns behave as before (the existing factory page tests pass unchanged).
- **SC-003**: A planted live runner's in-flight cell never shows rerun advice or an enabled Rerun.

## Assumptions

- The question is a standard modal yes/no question; tests replace it with an injected answer.
- Liveness is MG-3772's rule: the run folder's runner lock is held by a runner whose process is alive on this host
  (or, from another host, whose heartbeat is fresh). This feature adds no new mark.
- The command line already asks or refuses as MG-3772 decided; it is unchanged here.
