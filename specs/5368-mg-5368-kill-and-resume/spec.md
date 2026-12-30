# Feature Specification: A run of all entries can be stopped at every point and resumed

**Feature Branch**: `feat/mg-5368-kill-and-resume` (built on MG-5367)
**Feature id**: MG-5368 (ruling 565; a test for the resume of MG-789, MG-950 and MG-971)
**Created**: 2026-12-30
**Status**: Draft
**Input**: Register again a test that stops a run of all entries at every point, between two journal records and inside one, and
resumes it. It checks that nothing is lost and that nothing runs twice. It replaces what was taken out of the tests on
2026-12-15 and needs no window program.

## Words

- **Run**: one `mg_evidence run-all`, with its folder, its journal and one folder per entry.
- **Entry**: one experiment of the run. It counts as **finished** when the journal holds its whole "done" record, with the right checksum.
- **Stage**: the plan, each entry, the summary, the bundle.
- **Point**: a moment that the program names itself: before each journal record, inside each file that is written in one
  step, and while the bundle is packed.
- **Torn record**: the journal's last record, of which only a part was written.
- **Stand-in entry**: a small made-up program that takes an entry's place. It writes the same made-up result every time and
  notes each of its starts outside the run folder.

## Clarifications

### Session 2026-12-30 (nobody was asked: recorded defaults, each reversible)

- Q: Real entries or stand-ins? → A: Stand-ins. What is tested is the run's own book-keeping. The old tests ran real analyses:
  60 stops took about 8 x 130 s, and that is why they left the gate. A stand-in also counts its starts, which the old tests couldn't.
- Q: A selection of points, as before, or all? → A: All. With two short entries there are few enough.
- Q: What counts as "run twice"? → A: A finished entry that is started again. An entry without a whole "done" record must
  run again: its result isn't proven.
- Q: One test or several? → A: Three, so that each stays short and they can run side by side: between records, inside a
  record, inside a file or an entry.
- Q: What must happen after a stop before the plan is written? → A: The resume is refused and changes nothing, as MG-4536
  decided: without plan.json it can't know the run's choice. No entry has started by then, so nothing is lost.
- Q: What happens to the old test sources that nothing uses any more? → A: They stay for now. Deleting them is a separate,
  reported clean-up.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A run stopped between two records goes on where it stopped (Priority: P1)

A power cut ends a run of record that has worked for hours. The operator resumes it. Every entry that had finished must stay as
it is, and only the rest may run. Whoever changes the resume must learn at once when that is no longer so.

**Why this priority**: a second start of a finished entry costs time, and with a paid entry money. A lost one is lost evidence.

**Independent Test**: stop a made-up run before each of its journal records in turn, resume each, compare with a run that was
never stopped.

**Acceptance Scenarios**:

1. **Given** a run whose plan is written and that is stopped right before any of its journal records, **When** it is resumed,
   **Then** it ends complete with the same content as a run that was never stopped.
2. **Given** the same, **When** it is resumed, **Then** each entry that had finished isn't started again and all its files are
   unchanged, and every other entry is started exactly once by the resume.
3. **Given** a stopped run in which a file of a finished entry was changed afterwards, **When** it is resumed, **Then** that entry
   is started again, the resume says which file was the reason, and the content is right again.
4. **Given** a run that is stopped before its plan is written, **When** it is resumed, **Then** the resume is refused, no file
   changes and no entry has been started.

---

### User Story 2 - A record that was cut off is not believed (Priority: P1)

The computer stops while a record is being written, so half of it is in the journal.

**Why this priority**: a half record that counts would make an unproven result part of the evidence.

**Independent Test**: as story 1, with the first half of the next record added to the journal of each stopped run.

**Acceptance Scenarios**:

1. **Given** a run whose plan is written and that is stopped inside any of its journal records, **When** it is resumed, **Then** the half
   record is left out and named in the resume's own record and in the run's log, its stage runs again, and scenario 1 and 2 of story 1 hold.
2. **Given** a stopped run whose last record is whole but has a wrong checksum, **When** it is resumed, **Then** the outcome is the same.

---

### User Story 3 - A file or an entry that was cut off leaves nothing behind (Priority: P2)

The run stops while it writes a file, packs the bundle, or while an entry is working.

**Why this priority**: the same loss, but the program protects these places in another way.

