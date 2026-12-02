# Feature Specification: MG-603 First-run guided tour

**Feature Branch**: `603-mg-603-first-run-guided-tour`

**Created**: 2026-12-02

**Status**: Draft

**Input**: User description: "MG-603 First-run guided tour: Optional short tour of the start screen, Compose with AI, Connect Claude (paste key) or local model, generation, editing, the Panels tab and Review. Skippable, keyboard accessible, screen-reader named, never repeats unasked (per user), restartable from Help. Tests keyboard-only and offscreen. Preserve existing functionality and approved Round 3 decisions."

**Dependency and divergence**: The plan names MG-602 as the sequencing predecessor. MG-596..MG-602 (Studio pages,
Panels tab, palette, panel help, review hub, settings window, levels) land in parallel; this feature touches only the
tour, one Help command and one opt-in offer on the start screen (MG-586), and describes the layout by the keys and
names the studio has when it merges (divergence note). Research decision R4-D02 (MG-583) governs: no tutorial at
first launch, the tour is opt-in and short, once skipped it is never shown automatically again, and it is reachable
from Help.

## Clarifications

### Session 2026-12-02

Autonomous run (worktree agent rules): documented reversible defaults, not owner approvals. No owner blocker.

- Q: When exactly does an ignored offer count as "declined"? → A: When the start screen that showed the offer closes by any path other than "Start a short tour" (Compose with AI, Compose offline, Open recent, Close, Escape). The start screen's own choices keep their behaviour; only the tour state changes.
- Q: Does finishing or skipping from Help change a "declined" or "completed" state? → A: Yes: finishing stores completed, skipping stores skipped. Every non-"not seen" state suppresses automatic offers equally, so the overwrite changes nothing the person sees.
- Q: Is the tour a modal dialog? → A: No. A non-modal tool window over the studio (the person can read a step and look at the studio); it keeps keyboard focus when opened and returns focus to the widget that had it when closed.
- Q: Should a step "show me" by switching pages? → A: No for this feature: the tour only describes (FR-002), so it cannot interfere with the parallel MG-596..MG-602 layout work or trigger a provider flow; each step names the key that goes there.
- Q: How is the state stored and what if the store fails? → A: Key `ui/guidedTour/state` in the per-user settings with values `not_seen | declined | skipped | completed`; a write failure is ignored for the session (the tour itself never blocks), and an unreadable value other than empty is treated as declined.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A new person takes a short tour when they choose to (Priority: P1)

On the first start screen a person sees a small, secondary "Start a short tour" choice beside the main choices (Compose
with AI stays recommended and focused). Choosing it opens a tour of seven short steps: the start screen, Compose with
AI, connecting Claude by pasting a key or using a detected local model, generating (brief, plan, run, approve), editing
notes on the Edit page, the Panels tab and its key, and Review. Each step says what the place is for and which key or
command reaches it. The person moves with Next and Back and closes with Finish.

**Why this priority**: The plan scope; a newcomer learns the AI-first path without reading the guide.

**Independent Test**: Offscreen, from a fresh profile, the start-screen offer opens the tour; Next walks all seven
steps in order; Finish closes it and records "completed".

**Acceptance Scenarios**:

1. **Given** a fresh per-user profile, **When** the start screen opens, **Then** it shows the tour offer as a secondary choice and the initial focus stays on Compose with AI.
2. **Given** the tour is open, **When** the person presses Next six times and then Finish, **Then** each of the seven steps was shown in order with its title, text and key, and the tour state is "completed".
3. **Given** a step, **When** it is shown, **Then** nothing in the studio changes and nothing is sent or connected: the tour only describes.

---

### User Story 2 - The tour never comes back unasked (Priority: P1)

A person who skips the tour (Skip tour, Escape or closing the window), finishes it, or ignores the offer and closes the
start screen never sees the tour or the offer again by themselves, also after restarting the app. The choice is stored
per user.

**Why this priority**: Plan acceptance "never repeats unasked"; R4-D02.

**Independent Test**: Skip at step 3, restart the window with the same profile: no tour, no offer; same after finishing
and after closing the start screen without taking the offer.

**Acceptance Scenarios**:

1. **Given** the tour at any step, **When** the person presses Escape or Skip tour, **Then** it closes at once and the state is "skipped".
2. **Given** the state is skipped, completed or declined, **When** the app starts again, **Then** the start screen shows no tour offer and no tour opens.
3. **Given** a fresh profile, **When** the person closes the start screen (any choice other than the tour), **Then** the state becomes "declined" and the offer is not shown again.
4. **Given** smoke or test runs, **When** the app starts, **Then** the tour never opens by itself.

---

### User Story 3 - Restart the tour from Help (Priority: P1)

At any time the person opens Help > Guided tour... and the tour starts at step 1, whatever the stored state. Finishing
or skipping it again just updates the state.

**Why this priority**: Required by the brief; the only way back after skipping.

**Independent Test**: With state "skipped", the Help command opens the tour at step 1.

