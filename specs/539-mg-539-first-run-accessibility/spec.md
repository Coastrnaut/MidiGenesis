# Feature Specification: MG-539 First-run accessibility

**Feature Branch**: `539-mg-539-first-run-accessibility`

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-539 First-run accessibility: Simple onboarding without mandatory pointer or audio. Acceptance: Keyboard-only create, generate offline and save journey."

**Dependency and divergence**: Depends on MG-538 (keyboard reference) and builds on MG-394 (Simple Compose page in the
Studio 2.0 shell), MG-527 (keyboard action map), MG-528 (focus traversal), MG-529 (accessible names), MG-535 (text
size), MG-536 (reduced motion) and MG-537 (accessible alerts). The first-song journey today ends with "Listen" as the
only named next action, and an unattached (legacy) song is saved only through File > Save. Nothing in this feature
changes how a song is composed or stored.

## Clarifications

### Session 2026-12-01

Autonomous run (worktree agent rules): documented reversible defaults, not owner approvals. No owner blocker for the
automated scope; the owner's own keyboard-only and Narrator pass stays pending (W7, MG-540).

- Q: Which shell does the first-run journey cover? → A: The Studio 2.0 shell's Simple Compose page (the Round 3 onboarding surface, MG-394); the classic shell is unchanged and its keyboard path is the MG-527 key map.
- Q: When is a start a "first run" that moves focus into the description? → A: When the studio settings hold no stored workspace choice; a stored choice (any workspace) is respected and focus is not forced.
- Q: How does the page know that playback is not available? → A: After Listen performs the Play command, the transport is checked; if it is not playing, the page says in text that playback is not available and the flow stays at "created" with Open in Edit and Save offered.
- Q: Where is the keyboard guide and can it be hidden? → A: Always shown as one wrapped text paragraph on the Compose page under the title, built from the live key map; it is not dismissible and nothing about it is stored.
- Q: How is the unattached save dialog handled in automated tests? → A: The window gets an injectable save-path provider that replaces only the dialog (an empty answer is a cancelled dialog); the File > Save command and the document save path are the production ones.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - First song with the keyboard only (Priority: P1)

A musician who does not use a mouse starts the studio for the first time, types a description of the song, creates
it with the offline engine and saves it, using only the keyboard, without needing to look for where the cursor is.

**Why this priority**: This is the acceptance journey of the feature; a first run that needs a pointer excludes
keyboard and screen-reader users (WCAG 2.1.1 Keyboard as a design target).

**Independent Test**: Open a fresh studio (no stored settings) in the Studio 2.0 shell; send only key presses; reach a
created and saved song and check that no pointer event was delivered.

**Acceptance Scenarios**:

1. **Given** a first start with no stored settings, **When** the studio window appears, **Then** keyboard focus is in the song description field of the Compose workspace.
2. **Given** a description has been typed, **When** the person presses the create key combination shown on the page (or tabs to Create song and presses Space or Enter), **Then** one offline compose job starts and its actual state is shown as text.
3. **Given** the song has been created, **When** the person presses the save key combination, **Then** the song is saved (a version in an attached song workspace, or a project file chosen in the keyboard-operable save dialog for an unattached song) and the page states that it is saved.

---

### User Story 2 - Listening is optional (Priority: P1)

A person without speakers, with audio turned off, or who cannot hear the result, finishes the first song without
playing it. Every result of the journey is told in text; nothing depends on sound.

**Why this priority**: The acceptance names "without mandatory audio"; today the only next action after creation is
Listen.

**Independent Test**: Run the journey with no audio output; the page names a way forward that does not play audio
(open the song for editing, or save), and the song is created and saved while playback never starts.

**Acceptance Scenarios**:

1. **Given** a created song, **When** the page shows next actions, **Then** a non-audio next action (open in Edit) is offered next to Listen and is reachable by keyboard.
2. **Given** playback cannot start (no output device), **When** the person chooses Listen, **Then** the page says in text that playback is not available and that the song is created and can be saved or edited; the journey is not blocked.

