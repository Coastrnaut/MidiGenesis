# Feature Specification: MG-2527 Extends MG-475 Agent result summaries

**Feature Branch**: `feat/r7-g132-roles` (spec folder `2527-mg-2527-extends-mg-475-agent-result-summaries`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-2527 Extends MG-475 Agent result summaries. Rule-8 addition to the passed MG-475 (source R8-254; units codex-wave-010:84/110/130, CX013-0225). AC-1: keep bar comment marker @ song-annotations [extension], test backlog.r8_254.ac01. AC-2: prior decision context for a superseded rejected take is not shown or tested; display of the earlier decision(s) alongside the latest outcome for the same take, test backlog.r8_254.ac02."

**Dependency and data ownership**: Extends MG-475 (pass). The MG-475 session result summary lists every stored
candidate of a durable song session with its outcome and recorded reason. The person's own annotations of a candidate
(MG-503: a note, a favourite flag, tags; numbered versions, latest wins, empty means cleared) and every patch decision
the person made (MG-367..369) are already stored. This feature only reads them: the summary gains the person's latest
annotation note with the bar markers it contains, and the earlier decisions on the same take. It stores nothing, changes
no record, version, branch or lock, and contacts no provider. MG-475's own behaviour stays as passed.

## Clarifications

### Session 2026-12-22

Autonomous run (group agent rules): documented reversible defaults, not owner approvals.

- Q: Which decisions count as "earlier decisions" of a take? → A: The person's patch decisions on that candidate recorded in the same session, in storage order; the newest decides the outcome (MG-475), every one before it is an earlier decision. Decisions by agents or other sessions are not listed.
- Q: How far back does the superseded-original context reach when a successor is itself rebased again? → A: One step: each successor line names only its direct original (the record it was rebased from) and that original's newest decision; the original's own line keeps its own earlier decisions, so a chain is readable line by line.
- Q: Which written forms count as a bar marker? → A: The words "bar" or "bars" (any letter case) followed by a space and a positive whole number, optionally "-" and a second number (a range); other spellings ("m. 9", "b9", "measure 9") are quoted in the note but list no bars.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - My bar comments stay in the summary (Priority: P1)

The musician wrote a note on a take such as "bar 9 too busy; bars 5-8 keep". Reading the session's result summary, the
take's line shows that note exactly as written, and the bars it points at (9, 5, 6, 7, 8) are listed with the line, so
the comment keeps pointing at the bars it was written about.

**Why this priority**: AC-1 (keep bar comment marker @ song-annotations).

**Independent Test**: A fixture session where one candidate carries an annotation with "bar 9" and "bars 5-8", one
carries a cleared annotation and one none; the first line's note equals the stored note byte for byte and its bar list
is 5, 6, 7, 8, 9; the others show no note. Planted fault: the annotation is left out of the summary (MG-475's passed
behaviour), so the check fails.

**Acceptance Scenarios**:

1. **Given** a candidate whose latest annotation note contains "bar 9" and "bars 5-8", **When** the summary is built, **Then** its line quotes the note verbatim and lists bars 5, 6, 7, 8 and 9.
2. **Given** a candidate whose latest annotation version is empty (cleared), **When** the summary is built, **Then** its line shows no note and no bars, even though earlier versions had a note.
3. **Given** a candidate without any annotation, **When** the summary is built, **Then** its line text is identical to MG-475's.

### User Story 2 - Earlier decisions on the same take (Priority: P1)

The musician rejected a take, asked for a revision and later approved it, or rejected a take whose rebased successor
then arrived. The summary shows the newest outcome as before, and beside it the earlier decisions on that take (choice,
recorded reason, time) oldest first; a rebased successor's line names the original it superseded and that original's
newest decision with its recorded reason.

**Why this priority**: AC-2 (prior decision context for a superseded rejected take).

**Independent Test**: A fixture where take A is rejected and then approved, and take B is rejected and then rebased into
successor B'; A's line shows accepted plus "earlier: rejected (reason, time)", B's line keeps its newest decision and
B''s line names B and "rejected: <reason>". Planted fault: only the newest decision is shown, so the check fails.

**Acceptance Scenarios**:

1. **Given** a take with decisions reject then approve, **When** the summary is built, **Then** its outcome is accepted and one earlier decision "rejected" with its recorded reason and time is listed.
2. **Given** a rejected original that was rebased into a successor, **When** the summary is built, **Then** the successor's line names the original and its decision "rejected" with the recorded reason.
3. **Given** a take with exactly one decision and no decided original, **When** the summary is built, **Then** its line text is identical to MG-475's.

### Edge Cases

- An earlier decision with an empty rationale: shown as "no reason recorded", never invented.
- A note with "bar" words that are not markers ("barline", "bar x"): no bar number is listed for them; the note text is still quoted verbatim.
- A bar range written backwards ("bars 8-5") or over 64 bars wide: the note is quoted, the range is listed as written only if well formed (start <= end, width M - N + 1 <= 64); otherwise no bars are listed for it.
- A damaged annotation record: reported as a summary note; the rest is summarized.
- A successor whose original has no decision: no original-decision text (MG-475 behaviour).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each output line MUST carry the person's latest non-empty annotation note of that candidate, copied byte for byte from the stored record; a cleared (empty) latest annotation or none MUST show no note.
- **FR-002**: Each output line with a note MUST list the bar numbers named by the note's bar markers ("bar N" or "bars N", optionally "-M" for a range, any letter case, one space, N and M positive whole numbers; other spellings list nothing), ascending and without duplicates; the note text is never changed.
- **FR-003**: Each output line MUST list every earlier patch decision of the person on that candidate in the session (all but the newest, storage order), oldest first, each with choice, recorded rationale ("no reason recorded" when empty) and time.
- **FR-004**: A line of a candidate that is the rebased successor of an original MUST name its direct original record (one step back) and, when the original has a decision, that original's newest decision choice and recorded rationale.
- **FR-005**: The line's plain text MUST add these after MG-475's text only when present; a line without note, earlier decisions or decided original MUST be byte-identical to MG-475's.
- **FR-006**: The outcome, its precedence, counts and reasons MUST stay as MG-475 defines them; earlier decisions never change the outcome.
- **FR-007**: A damaged annotation record MUST be reported as a summary note.

### Non-functional Requirements

- **NFR-001**: Building the summary stores nothing and contacts no provider; the core part has no Qt and no network.
- **NFR-002**: The MG-475 tests pass unchanged.

### Non-goals

- Editing annotations from the summary, generating comments, moving bar markers when the song changes, cross-session history.

### Key Entities

- **Output summary line** (extended): adds annotation note, bar list, earlier decisions, superseded original and its decision.
- **Earlier decision**: choice, rationale, time.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of fixture notes appear byte for byte; bar lists equal the oracle for every fixture note.
- **SC-002**: 100% of earlier decisions in the fixture appear oldest first with their recorded reasons; 0 outcomes change.
- **SC-003**: Both planted faults are caught (the check fails with the fault and passes without it).
- **SC-004**: 0 records are created by building the summary; MG-475's test text is unchanged.

## Assumptions

- "Song annotations" are the person's MG-503 candidate annotations; the bar comment marker is a bar reference written inside the note.
- A "take" is one stored candidate; decisions are the person's patch decisions recorded for the session.
- The plain-text panel of MG-475 shows the extended text without layout change.
