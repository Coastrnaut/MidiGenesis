# Feature Specification: Reopening after a declined AI offer, and no contact from ordinary actions

**Feature Branch**: `feat/g-privacy`

**Created**: 2026-12-20

**Status**: Draft

**Input**: MG-3797, the rest of MG-2574 (AC-2 and AC-3 there) on top of MG-585; source R8-301. Ledger AC-1: reopening after
a declined offer shows no credential dialog and no repeated tour, and the earlier song is preserved. Ledger AC-2: level
selection, guide opening and project import make no network call and no silent credential probe.

## Clarifications

### Session 2026-12-20

Answered with documented defaults (no blocking questions, project rule); each default is the cautious choice.

- Q: Does the rule against key lookups also cover the start of the studio? → A: No. The studio looks up at the start
  whether a key is stored, to show "API key stored" in the Models panel (existing MG-172 behaviour). It shows no window and
  sends nothing. The rule covers the three actions of the ledger text; the start must only show no dialog.
- Q: Which kind of song must survive the restart? → A: A song in a song folder, the studio's normal kind, without a manual
  save.
- Q: What counts as "the tour appears again"? → A: The tour window opens by itself, or the start screen offers it. The Help
  menu entry stays.
- Q: Does project import mean the valid case only? → A: No. A damaged file and a file whose text names a provider and an
  address are opened too.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The studio respects a "no" after a restart (Priority: P1)

A musician declined network use, composed offline, saved nothing by hand and closed the studio. The next day the studio
opens with the same song. It does not ask for an API key, does not ask for network consent and does not start the guided
tour again. The musician goes on working.

**Why this priority**: a repeated prompt after a "no" is pressure, and a lost song is the worst outcome of a restart.

**Independent Test**: decline consent in a studio window with a song, close it, open a second window on the same folders
and settings, and look for dialogs, the tour, contact and the song.

**Acceptance Scenarios**:

1. **Given** a declined consent and a song made offline, **When** the studio is closed and opened again on that song,
   **Then** no window asks for a key or for consent, at the start or during the next 2 seconds without input.
2. **Given** the guided tour was offered and not taken before the restart, **When** the studio opens again with no song,
   **Then** the tour is neither opened nor offered on the start screen; it stays available from the Help menu. The same holds when
   the studio was closed with the tour open.
3. **Given** the restart, **Then** the song has the same notes, tracks and name as before, and the same stored version.
4. **Given** the restart, **Then** no provider is contacted and the AI status says offline.
5. **Given** the restart, **When** the musician asks for AI again, **Then** consent is asked, because a decline is not a
   permanent refusal.

---

### User Story 2 - Ordinary actions contact nobody and touch no stored key (Priority: P1)

Choosing the Simple or Professional level, opening the guided tour or a panel's help, and opening a project file are local
actions. None of them contacts anything, and none of them looks up the stored API key, which some systems show to the
person as a prompt.

**Why this priority**: a key lookup or a request behind an unrelated click breaks the promise that nothing happens before
the musician accepts.

**Independent Test**: count provider contact and key lookups before and after each action in one window.

**Acceptance Scenarios**:

1. **Given** an open studio, **When** the level is switched to Simple and back, **Then** the counts of connection attempts,
   name lookups, network objects, provider requests and key lookups do not change.
2. **Given** an open studio, **When** the guided tour is opened, walked through and closed, and a panel's help is opened,
   **Then** the counts do not change.
3. **Given** an open studio, **When** a project file is opened, valid or damaged, **Then** the counts do not change; a
   project file that names a provider starts nothing.
4. **Given** a check of several actions, **When** one of them is made to look up the key or to try a request on purpose,
   **Then** the check names that action and the count that changed, and reports the other actions as clean.

### Edge Cases

- The studio is closed while the consent question is open: nothing was granted, so the next start behaves as after a
  decline.
- A key was stored earlier and the musician then declined: the key stays stored. The restart may look up
  whether it exists (status text) but sends it nowhere and shows no window.
- The studio is closed while the guided tour is open: the tour counts as skipped, so it is not offered again. (Before this
  feature nothing was recorded in this case, and the tour came back.)
- The studio crashes while the guided tour is open: nothing is recorded, and the tour may be offered once more. Accepted.
- The settings hold an unknown tour state: the tour is not offered (existing rule of MG-603).
- Counts are compared per action, so an action that contacts something cannot be hidden by a quiet one.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: After a declined consent, reopening the studio MUST open no key dialog and no consent dialog by itself.
- **FR-002**: A guided tour that was offered once MUST NOT open or be offered again by itself after a restart. Closing the studio
  while the tour is open MUST count as skipping it.
- **FR-003**: The song that was open when the studio closed MUST reopen with the same content and stored version.
- **FR-004**: A restart after a decline MUST contact no provider and MUST show the AI status as offline.
- **FR-005**: A decline MUST NOT be stored as a permanent refusal: the next request for AI asks again.
- **FR-006**: Switching the level, opening the tour or a panel's help, and opening a project file MUST cause 0 connection
  attempts, 0 name lookups, 0 network objects, 0 provider requests and 0 lookups of the stored key.
- **FR-007**: The check of FR-006 MUST judge each action by its own before and after counts and MUST name the action and the
  count when one changes. A planted key lookup and a planted request attempt MUST each be reported.
- **FR-008**: Offline default, consent rules and stored settings MUST stay as they are.

### Key Entities

- **Contact counts**: connection attempts, name lookups, network objects, provider requests, key lookups.
- **Action result**: the action's name and the counts that changed while it ran.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: `backlog.r8_301.ac02_reopen_no_key_prompt_no_tour` passes scenarios 1 to 5 of US1. It fails when a key dialog,
  a consent dialog or the tour appears after the restart.
- **SC-002**: `backlog.r8_301.ac03_no_request_on_any_route` passes scenarios 1 to 4 of US2. It fails when a planted request or
  key lookup in one action is not reported.
- **SC-003**: The existing start screen, guided tour, level and MG-2574 tests pass unchanged.

## Assumptions

- "Credential dialog" means the window that asks for an API key, and "silent credential probe" means a lookup of the
  stored key that the person did not ask for.
- "Guide" means the guided tour and the built-in panel help. The studio opens no web page for either.
- "Project import" means opening a project file in the studio, with or without an open song folder.
- The start of the studio looks up whether a key is stored, for the status text of the Models panel; it opens no window.
- Showing a provider settings page looks up whether a key is stored; that is the purpose of the page and is not one of the
  three actions.
- Tests use an in-memory key store, a planted consent answer and a planted request that is refused by the offline rule. No
  provider is contacted.