**Acceptance Scenarios**:

1. **Given** any stored state, **When** Help > Guided tour... is triggered, **Then** the tour opens at step 1 of 7.
2. **Given** the tour is already open, **When** the command is triggered again, **Then** the same tour window comes to the front (no second tour).

---

### User Story 4 - Keyboard and screen-reader use (Priority: P1)

A keyboard-only person (and a screen-reader user) completes or skips the tour without the mouse: focus starts on
Next; Tab moves through Back, Next (Finish on the last step) and Skip tour; Enter activates the default button;
Alt+X (Next), Alt+I (Finish), Alt+B and Alt+S are mnemonics, chosen to avoid the menu-bar access keys because the tour is non-modal; Escape skips. Every control has an accessible name and description; the step
text is announced as "Step N of 7: <title>" in words.

**Why this priority**: Round 3 accessibility rule; plan acceptance "keyboard accessible".

**Independent Test**: An offscreen keyboard-only run with 0 pointer events completes the tour (Enter x7) and another
skips it (Escape), with accessible names asserted on every control.

**Acceptance Scenarios**:

1. **Given** the tour opens, **When** the person presses Enter seven times, **Then** the tour is completed with 0 pointer events.
2. **Given** step 1, **When** Back is checked, **Then** it is disabled; on step 7 Next reads Finish.
3. **Given** any step, **When** read by an accessibility client, **Then** the window, the step heading, the text and each button have non-empty accessible names.

### Edge Cases

- The settings store cannot be written: the tour still works for this session; the state is retried on the next change; nothing else fails.
- A stored state value that is unknown or malformed is treated as "not seen" only if it is empty; any other unknown text is treated as "declined" (conservative: never show unasked).
- The start screen is turned off ("Don't show this again"): the offer is not shown; Help still starts the tour.
- A song is open at launch (no start screen): no offer; Help still works.
- The classic shell: Help > Guided tour... is available in the Studio 2.0 shell only (the tour describes the Studio 2.0 layout); the classic shell is unchanged.
- The tour is open while another dialog opens: the tour is a non-blocking window; closing it by any means counts as skipping unless the last step was finished.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The tour MUST have exactly seven steps in this order: Start screen; Compose with AI; Connect Claude or a local model; Generate (brief, plan, run, approve); Edit; Panels tab; Review. Each step has a title, at most 60 words of text and the key or command that reaches the place.
- **FR-002**: The tour MUST only describe; opening, stepping, finishing or skipping MUST NOT change the song, the layout, the selection or the provider state, and MUST NOT create any network connection.
- **FR-003**: The tour MUST be opt-in: it MUST NOT open by itself at any launch. It is offered once, as a secondary choice on the start screen, while the per-user state is "not seen".
- **FR-004**: The per-user tour state MUST be one of not seen, declined, skipped, completed, stored in the user settings; any transition away from "not seen" is final for automatic offers.
- **FR-005**: Skip tour, Escape and closing the window MUST end the tour immediately and store "skipped" (unless the last step was finished: "completed").
- **FR-006**: Help > Guided tour... MUST start the tour at step 1 regardless of the state; a second request MUST raise the open tour.
- **FR-007**: All tour controls MUST be keyboard operable (Tab order Back, Next or Finish, Skip tour; Enter default; Alt mnemonics; Escape skips) and carry accessible names and descriptions; step position is given in words ("Step N of 7").
- **FR-008**: Colours MUST come from the application token palette (no style sheet), as the other Round 4 dialogs.
- **FR-009**: The step content and state rules MUST live in the Qt-free core so the core-only build tests them.

### Non-functional Requirements

- **NFR-001**: Tests run offscreen and keyboard-only, with no provider contact and no timing benchmark.
- **NFR-002**: Existing start-screen behaviour (focus, journeys of at most 3 actions, Escape records nothing about the start screen) MUST stay as tested by `test_start_screen`.

### Non-goals

- Contextual first-use tips and panel help (MG-599); the user guide (MG-604); highlighting or driving real controls; human usability claims.

### Key Entities

- **Tour step**: id, title, text, key hint, panel reference anchor (MG-605) for "learn more" in the guide.
- **Tour state**: not seen | declined | skipped | completed (per user).

### Data ownership

The tour state belongs to the person's user settings (not the song workspace, never in the portable archive).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: A keyboard-only run completes the tour in 7 key presses and skips it in 1 key press, with 0 pointer events.
- **SC-002**: After skip, finish or decline, 0 automatic tour openings and 0 offers across a restart with the same profile.
- **SC-003**: 100% of tour controls have non-empty accessible names and descriptions.
- **SC-004**: 0 network objects or connections are created by the tour.

## Assumptions

- The Panels tab key is taken from the shell when MG-597 lands; until then the tour names the catalogue key and is updated on merge (the step text lives in one table).
- "Per user" means the per-user application settings file the studio already uses for view preferences.
- No new research source is needed: R4-D02 with S1000, S1003, S996 and S1005 (MG-583) covers the decision.
