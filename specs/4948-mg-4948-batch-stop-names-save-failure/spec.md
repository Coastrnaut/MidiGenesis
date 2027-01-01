# Feature Specification: A batch record that wasn't saved is named and saved later

**Feature Branch**: `feat/mg-4948-batch-record-not-saved`

**Created**: 2026-12-26

**Status**: Draft

**Input**: MG-4948 (MONEY, value 3; split from MG-4667): Stop on a batch doesn't hide that its record couldn't be saved.

## Words

- **Batch**: requests that the provider window sends together. The provider answers later.
- **Batch record**: one file per batch in the folder `batches` of the song. It says whether the batch is open, finished, stopped, refused or uncertain, and never holds text of a request or an answer.
- **Unsaved record**: a batch record whose newest state couldn't be written. The file still holds an older state, or is gone.
- **Closed batch**: a batch that was stopped, or whose results were read.

**The gap today** (read in the code): when the record of a stopped batch can't be written, the window says only "was stopped". The program that stops the batch notes the failure, but the window drops the note. The same happens after "Get the batch results". The program then forgets the record. The file goes on saying that the batch is open. After a restart it counts against the limits again and is shown as open.

## Clarifications

### Session 2026-12-26

Autonomous run: each answer is the writer's careful default, not an answer of the owner.

- Q: What is "the next save"? → A: The next time the open song changes or is saved, a batch button is used, another song is opened, or the window closes. Each of them tries every unsaved record once.
- Q: May a new batch be sent while a record is unsaved? → A: No. If records can't be written, a new paid batch could be lost as well.
- Q: What if the file was deleted, but the song folder is there? → A: The record is written as a new file. It is the record of a paid batch.
- Q: What if the song folder itself is gone? → A: It isn't made again. The record stays unsaved and is named.
- Q: Is a record included that couldn't be updated just after sending? → A: Yes. It holds the provider's name for the batch. Without it, the results can't be read after a restart.

### Session 2026-12-31

- Q: Can a "submitted" that is written late replace the "finished" of another window (the lead's question)? → A: It could: writing can report a failure although the file was replaced; another window then reads the results, and the late try would open the batch again. FR-010 forbids it.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The person learns that the record is missing (Priority: P1)

A person stops an open batch while the song's folder can't be written. The window says that the batch was stopped, that its record could not be saved, and which file it is.

**Why this priority**: today the person believes that all is recorded, and sees the batch as open after a restart.

**Independent Test**: stop a batch while writing the record fails, and read the window's text.

**Acceptance Scenarios**:

1. **Given** an open batch and a record that can't be written, **When** the person presses Stop, **Then** the window says that the batch was stopped, names the record's file, and says that it is tried again at the next save.
2. **Given** the same, **When** the person asks for the results of a finished batch, **Then** the results are shown and the same sentence follows.
3. **Given** an unsaved record, **When** the person asks for a new batch offer, **Then** the record is tried once more; if that fails, there is no offer, the window says why, and nothing is sent.

---

### User Story 2 - The record is saved later (Priority: P1)

The folder can be written again. The record is saved without any action for the batch.

**Why this priority**: without it, the batch counts against the limits again after the next start.

**Independent Test**: let writing fail once, make it work, change the song, and read the file.

**Acceptance Scenarios**:

1. **Given** an unsaved record and a folder that can be written again, **When** the song changes or is saved, **Then** the record holds the batch's newest state, the window no longer names it, and a new batch can be offered.
2. **Given** an unsaved record, **When** the program is closed before the record could be saved, **Then** after the next start the batch is shown as its file says: as open, or as uncertain. It is not sent again.
3. **Given** a record file that was deleted while its song folder is there, **When** the batch is stopped, **Then** the record is written as a new file.

---

### Edge Cases

- Two records are unsaved: both are tried each time. One that can be saved is saved, even when the other fails.
- A batch was sent, its record couldn't be updated, and then it is stopped: only the newest state is kept and written.
- A request to the provider is running: unsaved records are tried after it, not beside it.
- Another song is open: the record goes to the song that the batch belongs to.
- The song is open for reading only, or its folder is gone: the record stays unsaved and is named. No folder is made.
- The song folder never comes back: no new batch is offered until MidiGenesis is started again. After that nothing is blocked, because the record went with the song folder. The privacy guide says so.
- A record of an earlier session that becomes uncertain at the start and can't be written: unchanged. The next start comes to the same answer, so nothing is lost and nothing is blocked.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When the record of a stopped batch can't be written, the window MUST say that the batch was stopped, that its record could not be saved, which file it is, and that it is tried again at the next save.
- **FR-002**: When the record of a batch whose results were read can't be written, the window MUST show the results and say the same about the record.
- **FR-003**: The newest state of every unsaved record MUST be kept while the program runs. It MUST be tried again at each next save: when the song changes or is saved, when an offer is asked for, when a batch is sent, collected or stopped, when another song is opened, and when the window closes.
- **FR-004**: While a record is unsaved, the window MUST go on naming it, and there MUST be no batch offer and no sent batch. The refusal MUST give the reason and say that nothing was sent.
- **FR-005**: Trying a record again MUST NOT contact the provider, send a batch, or book any amount a second time.
- **FR-006**: Stop MUST still ask the provider to stop the batch when the record can't be written.
- **FR-007**: A record MUST be written only in the folder of the song that it belongs to. A record file that is gone MUST be written as a new file when the song folder is there. A missing song folder MUST NOT be made.
- **FR-008**: The bytes of a record that is saved later MUST be the same as if it had been saved at once. When every record can be written, texts and records MUST be as before.
- **FR-009**: The privacy guide MUST say what happens when a batch record can't be saved.
- **FR-010**: A state written late MUST NOT replace a closed record (finished, cancelled or refused) with an open one (saved, submitted or uncertain). The closed record stays and counts as the newest state.

### Key Entities

- **Batch record**: unchanged; see MG-3802 and MG-3847.
- **Unsaved record**: the newest state of a batch record, kept in memory only until it is written.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In every tested case with a failing write, the window names the unsaved record (today 0 cases).
- **SC-002**: After the folder can be written again, 1 change of the song is enough to save every unsaved record.
- **SC-003**: 0 batches are sent while a record is unsaved, and 0 batches are sent again after a restart.
- **SC-004**: Each request of a batch is booked exactly once, however often its record is tried.

## Assumptions

- Only the provider window sends batches through this route. A song batch of the command line has its own records and isn't changed.
- The record says nothing about the answer's text. An answer that was shown but not stored is outside this feature.
- Two windows that close the same batch at once are outside this feature: both write a closed state, and the later one stays.
- Tests use a stand-in for the provider and temporary folders.
