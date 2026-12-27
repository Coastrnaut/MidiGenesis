# Feature Specification: Another song asks first when the song in the window is unsaved

**Feature Branch**: `fix/mg-4349-other-song-asks`

**Created**: 2026-12-23

**Status**: Draft

**Input**: MG-4349 another-song-asks-first (C:/GIT/MidiGenesis-tmp/alloc-after-q.md, from entry 118 of
C:/GIT/MidiGenesis-tmp/rechecks/round3-older-risk-1.md): "an unsaved song that isn't in a song folder is thrown away
without a question and without Undo by File > Open (.mgproj), a library entry, Start screen > recent song, File > New
song... and storing a new AI song. One door (Save / Discard / Cancel) for every way another song enters the window."

## Words

- **Unsaved song**: the song in the studio window has changes that are in no file, and it is not in a song folder. Such a
  song comes for example from Compose offline, Generate or an import. The window title shows a star, and the star decides:
  after Undo and Redo it is there even when the song is the saved one again, and the studio asks. The one exception is the
  empty song of FR-007, as long as nothing was changed, undone or redone since File > New.
- **Song folder**: a song that saves every finished change as a version by itself.
- **Another song enters the window**: the window shows a different song afterwards, because the person opened, created or
  stored one. A new result for the song in the window (Compose, Generate, an AI edit) is not another song in this sense;
  it stays one step of Undo, as today.
- **The question**: "The song has unsaved changes." with Save, Discard and Cancel.

## Clarifications

### Session 2026-12-23

Unattended run: each question was answered with the recommended default (lead standing rule); all are reversible.

- Q: What happens to the recovery journal of a song that the person discarded? → A: It is deleted once the other song is shown,
  as when the studio is closed with Discard, but only the journal this window wrote (FR-012). On a way that keeps the Undo
  history it stays.
- Q: Where does a new AI song go when the person cancels the question? → A: It stays complete in its new song folder, which was
  written before the question; the folder is named and listed with the recent songs (FR-010).
- Q: Does a library entry from an exported bundle ask, although Undo keeps the old song? → A: Yes, as Import MIDI does, with the
  words that Undo brings the song back (FR-001, FR-005).
- Q: What happens when the song changes while the question is open, for example because a Compose job ends? → A: The question is
  asked again for the song shown now; a change while a file is being chosen stops the way with the reason (FR-008).
- Q: Does File > New song... ask when it starts or when the song is made? → A: When Create song is pressed. Until then nothing is
  replaced, and Cancel keeps the typed text (FR-013).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Cancel keeps my song (Priority: P1)

A person composed a song offline and has not saved it. They open another song: by File > Open..., from the library, from
the recent songs on the start screen, with File > New song..., by applying an AI's new song, or with Open in the view that
asks for several songs. Today their song is gone at once. With this feature the studio asks first, and Cancel leaves
everything as it was.

**Why this priority**: today the whole song is lost without a word, and on all ways but the exported bundle Undo cannot bring it back.

**Independent Test**: for each way, start with an unsaved song, go the way, answer Cancel, and compare the song, its Undo
step, the star in the title and the recovery journal with the state before.

**Acceptance Scenarios**:

1. **Given** an unsaved song, **When** the person goes any of the ways to another song and answers Cancel (or presses
   Escape), **Then** the window still shows the same song, Undo and Redo give the same songs as before, the title still
   shows the star, the recovery journal is byte for byte the same, and the window says that nothing was opened.
2. **Given** a song without unsaved changes, **When** the person goes any of the ways, **Then** no question is asked and
   the other song is shown.

---

### User Story 2 - Save first, then go on (Priority: P1)

The person answers Save. The song is written to its file (or to a place the person chooses), and then the other song is
shown. When saving fails, nothing else happens.

**Why this priority**: Save is the default answer; if it lost the song after a failed write, the question would be a trap.

**Independent Test**: for each way, answer Save with a good place and read the file; answer Save with a place that cannot be
written, and with no place chosen, and compare with the state before.

**Acceptance Scenarios**:

1. **Given** an unsaved song, **When** the person presses Enter or answers Save and chooses a file, **Then** the file holds exactly the song
   that was shown, and the other song is shown.