---

### User Story 3 - The page says how to do it with the keyboard (Priority: P2)

On first run, the Compose page shows a short keyboard guide in text: type the description, the key combination to
create, the key combination to save, and where the keyboard reference (F1) is. The guide is part of the page's
readable text so a screen reader reads it with the page.

**Independent Test**: The guide lists each step with the key combination actually bound in the studio's key map; a
changed binding changes the guide.

### Edge Cases

- Create pressed with an empty description: nothing starts; the refusal is shown as text and focus stays in the description field.
- Create pressed while a song is being created: no second job starts.
- The person cancels the save dialog: nothing is saved, the page still says "not saved", and focus returns to the page.
- The save fails (for example a read-only folder): the failure is shown as text and announced; the song stays in the studio.
- The studio has a stored workspace other than Compose (not a first run): focus is not forced into the description.
- The studio runs in the classic shell (default): the classic first-run path is the MG-527 key map (File > New, Generate > Compose..., File > Save), unchanged here.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: On a first start of the Studio 2.0 shell (no stored workspace choice in the settings), the Compose workspace MUST be shown and keyboard focus MUST be placed in the song description field once the window is shown.
- **FR-002**: The description field MUST accept a create key combination (Ctrl+Enter) that performs exactly the Create song action; Tab and Shift+Tab MUST leave the field (no keyboard trap).
- **FR-003**: After a song is created, the page MUST offer a non-audio next action (Open in Edit) in addition to Listen; both MUST be keyboard-reachable buttons with accessible names.
- **FR-004**: When playback cannot start, the page MUST say so in text and keep offering the non-audio next action and saving; the flow state MUST NOT require listening to continue.
- **FR-005**: The page MUST offer a Save action that performs the studio's File > Save command (same command, same key combination); in an attached song workspace it MUST report that every change is already saved as a version.
- **FR-006**: The page MUST show a keyboard guide in text built from the studio's live key map (create, save, keyboard reference) so it never names a key combination that is not bound.
- **FR-007**: Every state change of the journey (job started, created, failed, cancelled, saved, playback unavailable) MUST be shown as text on the page; none is conveyed by sound alone.
- **FR-008**: The journey MUST run offline: no network object is created and nothing is sent to any provider.
- **FR-009**: The keyboard path MUST use the same commands as the pointer path: a created song is applied as one change (one committed version in an attached song workspace, MG-394), Save is the File > Save command, and no keyboard path skips a confirmation, lock or approval that the pointer path has.

### Non-functional requirements

- **NFR-001**: The automated journey test sends key events only and asserts that zero pointer events reached the studio.
- **NFR-002**: The Qt-free core state of the first-song flow stays Qt-free and network-free; core builds without Qt.
- **NFR-003**: Existing behaviour of MG-394 (three primary actions with a mouse) is preserved.

### Key Entities

- **First-song flow**: state (empty, ready, creating, created, listened, failed, cancelled), job id, whether playback is available, the primary and the alternative next action.
- **Keyboard guide step**: step id, text, key combination from the key map.

### Non-goals

- A guided tour, modal wizard or video. A first-run in the classic shell (covered by MG-527). Narrator verification (owner-pending, MG-540). Changes to composition or storage.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The keyboard-only journey (type description, create, save) completes with 0 pointer events in both an attached song workspace and an unattached song.
- **SC-002**: The journey completes with audio output unavailable and playback never started.
- **SC-003**: 100% of key combinations named in the guide are bound to the named command in the live key map.
- **SC-004**: 0 network objects created during the journey.

## Assumptions

- "First run" means no stored workspace choice in the studio settings; a stored choice is respected.
- The unattached save goes through the standard Windows save dialog, which is keyboard operable; automated tests replace only the dialog with an injected path, never the save command.
- Ctrl+Enter is the conventional "submit a multi-line field" key combination and is free in the MG-527 key map; this is checked by the test.
