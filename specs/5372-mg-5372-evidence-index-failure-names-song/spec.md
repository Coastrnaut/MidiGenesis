# Feature Specification: A song that can't be entered in the index ends the run and is named

**Feature Branch**: `feat/mg-5371-5375`

**Created**: 2026-12-30

**Status**: Draft

**Input**: MG-5372: "When the row of a kept song can't be written to songs/index.csv, the run ends with an error that names the song, in `mg_evidence run` and in `real_validation`." Every song that a run makes is kept
as a file and listed with its sha256 in the run's songs index. Today `mg_evidence` doesn't look whether the row was written, so on a full disk a run ends as finished with a song that nobody finds in the index.
`real_validation` stops, but names only the index file. Two sentences of MG-3154 (research, 2026-12-25) moved here, because MG-3154 changes no program.

## Clarifications

### Session 2026-12-30

Answered by the building agent with the default that is easiest to change back; no person was asked.

- Q: How does an evidence run end, as a refusal or as a technical failure? → A: As a technical failure (not run, exit 5), the way a missing key of a studio answer already ends it. An analysis can't catch it by accident.
- Q: Does the run go on with the other songs and report all of them at the end? → A: No. It ends at the first one. A disk that is full stays full, and the first name is enough to look.
- Q: Is the cut-off row taken out again? → A: No. Nothing of a run's folder is rewritten. The run is not run, so nobody reads its index as complete.
- Q: Which name does the message give when plan and project belong to the song? → A: The first file that is concerned, by its place in the songs folder, as in the index: the song file when its row is missing. When the song is listed or kept and only a
  file beside it (its plan, project or records) couldn't be copied or listed, that file is named, as "file" instead of "song".
- Q: Does `real_validation` mark the song as kept in its result when only the row is missing? → A: No, `song_kept` stays false as today. The message says that the file is there.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - An evidence run says which song isn't listed (Priority: P1)

A person runs an entry with `mg_evidence run`. The disk is full, or the index can't be opened, when a song is to be listed. The run ends and says which song is kept but not listed.

**Why this priority**: today nobody is told, and the run counts as finished.

**Independent Test**: run an entry whose analysis keeps one song while the index can't be opened.

**Acceptance Scenarios**:

1. **Given** an entry whose analysis keeps a song itself, **When** the row can't be written, **Then** the run ends as not run with exit 5, and the reason names the index and the song.
2. **Given** an entry whose studio call makes a song that the run keeps, **When** the row can't be written, **Then** the same.
3. **Given** either case, **When** the run has ended, **Then** the song file is still in its place with its bytes, and the run's record counts only listed songs.

---

### User Story 2 - A real-model run names the song too (Priority: P1)

A person runs `real_validation`. The row of a song can't be written. The run stops as today, and now also says which song is concerned.

**Why this priority**: the song was made with a paid answer; the person needs to find it.

**Independent Test**: plant a full disk at the index in a run with the mock provider and read the messages and the song folder.

**Acceptance Scenarios**:

1. **Given** a run with one song, **When** its row can't be written, **Then** the message and the last line name `index.csv` and the song, the exit code is 3 and no request is sent after that.
2. **Given** the index can't even be opened, **When** the song is to be kept, **Then** the song file is written all the same and named.
3. **Given** the row of the records file beside a song can't be written, **When** the run ends, **Then** the message names that file.

---

### User Story 3 - Two real-model runs of the same second have two folders (Priority: P2)

**Why this priority**: rare, but then two runs mix their songs in one folder and one index.

**Independent Test**: let many starts of the same second take their folder at the same moment and count the folders.

**Acceptance Scenarios**:

1. **Given** two runs of one experiment that started in the same second, **When** both take their songs folder at the same moment, **Then** they have two folders; the second name ends in `-2`.
2. **Given** the folders above the run folder aren't there yet, **When** two runs make them at the same moment, **Then** both runs get a folder.
3. **Given** a folder of that name is there already, **When** a run takes its folder, **Then** the folder there stays as it is and the run gets the next number.

### Edge Cases

- The song itself can't be copied in `mg_evidence run`: the run ends in the same way and says that the song isn't kept. Today this is silent too.
- The disk fills in the middle of a row: the cut-off row stays; the run ends and names the song.
- Several files belong to one song (plan, project): their rows are written in one piece, and the message names the song file, not each of them. When only a file beside the song can't be copied or listed, the message names that file.
- The songs folder can't be made at all: `real_validation` says so and names the song that isn't kept. No endless search for a free number.
- A file outside the run folder never stands in a message or record with its full path: the song is named by its place in the songs folder.
- A run without such a failure: the same files with the same bytes and the same messages as before.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `mg_evidence run` MUST check that the rows of a kept song were written. When not, the run MUST end as not run with exit 5 and a reason that names the index and the song.
- **FR-002**: FR-001 MUST hold for a song that the analysis keeps itself and for one that a studio call of the run made.
- **FR-003**: When the song file itself can't be copied, `mg_evidence run` MUST end in the same way and say that the song isn't kept. When a file beside the song (its plan or project) can't be copied, the run MUST end
  in the same way and name that file; the song stays kept and listed.
- **FR-004**: `real_validation` MUST name the song, or the file beside it whose row is missing, in the message at the failure and in the last line of the run, beside the name of the file that couldn't be written. Exit code 3 and "nothing more is sent" stay.
- **FR-005**: A song file that was written MUST stay. `real_validation` MUST write the song files before it opens the index, so a closed index doesn't cost the song.
- **FR-006**: `real_validation` MUST make its run folder in one step that fails when the folder is there, and take the next number then. When the folder can't be made for another reason, it MUST stop with a message.
- **FR-007**: The record of an evidence run MUST count only songs whose row was written.
- **FR-008**: Without a failure, every file, message and exit code of both programs MUST stay as before. The feature sends nothing and changes no file of an earlier run.

### Key Entities

- **Song name in a message**: the arm and the file name, as in the first column of the index, for example `A/u1_s7.mid`.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 100% of the tested failures at the index the run doesn't end as finished, and its last message names the song.
- **SC-002**: In each of these cases the song file is there with the bytes of a run without the failure.
- **SC-003**: In 50 rounds with 8 starts of the same second each, and in 200 rounds with 2 starts while none of the folders above exists yet, every start has a folder of its own.
- **SC-004**: The existing checks of both programs' kept songs pass unchanged.

## Assumptions

- The same-second folder of `mg_evidence run` belongs to MG-2110 AC-3 and isn't part of this feature.
- The other records of `mg_evidence run` (attempts and recorded answers) are appended without a check as well. That is a separate fault and is reported, not mended here.
- `real_validation` is a test tool of the repository; its runs with a paid provider aren't used in any test here.
- The new words wait for the owner's yes before the feature joins.
