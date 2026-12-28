# Feature Specification: A proposal is made on the song with the edit that is still waiting

**Feature Branch**: `platform/macos-arm64` (macOS lane; joins in gate 12)

**Created**: 2026-12-28

**Status**: Draft

**Input**: User description: "MG-5266. Two tests for the two places repaired in gate 11: generate with an extension into the selected track, and answer a motif; each while an edit is waiting. Red against 20479b7e12 with the address checker. Each test also checks what a person would see: the proposal is made on the song WITH the waiting edit. If answering a motif can't be made red on Windows, the spec says so. Not in it: no proposal while a refused edit is kept." (lead, docs/lab/macos.md, 2026-12-28 01:22 EST)

## Background

In a song with a workspace, an edit is shown at once and stored a moment later. Until then it is "waiting". Asking for the
song's version stores the waiting edit first, and the song shown is then another object in memory. Two commands kept the old
one and read it after it was gone (repaired by e314ebe710 and 971ef4f776 on `main`):

- **Generate into selected track (extension)** passed the song and asked for the version in one call. In which order that
  happens is open in C++: Clang goes from left to right and read the lost song (a crash, or "the selected track is not in the
  song"); the Windows compiler normally goes from right to left and was right by luck.
- **Answer motif** held the song while it asked for the version, so it read the lost song on every system.

The first was found by chance, by `test_mg4986_front_roll_track` on macOS. For the second no test had an edit waiting:
`test_mg4151_motif_answer_window` stays green on the faulty program, with the address checker too.

## Clarifications

### Session 2026-12-28

Answered by the author with the recommended, reversible default (autonomous run).

- Q: How does a test make sure that the edit still waits? → A: It sets the longest pause before storing (2 s) with storing on the window's own thread, makes the edit and starts the command at once, with no waiting and no handling of events in between.
- Q: Is the command started with the keyboard or directly? → A: Through the command itself (the menu's action, the button's click). Reaching the button with the keyboard is tested by `test_mg4151_motif_answer_window`, and keys would handle events before the command.
- Q: Which edit is made? → A: One that the result must show: for the motif a note of the motif itself, for the extension a note of the selected track that the proposal must keep.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - An extension's proposal holds the edit made just before (Priority: P1)

A person changes the song and at once uses "Generate into selected track (extension)".

**Why this priority**: the fault ended the program or refused the command, right after the person's work.

**Independent Test**: one window, one song with a workspace, an edit that is still waiting, then the command.

**Acceptance Scenarios**:

1. **Given** a song with a workspace, an enabled extension, a track and bars selected, and an edit that isn't stored yet,
   **When** the person uses the command, **Then** a proposal is there for that track, and the song it is made on holds the edit.
2. **Given** that proposal, **When** the person accepts it, **Then** the song holds the edit and the extension's new notes.

---

### User Story 2 - A motif's answer follows the edit made just before (Priority: P1)

A person changes a note of the motif and at once presses "Answer motif".

**Why this priority**: the program read the lost song on every system, Windows too.

**Independent Test**: one window, one song with a workspace, a changed motif note that is still waiting, then the button.

**Acceptance Scenarios**:

1. **Given** a song with a workspace and a changed motif note that isn't stored yet, **When** the person presses "Answer motif",
   **Then** a proposal is pending and the song it is made on holds the changed note.
2. **Given** that proposal, **When** the person accepts it, **Then** the answer is the changed motif moved by the chosen
   interval, not the motif from before the edit.

### Edge Cases

- The edit is already stored or on its way when the command starts: the old program was right by luck there. So each test must
  make sure that the edit is still waiting right before the command, or it would prove nothing.
- The extension's own program needs time to answer. It is started and used once before the edit, so that its answer comes well
  within the 2 s pause.
- A song without a workspace: nothing waits there; `test_mg4151_motif_answer_window` covers that.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: One test MUST use "Generate into selected track (extension)" while an edit waits, one "Answer motif".
- **FR-002**: Each test MUST check right before the command that the edit is still waiting, and right after it that no edit
  waits any more. Between the edit and the command the test
  MUST NOT wait or handle events, so that the program's own timer can't store the edit first.
- **FR-003**: Each test MUST check that the proposal is there, for the right track, and that it was made on the version that
  holds the edit. For the motif the test reads that from the proposal. An extension's proposal doesn't show its song; there
  accepting it is the check, because the window refuses a proposal made on any other version.
- **FR-004**: Each test MUST accept the proposal and check that the song holds the edit and the new notes. For the motif the
  new notes MUST be those of the changed motif, and differ from the answer to the unchanged one.
- **FR-005**: Built with the address checker, each test MUST be red on `20479b7e12` and green on `6ce317f03b`; the red run is
  kept as a file in this folder.
- **FR-006**: No file of the program changes. No network, no provider, no key.
- **FR-007**: This spec MUST say where a test can't be red without the checker (see Limits).

### Limits

- **Extension, on Windows: this fault can't be made red there.** The old line gives the right result with that compiler's order,
  so there is nothing to see, with or without a checker. The test guards something else there: a proposal made on the
  song from before the edit, or with its version, is red on every system.
- **Motif, on Windows without a checker: red is likely, not certain.** The old program read memory that was already given back.
  What it finds there isn't fixed: often an empty song ("the song has no track yet") or an end of the program, now and then the
  old values. Not tried on Windows; only the address checker makes the red certain.

### Key Entities

- **Waiting edit**: a change that the song shown holds and the stored song doesn't yet.
- **Proposal**: the suggested new song; it names the song and the version it was made on.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the program before the repair both tests are red with the checker (2 of 2), each at the repaired place.
- **SC-002**: On the program after the repair both are green in 20 of 20 repeats, with and without the checker.
- **SC-003**: Both tests together take less than 10 seconds without the checker.

## Assumptions

- The two repairs are on `main` since gate 11 and aren't changed here.
- Not in it: "no proposal while a refused edit is kept" (lead).
- Red on Windows and Linux isn't tried here; the lead's gates run the tests there.
