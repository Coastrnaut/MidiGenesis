# Feature Specification: AI activity view additions: cancelled runs, keyboard reach, unknown counts (MG-2583)

**Feature Branch**: `feat/r7-g001-privacy`

**Created**: 2026-12-21

**Status**: Draft

**Input**: Ledger MG-2583, a rule-8 addition to the passed MG-595 AI activity view (specs/595-mg-595-ai-activity-view), source R8-310.
AC-1: cancelling a running song shows the run's state as cancelled, with no billing after the cancel point (test
`backlog.r8_310.ac01`; planted: the MG-595 behaviour, where a cancelled session silently leaves the view, fails the ask). AC-2: the
status-bar button stays visible and reachable by keyboard during a long status message, has a useful name and opens the view
(codex-wave-010:192). AC-3: after a restart with partial records, counts that were never recorded are named unknown, never zero
(codex-wave-010:193).

## Clarifications

### Session 2026-12-21

Autonomous run: each answer is the recommended, reversible default.

- Q: Which cancelled sessions are "recent"? → A: The 5 newest by cancel time, with no time window; older ones are counted in one line.
- Q: Which provider requests count as billed after the cancel? → A: Attempts by one of the session's task roles created after the
  cancel time that were sent (dispatched); a reservation that was never sent is not a request.
- Q: Does the status-bar summary change when only cancelled sessions exist? → A: No new word: it says "nothing running" (the
  existing wording for a non-empty view with nothing working), and "No AI work is recorded" is no longer shown in that case.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A cancelled song says it is cancelled and that nothing was billed after (Priority: P1)

A musician cancels a song the AI is working on. The AI activity view must say the song was cancelled and whether any provider
request was charged after the cancel. Today the song just disappears from the view.

**Why this priority**: the person needs to see that cancel stopped the spending; a silent disappearance hides it.

**Independent Test**: start a song session with a running task, cancel it, build the activity: it lists the session under
"Recently cancelled" with "cancelled" and "no provider request was recorded after the cancel"; the cancelled task cannot be
dispatched any more.

**Acceptance Scenarios**:

1. **Given** a song session with a running task, **When** the person cancels it and the view is built, **Then** the session is
   listed as cancelled with its cancel time and "no provider request was recorded after the cancel".
2. **Given** that cancelled session, **When** anything tries to mark its task as about to send a request, **Then** it is refused and
   the view still says nothing was recorded after the cancel.
3. **Given** a provider request recorded by one of that session's roles after the cancel time (planted record), **When** the view is
   built, **Then** it says "1 provider request was recorded after the cancel" instead of claiming none.
4. **Given** the MG-595 behaviour (cancelled sessions not shown) planted, **When** the test runs, **Then** it fails.

### User Story 2 - The AI activity button stays reachable while the status bar shows a long message (Priority: P1)

A person who uses the keyboard opens the AI activity view from the status bar while a long status message is shown.

**Why this priority**: a button that is pushed out or unreachable by a long message locks keyboard users out of the view.

**Independent Test**: show a long status message, then check the button is visible, has the name "AI activity", takes keyboard
focus, and Space opens the AI activity view.

**Acceptance Scenarios**:

1. **Given** a 300-character status message, **When** the window is shown, **Then** the AI activity button is visible with a width
   above zero and its accessible name is "AI activity".
2. **Given** the same, **When** the button gets keyboard focus and Space is pressed, **Then** the AI activity view opens.

### User Story 3 - After a restart, what was never recorded is called unknown (Priority: P2)

The program stopped while a provider request was in flight; its usage and cost were never recorded. After the restart the view
shows that attempt.

**Why this priority**: a zero where the truth is unknown under-reports spending.

**Independent Test**: record an attempt as sent with no usage and no cost, restart the session, build the view: the cost line names
the unknown cost and the unknown token use of that attempt.

**Acceptance Scenarios**:

1. **Given** an attempt sent before a stop with usage and cost never recorded, **When** the view is built after the restart,
   **Then** the cost line says that 1 attempt has an unknown cost and 1 attempt has unknown token use.
2. **Given** that every attempt's cost is unknown, **When** the view is built, **Then** the cost line says the cost is unknown and
   does not present a known total of zero as the cost.

### Edge Cases

- No cancelled session: the "Recently cancelled" section says "none" (text view) and is listed with that row in the window.
- Many cancelled sessions: only the 5 newest by cancel time are listed; the rest are counted in one line.
- A cancelled session whose records cannot be read: a note names it, as for other sessions.
- A completed (not cancelled) session is not listed as cancelled.
- Only cancelled sessions recorded: the button reads "AI: nothing running" and the view lists them.
- An attempt reserved after the cancel but never sent is not counted as a request after the cancel.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The activity MUST list up to 5 most recently cancelled song sessions with the word "cancelled", the cancel time and
  the number of provider requests by that session's roles recorded after the cancel, in words: "no provider request was recorded
  after the cancel" when 0, otherwise "N provider request(s) by its roles were recorded after the cancel".
- **FR-002**: More than 5 cancelled sessions MUST be counted in one line ("N earlier cancelled sessions").
- **FR-003**: A cancelled session's task MUST NOT be markable as about to send a request (existing MG-357 rule, proven here).
- **FR-004**: The cost line MUST name the number of attempts whose cost is unknown and of attempts whose token use is unknown; when
  no attempt has a known cost it MUST say the cost is unknown rather than give a zero total as the cost.
- **FR-005**: The status-bar button MUST stay visible, keep the accessible name "AI activity", take keyboard focus and open the view
  on Space, also while a long status message is shown.
- **FR-006**: The window's AI activity view MUST show the cancelled sessions in a "Recently cancelled" section.
- **FR-007**: Building the activity MUST still write and send nothing (MG-595 rule).
- **FR-009**: The new rows and sentences MUST show only labels, roles, times and counts, never request or reply content.
- **FR-008**: Existing MG-595 texts other than the new section and the new cost sentence MUST stay unchanged.

### Key Entities

- **Cancelled session row**: session id, label, mode, cancel time, roles, provider requests recorded after the cancel, link.
- **Unknown counts**: attempts with unknown cost, attempts with unknown token use (dispatched, not released, usage not recorded).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: A cancelled running song appears as cancelled with "no provider request was recorded after the cancel" (1 of 1), and
  the planted MG-595 behaviour fails the test (1 of 1).
- **SC-002**: With a 300-character status message the button is visible and opens the view by keyboard (1 of 1).
- **SC-003**: After a restart with one unrecorded attempt, the cost line names 1 unknown cost and 1 unknown token use; no line states
  a zero cost as known (1 of 1).

## Assumptions

- Mock providers and local records only; nothing is sent.
- A provider attempt belongs to a session's work when its role is one of the session's task roles; the record has no session link,
  so the count is by role and time and the text says "by its roles".
- The cancel time is the session record's last update time, which the cancel writes.
- Slot 8 changes the provider window; this feature changes only the AI activity files.
