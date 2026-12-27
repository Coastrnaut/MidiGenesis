# Feature Specification: The privacy notice shows when it is out of date and can be read again

**Feature Branch**: `feat/mg-3940-3946-studio-parts`
**Created**: 2026-12-22
**Status**: Draft
**Input**: User description: "MG-3942 Studio: notice screens refresh with the staleness check. The privacy notice screens
re-read the summary and show when it is stale (core: include/midigenesis/ai/privacy_summary.h, MG-2356 noticeStaleIds).
AC-1: a stale summary is marked stale on screen | AC-2: refresh re-reads it and clears the mark | AC-3: no outbound
connection is made by a refresh; offscreen test."

## Clarifications

### Session 2026-12-22

Autonomous run (lead's standing rule: recommended option taken, recorded here, reversible).

- Q: Does an out-of-date notice stop anything, such as a send or a key test? → A: No; it is a mark on the notice only.
  Every request still builds and shows its own consent text when it is made; this page sends nothing.
- Q: When the page itself changes a setting (saving the local connection, removing the key), is the notice marked out
  of date? → A: No; the page rebuilds its notice at once after its own changes, as before, so the mark only appears for
  changes made elsewhere (for example the sharing choices).
- Q: Is the Refresh notice button shown only while the notice is out of date? → A: No; it is always shown and always
  available, so it is always in the same place for keyboard users; refreshing a current notice changes nothing.

### Session 2026-12-23

Repair of the independent checklist reader (reader ae11, 2026-12-23; decision 446, A3), no questions asked.

- Q: Which scenario checks FR-009 (the name 'Notice status' and the keyboard)? → A: User Story 1 scenario 4.

### Session 2026-12-27

Repair of the outside reader's findings (gate 9, requirements-read.md), no question asked, no requirement changed.

- Q: What happens in User Story 1 scenario 4? → A: The person moves through the page with assistive technology or the Tab key.
- Q: Which scenario and which measure check FR-010 (the mark blocks and starts nothing)? → A: User Story 1 scenario 5 and SC-007.
- Q: Which of the timed checks does SC-006 judge? → A: The middle value of 25 checks in each of two states (amendment 001).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See that the notice no longer matches the settings (Priority: P1)

The AI settings page shows "What is sent and to whom", built from the payload policy and the chosen provider when the
page last read it. If the sharing choices change elsewhere (for example the song title is now shared), the notice on
screen would describe the old choices. The page compares the notice it shows with the notice the current choices give
and, when they differ, marks it as out of date and names the lines that changed.

**Why this priority**: MG-2356 AC-1 made the core able to tell; without this part the person still reads a stale notice
as true.

**Independent Test**: Open the page offscreen, change the planted policy (title shared), run the check: the mark appears
and names the title line.

**Acceptance Scenarios**:

1. **Given** the page shows the notice for the current choices, **When** the check runs, **Then** no mark is shown.
2. **Given** the song title becomes shared after the notice was shown, **When** the check runs, **Then** the page shows
   "Out of date: 1 line of this notice no longer matches the current settings (song title). Choose Refresh notice to read
   it again." and the notice text itself is unchanged until the person refreshes.
3. **Given** the context size limit of the sharing choices changes, **When** the check runs, **Then** the mark names
   exactly the lines the core comparison reports for that change.
4. **Given** the mark is shown, **When** the person moves through the page with assistive technology or the Tab key, **Then**
   assistive technology reads the mark under the name 'Notice status', and Tab reaches Refresh notice after the notice.
5. **Given** the page shows a current notice, **When** the check marks it as out of date, **Then** every action of the page
   is as available as before, and the mark starts none (FR-010).

---

### User Story 2 - Read the notice again (Priority: P1)

The person chooses "Refresh notice"; the page builds the notice again from the current choices, shows it and clears the
mark.

**Why this priority**: ledger AC-2.

**Independent Test**: With the mark shown, choose Refresh notice; the notice equals the core notice for the current
choices and the mark is gone.

**Acceptance Scenarios**:

1. **Given** a marked notice, **When** the person chooses Refresh notice, **Then** the notice text equals the core text for
   the current choices and the mark is no longer shown.
2. **Given** a current notice, **When** the person chooses Refresh notice, **Then** the text is unchanged and no mark is shown.

---

### User Story 3 - Checking and refreshing never contact anything (Priority: P1)

The check and the refresh only rebuild text on this computer: no request to a provider, no local model detection, no key
read beyond what the page already shows.

**Why this priority**: ledger AC-3; the offline default.

**Independent Test**: Run the check and the refresh with a counting detection runner and a counting key tester: both
counts stay 0 and no server exists.

**Acceptance Scenarios**:

1. **Given** the page with detection on open turned off, **When** the check and the refresh run many times, **Then** no
   detection starts, no key test starts and no outbound connection is made.

### Edge Cases

- Several lines differ: the mark gives the number and every changed line's name, in the core's order.
- The notice becomes current again without a refresh (the choice is changed back): the next check removes the mark.
- The page is hidden: the timed check does not run; it runs again when the page is shown.
- The change is announced once to the alert center when the notice first becomes out of date (not on every check).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The page MUST keep the notice it shows and check it against the notice the current choices give, using the
  core comparison (MG-2356), when the page is shown, every 2 seconds while it is visible, and on request.
- **FR-002**: When lines differ, the page MUST show "Out of date: N line(s) of this notice no longer match(es) the current
  settings (<names>). Choose Refresh notice to read it again.", with the count and the plain names of the changed lines
  in the core's order ("1 line ... no longer matches", "N lines ... no longer match").
- **FR-003**: Line names MUST be plain words: recipient_header "who receives it", retention_facts "retention facts",
  title "song title", track_names "track names", score_context "song summary"; any other line id with its underscores
  read as spaces.
- **FR-004**: While out of date the notice text MUST stay as it was shown; the mark is the only change.
- **FR-005**: "Refresh notice" MUST rebuild the notice from the current choices, show it and clear the mark.
- **FR-006**: When the check finds no difference the mark MUST NOT be shown. The page's own setting changes rebuild the
  notice at once (no mark). "Refresh notice" is always shown and available.
- **FR-010**: An out-of-date mark MUST NOT block or start any action; it only describes the notice.
- **FR-007**: The first time the notice becomes out of date (or the set of changed lines changes) the page MUST post one
  polite message to the alert center: "The privacy notice in AI settings is out of date; choose Refresh notice to read it
  again." After the notice is current again (by Refresh notice or a change back), the next out-of-date state is announced
  again.
- **FR-008**: The check and the refresh MUST make no outbound connection, start no model detection and no key test, and
  read no credential.
- **FR-009**: The mark MUST be readable by assistive technology (named "Notice status") and the Refresh notice button
  reachable by keyboard.

### Key Entities

- **Shown notice**: the notice as last built for the screen.
- **Changed lines**: the core's list of line ids that differ between the shown notice and the current choices.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 3 planted changes (title shared, track names shared, context size limit changed) each mark the notice with the
  right line names; 0 marks with no change.
- **SC-002**: After Refresh notice the shown text equals the core text for the current choices and no mark is shown, 3 of 3.
- **SC-003**: 50 checks and 50 refreshes start 0 detections and 0 key tests; the test opens no server.
- **SC-004**: The alert center gets exactly one message per new out-of-date state, not one per check.
- **SC-005**: The existing AI settings page checks pass unchanged.
- **SC-006**: One check takes under 10 ms on the planted page (the timed check never makes the page wait). The middle value
  of 25 checks is judged, in each of two states on its own (amendments/001.md).
- **SC-007**: When the mark appears, 0 of the page's buttons and fields change whether they can be used, and 0 detections,
  key tests and saves start.

## Assumptions

- The AI settings page's "What is sent and to whom" is the studio's notice screen built from the privacy summary; other
  consent dialogs build their text per request and are not kept on screen, so they are out of scope.
- The 2-second timed check is cheap (text only) and runs only while the page is visible.
- No core change: the summary and the comparison (MG-591, MG-2356) are used as they are.
