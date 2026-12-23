# Feature Specification: Studio transcripts are deleted when their time is over

**Feature Branch**: `fix/mg-4173-transcripts-expire`
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-4173 (random re-check of MG-179, 2026-12-22). The provider studio tells the person that redacted
transcripts "are kept for N days", but nothing in the product ever deletes them, and switching transcripts off leaves
the files that exist. They stay past the stated time.

## Clarifications

### Session 2026-12-22

Autonomous run: documented, reversible defaults (lead decision under the standing rule), not owner approvals.

- Q: When does "the studio starts" happen? → A: When the provider studio is created (the main window creates it at
  application start) and whenever its transcript folder is set to another folder.
- Q: How does the person agree to a lower retention set with the number box, which changes one step at a time? → A:
  The question is asked only when the new value would delete something; the number box applies a typed value only when
  editing ends (Enter or leaving the box), not on every key press. Declining puts the box back to the old value.
- Q: Does the expiry at start or after a write also ask first? → A: No. The person already chose the retention; only a
  change of the setting asks first (FR-004). Start-up and running expiry report what they removed in the note.
- Q: What is a file in the folder that cannot be read as JSON, or whose format or session does not match? → A: Not a
  studio transcript: it is left in place byte-identical and named in the note (FR-007, FR-005).
- Q: How often does the running check repeat? → A: Every 60 minutes while the studio exists, plus after every write.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Old transcripts go without the person asking (Priority: P1)

The person chose to keep redacted provider transcripts for 7 days. When they open the studio, every transcript entry
older than 7 days is deleted, and the transcript note says how many were removed. While the studio stays open, entries
that pass their time are deleted too: after each new transcript is written, and every 60 minutes.

**Why this priority**: This is the promise the studio already makes on screen ("kept for N days"); today it is not kept
(the planted fault: the deletion exists but nothing calls it).

**Independent Test**: In a temporary transcript folder, plant one entry dated 8 days ago and one dated 1 day ago, with
retention 7. Open the studio on that folder: the old entry is gone, the new one stays, and the note names the removal.

**Acceptance Scenarios**:

1. **Given** retention 7 and a transcript file whose only entry is 8 days old, **When** the studio opens, **Then** the
   file is deleted and the transcript note says "1 expired transcript entry removed" (or the plural form).
2. **Given** retention 7 and a file with one 8-day-old entry and one 1-day-old entry, **When** the studio opens,
   **Then** the file keeps only the recent entry.
3. **Given** retention 7 and an open studio, **When** a new transcript entry is written, **Then** expired entries in
   the folder are deleted in the same step.
4. **Given** retention 7 and an open studio, **When** the 60-minute check runs, **Then** expired entries are deleted
   without the person doing anything.

---

### User Story 2 - A shorter time or "off" says first what it deletes (Priority: P1)

The person lowers the retention from 30 to 3 days, or sets it to 0 (off). Before anything is deleted, the studio says
how many transcript files and entries the new setting removes and asks for confirmation. If the person agrees, they
are deleted and the note says what was removed. If the person declines, the old retention stays and nothing is
deleted.

**Why this priority**: Ledger AC-2. Switching off today leaves every file in place, against the "nothing is written"
promise.

**Independent Test**: With three files (2, 10 and 40 days old) at retention 30, lower the retention to 3: the question
names 2 files; agreeing deletes them. Then set 0: the question names 1 file; agreeing deletes it.

**Acceptance Scenarios**:

1. **Given** retention 30 and files 2, 10 and 40 days old, **When** the person sets 3 days, **Then** the question says
   that 2 transcript files would be deleted, and agreeing deletes exactly those two.
2. **Given** the same files, **When** the person sets 3 days and declines, **Then** the retention stays 30 and all
   three files remain.
3. **Given** any transcript files, **When** the person sets 0 (off) and agrees, **Then** every transcript file the
   program wrote is deleted and the note says how many.
4. **Given** a shorter time that removes nothing, **When** the person sets it, **Then** no question is asked and the
   retention changes.
5. **Given** a longer time, **When** the person sets it, **Then** no question is asked and nothing is deleted.

---

### User Story 3 - Nothing is passed over, nothing else is touched (Priority: P1)

