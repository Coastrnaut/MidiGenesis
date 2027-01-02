# Feature Specification: The whole offline journey by keyboard and screen reader (MG-2422)

**Feature Branch**: `feat/spec-ahead-1` (spec directory `2422-mg-2422-extends-mg-292-provider-studio-ux`)
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-2422 (R8-149; unit CX008-0099), a rule-8 addition to the passed MG-292 provider studio UX, started under
owner decisions 311 and 323. AC-1: the complete offline journey works by keyboard and screen reader at the studio screen
(test `backlog.r8_149.ac01`; it must fail when the MG-292 behaviour is reverted to its passed state).

## Clarifications

### Session 2026-12-22

Autonomous run (spec-ahead agent): documented reversible defaults under the owner's standing authorization, not owner
approvals.

- Q: Which commands make up the "new song" and "generate" steps? → A: The Create page: its description field is "new song"
  and Ctrl+Enter there is "generate" (corrected 2026-12-25; the New song wizard makes a plan, no song). No AI path is used
  on the offline journey.
- Q: How are key actions counted for the 16-action bound? → A: Each key or key chord is one action; text typed into the
  command palette or a file name field counts as one action per field; Enter and Escape each count one.
- Q: Which export is the journey's last step? → A: The Create page's Export MIDI, which writes the same production MIDI
  files as File > Export production MIDI, including its folder and confirm (corrected 2026-12-25).
- Q: How is "MG-292 reverted to its passed state" reproduced in a test? → A: A planted copy of the catalogue in which the
  provider studio's way in is the MG-292-era text ("Click the connection status in the header"); the check must fail
  with `journey.no_keyboard_path` on that copy.
- Q: Where do the announcement words come from? → A: For the provider studio, the studio's status text; for every step, the
  table holds the opening words of the text the studio itself shows (corrected 2026-12-25); none of them
  carries song content, file paths or provider text.

## Background

MG-292 put the provider choice, consent, credentials, status, cost and transcript settings into the studio, offline by
default, and proved that nothing is contacted. Its tests check single controls. Nobody has checked that a musician who
uses only the keyboard and a screen reader can go the whole offline way: start the studio, choose to compose offline,
confirm in the provider studio that the studio is offline and nothing is contacted, make a new song, generate it
offline, listen, save and export a MIDI file. Today the information-architecture catalogue gives the provider studio's
way in as "Click the connection status in the header", which is not a keyboard path.

### Session 2026-12-23

Repairs of the independent checklist reader (reader ae11, 2026-12-23; decision 446, A3), no questions asked.

- Q: What does this feature's own test cover of User Story 1? → A: The journey table checked against the catalogue;
  replaying the keys in the live window and scenario 4 belong to the window-walk split.
- Q: Which scenario checks FR-009 (the start screen switched off)? → A: User Story 1 scenario 5: 7 steps, starting at the
  provider studio, and the check passes.
- Q: What does SC-002 count here? → A: At most 16 key actions and 0 of 8 steps naming an AI, provider-connect or consent
  command; contacts and prompts are counted by the window-walk split.

### Session 2026-12-25

Corrections found by the walk in the real window (T013); reversible lead defaults, not owner approvals.

- Q: Which keys make the new song and generate it? → A: Ctrl+1 and Tab reach the description on the Create page; the typed
  description and Ctrl+Enter make the song on this computer.
