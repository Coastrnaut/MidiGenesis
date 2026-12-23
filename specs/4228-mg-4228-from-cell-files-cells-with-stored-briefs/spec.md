# Feature Specification: A song that was sent with a stored brief can be filed (MG-4228)

**Feature Branch**: `feat/mg-4228-stored-briefs`

**Created**: 2026-12-22

**Status**: Draft

**Input**: "`factory record from-cell` rebuilds the request from the pool's brief, while a plan like X3 sends its own stored briefs." Ledger row
MG-4228. Source: research, 2026-12-22. Parents: MG-3771 (`from-cell`) and MG-3654 amendment 007 (stored briefs in a plan).

**The words used here**: a *brief* is the short description of a song that the model gets. A *brief pool* is the list of briefs that a run is
planned from; the program writes the text of a pool brief itself. A *stored brief* is a text file with the exact brief text that was sent
earlier; a plan can use one for each song instead of the program's own text. The *list of stored briefs* names each file with the hash of its
text and the hash of the whole request. The plan keeps the hash of that list. A *cell* is one song of a run. *Filing* a song means making its
song folder with the record that proves where the song came from.

## Clarifications

### Session 2026-12-22

No person was asked. Each answer is the careful and reversible default.

- Q: Which brief hash stands in the record's header, the stored brief's or the pool's? → A: The stored brief's, because the header proves what
  was sent. The pool's hash stands beside it, in the part that says where the record came from (FR-003).
- Q: Where is the list of stored briefs found? → A: In the file that the person names with `--sent-briefs`, else in `sent-briefs.json` beside the
  run folder. The plan keeps only its hash, so any copy with that hash is right (FR-004).
- Q: Is the pool's brief used when the list cannot be found? → A: No, never. The cell is refused, because the record would name a brief that was
  not sent (FR-006).
- Q: Does a changed brief of another cell stop the filing? → A: No. Each record stands for one song (FR-007).
- Q: Does the record of a song with a pool brief say so in words? → A: No. Its files stay byte for byte as they are; a record without the new
  words has a pool brief (FR-010).

### Session 2026-12-23

The lead decided these after an independent reader had read the code.

- Q: What proves that the brief pool is the plan's, when the sent text is a stored brief? → A: The hash of the pool file, which the plan keeps. The
  request holds only the stored text, so any pool would fit; another one is refused, because the seed and the pool brief's hash would be wrong (FR-014).
- Q: What does the message say when the list has no entry for the cell? → A: Also what to do: use the run folder and the list as they were planned (FR-006).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A song with a stored brief gets its record (Priority: P1)

A person ran a plan that sends stored briefs, to repeat earlier songs with exactly the same words. A song came back. Today it cannot be filed:
the program builds the request again from the pool's brief, sees that it differs from what was sent, and refuses. The person wants the record
to show the brief that was really sent.

**Why this priority**: without the record no song of such a plan can be posted, judged or delivered.

**Independent Test**: a made-up run folder whose plan uses stored briefs, with one finished song; file it and read the record. Nothing is sent.

**Acceptance Scenarios**:

1. **Given** a finished cell of a plan with stored briefs, **When** the person files it, **Then** the song folder holds the stored brief's text
   byte for byte, the record's brief hash is the hash of that text, and the record says that the brief came from the plan.
2. **Given** the same cell, **When** the person reads the record, **Then** it also names the hash of the plan's list of stored briefs and the
   hash of the pool's brief, so that both can be found again.
3. **Given** the filed song, **When** the record is checked and the song is posted, **Then** both work as for any other song.

---

### User Story 2 - A brief that is not the plan's is refused (Priority: P1)

Someone changed a stored brief after the run, or points to the wrong list. A record made from it would name words that were never sent.

**Why this priority**: a song record is written once and proves where the song came from; a wrong one is worse than none.

**Independent Test**: change one letter of the stored brief of a finished cell, file the cell and look for a song folder.

**Acceptance Scenarios**:

1. **Given** a stored brief whose text no longer has the hash in the plan's list, **When** the person files the cell, **Then** it is refused,
   the message names the cell, the hash of the text and the plan's hash, and nothing is written.
2. **Given** a list of stored briefs that is not the one of the plan, **When** the person files the cell, **Then** it is refused, the message names
   the cell and both hashes of the list, and nothing is written.
3. **Given** a list that cannot be found, **When** the person files the cell, **Then** it is refused, the message says where it was looked for
   and how to name the file, and nothing is written.