2. **Given** an unsaved song, **When** the person answers Save and the file cannot be written or no file is chosen, **Then**
   the other song is not shown, the song, Undo, star and recovery journal are as before, and the window says that the song
   was not saved.

---

### User Story 3 - Discard tells the truth (Priority: P2)

The person answers Discard. Before they do, the question says whether Undo can bring the song back.

**Why this priority**: the present words promise Undo. For most of these ways that would be false.

**Independent Test**: for each way, read the words of the question, answer Discard, and try Undo.

**Acceptance Scenarios**:

1. **Given** an unsaved song and a way that ends its Undo history, **When** the question is asked, **Then** it says that
   Undo cannot bring the discarded changes back; after Discard the other song is shown and Undo does not give the old one.
2. **Given** an unsaved song and a way that keeps the Undo history (a library entry from an exported bundle, Import MIDI, a
   song text), **When** the question is asked, **Then** it says that Undo brings the song back; after Discard, Undo does.

---

### User Story 4 - A paid AI song is not lost by the question (Priority: P1)

An AI made a new song and the person applies it while an unsaved song is in the window. The AI's song is stored in its own
song folder before the question is asked. Cancel keeps the song in the window, and the AI's song can be opened later.

**Why this priority**: the person paid for the reply. A question that loses it on Cancel would replace one loss by another.

**Independent Test**: apply a mock AI song with an unsaved song in the window, answer Cancel, then open the new song from the
recent songs and compare it with the reply.

**Acceptance Scenarios**:

1. **Given** an unsaved song and a finished AI reply, **When** the person applies it and answers Cancel, or answers Save and
   saving fails, **Then** the AI's song is complete in a new song folder, the window names that folder, the recent songs list it, and opening it shows the song with
   the AI and its model named as author.
2. **Given** an unsaved song and a finished AI reply, **When** the song folder cannot be made or written, **Then** no question
   is asked, the song in the window is unchanged, and the reply stays available as it does today.

### Edge Cases

- The file to open is damaged or missing: no question; the song is unchanged and the reason is shown, as today.
- The folder to open cannot be opened after the person answered Discard: the song in the window is still there, unsaved, with
  its Undo history and journal.
- A Compose job ends while the question is open and puts its song in the window: the answer was about another song, so the
  question is asked again for the song shown now, and nothing is saved or discarded before that.
- The song changes while the file for Save is being chosen: nothing is saved or opened, the song shown now is still unsaved, and
  the window says why. The next way asks about that song.
- The song in the window has a file and unsaved changes: the same question; Save writes that file.
- The empty song of File > New after a saved song is not asked about; after Discard in File > New it is, because only Undo still
  holds the discarded song (FR-007).
- The file to open is the file the song is saved to by the answer Save: the song just saved is shown, not the version read before
  the question.
- The file to open can no longer be read after the question was answered: nothing is opened, the song in the window stays as it is
  (after Discard still unsaved, with its Undo history and journal), and the reason is shown.
- The song in the window is in a song folder: no question. Opening a project file adds it as a new version. Edits that still
  wait are stored first; if they cannot be stored, the project is not opened and the waiting edits still wait.
- The song in the window is in a song folder and the person chooses a recent song folder, New song... or a new AI song: refused as
  today, nothing changes. A recent project file is added as a new version, like any project file (FR-009).
- The person answers Cancel in File > New song...: no folder was made and the typed text is kept.
- After Discard, the recovery journal of the discarded song that this window wrote is deleted once the other song is shown, so
  the next start does not offer a song that the person discarded. A journal of another window is never touched.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The studio MUST ask the question before another song replaces an unsaved song, on each of these ways: File >
  Open... with a project file; a library entry (project file or exported bundle); Start screen > recent song (file or folder);
  File > New song...; applying a new AI song; Open in the view that asks for several songs. Import MIDI and song texts keep
  asking.
- **FR-002**: The question MUST be asked in one place that every way passes, so that a way added later that opens a project or a
  song folder asks without code of its own.
