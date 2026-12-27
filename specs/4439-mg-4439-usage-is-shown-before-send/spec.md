# Feature Specification: The usage is shown before a send (MG-4439)

**Feature Branch**: `feat/mg-4436-4438-shown-offline`

**Created**: 2026-12-23

**Status**: Draft

**Input**: "The consent, which is the owner's text, says 'Before every send you see … your five-hour and weekly usage', but by default the usage is
only read after Send is pressed and the send follows at once. The program must become true, not the text: the usage is read when the preview opens
and shown before Send can be pressed; if it can't be read, the window says so and the guard's rules stay as they are." Lead, 2026-12-23.

**The gap today**: the window **Send to Claude Code (subscription)** says "No usage reading yet". The person presses **Send**; the program reads the
usage and, if the limits allow it, sends at once. The person has agreed to a text that promises the figures before every send, and never sees them
in time.

What the window says about the usage after this feature:

| State | Text |
|---|---|
| Claude Code is not allowed for this song yet | "Your five-hour and weekly usage is read after you allow Claude Code for this song; Send asks you first. Nothing is sent before your usage is shown here. You can also enter both figures and press \"Use these readings\"." |
| The usage is being read | "Reading your five-hour and weekly usage from Claude Code. This can take a few minutes; Send waits for it. You can also enter both figures and press \"Use these readings\"." |
| The usage was read | "Five-hour usage 42%, weekly usage 30% (source: claude /usage, 0 s old; valid for 10 minutes, not after a send). Pause at 95% five-hour, stop at 100% weekly." (as today) |
| A figure is missing in the report | "not reported" in place of that figure |
| The usage can't be read | "Your usage could not be read (cli.usage.reader_failed: ...). Nothing is sent without it. Press Send to read it again, or enter both figures that Claude Code shows and press \"Use these readings\"." |

## Clarifications

### Session 2026-12-23

No person was asked by this session. Each answer is the careful and reversible default.

- Q: Is the usage read before the person has allowed Claude Code for this song? → A: No. Reading it starts Claude Code, and nothing may start before
  the yes. For the first send of a song the order is: text, **Send**, question, yes, usage, **Send** (FR-002).
- Q: Does a press of **Send** that had to read the usage also send? → A: No, never. It shows the usage; the next press sends (FR-003).
- Q: What happens when the person closes the window or enters figures while the usage is being read? → A: The reading is stopped and its result is not
  used. It does not count as a failed reading (FR-005, FR-006).
- Q: Is the usage read again by itself while the window stays open? → A: No. A reading older than 10 minutes is not valid; the next press reads and
  shows a new one (FR-003).
- Q: Does the text of the consent change? → A: No (FR-009).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The person sees the usage and then decides (Priority: P1)

A person who allowed Claude Code for a song opens the send window. The window reads the usage and shows it. Only then can the person press **Send**.

**Why this priority**: it is what the person agreed to. The subscription is the person's own, and a send uses a part of it.

**Independent Test**: open the window for a song with a consent and watch it until **Send** can be pressed.

**Acceptance Scenarios**:

1. **Given** a consent for this song, **When** the window opens, **Then** it says that the usage is being read, **Send** can't be pressed, and the
   window can still be used and closed.
2. **Given** scenario 1, **When** the usage has been read, **Then** both figures are shown, **Send** can be pressed, nothing has been sent, and one
   press sends.
3. **Given** no consent for this song, **When** the window opens, **Then** no usage is read. **When** the person presses **Send** and says yes,
   **Then** the usage is read and shown and nothing is sent until the person presses **Send** again.
4. **Given** the person said no, **Then** no usage is read and nothing is sent, as today.
5. **Given** a shown reading that is older than 10 minutes, **When** the person presses **Send**, **Then** a new one is read and shown, and nothing is
   sent until the next press.

---

### User Story 2 - The usage can't be read (Priority: P1)

The report fails or takes too long. The window says why, and nothing is sent on a guess.

**Why this priority**: an unknown usage must never send.

**Independent Test**: open the window with a report without figures.

**Acceptance Scenarios**:

1. **Given** a consent, **When** the usage can't be read, **Then** the window says so with the reason, and nothing is sent.
2. **Given** scenario 1, **When** the person presses **Send**, **Then** the usage is read again; with figures they are shown and the next press sends.
3. **Given** scenario 1, **When** the person enters both figures, **Then** these are used, as today.

---

### User Story 3 - The person does not want to wait (Priority: P2)

The report can take minutes. The person closes the window or enters the figures.

**Why this priority**: a window that can't be left, or a program that goes on unseen, would be worse than today.

**Independent Test**: open the window with a slow report; close it, or enter figures.

**Acceptance Scenarios**:

1. **Given** the usage is being read, **When** the person closes the window, **Then** the reading is stopped within 5 seconds, nothing is sent, and
   the next reading is not held back by it.
2. **Given** the usage is being read, **When** the person enters both figures, **Then** the reading is stopped, the entered figures are shown and
   used, and no later result replaces them.

### Edge Cases

- **Offline** or **Local only** is chosen while the window is open: a reading ends, and **Send** is refused, as today.
- Another reading of the same login is running: this one waits for its turn or takes the shared result, as today.
- The usage is at a limit: it is shown, and **Send** refuses, as today.
- Both figures were entered before the consent: after the yes the same press sends, because they were shown before it.
- A send that did not start leaves the window open: the next press reads and shows the usage first.
- A reading from the same second as the last start does not count, as today.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: With a consent for the song, the usage MUST be read when the send window opens, and **Send** MUST stay off until it is shown or can't be
  read. The window MUST stay usable.
- **FR-002**: Without a consent no usage may be read and no program started; the window MUST say when the usage is read.
- **FR-003**: A press of **Send** MUST send only on a reading that the window showed before that press.
- **FR-004**: When the usage can't be read, the window MUST say so with the code and the reason, and MUST send nothing.
- **FR-005**: Closing the window MUST stop a reading in progress. It MUST NOT count as a failed reading and MUST be recorded in the usage log.
- **FR-006**: Entered figures MUST stop a reading in progress; its result MUST NOT be used.
- **FR-007**: The rules that allow or refuse a send MUST NOT change: an unknown usage never sends, a reading is valid for 10 minutes and not after a
  send, readings of one login take turns, the limits stay.
- **FR-008**: A figure that the report does not name MUST be shown as "not reported", not as 0%.
- **FR-009**: The text of the consent MUST NOT change.
- **FR-010**: The guide MUST describe the new order.
- **FR-011**: The tests MUST contact no provider and start only the stand-in.

### Key Entities

- **Usage reading**: five-hour and weekly percentage, source, time; or the reason why there is none.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 sends happen on a usage that was not shown before the press.
- **SC-002**: 0 programs start before the consent.
- **SC-003**: After closing the window during a reading, 0 readings go on after 5 seconds, and the next reading starts without a hold.
- **SC-004**: 0 changed rules of the guard; its own tests pass unchanged.

## Assumptions

- This replaces one part of MG-3662 (FR-007 there): a reading is now also taken when the person opens the send window. Opening it is an action of the
  person; there is still no reading at a start of the studio or when a song is opened.
- A person who only looks at the text and closes the window starts Claude Code's usage report too, once a consent exists. A usage report normally
  uses nothing of the subscription. Results of the last 5 minutes are shared, so opening the window again does not read again.
- Song batches and the command line have their own plan, consent and usage rules and stay as they are.
- MG-4440 (the consent of a new song is filed under a temporary song) is not part of this.
- Which public page names this behaviour: `docs/guides/privacy-security.md`, "What is sent". It changes.
