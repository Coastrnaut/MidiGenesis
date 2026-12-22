# Feature Specification: MG-3029 Start screen offers a new brief or revising the selected song; helpers read the selected draft

**Feature Branch**: `feat/spec-ahead-6`
**Created**: 2026-12-22
**Status**: Draft
**Input**: Ledger MG-3029 (capability gui-studio | start-screen, source codex-wave-019:74): "start offers new brief or revise selected project; helpers read selected draft"; a planted run where it does not must be rejected. Group R7-G116.

## Context

The start screen (MG-586) offers Compose with AI, Compose offline and Open recent. Opening a recent song enters the Compose workspace, where Create makes a new song over the open one; there is no way to say "revise this song" from the start. The composer's helper panels (AI verbs, region instructions, kept candidates) always read the song's main line, while the editors' AI actions read the draft the person has selected (the song's current branch). A person working on a draft therefore gets helpers that read a different version of the song from the one on screen.

## Clarifications

### Session 2026-12-22

- Q: Where is a song's last selected draft recorded? → A: In the person's studio settings, keyed by the song's location, written at each draft switch; never in the song's files (a switch writes no version or record today, and that stays so).
- Q: Are the existing Compose with AI and Compose offline buttons renamed? → A: No; they are grouped under a "New song from a brief" heading, so their names, keys and tests stay.
- Q: Can a person leave revise mode on the Compose page? → A: Yes; a "New song instead" button leaves revise mode and starts an empty new song after the usual unsaved-changes question.
- Q: What happens for a song file without drafts (a single .mgproj file, not a project folder)? → A: Revise opens it as today; the page says "main line"; the helper panels need a song folder and show their existing placeholder.
- Q: Which key does Revise use? → A: Alt+R ("&Revise this song"); the start screen's other keys are Alt+D and Alt+T, so it is free.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Choose new brief or revise at the start (Priority: P1)

A person opens the studio. The start screen asks what to do in two named choices: "New song from a brief" (the existing Compose with AI and Compose offline) and, when a recent song is selected, "Revise this song". Revise opens the selected song on its last selected draft and puts the keyboard in a revise description field that says which song and draft it will change. A new brief never changes the selected song.

**Why this priority**: today the only start route over an existing song is Create, which replaces it.

**Independent Test**: offscreen, with a recent project that has a draft selected, choose Revise; the song opens on that draft, the description field names the song and the draft, and no new song is made. Choose New song instead; the selected project is not opened or changed.

**Acceptance Scenarios**:

1. **Given** no recent song is selected, **When** the start screen shows, **Then** "Revise this song" is disabled and says "Select a recent song to revise it."
2. **Given** a recent song is selected, **When** the person chooses Revise (button or Alt+R), **Then** the song opens on its last selected draft, the Compose workspace shows "Revising <song> (draft <name>)", and the keyboard is in the revise description.
3. **Given** the revise description is typed and the person presses Revise song, **When** an AI is chosen, **Then** the description goes to the AI verbs' Global change for that song and draft, prepared for its preview; nothing is sent until the person confirms (consent and the outbound text as today).
4. **Given** no AI is chosen, **When** the person presses Revise song, **Then** the reason is shown, nothing is sent and the song is unchanged, and "Open in Edit" is offered; the offline composer is not run in its place.
5. **Given** a recent song is selected, **When** the person chooses New song from a brief, **Then** the selected song is not opened and no file of it changes.

---

### User Story 2 - Helpers read the selected draft (Priority: P1)

A person on a draft (not the main line) opens the AI verbs, region instructions or kept candidates. Each panel reads and writes that draft and names it in its header. When the person selects another draft, each panel re-reads at once.

**Why this priority**: a helper that reads another version gives answers about notes the person cannot see.

**Independent Test**: offscreen, a song with branches main and draft-1, draft-1 selected; each helper panel reports draft-1, its prepared request or listing reads draft-1's notes; switching to main updates all three.

**Acceptance Scenarios**:

