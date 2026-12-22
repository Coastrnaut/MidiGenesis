# Feature Specification: Classic recovery journal reads past a damaged record; a failed autosave is shown (MG-3913)

**Feature Branch**: `feat/recovery-and-rerun-confirm` (spec directory `3913-mg-3913-recovery-journal-resync`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: Lead brief 2026-12-22 (decision 322), from research's RP-283 failure map (ST-08, ST-12,
`docs/lab/research-review-audit/rp283-failure-recovery-map.md` on research/paper). A classic `.mgproj` song's autosaves go
to a recovery journal of records `MGJ1 <length> <sha256>\n<body>\n`. New records are appended after a damaged or torn one,
but recovery stops at the first damaged record, so every later autosave is unreachable. The autosave timer also ignores a
failed write. Song folders (the default) do not use this journal; MG-2902 covers their status for a read-only journal folder,
not this timer.

## Clarifications

### Session 2026-12-22

Autonomous run: each answer is the recommended, reversible default.

- Q: Where does recovery look for the next record after a damaged one? → A: At the next occurrence of the text "MGJ1 " anywhere after the damaged record's header (not only at a line start), so a torn record without its line break followed by a new record is still found.
- Q: What do the status message and label say? → A: Message: "Autosave failed: <reason>. The song is not saved in the recovery journal; save it with File > Save." Label (object name autosaveStatusLabel): "Autosave failed" while the streak lasts, empty otherwise.
- Q: Does a failed autosave stop later autosaves? → A: No: the timer keeps trying; only the message is limited to once per streak.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Work saved after a torn write is recovered (Priority: P1)

A musician's studio crashes in the middle of an autosave, leaving a torn record. They reopen, recover, keep working, and
the studio crashes again. On the next start the recovery offers the newest autosave, not the one before the torn write.

**Independent Test**: a planted journal of a good record, a damaged one and a later good record recovers the later one.

**Acceptance Scenarios**:

1. **Given** a good record A, then a record damaged in one of five ways (wrong hash, wrong length, torn header, torn body,
   a body that contains the text "MGJ1"), then a good record B, **When** the journal is recovered, **Then** B is returned.
2. **Given** a journal with no damage, **When** it is written and recovered, **Then** the bytes written and the content
   recovered are exactly what they are today.
3. **Given** a journal whose every record is damaged, **When** it is recovered, **Then** nothing is offered (`journal.empty`, as today).

### User Story 2 - A failed autosave is visible (Priority: P2)

If an autosave cannot be written, the musician sees it in the status bar once, without a dialog, so they know the song is
not protected; after the next good autosave the notice clears.

**Independent Test**: a planted unwritable journal path shows one notice over several failed autosaves, and a later
writable path clears it.

**Acceptance Scenarios**:

1. **Given** an unwritable journal, **When** three autosaves fail in a row, **Then** one status message is shown (it says the song is
   not saved in the recovery journal) and the autosave status label reads "Autosave failed"; no dialog opens.
2. **Given** that failure streak, **When** an autosave succeeds, **Then** the label clears, and a later failure shows the
   message again (a new streak).

### Edge Cases

- A damaged record's body may itself contain "MGJ1 " text: such a false header is accepted only if its own length and hash
  verify, so damage can never smuggle in an unverified record.
- A torn record without its final line break followed directly by a new record: the new record is still found.
- A header whose length runs past the end of the file is torn; recovery continues looking after it.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Recovery MUST return the last record in the file whose header parses and whose body has exactly the stated
  length and the stated sha256, skipping damaged and torn records wherever they occur.
- **FR-002**: A record MUST never be accepted unless its length and sha256 verify.
- **FR-003**: Writing a record MUST produce the same bytes as today, and an undamaged journal MUST recover the same content.
- **FR-004**: Recovery time MUST stay linear in the file size for journals the product writes, where "MGJ1 " appears only
  at record starts: each verified record is read once and skipped past. Only a candidate "MGJ1 " text costs extra (its
  header line is read, and a hash is computed only when its body ends at a line break or the end of the file), so the
  extra work is bounded by the number of such candidates times the line length (lead analyze, 2026-12-22).
- **FR-005**: The classic autosave timer MUST act on a failed autosave: one non-blocking status message per failure streak,
  and an autosave status label naming the failure until the next good autosave clears it (with the failure message, if it
  is still on the status bar). A failure streak starts at the first failed autosave after the window opened or after a
  good autosave, and ends at the next good autosave; autosaves skipped because nothing changed neither start nor end it.

### Key Entities

- **Journal record**: `MGJ1 <length> <sha256>\n<body>\n`; unchanged format.

## Success Criteria *(mandatory)*

- **SC-001**: All five planted damage kinds followed by a good record recover the later record (5 of 5).
- **SC-002**: An undamaged journal's bytes and recovered content are identical to today's.
- **SC-003**: Three failed autosaves give exactly one status message; a good autosave clears the label.

## Assumptions

- Song-folder (workspace) autosave status stays with MG-2902; this id covers the classic `.mgproj` timer only.
- Starting a fresh journal after damage (RP-283 T1) and offering second journals (T2) are not part of this id.