- Q: How does the person play from the description field? → A: With the Transport menu (Alt+N, P); Space types a space there.
- Q: Which keys save and export? → A: Ctrl+S, file name, Enter; then Alt+X, folder, Enter (the key map's Create page key).
  The whole journey takes 16 key actions.
- Q: How are the announcements checked? → A: The studio's own text at the end of each step begins with the table's words;
  `test_offline_journey_window` compares them in the real window.

### Session 2026-12-27

Correction found by the same walk (a reversible lead default, not an owner approval).

- Q: Which key makes the new song after Provider studio? → A: Esc. Provider studio opens in the Settings window; Esc closes it and
  the description of the empty song has the focus again, so Ctrl+1 and Tab aren't needed. The whole journey takes 15 key actions.

Ruling 461 of the lead (reversible):

- Q: May the walk contact anything? → A: Exactly one look for a local model, only at 127.0.0.1:1234 and only when Provider studio opens
  (opening the AI settings asks for it, MG-589). A second look, another address or port, or a look at another step fails the walk.
  That there is no look after Compose offline, because the page says that nothing is contacted, is MG-5244.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A keyboard and screen-reader user completes the offline journey (Priority: P1)

A musician who does not use a mouse starts the studio. Every step of the offline journey has a keyboard path, every
control they land on has a name their screen reader speaks, and every change of state (offline chosen, song created,
generation finished, saved, exported) is announced in words. Nothing is contacted and no consent question appears,
because nothing leaves the computer.

**Why this priority**: AC-1; the offline route is the default and must be usable by everyone.

**Independent Test** (this feature): the journey table is checked against the catalogue; replaying the keys in the live
window and US1 scenario 4 are tested by the window-walk split.

**Acceptance Scenarios**:

1. **Given** a fresh start, **When** the start screen is shown, **Then** "Compose offline" is reachable with its Alt
   access key and its spoken description says no AI provider is contacted.
2. **Given** offline composing chosen, **When** the person opens the provider studio by keyboard (the command palette
   route), **Then** the mode reads "Offline" and the status says in words that nothing is contacted.
3. **Given** the provider studio, **When** the person goes on with new song, generate, play, save and export by
   keyboard, **Then** each step's control has a spoken name and each finished step is announced in words.
4. **Given** the whole journey, **When** it ends, **Then** nothing was contacted except the one look of FR-007, no host
   lookup or network object was made and no consent prompt was shown.
5. **Given** "don't show again" is stored, **When** the journey is checked, **Then** it has 7 steps, starts at the provider
   studio and passes.

---

### User Story 2 - The check fails when the journey is broken (Priority: P1)

If any step loses its keyboard path, its spoken name or its announcement, or an access key clashes with a menu-bar key,
the journey check fails and names the step. Reverting the MG-292 studio to its passed state (where the provider
studio's way in is a click only) makes it fail.

**Why this priority**: AC-1's failure condition; a check that cannot fail proves nothing.

**Independent Test**: planted broken tables (a step whose path is "click", an empty name, a missing announcement, an
access key equal to Alt+F) are each rejected with the step and the reason.

**Acceptance Scenarios**:

1. **Given** a journey whose provider-studio step has only a click path, **When** checked, **Then** it fails with
   `journey.no_keyboard_path` naming that step.
2. **Given** a step with an empty spoken name or no announcement, **When** checked, **Then** it fails with
   `journey.unnamed` or `journey.silent`.
3. **Given** a step whose access key equals a menu-bar access key, **When** checked, **Then** it fails with
   `journey.key_clash`.
4. **Given** a journey of more key actions than the stated bound, **When** checked, **Then** it fails with
   `journey.too_long`.

### Edge Cases

- A step reachable both by a shortcut and by the command palette: either path counts; the shortest is recorded.
- The start screen switched off ("don't show again"): the journey starts at the studio with Offline already the mode
  (old route of the stored preference) and skips step 1.
- A missing or unreadable stored studio preference loads its default (Offline), as in MG-292.
- A mock provider mode is not part of the offline journey; if the stored mode is Mock the journey announces "mock" in
  words and is not counted as offline.
- An announcement must not depend on colour or sound only; it is text a screen reader reads, and it never carries song
  content, file paths or provider text.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The product MUST hold one journey table for the offline journey with 8 steps in this order: compose
  offline on the start screen, open the provider studio, read its offline status, new song, generate offline, play, save,
  export MIDI; each with the surface, the control, its keyboard path, its spoken name and the words announced when the
  step finishes.
- **FR-002**: Every step's keyboard path MUST be a key sequence taken from the studio's command and key catalogue or key map; a
  path with any part that needs a pointer (the words click, drag, hover or mouse) or no path ("none") MUST be rejected
  with `journey.no_keyboard_path`, and a path naming a command the catalogue does not have with `journey.unknown_path`.
- **FR-003**: Every step MUST have a non-empty spoken name (`journey.unnamed`) and a non-empty announcement in words
  (`journey.silent`).
- **FR-004**: No step's access key may equal a menu-bar access key (`journey.key_clash`). This covers the step's own letter
  and every Alt+letter among its further keys, such as Alt+X for Export MIDI.
- **FR-005**: The whole journey MUST take at most 16 key actions (`journey.too_long`); a key or chord counts one, a
  typed field counts one, Enter and Escape count one each.
- **FR-006**: The provider studio MUST be reachable by keyboard; the catalogue's way in MUST name a key sequence (the
  command palette route), and the offline mode and status MUST be spoken in words ("Offline", "nothing is contacted").
- **FR-007**: The offline journey MUST contact nothing except one look for a local model at 127.0.0.1:1234 when the provider studio
  opens (MG-589, ruling 461; MG-5244 takes it away after Compose offline) and MUST show no consent prompt.
- **FR-008**: The check MUST fail and name the step when MG-292's studio is reverted to its passed state.
- **FR-009**: A missing stored studio preference MUST take the MG-292 default (Offline); the start-screen preference
  "don't show again" MUST skip step 1 only.

### Key Entities

- **Journey step**: id, surface (start screen, provider studio, main window), control name, keyboard path, spoken name,
  announcement words.
- **Journey verdict**: pass, or the first failing step with its code.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: All 8 journey steps have a keyboard path, a spoken name and an announcement (8/8).
- **SC-002**: The journey takes at most 16 key actions and 0 of its 8 steps name an AI, provider-connect or consent command;
  contacts and prompts are counted by the window-walk split.
- **SC-003**: Each of the 4 planted broken journeys fails with its own code and names its step (4/4).
- **SC-004**: The check fails on the MG-292 passed-state catalogue (provider studio reachable by click only).

## Traceability

- AC-1 → User Stories 1-2, FR-001..FR-009, SC-001..SC-004.

## Assumptions

- The studio's command and key catalogue (the information-architecture catalogue) is the single source of keyboard
  paths; the journey table names its entries rather than repeating key text.
- Walking the live studio window with a keyboard and the accessibility interface (offscreen) is a GUI split for the
  studio window slot (proposed new id); this feature delivers the journey table, its rules and the catalogue entry.
- The command palette already opens panels and tabs by name (Ctrl+K, type, Enter), so the provider studio's keyboard
  path exists today; only the catalogue's way-in text still says "click". If the window walk of the split finds the
  palette route missing, that split adds it.
- Real screen-reader listening is human validation and is not claimed; "spoken name" means the accessible name and
  description exposed to assistive technology.