A transcript file that cannot be deleted (for example it is read-only or in use) is named in the note, never skipped
silently. A transcript entry whose date cannot be read stays and is named, because its end date is unknown. Files in
the transcript folder that the program did not write, and anything outside that folder, are never deleted or changed.
Musical work (songs, projects, candidates, the song's own transcript vault) is never touched.

**Why this priority**: Ledger AC-3 and AC-4; deletion must never lose the wrong data.

**Independent Test**: In the folder, plant a read-only expired transcript, a transcript with an unreadable date, a
`notes.json` that is not a transcript, a `.mid` file, and a file outside the folder. Run the expiry: the read-only file
and the undated transcript are named; every other planted file is byte-identical.

**Acceptance Scenarios**:

1. **Given** an expired transcript file that cannot be deleted, **When** expiry runs, **Then** the note names that
   file as "could not be deleted" and the result reports it as a failure.
2. **Given** a transcript entry with an unreadable date, **When** expiry runs with retention above 0, **Then** the
   entry stays and the note names its file as "kept: date not readable".
3. **Given** a `.json` file in the folder that is not a transcript written by the program, **When** expiry runs or all
   transcripts are deleted, **Then** the file stays byte-identical and is named as "not a studio transcript, left in
   place".
4. **Given** files with other extensions, sub-folders and links in the folder, **When** expiry runs, **Then** none of
   them is read, changed or deleted.

### Edge Cases

- The transcript folder does not exist: expiry does nothing and reports nothing removed.
- Retention 0 (off) at start: every transcript file the program wrote is deleted at start, including entries whose
  date cannot be read (the person turned transcripts off; nothing written by the program may stay).
- An entry dated in the future stays (its end date has not passed).
- An entry exactly at the cut-off (now minus N days) stays; only entries older than the cut-off go.
- A `.json` file that cannot be read as JSON, or whose format or session does not match its name, is not a studio
  transcript: it stays and is named.
- A transcript file whose entries can be read but which cannot be rewritten after removing some entries is named as
  "could not be shortened"; its entries stay and are not counted as removed.
- A studio transcript with no entries left (or none at all) is deleted.
- A file that cannot be opened for reading is named as "could not be read" and left in place.
- The studio's write fails: the request result stands (MG-179 rule) and expiry still runs on the next write or check.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When the studio is created, and when its transcript folder is set to another folder, it MUST delete every transcript entry older than the retention (now minus N days)
  in its transcript folder; a file left without entries MUST be deleted.
- **FR-002**: While the studio is open it MUST run the same expiry after each transcript it writes and every 60
  minutes, with no action by the person. Expiry at start, after a write and on the timer MUST NOT ask first.
- **FR-003**: Retention 0 (off) MUST delete every transcript file the program wrote, at start and when the setting
  changes.
- **FR-004**: Before a lower retention or 0 deletes anything, the studio MUST tell the person how many transcript files
  it will delete whole, how many it will shorten, and how many entries go, and MUST delete them only after the person
  agrees; declining MUST keep the old retention
  and delete nothing, and the number box MUST show the old value again. When the change deletes nothing, it MUST NOT
  ask. A typed value MUST be applied only when editing ends, not on every key press.
- **FR-005**: After every expiry that removed, kept or failed on anything, the transcript note MUST say how many
  entries and files were removed and MUST name every file that could not be read, deleted or shortened, every file
  kept because an entry date cannot be read, and every file left in place because it is not a studio transcript. The
  note MUST hold file names and counts only, never transcript content.
- **FR-006**: A transcript entry whose date cannot be read MUST stay while retention is above 0.
- **FR-007**: Expiry and "Delete all transcripts" MUST touch only regular `.json` files directly in the transcript
  folder whose content is a studio transcript written by the program (format version 1, the session named in the file
  equal to the file name, and a list of entries). Every other file, sub-folder and link, and everything outside the folder, MUST stay
  unchanged.
- **FR-008**: Expiry MUST NOT touch musical work: songs, projects, candidates or the song's own transcript vault
  (MG-180 workspace transcripts).
- **FR-009**: Expiry MUST make no network connection and MUST NOT contact any provider.
- **FR-010**: Writing a transcript MUST NOT replace a file of the same name that is not a studio transcript; the
  write is refused and reported as "Transcript not written", and the file stays byte-identical.

### Key Entities

- **Studio transcript file**: one session's redacted entries, written by the studio (MG-179), in the transcript folder.
- **Expiry result**: entries removed, files deleted, files shortened, and the named files that failed, were kept for an
  unreadable date, or were left in place as not studio transcripts.
- **Expiry preview**: the same counts for a proposed retention, computed without deleting anything.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the planted folder, 100% of entries older than the retention are gone after the studio opens, and 0
  entries within the retention are lost.
- **SC-002**: 100% of lowered-retention and switch-off changes that delete anything ask first with the exact file and
  entry counts later deleted; 0 files are deleted after a decline.
- **SC-003**: 100% of planted files that cannot be deleted, have an unreadable date or are not studio transcripts are
  named in the note; 0 of them are passed over.
- **SC-004**: 0 bytes change in any planted file that is not a studio transcript, inside or outside the folder.

## Assumptions

- "End date" of an entry is its write time plus the retention; an entry without a readable write time has no readable
  end date.
- A 60-minute check is enough for "while it runs": retention is counted in whole days.
- Retention 0 means the person turned transcripts off; then entries without a readable date go too (FR-003), because
  nothing written by the program may stay.
- The song workspace's transcript vault (MG-180, `TranscriptVault`) already purges its own records and is out of scope.
- Non-goals: secure erasure, encryption of these files, a list view of transcript files, changing what is written.
