# Feature Specification: Plan edits over MCP say what a lock left out and how to go on

**Feature Branch**: `feat/g18-audit-faults-3` (ledger id MG-5352, spec folder `specs/5352-mg-5352-mcp-plan-edits-name-locks`)

**Created**: 2026-12-29

**Status**: Draft

**Input**: MG-5352; items 3, 7 and 12 of row MG-1030 in the test audit (`audit-700/open-rows.tsv`). MG-1643 did the same for the command line.

## Background (facts at 50381219bd)

An assistant such as Claude Code edits a song's plan through tools. When a tool writes a part again, notes that the person locked stay. A new note that meets
such a note at the same pitch is left out. The command `midigenesis mgl patch` lists these notes; the tools' answers don't. The assistant then tells the person that
the bars are new, and nobody learns that notes are missing.

When a lock refuses the whole edit, the tool says what is locked but drops the advice that belongs to the message ("unlock the track first"). An assistant can't
unlock anything, so it needs to know whom to ask.

Item 12 said that the tools don't name the grant they need. That fault is gone: a call without the grant is refused with the grant's name, the option that gives it and
"Nothing was run".

## Clarifications

### Session 2026-12-29

Autonomous run: each question is answered with a documented default (reversible).

- Q: Which tools? → A: Those whose edits write notes again: `candidate.create`, `edit.preview`, `edit.apply`, `generator.apply`, `rhythm.apply`, `melody.apply_motif`,
  `workspace.revise_song`, and the kept results of `evolve.search`. `harmony.apply` and `arrangement.apply` leave no note out.
- Q: What is listed? → A: Each note with track, bar, beat, pitch and the reason, as on the command line; at most 200, and the number of all.
- Q: Which edit does the list belong to? → A: The one that the answer is about. A candidate made from another candidate doesn't repeat the notes that the first edit left
  out. An edit with several steps lists what each step left out, as the command line does, even when a later step writes the same bars again.
- Q: And when nothing was left out? → A: The answer is as before.
- Q: `generator.apply` with `context`? → A: It works by another way that has no such list. It isn't named there; the field's absence there says nothing. The tool's text says so.
- Q: The words after a refusal by a lock? → A: The advice that the message has, then "Only the person can unlock it: ask them, or change another part."
- Q: Locks found only when the result is compared (`locks.refused`: sections, bars, notes)? → A: Their advice says "Unlock it first", which an assistant can't do. So the
  same sentence follows: only the person can unlock it. The message before it stays.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The assistant can say what is missing (Priority: P1)

**Why this priority**: notes that the person asked for are missing, and nobody says so.

**Independent Test**: a part with one locked note, written again by each tool.

**Acceptance Scenarios**:

1. **Given** a bass with a locked note, **When** a tool writes its bars again and a new note has the same pitch at that time, **Then** the answer lists the new note with
   track, bar, beat, pitch and reason, and the number of such notes.
2. **Given** the same edit as a preview, **When** it is asked, **Then** the preview lists the same notes.
3. **Given** no locked note, **When** a tool writes the bars again and nothing is left out, **Then** the answer has neither list nor number.

### User Story 2 - A refusal says how to go on (Priority: P2)

**Why this priority**: the song is safe, only the way on is missing.

**Independent Test**: a locked track and a locked section, edited by the tools.

**Acceptance Scenarios**:

1. **Given** a locked track, **When** a tool wants to change it, **Then** the refusal names the track, the advice and that only the person can unlock it.
2. **Given** a refusal for another reason that has an advice, such as an unknown engine, **When** it is told, **Then** the advice is there, without a word about unlocking.
3. **Given** any refusal, **When** it is told, **Then** its codes are the ones as before.

### Edge Cases

- Two new notes of the same pitch that would sound together: the later one is left out and listed too, with the same reason. Songs from the engines have no such pair.
- A note that isn't locked but sounds into the bars from before keeps its place too; the reason is worded for both.
- More than 200 notes: the list has the first 200, the number has all.
- The tools' text limit may cut a very long name; the codes stand first.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The answers of the named tools MUST list each new note that was left out because a note that stays has the same pitch at that time, for
  the edit that the answer is about.
- **FR-002**: The list MUST be the one that the command line gives for the same edit, up to 200 notes, with the number of all.
- **FR-003**: Without such notes the answers MUST be as before.
- **FR-004**: A refusal of an edit MUST carry the advice that belongs to its message.
- **FR-005**: A refusal by a lock MUST say that only the person can unlock it, and what else is possible.
- **FR-006**: Codes, music, revisions and permissions MUST stay.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Tools of the list whose answer hides a left-out note: 0 of 8 (before: 8 of 8).
- **SC-002**: Refusals by a locked track, section or chord without advice: 0.
- **SC-003**: Answers without left-out notes that changed: 0.

## Assumptions

- The tools' answer descriptions gain two fields. Recorded lists of the tools change with them; they are renewed by their own tool.
- `workspace.revise_song` and `evolve.search` use the same functions as the six tools with a test of their own.
