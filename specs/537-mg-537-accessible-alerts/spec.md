# Feature Specification: MG-537 Accessible alerts

**Feature Branch**: `537-mg-537-accessible-alerts`

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-537 Accessible alerts: Expose save/network errors and approval state without stealing focus. Acceptance: Screen reader event test and status text."

**Context**: The save status badge (MG-342) changes its text and name, and the composer session (MG-330) writes its state into a panel label. Neither tells assistive technology that something important happened: a person working in the piano roll does not hear that saving failed, that a provider could not be reached, or that changes are waiting for approval. The transport status (MG-525) already announces without moving focus; this feature applies the same rule to errors and approvals.

## Clarifications

### Session 2026-12-01

Resolved autonomously as documented, reversible defaults; no owner blocker.

- Q: Which events are alerts? → A: Save failed (assertive), saving works again after a failure (polite); composer session errors: provider unavailable, network use not allowed, cannot start, failed (assertive); approval state: the number of changes awaiting approval rises from or falls to zero, or changes (polite).
- Q: What is the visible status text? → A: The alert text is also shown in the status bar (which mirrors it into its tooltip and accessible description, MG-535); the save badge keeps its own text.
- Q: How is an alert delivered to assistive technology? → A: As an announcement (assertive or polite) when the toolkit supports it (Qt 6.8+); otherwise as a name change of the status bar. Never by moving focus or opening a dialog.
- Q: Are repeated identical alerts announced again? → A: No: an alert is announced when its text differs from the previous alert of the same kind, so a status refresh does not repeat it.
- Q: Can an alert carry private data such as prompts, payloads or keys? → A: No: alert text is built only from the existing, already redacted save badge and composer status texts plus counts; it is never logged or written to disk.
- Q: Is the alert history kept? → A: The last 20 alerts are kept in memory for the session (text, level, time) for tests and a later alert log; nothing is persisted.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Hear that saving failed (Priority: P1)

A screen-reader user edits notes. The workspace cannot store the edit (disk error). Without leaving the roll, they hear "Save failed: ... Choose Edit > Retry save." and the status bar shows the same text. When saving works again, they hear "Saved again (version N)".

**Why this priority**: Not knowing that work is unsaved risks loss; WCAG 4.1.3 (A11Y-15, A11Y-17).

**Independent Test**: An injected store failure on a real workspace raises exactly one assertive alert with the badge's text, the status bar shows it, and keyboard focus is unchanged; a successful retry raises one polite alert.

**Acceptance Scenarios**:

1. **Given** focus in the piano roll, **When** a save fails, **Then** one assertive alert names the failure and the retry path, focus stays in the roll, and the status bar shows the text.
2. **Given** a failed save, **When** retry succeeds, **Then** one polite alert says it was saved again with the version.

---

### User Story 2 - Hear provider and network problems (Priority: P1)

When a composer session cannot use a provider (unavailable, network use not allowed, start refused, run failed), an assertive alert gives the session's reason in words.

**Independent Test**: Starting a session that asks for a provider while none is available raises an assertive alert with the reason; focus does not move.

---

### User Story 3 - Hear that changes wait for approval (Priority: P1)

When the composer session stages changes that need the person's approval, a polite alert says how many wait; when the last is approved or rejected, a polite alert says none wait.

**Independent Test**: An offline session produces staged changes: one polite alert with the count; rejecting them all produces "No changes wait for your approval".

### Edge Cases

- No assistive technology is active: alerts are still shown in the status bar and kept in the history; no events are sent.
- Several alerts in a row: each is announced once; identical repeats are suppressed.
- The panel that produced the state is hidden or closed: alerts still arrive (they do not depend on the panel being visible).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Save failure and recovery after failure MUST produce assertive and polite alerts with the save status text.
- **FR-002**: Composer session errors about providers, network use, start refusals and failed runs MUST produce assertive alerts with the session's reason.
- **FR-003**: Changes in the number of changes awaiting approval MUST produce polite alerts with the count (or "none").
- **FR-004**: Every alert MUST be shown as status text and delivered to assistive technology as an announcement (or a name change where announcements are unavailable), without moving keyboard focus or opening a window.
- **FR-005**: Identical consecutive alerts of the same kind MUST NOT be repeated; the last 20 alerts MUST be available in memory.

### Non-functional requirements

- **NFR-001**: GUI only; no network, no persistence of alerts.
- **NFR-002**: Existing autosave, composer session, playback accessibility and naming tests stay green.

### Key Entities

- **Alert**: kind (save, provider, approval), level (polite, assertive), text, time.

### Non-goals

- A visible alert log panel; alerts for every status message; screen-reader speech verification (MG-540).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Each of the 3 alert kinds produces exactly 1 announcement event per state change in the test, with 0 focus changes.
- **SC-002**: 100% of alerts also appear as status text.
- **SC-003**: A refreshed but unchanged state produces 0 additional announcements.

## Assumptions

- The Qt kit (6.11) supports announcement events (Qt 6.8+); Qt's Windows bridge forwards them to UI Automation. Only Qt's event is checked; no screen reader is run.