4. **Given** a brief pool file that is not the one of the plan, beside the run folder or named by the person, **When** the person files the cell,
   **Then** it is refused, the message names the cell, both hashes of the pool file and the option that names the right one, and nothing is written.

---

### User Story 3 - Songs with pool briefs stay as they are (Priority: P1)

Hundreds of songs are filed from pool briefs. Their records must not change because of this.

**Why this priority**: records are compared by hash.

**Independent Test**: file the same made-up cell with a pool brief with the program before and after the change and compare every file.

**Acceptance Scenarios**:

1. **Given** a finished cell of a plan without stored briefs, **When** the person files it, **Then** every file of the song folder is byte for
   byte the same as before this change.
2. **Given** such a plan, **When** the person names a list of stored briefs all the same, **Then** it is refused, because the plan has none, and
   nothing is written.

### Edge Cases

- Only another song's stored brief was changed: this cell can still be filed.
- The plan's list has no entry for the cell: refused, with the cell's number and what to do; nothing is written.
- The pool file has the same briefs but other bytes than the plan's (for example it was saved again by an editor): refused, because only the hash of
  the file proves it.
- The brief text fits, but the whole request built from it is not the request of the plan (for example another prompt sheet): refused as today.
- The pool's own brief of the cell is outside the ranges for new briefs, as in repeated older songs: the cell can be filed, because the run was
  allowed to send it.
- The stored brief has other line ends or no line end at its end: its bytes are kept as they are.
- The song came in several replies, or a person accepted it after a safety stop: the marks of the record are as for any other song.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When the plan of a run names stored briefs, `factory record from-cell` MUST build the request of the cell from the cell's stored
  brief and not from the pool's brief text.
- **FR-002**: The song folder MUST hold the stored brief's bytes in a file of its own, and the send event of the record MUST list that file with its hash.
- **FR-003**: The brief hash in the record's header MUST be the hash of the stored brief. The header MUST also say that the brief came from
  the plan, and name the hash of the plan's list, the hash of the pool's brief and the twist number when the list gives one other than 0.
- **FR-004**: The list of stored briefs MUST be read from the file that the person names with `--sent-briefs`; without it
  from `sent-briefs.json` beside the run folder, where the pool is looked for too. Its hash MUST equal the one that the plan keeps.
- **FR-005**: A stored brief whose hash differs from the one in the list, and a list whose hash differs from the plan's, MUST be refused. The message MUST name the cell and
  both hashes.
- **FR-006**: A missing list, a list without an entry for the cell and a list named for a plan without stored briefs MUST be refused, each with a
  message that says what to do. The pool's brief MUST NOT be used in place of a stored brief.
- **FR-007**: Only the stored brief of the filed cell is read and checked. Changes in other cells' briefs MUST NOT stop it.
- **FR-008**: The request that is built again MUST have the hash that the plan keeps for the cell and the one that the list keeps, else the cell is refused.
- **FR-009**: After every refusal the song folder MUST NOT exist, and no file of the run changes.
- **FR-010**: For a plan without stored briefs every written file MUST stay byte for byte as before.
- **FR-011**: The command MUST send nothing and start no program.
- **FR-014**: For a plan with stored briefs the hash of the brief pool file MUST equal the one that the plan keeps, else the cell MUST be refused. The
  message MUST name the cell, both hashes and how to name the right file.
- **FR-012**: The command reference MUST describe the stored brief, the place where the list is looked for and the refusals.
- **FR-013**: The tests MUST use made-up briefs and songs only.

### Key Entities

- **Stored brief**: the exact text that was sent, its hash and the hash of the request built from it.
- **List of stored briefs**: one entry for each cell; the plan keeps the list's hash.
- **Song record**: names the brief's hash and, new here, where the brief came from.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the finished cells of a plan with unchanged stored briefs can be filed; today it is 0%.
- **SC-002**: In 0 records does the named brief differ from the brief that was sent.
- **SC-003**: 0 files are written in each of the refused cases of User Stories 2 and 3 and of the edge cases.
- **SC-004**: For cells with pool briefs 0 bytes differ from before.

## Assumptions

- The person still has the list and the brief files of the plan. The run folder does not hold them, only the list's hash; keeping a copy there is
  not part of this feature.
- The pool must be the plan's own; its hash is compared with the plan's.
- The pool is still needed for the song's seed and for the parts of the request that come from its numbers.
- Songs that were filed before keep their records.
- Plans over the API are refused by `from-cell` as today.
