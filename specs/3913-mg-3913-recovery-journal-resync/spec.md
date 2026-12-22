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
3. **Given** a journal whose every record is damaged, **When** it is recovered, **Then** nothing is offered (as today).

### User Story 2 - A failed autosave is visible (Priority: P2)

If an autosave cannot be written, the musician sees it in the status bar once, without a dialog, so they know the song is
not protected; after the next good autosave the notice clears.

**Independent Test**: a planted unwritable journal path shows one notice over several failed autosaves, and a later
writable path clears it.

**Acceptance Scenarios**:

1. **Given** an unwritable journal, **When** three autosaves fail in a row, **Then** one status message is shown and the
   autosave status label says the song is not saved in the recovery journal; no dialog opens.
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
- **FR-004**: Recovery time MUST stay linear in the file size for journals the product writes (each byte is scanned a fixed
  number of times; a hash is computed only for candidates whose end falls on a record boundary or the end of the file).
- **FR-005**: The classic autosave timer MUST act on a failed autosave: one non-blocking status message per failure streak,
  and an autosave status label naming the failure until the next good autosave clears it.

### Key Entities

- **Journal record**: `MGJ1 <length> <sha256>\n<body>\n`; unchanged format.

## Success Criteria *(mandatory)*

- **SC-001**: All five planted damage kinds followed by a good record recover the later record (5 of 5).
- **SC-002**: An undamaged journal's bytes and recovered content are identical to today's.
- **SC-003**: Three failed autosaves give exactly one status message; a good autosave clears the label.

## Assumptions

- Song-folder (workspace) autosave status stays with MG-2902; this id covers the classic `.mgproj` timer only.
- Starting a fresh journal after damage (RP-283 T1) and offering second journals (T2) are not part of this id.
