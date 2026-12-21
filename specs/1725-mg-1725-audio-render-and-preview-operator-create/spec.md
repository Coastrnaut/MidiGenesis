# Feature Specification: Studio export renders the audio of a given revision

**Feature Branch**: `feat/g-audio-export`

**Created**: 2026-12-20

**Status**: Draft

**Input**: MG-1725 (CAP-0266 AC-1): "render revision audio headless: studio command renders audio of a given revision.
Test backlog.cap_0266.ac01_render_revision_audio_headless [fail: command always renders the head revision]".

## Clarifications

### Session 2026-12-20

- Q: Is the audio a new command or a format of the export that already picks versions? → A: A format, `studio export --format wav`; version choice, refusals and manifest are then the ones that exist.
- Q: Can the operator choose a SoundFont here? → A: No; the built-in instrument set only, and the result names it. A SoundFont render needs an approval that belongs to the machine, not to the version.
- Q: What happens with options of other formats? → A: They are refused as for the other formats that cannot use them; none is ignored.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Hear an earlier version without the studio window (Priority: P1)

An operator keeps several versions of a song. They want the sound of one named version, not of the newest one, from a
script and with no window open. They run `studio export` with the audio format and the version's id and get a WAV file
of exactly that version.

**Why this priority**: today only MIDI and score formats can be exported per version; for sound the operator must first
export the version and then render that file, and nothing ties the sound to the version.

**Independent Test**: make a song with two versions that sound different, export the audio of the first one, and compare
it with the sound of the first and of the second version.

**Acceptance Scenarios**:

1. **Given** a song with an older version A and a newest version B that differ in notes, **When** the operator exports
   the audio of A by its id, **Then** the WAV holds the sound of A, byte for byte the same as rendering A directly, and
   not the sound of B.
2. **Given** the same song, **When** no version is named, **Then** the WAV holds the newest version.
3. **Given** a finished export, **When** the operator reads the result and the manifest beside the file, **Then** both
   name the version's id, and the WAV's size and SHA-256.

---

### User Story 2 - Clear refusals (Priority: P2)

The operator gets a refusal and no file when the request cannot be met.

**Why this priority**: a script must not mistake an old file for a new one.

**Independent Test**: call the export with an unknown id, with an existing output and as a dry run; look at the folder.

**Acceptance Scenarios**:

1. **Given** an id that is not a version of the song, **When** the audio is asked for, **Then** the command fails with a
   documented error and writes nothing.
2. **Given** `song.wav` exists already, **When** the export runs without `--overwrite`, **Then** it is refused with
   `studio.output.exists` and the old file is unchanged.
3. **Given** a dry run, **When** the export runs, **Then** size and hash are reported and nothing is written.

### Edge Cases

- A version longer than the renderer's time limit is refused with the renderer's own reason and nothing is written.
- The sound file is written and the manifest cannot be: the command fails, says so, and removes an old manifest that would
  describe the replaced file, as for the other formats.
- Muted and soloed tracks: the sound follows the version's mute and solo marks, as every render does.
- Options that belong to other formats (licence, AI mark, song marks, muted-track export and so on) keep their existing
  refusals; none of them is accepted silently for audio, so the
  operator never believes that a mark is in the WAV.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `studio export` MUST accept the format `wav` and write `song.wav` to the output folder.
- **FR-002**: The sound MUST be that of the version named by `--revision`, else of the head of the named branch, else of
  the main branch's head.
- **FR-003**: The file MUST be byte-identical to a direct render of that version with the built-in instrument set and
  default settings in the same build.
- **FR-004**: The result and the manifest MUST name the version, the file's size and SHA-256, and state the instrument
  set, length in seconds, sample rate, peak level and number of clipped samples.
- **FR-005**: The existing refusals (existing file, folder inside the project, missing folder, malformed or unknown
  version) and the dry run MUST apply unchanged; a refused export writes nothing.
- **FR-006**: Every other export format MUST give the same bytes and results as before.
- **FR-007**: The command MUST work offline and without a window, sound device, SoundFont or outside program.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In a song with 2 versions, the audio export of the older version matches that version's own render in 100%
  of its bytes and differs from the newest version's render (`backlog.cap_0266.ac01_render_revision_audio_headless`).
- **SC-002**: With the behaviour "always render the head" put in, that test fails.
- **SC-003**: The existing tests of the other export formats pass unchanged.

## Assumptions

- `studio export` already chooses versions, checks outputs and writes the manifest, so audio is one more format there
  instead of a new command.
- The built-in instrument set is the only renderer offered here; a SoundFont render of a version is out of scope.
- The bytes are promised within one build; no cross-platform sample identity is claimed.
