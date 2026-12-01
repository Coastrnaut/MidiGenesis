# Feature Specification: MG-564 Corruption recovery

**Feature Branch**: `564-mg-564-corruption-recovery`

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-564 Corruption recovery: Tamper DB backup/blob/archive and test incomplete WAL recovery. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: No silent corruption; read-only/restore options; original preserved. Preserve existing functionality and approved Round 3 decisions."

Phase: Usability and fault-injection testing. Builds on MG-335 (health and write guard), MG-346 (startup recovery),
MG-347..349 (backups, verified manifests, restore as a new song), MG-353/354 (portable archive export and import gates),
MG-321 (content-addressed stored content) and MG-337 (write-ahead journal durability). A fault-injection verification
on copies of real song files; any defect found is repaired test-first.

## Clarifications

### Session 2026-12-01

Answered autonomously with documented, reversible defaults (no owner blocker).

- Q: What counts as "the same" when damage is judged harmless? → A: Every stored table of the damaged copy, read through a read-only connection, is byte-identical (sorted rows, typed values) to the undamaged file, and every version decodes to its saved music; anything less with no report is silent.
- Q: Which byte positions are damaged in song files? → A: Four fixed positions on every page (page start, near start, middle, near end; offset 100 on the first page), 13 header fields, and 200 positions from a seeded generator (seed 564), one copy per position.
- Q: How are backups and archives damaged? → A: Backups: every 61st byte of the database copy and every 7th byte of the manifest; archives: every 53rd byte, the last 200 bytes (container directory) and 100 seeded positions (seed 565).
- Q: How is an interrupted journal produced? → A: The song file and its write-ahead journal are copied while the song is open after six acknowledged edits (the state a crash leaves); the copy of the journal is cut at every frame boundary and in the middle of every frame, and three single frames are damaged.
- Q: Which recovery options must be shown for detected damage? → A: Writes refused by the health guard with actions, read-only inspection, restore of a verified backup as a new song folder; the damaged file kept unchanged. No in-place repair.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Damaged songs are never shown as if they were fine (Priority: P1)

A song file, one of its backups or an exported archive is damaged on disk (bad sector, sync tool, interrupted copy).
When the musician opens it, restores it or imports it, the damage is either reported or it is proven harmless: the song
reads back exactly as it was stored. A damaged song is never presented as valid music that differs from what was saved.

**Why this priority**: Silent corruption destroys trust in every saved version; it is the acceptance gate.

**Independent Test**: Damage bytes in copies at systematic and seeded random positions; an independent reader classifies
each copy as detected, harmless (byte-identical stored content) or silent; silent must be zero.

**Acceptance Scenarios**:

1. **Given** a copy of a song file with one damaged byte, **When** it is opened and checked, **Then** the damage is
   reported, or every stored record reads back identical to the undamaged file.
2. **Given** a song whose stored music content was altered, **When** it is checked, **Then** the alteration is always
   reported.
3. **Given** a damaged backup or archive, **When** it is restored or imported, **Then** it is refused with nothing created,
   or the result equals the original song.

### User Story 2 - Recover without losing the original (Priority: P1)

When damage is detected, the musician can still look at the song read-only, is stopped from writing into it, and can
restore a verified backup as a new song; the damaged file is kept exactly as it was (for later rescue).

**Independent Test**: Detected damage on a live song: writes refused with a plain reason and action, read-only inspection
works where the engine can read, a verified backup restores into a new folder equal to the backup, and the damaged
file's bytes are unchanged.

### User Story 3 - An interrupted write-ahead journal recovers to a saved version (Priority: P2)

After a crash the journal file may be cut short or partly damaged. Reopening lands exactly on one of the acknowledged
versions with exactly the history before it; nothing half-written appears.

**Independent Test**: Copies of the song and its journal taken while open, the journal cut at every frame boundary and in
the middle of every frame, and single damaged frames; each reopen lands on an acknowledged version with its exact
history and a clean integrity check.

### Edge Cases

- Damage in unused space (freed pages, padding): harmless only if every record is identical.
- Damage in the file header (page size, format numbers): the file is refused.
- Damage to a backup's manifest that does not change its meaning: accepted only if the restored song equals the backup.
- Damage in archive container fields that carry no content (timestamps): accepted only if the imported song equals the
  source.
- A journal cut inside the very first frame: the last checkpointed version.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: For every damaged copy of a song file, the song MUST either be reported damaged (open refusal, integrity
  problem, history check finding or version decode error) or read back with every stored record identical to the
  undamaged file. Zero silent outcomes.
- **FR-002**: An alteration of any stored music content MUST always be reported.
- **FR-003**: A damaged backup MUST be refused for restore with no folder left behind, unless the restored song equals the
  backup in every version; the backup files MUST never be changed by the attempt.
- **FR-004**: A damaged portable archive MUST be refused for import with nothing created, unless the imported song equals
  the source in every version; the archive MUST never be changed.
- **FR-005**: For detected damage on a live song, writes MUST be refused before anything is written, with health issues
  that each name an action; read-only inspection MUST remain possible where the engine can read; restoring a verified
  backup MUST create a new song folder equal to the backup.
- **FR-006**: Checking, inspecting or attempting to restore MUST NOT change the damaged file's bytes; the original song
  file, backups and archives used as fixtures MUST be unchanged.
- **FR-007**: A song reopened with a truncated or partly damaged journal MUST land on an acknowledged version with
  exactly the acknowledged history up to it, and a clean integrity check.
- **FR-008**: Positions and seeds of all damage MUST be recorded so every run is reproducible.

### Key Entities

- **Damaged copy**: family (database page, stored content, backup, archive, journal), position, seed.
- **Verdict**: detected (with the first reason), harmless, silent.
- **Truth**: per-version canonical music, history order and a canonical dump of every stored table of the undamaged file.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 silent outcomes across all damaged copies (at least several hundred positions per run).
- **SC-002**: 100% of stored-content alterations detected.
- **SC-003**: 100% of refused restores and imports leave nothing behind; 100% of accepted ones equal the original.
- **SC-004**: 100% of journal truncation and damage cases recover to an acknowledged version with its exact history.
- **SC-005**: 0 changed bytes in any original, backup, archive or damaged copy after checking.

## Assumptions

- Damage is a single changed byte per copy (XOR) or a truncation; multi-byte and adversarial forgeries that recompute
  checksums are out of scope (the MG-354 hostile-archive gates cover crafted archives).
- The content oracle compares every stored table byte for byte; records the engine's integrity check cannot see (for
  example free text inside a row) count as silent if they differ undetected.
- No hardware fault is produced; power loss and process kill belong to MG-351 and MG-558..562.

## Non-goals

- Repairing damaged files in place; new user interface; encryption of archives.