- **FR-003**: Cancel, Escape and closing the question MUST leave the song shown, its Undo and Redo steps, the star, its file
  path and the recovery journal as they were, and the window MUST say that nothing was opened. Import MIDI and song texts say, as
  before, that the import was cancelled and the song is unchanged.
- **FR-004**: Save MUST write the song shown before the other song is shown. When the song was not saved, the other song MUST
  NOT be shown, the state MUST be as for Cancel, and the window MUST say why it was not saved. Saving deletes this window's
  recovery journal, as every Save does.
- **FR-005**: The question MUST say whether Undo brings the song back after Discard, and this MUST be true for the way taken.
- **FR-006**: Save MUST be the default button and Escape MUST answer Cancel.
- **FR-007**: The studio MUST NOT ask when the song has no unsaved changes, when it is in a song folder, or when the project file or
  library entry to open cannot be read. A song folder is asked about before it is touched, so the question can come for a folder that
  then turns out to be damaged; the song in the window is not lost by that (Edge Cases). The empty song that File > New puts in place of
  a saved song has nothing to save, although it shows the star, and is not asked about until something is changed, undone or redone. When the song before it was discarded, only Undo
  still has that song and opening another ends Undo, so the studio asks.
- **FR-008**: When the song shown changes while the question or the choice of a file is open, the answer MUST NOT be used for the
  other song: the studio asks again, or stops with the reason.
- **FR-009**: For a song in a song folder (which is never asked about), edits that wait MUST be stored before a project file is added as a new version. If they
  cannot be stored, the project file MUST NOT be added or shown.
- **FR-010**: A new AI song MUST be complete in its own song folder before the question is asked. After Cancel or a failed Save it
  MUST stay there, the window MUST name the folder, and the recent songs MUST list it.
- **FR-011**: The author and model recorded for a stored AI song MUST be the same as before this feature.
- **FR-012**: After Discard on a way that ends the Undo history, the recovery journal that this window wrote MUST be deleted, but
  only after the other song is shown. A journal of another window MUST NOT be deleted.
- **FR-013**: Cancel in File > New song... MUST make no folder and keep the typed text.
- **FR-014**: The user guide MUST say what the question does and when Undo can bring the song back. The pages are the quickstart ("Where
  your song is", docs/guides/quickstart.md, which names File > Open... and the recent songs) and troubleshooting (the recovery journal of
  classic projects, docs/guides/troubleshooting.md, which must also say that Discard deletes this window's journal).

### Key Entities

- **Unsaved song**: song, Undo and Redo steps, file path (may be empty), star, recovery journal of this window.
- **The answer**: Save, Discard or Cancel, given for exactly the song shown when the question was asked.

## Success Criteria *(mandatory)*

- **SC-001**: On 8 of 8 ways, Cancel leaves the song, its Undo step, the star and the recovery journal unchanged. Before this
  feature it was 0 of 8.
- **SC-002**: On 8 of 8 ways, Save leaves a file with exactly the song that was shown; a failed Save shows the other song on 0 of
  8 ways.
- **SC-003**: On 8 of 8 ways, what the question says about Undo agrees with what Undo does after Discard.
- **SC-004**: After Cancel, a new AI song can be opened from the recent songs with every note of the reply.
- **SC-005**: With a song without unsaved changes, the number of questions on all ways is 0.
- **SC-006**: Every way of FR-001 asks once with an unsaved song, and a way that only opens a project or a song folder, with no
  question of its own, asks too; the pages of FR-014 name the question.

## Assumptions

- File > New (an empty song) has its own question since MG-1672 with true words; it is not changed here.
- Compose, Generate and AI edits replace the song shown as one Undo step and do not ask, as today.
- Nothing is sent to an AI by this feature: no request, no resend, no switch of provider. The question holds no song text.
- MG-4259 and MG-4265 (edits that a song folder refuses), MG-4355 (journals kept beside the first one) and MG-4431 (saving a new
  AI song while a song folder is open) are other ids and are not built here.
- MG-4350 asks its recovery question only after this one; MG-4399 keeps the composer session's unsaved answers when another song
  is opened.
- MG-4049 changes how the start screen opens a song folder; both changes must be able to live together.
