# Feature Specification: Resume choice with thumbnails and a legend that match the screen

**Feature Branch**: `feat/mg-3940-3946-studio-parts`
**Created**: 2026-12-22
**Status**: Draft
**Input**: User description: "MG-3940 Studio: resume choice shows the thumbnail and legend that match the screen. The studio
window part of MG-2788 AC-2 (core resume never resends, done on feat/r7-g009-privacy df571c84cd). AC-1 the resume dialog
shows one thumbnail per resumable item, matching the current screen size class | AC-2 the legend names every mark shown |
AC-3 choosing resume sends nothing again (no resend), offscreen test."

## Clarifications

### Session 2026-12-22

Autonomous run (lead's standing rule: recommended option taken, recorded here, reversible).

- Q: What does a thumbnail show: a preview of the song's notes, or the task's own saved state? → A: The task's saved
  state only: its mark, name, role and attempt count, drawn when the choice opens; no note preview.
- Q: Which screen gives the size class when the window spans two screens? → A: The screen that holds the centre of the
  studio window.
- Q: Is the size class read again if the window moves to another screen while the choice is open? → A: No; it is read
  once when the choice opens, and the dialog states the size it read.
- Q: What is a task's attempt count, given the session keeps no attempt list per task? → A: The number of times the
  task's saved history entered the running state ("runs started").
- Q: Can the person decide an uncertain task (retry or abandon) inside the resume choice? → A: No; the choice only shows
  and resumes. Uncertain tasks keep their existing decision flow and are never resent by the choice.

### Session 2026-12-23

Repair of the independent checklist reader (reader ae11, 2026-12-23; decision 446, A3), no questions asked.

- Q: Which scenario checks FR-009 (accessible names, keyboard, Not now as default)? → A: User Story 1 scenario 4.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See what Resume will continue before choosing it (Priority: P1)

A person reopens a song whose session was paused or closed during a run. Pressing Resume first shows a resume choice: one
small picture (thumbnail) per item that Resume would affect, each drawn from that item's saved state, with a legend that
explains every mark the pictures use. The person then chooses Resume or Not now.

**Why this priority**: MG-2788 AC-2 asks that the choice and legend show the real saved state on the real screen, not a
stock picture. Without it the person resumes blind.

**Independent Test**: Open the session controls bar on a planted session with one interrupted, one uncertain and one
finished task; press Resume; read the resume choice offscreen.

**Acceptance Scenarios**:

1. **Given** a session with an interrupted task and an uncertain task (and a finished one), **When** the person presses
   Resume, **Then** the resume choice shows exactly two thumbnails, one per resumable task, in task order, each labelled
   with the task's name and its state.
2. **Given** the same session, **When** the resume choice is shown, **Then** each thumbnail shows the mark of its task's
   actual state (not one picture for all), and changing the planted state of a task changes its mark.
3. **Given** a session with no resumable item, **When** the person presses Resume, **Then** no resume choice opens and the
   bar says there is nothing to resume.
4. **Given** the open choice, **When** Enter is pressed at once, **Then** Not now is taken; and Tab reaches both
   buttons, and each thumbnail's accessible name is '<name>: <state>'.

---

### User Story 2 - Thumbnails sized for the screen that is actually available (Priority: P1)

The thumbnails take the size class of the screen area available to the studio window (compact, regular or wide), so the
choice fits a small laptop screen and uses the room of a wide one.

**Why this priority**: the ledger's AC-1 ("matching the current screen size class") and the source idea ("correspond to
actual available screen rather than mock thumbnail").

**Independent Test**: Give the dialog three planted available-screen sizes and read each thumbnail's size.

**Acceptance Scenarios**:

1. **Given** an available screen width under 1024 px, **When** the choice opens, **Then** every thumbnail is the compact
   size (96 x 54 px).
2. **Given** a width from 1024 to 1919 px, **Then** every thumbnail is the regular size (160 x 90 px); **given** 1920 px or
   more, **Then** the wide size (240 x 135 px).
3. **Given** any size class, **Then** the dialog states the size class it used and the available size it was read from.

---

### User Story 3 - A legend that names every mark shown (Priority: P2)

Below the thumbnails a legend lists each mark that appears in at least one thumbnail, with its plain meaning, and no mark
that does not appear.

**Why this priority**: the ledger's AC-2.

**Independent Test**: For planted sessions with different state mixes, compare the legend entries with the set of marks
drawn.

**Acceptance Scenarios**:

1. **Given** thumbnails showing the interrupted and uncertain marks, **When** the legend is read, **Then** it has exactly
   two entries, one for each, with their meanings.
2. **Given** only queued tasks, **Then** the legend has one entry (not started).

---

### User Story 4 - Choosing Resume sends nothing again (Priority: P1)

Choosing Resume in the dialog runs the existing resume (MG-459, MG-2788): finished work is never run again and an uncertain
request is never resent; it still waits for the person's decision. Choosing Not now changes nothing.

**Why this priority**: the ledger's AC-3 and the project's no-automatic-resend rule.

**Independent Test**: Offscreen, with no provider: choose Resume and check that the uncertain task is still uncertain, the
finished task still finished, and no task's runs-started count grew; choose Not now and check the session is byte-for-byte unchanged.

**Acceptance Scenarios**:

1. **Given** the choice with an uncertain task, **When** the person chooses Resume, **Then** the uncertain task stays
   uncertain with its runs-started count unchanged, and the bar status says the session resumed from the saved records.
2. **Given** the choice, **When** the person chooses Not now, **Then** no task state changes and the status says nothing
   was resumed.

### Edge Cases

- More resumable items than fit: the thumbnails scroll; none is dropped and the dialog says how many there are.
- No screen information (offscreen platform without a screen): the regular size class is used and the dialog says the
  available size was not known.
- A task whose state changes between opening the choice and choosing Resume: the resume uses the state at the time of the
  choice (the existing controls re-read the session); the dialog is not a record of it.
- A task name too long for the thumbnail: it is shortened with an ellipsis; the full name is the tooltip and the
  accessible name.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Pressing Resume in the session controls bar MUST show the resume choice before anything resumes whenever the
  session has at least one resumable item; with none it MUST not open and the bar MUST say there is nothing to resume.
- **FR-002**: A resumable item is a task of the session in one of the states queued, ready, waiting for approval,
  interrupted or uncertain. Finished, failed and cancelled tasks are not shown.
- **FR-003**: The choice MUST show exactly one thumbnail per resumable item, in the session's task order, each labelled
  with the task's name and state, and each drawn when the choice opens from that task's saved state (no stock picture): its mark, name, role and runs-started count
  (the times its saved history entered running); no preview of the song's notes.
- **FR-004**: Each thumbnail MUST carry the mark of its task's state: not started (queued or ready), waiting for approval,
  interrupted, or uncertain (the answer may be lost; it is never resent). Each mark MUST differ by shape and text, not by
  colour alone.
- **FR-005**: The thumbnail size MUST follow the size class of the available screen area of the screen that holds the
  centre of the studio window, read once when the choice opens: compact under 1024 px wide (96 x 54), regular 1024-1919 px (160 x 90), wide 1920 px or more (240 x 135). With
  no screen information the regular class is used. The dialog MUST state the class and the available size it read.
- **FR-006**: The legend MUST list exactly the marks drawn in at least one thumbnail, each with its plain meaning.
- **FR-007**: Choosing Resume MUST run the existing session resume only (the choice offers no per-task retry or abandon); it MUST NOT start, resend or retry any provider
  request itself, and an uncertain task MUST stay uncertain until the person decides it.
- **FR-008**: Choosing Not now (or closing the dialog) MUST change nothing in the session.
- **FR-009**: Every thumbnail MUST have an accessible name with the task name and state, and the dialog's buttons MUST be
  reachable by keyboard, Not now being the default.
- **FR-010**: The behaviour MUST be covered by offscreen tests with planted sessions and no provider.

### Key Entities

- **Resumable item**: a session task in a resumable state; name, role, state, runs-started count.
- **Resume mark**: one of not started, waiting for approval, interrupted, uncertain; shape, text and meaning.
- **Screen size class**: compact, regular or wide, with its thumbnail size and the available size it came from.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For a planted session with N resumable and M other tasks, the choice shows exactly N thumbnails (checked for
  N = 0, 2 and 12).
- **SC-002**: For available widths 800, 1366 and 2560 px, the thumbnails are 96 x 54, 160 x 90 and 240 x 135 px.
- **SC-003**: For every planted state mix, the legend's entries equal the set of marks drawn (no missing, no extra entry).
- **SC-005**: With 50 resumable tasks the choice is ready to read within 200 ms of pressing Resume.
- **SC-004**: After choosing Resume, 0 tasks have a larger runs-started count and every uncertain task is still uncertain; after Not now,
  the saved session is unchanged.

## Assumptions

- The session controls bar (MG-459) and its controls are the resume path; this feature only adds the choice in front of
  it. Composer run resume (composer_session) keeps its own lost-turn prompts and is out of scope.
- "Available screen" is the screen's available geometry (the screen minus task bars), read when the choice opens; tests
  plant it through a test seam.
- The pixel thresholds and sizes above are documented defaults chosen for 16:9 thumbnails; they are not user settings.
- No provider, network or credential is touched; tests run offscreen.
- The studio window always gives the bar its list of resumable items. A bar built without that list (older callers and
  tests that predate this feature) keeps resuming directly, as before; FR-001 applies to the studio window.
