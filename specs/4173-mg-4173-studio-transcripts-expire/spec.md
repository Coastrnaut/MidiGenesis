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
- Q: Does the expiry at start or after a write also ask first? → A: Only under a setting the person has not confirmed
  (changed by the lead's ruling of 2026-12-22 after independent reader a44; FR-012). Files that stayed from before the
  update are never deleted without a word: the studio names their number and the oldest and newest date and deletes
  only after a yes; no, or closing the question, keeps them, and the question is not asked again until the person
  changes the setting. Under a confirmed setting, start-up and running expiry ask nothing and report in the note.
- Q: Which setting does an expiry use when the settings cannot be read, or another studio window changed them? →
  A: Each expiry and each write reads the stored setting again (FR-002). A setting that is not really stored or cannot
  be read deletes nothing, and the note says so once (FR-011); it never counts as "off".
- Q: What is a confirmed setting? → A: A retention the person set in the studio (asked first when it deletes
  anything, FR-004), or a stored retention the person said yes to in the question of FR-012. The answer is kept with
  the studio preferences, per setting.
- Q: What is a file in the folder that cannot be read as JSON, or whose format or session does not match? → A: Not a
  studio transcript: it is left in place byte-identical and named in the note (FR-007, FR-005).
- Q: How often does the running check repeat? → A: Every 60 minutes while the studio exists, plus after every write.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Old transcripts go without the person asking (Priority: P1)

The person chose, in the studio, to keep redacted provider transcripts for 7 days. When they open the studio, every transcript entry
older than 7 days is deleted, and the transcript note says how many were removed. While the studio stays open, entries
that pass their time are deleted too: after each new transcript is written, and every 60 minutes.

**Why this priority**: This is the promise the studio already makes on screen ("kept for N days"); today it is not kept
(the planted fault: the deletion exists but nothing calls it).

**Independent Test**: In a temporary transcript folder, plant one entry dated 8 days ago and one dated 1 day ago, with
a confirmed retention of 7. Open the studio on that folder: the old entry is gone, the new one stays, and the note names the removal.

**Acceptance Scenarios**:

1. **Given** a confirmed retention 7 and a transcript file whose only entry is 8 days old, **When** the studio opens, **Then** the
   file is deleted and the transcript note says "1 expired transcript entry removed" (or the plural form).
2. **Given** a confirmed retention 7 and a file with one 8-day-old entry and one 1-day-old entry, **When** the studio opens,
   **Then** the file keeps only the recent entry.
3. **Given** a confirmed retention 7 and an open studio, **When** a new transcript entry is written, **Then** expired entries in
   the folder are deleted in the same step.
4. **Given** a confirmed retention 7 and an open studio, **When** the 60-minute check runs, **Then** expired entries are deleted
   without the person doing anything.

---

### User Story 2 - A shorter time or "off" says first what it deletes (Priority: P1)

The person lowers the retention from 30 to 3 days, or sets it to 0 (off). Before anything is deleted, the studio says
how many transcript files and entries the new setting removes and asks for confirmation. If the person agrees, they
are deleted and the note says what was removed. If the person declines, the old retention stays and nothing is
deleted.

**Why this priority**: Ledger AC-2. Switching off today leaves every file in place, against the "nothing is written"
promise.

**Independent Test**: With three files (2, 10 and 20 days old) at retention 30, lower the retention to 3: the question
names 2 files; agreeing deletes them. Then set 0: the question names 1 file; agreeing deletes it.

**Acceptance Scenarios**:

1. **Given** retention 30 and files 2, 10 and 20 days old, **When** the person sets 3 days, **Then** the question says
   that 2 transcript files would be deleted, and agreeing deletes exactly those two.
2. **Given** the same files, **When** the person sets 3 days and declines, **Then** the retention stays 30 and all
   three files remain.
3. **Given** any transcript files, **When** the person sets 0 (off) and agrees, **Then** every transcript file the
   program wrote is deleted and the note says how many.
4. **Given** a shorter time that removes nothing, **When** the person sets it, **Then** no question is asked and the
   retention changes.
5. **Given** a longer time under a confirmed setting, **When** the person sets it, **Then** no question is asked and
   nothing is deleted.
6. **Given** a new time that deletes anything, **When** the question is shown, **Then** it also names the oldest and
   newest date of the entries that would go.

---

### User Story 3 - Nothing is passed over, nothing else is touched (Priority: P1)

A transcript file that cannot be deleted (for example it is read-only or in use) is named in the note, never skipped
silently. A transcript entry whose date cannot be read stays and is named, because its end date is unknown. Files in
the transcript folder that the program did not write, and anything outside that folder, are never deleted or changed.
Musical work (songs, projects, candidates, the transcripts kept with the song) is never touched.

**Why this priority**: Ledger AC-3 and AC-4; deletion must never lose the wrong data.

**Independent Test**: In the folder, plant a read-only expired transcript, a transcript with an unreadable date, a
`notes.json` that is not a transcript, a `.mid` file, and a file outside the folder. Run the expiry: the read-only file
and the undated transcript are named; every other planted file is byte-identical.

**Acceptance Scenarios**:

1. **Given** an expired transcript file that cannot be deleted, **When** expiry runs, **Then** the note names that
   file under "could not be read, deleted or shortened" and the result reports it as a failure.
2. **Given** a transcript entry with an unreadable date, **When** expiry runs with retention above 0, **Then** the
   entry stays and the note names its file as "kept: date not readable".
3. **Given** a `.json` file in the folder that is not a transcript written by the program, **When** expiry runs or all
   transcripts are deleted, **Then** the file stays byte-identical and is named as "not a studio transcript, left in
   place".
4. **Given** files with other extensions, sub-folders and links in the folder, **When** expiry runs, **Then** none of
   them is read, changed or deleted.

### User Story 4 - Files from before are never deleted without a word (Priority: P1)

The studio is updated. The settings hold the retention the person chose before, but nothing records that they agreed
to deletion under it, and older transcript files are still in the folder. At the first start the studio says how many
entries and files would go, with the oldest and newest date, and deletes only after the person says yes. No, or
closing the question, keeps every file, and the studio does not ask again until the person changes the setting.

**Why this priority**: The lead's ruling of 2026-12-22 after reader a44: deletion that the person never saw coming
loses what they may want to keep.

**Independent Test**: Retention 7 stored without a confirmation, entries 20, 10 and 1 day old. Start the studio and
answer the real Yes/No box: yes deletes the two old files; no and closing the box keep all three.

**Acceptance Scenarios**:

1. **Given** an unconfirmed retention 7 and entries 20, 10 and 1 day old, **When** the studio starts, **Then** nothing
   is deleted before the person answers, and the question names 2 entries in 2 files and the dates of the 20- and
   10-day-old entries.
2. **Given** that question, **When** the person says yes, **Then** exactly the two old files are deleted and the
   setting counts as confirmed; an entry that expires later under it goes without a question.
3. **Given** that question, **When** the person says no or closes it, **Then** all three files stay, the note says
   that 2 older transcript entries are kept because the person said no, a "Delete the kept transcripts" control is
   offered, and the hourly check asks nothing.
4. **Given** a no to that question, **When** the 1-day-old entry and an entry written after the no pass 7 days,
   **Then** both are deleted without a question, the two entries named in the question stay, and the note still counts
   2 kept entries, never 3.
5. **Given** a no to that question, **When** the person uses "Delete the kept transcripts", **Then** the two kept
   entries are deleted and the setting counts as confirmed.
6. **Given** a no to that question, **When** the person changes the setting, **Then** the question of FR-004 comes for
   the new setting.
7. **Given** a stored no whose time cannot be read, **When** the studio starts and the hourly check runs, **Then**
   nothing is deleted, nothing is asked, and the note says that the time of the earlier no cannot be read.

---

### User Story 5 - A setting that cannot be used deletes nothing (Priority: P1)

The settings file is damaged, written by a newer version, missing the retention, holds a value outside 0 to 365, or
cannot be read; or a second studio window changed the retention. Expiry never takes any of these as "off": it deletes
nothing, and the note says why, once. Each expiry reads the stored setting again, so a second window's change applies,
whether it made the time shorter or longer.

**Why this priority**: Reader a44, faults 1 and 2: the old reading turned each of these into 0, and 0 deletes every
transcript.

**Independent Test**: For each unreadable case, plant two transcript files and start the studio: both stay, no question
comes, and the note names the reason once. With two studio windows on one settings file, a shorter time set in one is
used by the other's next expiry, and so is a longer time.

**Acceptance Scenarios**:

1. **Given** settings with an unknown or missing version, a damaged, missing or out-of-range retention, or a file that
   cannot be read, **When** the studio starts and the hourly check runs, **Then** no transcript file is deleted, no
   question is asked, and the note says once that the stored retention cannot be used and nothing was deleted.
2. **Given** two studio windows at a confirmed 30 days, **When** one sets 3 days, **Then** the other's next expiry
   deletes entries older than 3 days.
3. **Given** two studio windows, **When** one sets 60 days, **Then** the other's next expiry keeps an entry 40 days old,
   and saving another preference in the other window keeps the stored 60 days.

### Edge Cases

- The transcript folder does not exist: expiry does nothing and reports nothing removed.
- Retention 0 (off) at start: under a confirmed 0, every transcript file the program wrote is deleted at start,
  including entries whose date cannot be read (the person turned transcripts off; nothing written by the program may
  stay). Under an unconfirmed 0, the person is asked first (FR-012).
- A 0 that was never really stored (a missing key, a damaged file, an unknown version) is not "off": nothing is
  deleted (FR-011).
- A question (FR-004 or FR-012) is open when the hourly check or a write comes: no second question and no deletion
  until it is answered.
- After a no, an entry that was younger than the retention at the time of the no, or written after it, is not held
  back: it expires as the setting says.
- The time of a stored no cannot be read: nothing is deleted (FR-012).
- A no under "off" (0 days): the question named every entry, so every entry stays, also an undated one and one dated
  in the future (written while the clock was ahead); "an entry dated in the future stays" and "under 0 every file goes"
  do not conflict here, because a no keeps them all until the person deletes them or changes the setting.
- An entry dated exactly at the cut-off is not named by the question and is not held back by a no.
- A damaged stored answer confirms nothing: the question comes again.
- An entry dated in the future stays (its end date has not passed).
- An entry exactly at the cut-off (now minus N days) stays; only entries older than the cut-off go.
- A `.json` file that cannot be read as JSON, or whose format or session does not match its name, is not a studio
  transcript: it stays and is named.
- A transcript file whose entries can be read but which cannot be rewritten after removing some entries is named
  under "could not be read, deleted or shortened"; its entries stay and are not counted as removed.
- A studio transcript with no entries left (or none at all) is deleted.
- A file that cannot be opened for reading is named under "could not be read, deleted or shortened" and left in place.
- The studio's write fails: the request result stands (MG-179 rule) and expiry still runs on the next write or check.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When the studio is created, and when its transcript folder is set to another folder, under a confirmed setting
  (FR-012) it MUST delete every transcript entry older than the retention (now minus N days) in its transcript folder; a file left without entries MUST be deleted.
- **FR-002**: While the studio is open it MUST run the same expiry after each transcript it writes and every 60
  minutes, with no action by the person. Each expiry and each write MUST first read the stored retention again
  (another studio window may have changed it); when it cannot be used, FR-011 applies. Under a confirmed setting
  (FR-012), expiry at start, after a write and on the timer MUST NOT ask first.
- **FR-003**: Retention 0 (off) MUST delete every transcript file the program wrote: when the person sets 0 and agrees
  (FR-004), and at start, after a write and on the timer under a confirmed 0. Under an unconfirmed 0 the person is
  asked first (FR-012). A 0 that is not really stored never deletes anything (FR-011).
- **FR-004**: Before a new retention deletes anything (a shorter time, 0, or any value while older files kept under an
  unconfirmed setting remain), the studio MUST tell the person how many transcript files it will delete whole, how many
  it will shorten, how many entries go and the oldest and newest date among them, and MUST delete them only after the
  person agrees; declining MUST keep the old retention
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
- **FR-008**: Expiry MUST NOT touch musical work: songs, projects, candidates or the transcripts kept with the song
  (MG-180 workspace transcripts).
- **FR-009**: Expiry MUST make no network connection and MUST NOT contact any provider.
- **FR-010**: Writing a transcript MUST NOT replace a file of the same name that is not a studio transcript; the
  write is refused and reported as "Transcript not written", and the file stays byte-identical.
- **FR-011**: Expiry MUST delete only when a retention is really stored: the settings file was read without error, a
  known version (1) is stored, and the retention holds a whole number of days from 0 to 365. In every other case (the
  file cannot be read, the version is missing or unknown, the retention is missing, damaged or out of range) expiry
  MUST delete nothing and MUST NOT ask; while transcript files exist the note MUST say that the stored retention cannot
  be used, why, and that nothing was deleted, once, however often the check runs. A transcript write is then refused
  and reported as "Transcript not written".
- **FR-012**: A setting is confirmed when the person set it in the studio, or said yes to the question below for it.
  Under a stored retention that is not confirmed (the first start after the update, or a value changed outside the
  studio), the studio MUST NOT delete any existing entry without asking: the question MUST name the number of entries
  and files and the oldest and newest entry date, and deletion MUST follow only a yes. No, or closing the question,
  MUST keep the entries the question named and MUST be remembered for that setting with its time (the moment the entries were
  counted for the question): the question MUST
  NOT come again for them until the person changes the setting. A no holds back only the entries the question named
  (those dated before the time of the no minus the retention; under "off", every entry, also an undated or a
  future-dated one); every newer entry, including one written after
  the no, MUST expire as the setting says, without a question. When the time of the no cannot be read, nothing MUST be
  deleted and the note MUST say so. While entries are held back, the note MUST say how many older entries are kept
  because the person said no (never counting an entry the person was not asked about) and the studio MUST offer a way
  to delete them, after which the setting counts as confirmed. Only entries that expire later under a confirmed setting
  go without a question.
- **FR-013**: Saving any other studio preference MUST keep the stored retention and the person's answers unchanged.

### Key Entities

- **Studio transcript file**: one session's redacted entries, written by the studio (MG-179), in the transcript folder.
- **Expiry result**: entries removed, files deleted, files shortened, and the named files that failed, were kept for an
  unreadable date, or were left in place as not studio transcripts.
- **Expiry preview**: the same counts for a proposed retention, and the oldest and newest date among the entries
  that would go, computed without deleting anything.
- **Stored retention**: the retention as stored with the studio preferences, with the reason when it cannot be used,
  and the setting the person confirmed or declined deletion for.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the planted folder, under a confirmed setting, 100% of entries older than the retention are gone after the studio opens, and 0
  entries within the retention are lost.
- **SC-002**: 100% of lowered-retention and switch-off changes that delete anything ask first with the exact file and
  entry counts later deleted; 0 files are deleted after a decline.
- **SC-003**: 100% of planted files that cannot be deleted, have an unreadable date or are not studio transcripts are
  named in the note; 0 of them are passed over.
- **SC-004**: 0 bytes change in any planted file that is not a studio transcript, inside or outside the folder.
- **SC-005**: In each of the 6 planted unreadable cases (unknown version, missing version, damaged value, out-of-range
  value, missing key, unreadable file), 0 transcript files are deleted and 0 questions are asked; the reason appears
  once in the note.
- **SC-006**: With two studio windows on one settings file, 100% of expiries in one window use the retention last
  stored by the other, for a shorter and a longer time.
- **SC-007**: At the first start with older files under an unconfirmed setting, 0 files are deleted before a yes; the
  question names the exact entry and file counts and the oldest and newest date; after no or closing, 0 of the named
  entries are deleted and 0 further questions come until the setting changes, while 100% of entries not named in the
  question expire on time; the kept count in the note equals the number of named entries.

## Assumptions

- "End date" of an entry is its write time plus the retention; an entry without a readable write time has no readable
  end date.
- A 60-minute check is enough for "while it runs": retention is counted in whole days.
- Retention 0 means the person turned transcripts off; then entries without a readable date go too (FR-003), because
  nothing written by the program may stay.
- The transcripts kept with each song in its workspace (MG-180) already expire by their own rule and are out of scope.
- The person's yes or no is kept with the studio preferences as the setting it applies to (a number of days), never
  with transcript content.
- Dates in the question are local calendar days (the person's time zone).
- Non-goals: secure erasure, encryption of these files, a list view of transcript files, changing what is written.