1. **Given** draft-1 selected, **When** the AI verbs panel prepares a Global change, **Then** the prepared request is built from draft-1 (its chart differs from main's in the test song) and the header names "draft-1".
2. **Given** draft-1 selected, **When** a region instruction or kept candidate is listed or made, **Then** it is on draft-1.
3. **Given** the person switches to main, **When** any helper panel is shown, **Then** it reads main; a prepared but unsent request built on the old draft is dropped with the reason "The draft changed; prepare again".

### Edge Cases

- A recent song whose last selected draft no longer exists opens on main and says so.
- A song stored before drafts were recorded (no last-selected draft): main, as today (old route).
- A single song file without drafts: Revise opens it as today and the page says "main line"; the helper panels show their existing need-a-song-folder placeholder.
- A recent entry that is missing on disk: Revise is disabled for it with the existing reason.
- Keyboard: Alt+R is free on the start screen (it has no menu bar; its other keys are Alt+D and Alt+T); Tab order: Compose with AI, Compose offline, Revise this song, recent list, Open, Close; the tour button, when shown, keeps its place.
- A running AI send when the draft changes: the send continues to its end on its own draft (one attempt, never resent); its result is kept as a candidate on that draft and nothing is applied to the newly selected one.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The start screen MUST offer two named choices: "New song from a brief" (a heading over the existing Compose with AI and Compose offline buttons, unchanged) and "Revise this song" (enabled only with an existing recent song selected).
- **FR-002**: Revise MUST open the selected song on its last selected draft, read from the studio settings keyed by the song's location (main when none is recorded or it no longer exists, stated; the song's files are never written to record it), and enter the Compose workspace in revise mode: the page names the song and the draft, and the description field has the keyboard.
- **FR-003**: In revise mode, Revise song MUST hand the description to the AI verbs' Global change on that song and draft, prepared for its preview; consent before the first call, the outbound text before each send and the person's Apply stay as they are; no silent fallback to the offline composer and no switch of provider.
- **FR-004**: With no AI chosen, Revise song MUST show the reason, change nothing and offer Open in Edit.
- **FR-005**: New song from a brief MUST NOT open or change the selected song. In revise mode, "New song instead" MUST leave revise mode and start an empty song after the usual unsaved-changes question.
- **FR-006**: The AI verbs, region instructions and kept candidates panels MUST read and write the draft the person has selected, name it in their headers, and re-read when the selection changes; a prepared, unsent request on the old draft is dropped with the stated reason. While a send is running, the AI verbs panel stays on its draft and says "Sending on draft <old>; switches to <new> when done", then re-reads.
- **FR-007**: Stored songs MUST replay unchanged; a song without a recorded selected draft MUST use main (the old route).
- **FR-008**: A checker MUST reject a planted run in which the start screen lacks the revise choice for a selected song, or a helper panel reads a draft other than the selected one.
- **FR-009**: Tests make no provider call and no spend (the AI verbs are prepared, never sent; a mock transport is never counted as a real model).
- **FR-010**: Start screen keys: "Revise this song" uses Alt+R; the mnemonics on the start screen stay unique; keyboard.md lists the new key.

### Key Entities

- **Selected draft**: the branch the person has selected for the open song; recorded with the song so Revise can reopen it.

## Success Criteria *(mandatory)*

- **SC-001**: With a recent song selected, Revise opens it on its selected draft in 1 step, and the page names song and draft (3 of 3 checks).
- **SC-002**: New song from a brief leaves the selected song's files byte-identical.
- **SC-003**: All 3 helper panels read the selected draft before and after a switch (6 of 6 checks).
- **SC-004**: Two planted runs (no revise choice; a helper on main while draft-1 is selected) are each rejected.

## Assumptions

- "Helpers" are the composer helper panels that take a song branch today: AI verbs, region instructions and kept candidates. The approval inbox and proposal details work across branches and are not changed.
- "Draft" means the song's branch selected in the studio (the document's head branch).
- Revise uses the AI verbs' existing Global change verb; no new verb.
- No metric registry rows and nothing the CHART reads change.
- Estimate about 4 h; proposed split: 3029a helpers read the selected draft (US2), 3029b start-screen revise (US1).