**Independent Test**: stop the made-up run at each file that is written in one step, while packing, and while its second entry works.

**Acceptance Scenarios**:

1. **Given** a run stopped while it writes a file, **When** the folder is looked at, **Then** that file is absent or complete; **and
   when** it is resumed, **Then** the leftover is removed and named, and scenario 1 and 2 of story 1 hold.
2. **Given** a run stopped while an entry works, **When** it is resumed, **Then** that entry's half-made folder is removed and named,
   and the entry runs again from the start.
3. **Given** a resume that is itself stopped while it repairs the journal, **When** the run is resumed again, **Then** scenario 1 and
   2 of story 1 hold.

### Edge Cases

- **Before the first record**: the journal is empty and there is no plan: story 1, scenario 4.
- **After the last record**: the run had finished; that isn't a stop.
- **A new kind of point**: when the program gets a new point, the tests cover it without being changed. A journal record that is
  written without a point before it makes them fail, and so does a point that is gone.
- **A damaged record in the middle**: not part of this; `evidence.r7_run_all` covers it.
- **The kill itself fails or comes too late**: the test fails and says so; it isn't counted as a stop.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The tests MUST take the list of points from an uninterrupted run and stop one run at each of them, with none left
  out. The run and everything it started are ended by force.
- **FR-002**: The tests MUST fail when the list lacks the start or the end of a stage or one of the seven other points of the data
  model (more are allowed), or when the journal holds more
  records than there are points before a record.
- **FR-003**: After each stop and resume the run MUST be complete and have the content root of the uninterrupted run. When
  the plan wasn't written yet, the resume MUST be refused instead, with every file unchanged and no entry started.
- **FR-004**: For each entry the tests MUST count the starts. After the resume there are as many as before it when the entry
  had finished, and exactly one more when it hadn't.
- **FR-005**: Every file of a finished entry MUST be the same before and after the resume, with none added or removed, and the
  resume's record MUST list exactly the finished stages as taken over.
- **FR-006**: For each journal record there MUST be a second case with the first half of that record at the journal's end. It is
  named as torn and never counts. Inside the first record there is no plan yet: the resume is refused (FR-003) and names nothing.
  One more case has a last record that is whole but has a wrong checksum: it doesn't count either, and the reason is named.
- **FR-007**: After a stop inside a file the target MUST be absent or complete, and no temporary file may be left after the resume.
- **FR-008**: The count of starts MUST be shown to work by a case in which a second start is right (story 1, scenario 3).
- **FR-009**: The tests MUST need no window program, no Python, no provider, no key and no network, and touch only their own
  temporary folder.
- **FR-010**: The tests MUST be part of the gate within these limits (ruling 567): the one between records stays up to 120 s, as a named
  exception, because it guards against lost work; each of the other two stays while it takes under 30 s. One that takes longer is
  taken out of the gate's list by name, and its log is then named for each release.

### Key Entities

- **Point list**, **stand-in entry**, **list of starts**: see Words.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the points that the program names are stopped at and resumed. Every resume ends with the content of
  an uninterrupted run, or, before the plan is written, in a refusal that changes nothing.
- **SC-002**: 100% of the journal records are also cut in half once, with the same result.
- **SC-003**: No finished entry is started again in any of these cases, and none of its files changes.
- **SC-004**: In the gate the test between records takes at most 120 s, and each of the other two under 30 s.

## Assumptions

- This feature changes no program. If a test fails on today's program, that is a finding for the lead and gets a repair of its own.
- The points are those that the program names. A stop between two of them leaves the same files as one at the next point, except
  inside a record (story 2), a file and an entry (story 3), which have their own cases.
- The file system keeps what was written before the stop. Data that is lost in the disk's own memory isn't covered.
- A finished file that the run doesn't write in one step, such as the log, has no point.
- The run uses development programs. A registered run has the same journal and the same resume; MG-5366 and MG-5367 cover the difference.
- The tests start no Python, but CMake registers them only where it finds Python, and making the root needs git. Without Python
  they are missing without a word; so a log counts only when it shows all three names.
- A resume has one more point, inside its own record (resume.json). It isn't stopped at: the file only reports, and a second resume
  writes it again.
- One entry at a time. Several at once (`--jobs`) aren't covered, as before.
- Only the test programs are new, so no text that a person sees changes.
