# Feature Specification: Adding a song to an album keeps the planned key, tempo and energy (MG-4154)

**Feature Branch**: `fix/album-job-faults` (spec directory `4154-mg-4154-album-keeps-planned-values`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-4154 (predecessor MG-3824; research RP-220, RP-543, RP-213). Ledger scope: "add-track overwrites the planned
values with those of the song (album_store.cpp:190-192), so the album record cannot show that a song missed its plan:
planned 110 BPM, arrived with 114, shown as declared 114. The test of MG-3824 never adds a song through the store."
Acceptance (ledger):

- AC-1: planned and real values are both stored and shown; the planted cases of research go through add-track and the
  wrong tempo and the wrong key are named [planted: today's overwrite].
- AC-2: albums stored before open as they are, and their planned value is called unknown where it was overwritten.
- AC-3: the help of album stage says that the real key is the KEY line of the song, not a key read from its notes.
- AC-4: near MG-4117: planned value, song version and real value appear together.

**Fault re-read on fb5dd0b012 (batch P)**: still present. `AlbumService::addTrack` (src/workspace/album_store.cpp:186-192)
copies the song's key, tempo and energy over a planned slot that has no song yet; `cmdAlbumAddTrack`
(src/cli/studio/studio_album_export.cpp:952-976) reads those from the song's KEY and first TEMPO line.

## Clarifications

### Session 2026-12-22 (autonomous, reversible defaults)

- Q: Where are the song's values kept, and does an album stored before change its bytes? → A: In the album track as one
  optional field "song" (key, tempo, energy), written only when known, the same way MG-3826 added its optional slot
  fields under mg.album/1. An album without it keeps its canonical bytes and hash. This is album JSON, not MGL: no MGL
  schema or grammar change.
- Q: When is a key or tempo "named" as a difference? → A: Tempo: when the whole-number BPM differs at all (the planted
  case is 4 BPM). Key: when the two keys are not the same album key (same tonic and mode, spelling ignored). Energy is
  never named (it is an estimate).
- Q: Which ids do the planted cases use when their songs are added? → A: The id is the song file's name before the first
  "-" (two-4-bpm-fast.mgl is track two), so a case's songs land in their planned slots whatever their order; order is
  MG-3824's measure A1, not this one. Only FX-A2-F (tempo of two) and FX-A3-F (key of two) name a difference.
- Q: Where do plan, song version and song value appear together (AC-4)? → A: In a new "plan" list beside the record in
  the output of `studio album stage` (JSON and text), one entry per track; the record mg.album.stage/2 itself is not
  changed (MG-4117 owns record versions). The add-track result carries the same entry for the track it added.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See that a song missed its plan (Priority: P1)

A musician plans an album: track "two" in G major at 110 BPM. They add a song made at 114 BPM. The album keeps 110 as
the plan, stores 114 as the song's value, and the add-track result says: tempo 114, planned 110.

**Independent Test**: the planted album of tests/fixtures/album_stage/planted with each of its 14 cases added through
`studio album add-track`.

**Acceptance Scenarios**:

1. **Given** the planted album and case FX-A2-F (song two 4 BPM too fast), **When** its songs are added through
   add-track, **Then** the album keeps 110 as track two's planned tempo, stores 114 as its song tempo, and the add-track
   result for two names the tempo (planned 110, song 114).
2. **Given** case FX-A3-F (song two a whole tone higher), **Then** the key is named (planned G major, song A major).
3. **Given** a pass case (FX-A1-P, FX-A2-P, ...), **Then** no difference is named for any song.
4. **Given** a planted store that still overwrites the plan, **Then** the test's check finds no named difference in
   FX-A2-F and rejects it.

### User Story 2 - Albums stored before still open (Priority: P1)

**Independent Test**: an album stored in today's form (a track with a song and no stored song values).

**Acceptance Scenarios**:

1. **Given** such an album, **When** it is read, **Then** it opens with the same bytes and the same hash.
2. **Given** such a track, **When** its plan is shown, **Then** the planned value is "unknown" (the stored value may be
   the song's, written over the plan before this change) and the stored values are shown as the song's.
3. **Given** a planned track without a song yet, **Then** its planned values are shown as they are (nothing was
   overwritten).

### User Story 3 - The help says where the real key comes from (Priority: P2)

**Acceptance Scenarios**:

1. **Given** `studio album stage --help` (and its catalog entry), **Then** it says that a song's real key is the KEY
   line of the song (its declared key), not a key read from its notes.
2. **Given** a planted help text without that sentence, **Then** the test rejects it.

### User Story 4 - Plan, song version and song value together (Priority: P2)

**Acceptance Scenarios**:

1. **Given** an album with songs, **When** the musician runs `studio album stage`, **Then** next to the record the
   output has one plan line per track with the planned key, tempo and energy, the song version (revision) the values
   were read from, and the song's key, tempo and energy, and names every key or tempo that differs.
2. **Given** the add-track result, **Then** it also shows planned values, song values and the new song version together.
3. **Given** a planted output with the song version left out, **Then** the test rejects it.

### Edge Cases

- A song whose key or tempo an album cannot hold (a plan in E_HARMONIC_MINOR, a TEMPO of 320; an album holds nine modes
  and 20..300 BPM; research reading 2, 2026-12-22): `studio auto album` stores no song values for that track and
  finishes as before, saying so once for that track (result.album.notes and a warning); no value is rounded or replaced.
  Lists and `album stage` then read that track's song values from the song and show the stored values as its plan.
- A song without a plan in a planned slot is read with the key its score declares, then its stored song key, then the
  track's key; that last one is marked `key_source: planned` when a plan is there, so `album order`, `album arc` and
  `album sequence` never call the planned key measured. Older albums and readings keep their bytes (the field is written
  only then).
- Named change (lead 2026-12-22): an auto-album plan without KEY whose score declares no key now reads as
  `key_source: planned` in `album order`, `album arc` and `album sequence` (before: the planned key passed as measured).
  This is the one existing case whose readings gain a field; cli.album_song_values_hold covers it. `album stage`, the window and
  `album show` give such a track its plan and no song values, and say that the song declares no key (song_note).
- C major set by hand in a song whose plan has no KEY can't be told from the default: such a song counts as one that
  declares no key, and the track keeps its planned key.
- A track that is new to the album (no planned slot before): its planned values are the song's (there was no plan);
  the song values are stored too, so later views do not call the plan unknown.
- Energy: the song's energy is an estimate from its plan (sections without ENERGY count 0.5); it is stored and shown
  but never named as a difference.
- Tempo: the song's tempo is its first TEMPO line; a later tempo change is not compared here (the stage record shows the
  end tempo).
- A track whose slot already holds a song is refused as today; nothing is stored.
- An album whose songs did not come through add-track: `studio auto album` stores the song's own values beside the plan
  in the same way (research reading b, 2026-12-22). An album stored before this change (a song, no stored song values):
  the window and `midigenesis_ws album show` read the values from the song and call the plan unknown; when the song cannot
  be read they show the stored values as planned. A plan is never shown as the song's value.
- The window and `midigenesis_ws album show` list each track with the song's values and, when they differ, the planned
  values and what differs; `midigenesis_ws album add-track` and the window's message after adding name the plan entry.
- The song changes after add-track (a newer version on its branch): the stored song values and their version stay as
  read; `studio album stage` also shows the branch's current version, so a reader sees that the values are older.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001** (AC-1): Adding a song to a planned slot MUST keep the slot's planned key, tempo and energy and MUST store
  the song's key, tempo and energy beside them, in the track's optional "song" field.
- **FR-002** (AC-1): Adding a song to a new slot MUST store the song's values both as planned and as the song's.
- **FR-003** (AC-1): The add-track result MUST name each of key and tempo where the song differs from the plan, with
  both values; tempo differs when the whole-number BPM differs, key when the two are not the same album key; energy is
  shown, never named.
- **FR-004** (AC-2): An album stored without song values MUST open with unchanged bytes and hash; for a track that has a
  song but no stored song values, the planned value MUST be shown as unknown and the stored values as the song's.
- **FR-005** (AC-3): The help of `studio album stage` MUST say that a song's real key is its KEY line, not a key read
  from its notes.
- **FR-006** (AC-4): `studio album stage` MUST show, in a "plan" list beside the record, per track the planned values
  (or unknown), the song version and the song values together; the stage record itself (mg.album.stage/2) is unchanged
  (MG-4117 owns record versions).
- **FR-007**: Each acceptance test MUST reject its planted fault (AC-1 today's overwrite; AC-2 a planned value claimed
  for an old filled track; AC-3 the help without the sentence; AC-4 the output without the song version).
- **FR-008**: Tests run offline on synthetic fixtures; no provider is involved.

### Key Entities

- **Planned values**: key, tempo, energy of a slot as the album plan says.
- **Song values**: read when the song was added and stored only from this change on. From an MGL plan (`--mgl`, or
  a song file with an attached plan): key = its KEY line, tempo = its first TEMPO line, energy = plan estimate. From a
  song file without a plan (`--song` .mgproj or .mid): key = the song's declared key, tempo = its tempo at the start,
  energy 0.5.
- **Plan line**: track id, planned values or "unknown", song version, song values, named differences.

## Success Criteria *(mandatory)*

- **SC-001**: In 14 of 14 planted cases the named differences equal the expected ones: FX-A2-F names the tempo of
  two, FX-A3-F names the key of two, and the other 12 cases name none.
- **SC-002**: An album stored before opens byte for byte; 100% of its tracks with songs show planned "unknown".
- **SC-003**: The four planted faults are rejected (4 of 4).

## Assumptions

- "Shown" means the add-track result and the `studio album stage` output (JSON and text); no new command.
- The song values are those add-track already reads today (KEY line, first TEMPO line, plan energy).
- The stage record format is not changed here; MG-4117 adds versions and bibles to its receipts.
- Song kinds covered: every song added through the album store, i.e. MGL plans and song files from `studio album
  add-track`, the workspace CLI's album add and the studio window's album panel (all call the same store function).
  Albums created whole with `studio album create --file` are planned values only and are not changed.
