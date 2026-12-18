# Feature Specification: Sound export records the SoundFont and its licence (MG-3522)

**Feature Branch**: `feat/mg-3522-soundfont-record` (spec folder `specs/3522-mg-3522-audio-export-soundfont-licence`)

**Created**: 2026-12-18

**Status**: Draft

**Input**: Ledger row MG-3522: "Beside a sound file a small record holds the SoundFont name, hash and licence text; with an
unknown licence it says unknown" (AC-1) and "The record names the sound file by hash, so a wrong pair is found" (AC-2).
Scope note: after the 1000 features in order; MG-1247 covers the release statement and MG-2925 the preview label.
Research source: RP-524 finding i21505 ("each SoundFont under its own licence").

## Clarifications

### Session 2026-12-18

Autonomous run; each answer is a reversible lead decision with the conservative option.

- Q: Does this item add a command-line verb to check a record against a sound file? → A: No. The check is a product
  function in the core, covered by the test (FR-006); a person can also compare the sound file's SHA-256 with the
  record by hand. A CLI verb would be a new public contract and is left for a later id.
- Q: Is the record's text deterministic, so the same render gives the same record bytes? → A: Yes. Fixed key order,
  one-space indent, a final newline, no time stamp (FR-003, FR-005); two equal renders give byte-identical records.
- Q: Which renderer name goes into the record, and may it hold a path? → A: The name recorded with the render
  (for FluidSynth "fluidsynth-<version>/<SoundFont file name>#<12 hex>"); it holds a file name, never a folder.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A sound file says which SoundFont made it and under which licence (Priority: P1)

A person exports a song as sound with FluidSynth and an approved SoundFont. Beside the sound file they find a small
record that names the SoundFont, gives its SHA-256 hash and holds the licence text recorded when the SoundFont was
approved. When they share or publish the sound later, they can see which terms apply without remembering the setup.

**Why this priority**: it is the whole point of the item (AC-1): a SoundFont has its own licence, separate from the MIT
code and the music, and the sound file alone does not say which one was used.

**Independent Test**: render a song to a sound file with a SoundFont backend whose approval carries a licence text; the
record beside the file names the SoundFont file, its hash and that licence text.

**Acceptance Scenarios**:

1. **Given** an approved SoundFont whose approval records the licence text "CC-BY 3.0", **When** a song is rendered to
   `song.wav` with it, **Then** `song.wav.soundfont.json` exists beside it and holds the SoundFont's file name, its
   SHA-256 and the licence text "CC-BY 3.0".
2. **Given** a SoundFont backend with no licence text (empty or only spaces), **When** a song is rendered with it,
   **Then** the record's licence reads `unknown` and says the licence is not known.
3. **Given** a production bundle exported with a SoundFont backend, **When** the bundle is written, **Then** it holds
   `preview.wav.soundfont.json` beside `preview.wav`, and the bundle manifest lists that file.

---

### User Story 2 - A record paired with the wrong sound file is found (Priority: P1)

Sound files get renamed, copied and swapped. The record names its sound file by hash, so a check of a sound file against
a record tells whether they belong together.

**Why this priority**: AC-2; without it a record moved beside another sound file would give the wrong licence.

**Independent Test**: check a record against its own sound file (match) and against a different sound file (mismatch
reported with both hashes).

**Acceptance Scenarios**:

1. **Given** a record and the sound file it was written with, **When** they are checked, **Then** the check passes.
2. **Given** a record and a different sound file (even one byte changed), **When** they are checked, **Then** the check
   fails with the code `soundfont_record.mismatch` and names the expected and the found hash.
3. **Given** a text that is not a record (not JSON, wrong schema, missing hash), **When** it is checked, **Then** the
   check fails with `soundfont_record.invalid`.

---

### User Story 3 - Sound made without a SoundFont is unchanged (Priority: P1)

Most sound files are made with the built-in oscillator, and Music's render paths depend on their bytes. Those renders
use no SoundFont, so they get no record, and every file they write keeps its bytes.

**Why this priority**: guard rail from the lead: render paths Music uses must keep their bytes.

**Independent Test**: render with the oscillator (no backend and the oscillator backend) and export a bundle without a
SoundFont: no record file is written, and the sound file and bundle manifest are byte-identical to a render made before
this change.

**Acceptance Scenarios**:

1. **Given** a render with the oscillator, **When** it finishes, **Then** no `.soundfont.json` file exists beside the
   sound file.
2. **Given** any render with a SoundFont, **When** it finishes, **Then** the sound file's bytes equal those of the same
   render made without writing a record.

### Edge Cases

- Licence text with line breaks, quotes or non-ASCII characters: stored exactly as recorded (JSON escaping), never cut.
- Licence text longer than 64 KiB: stored as recorded up to 64 KiB, then cut, and the record says it was cut
  (`licence_truncated: true`); an approval manifest is at most 4 MiB, so this is rare.
- Writing the record fails (disk full, read-only folder): the render reports the failure (`soundfont_record.io`); the
  sound file already written stays, as with any later write failure.
- The record's own name collides with an existing file: it is replaced atomically, like the sound file beside it.
- The blind listening packet (`studio listen packet`): no record is written into the listener folder, which must not name
  the renderer; the key folder's provenance already records the SoundFont hash. Unchanged by this item.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A sound file written with a SoundFont backend through the single-file render (the `renderWav` path used
  by the studio and tools) MUST get a record file beside it named `<sound file name>.soundfont.json`.
- **FR-002**: A production bundle exported with a SoundFont backend MUST hold `preview.wav.soundfont.json` beside
  `preview.wav`, listed in the bundle's file list and manifest like every other bundle file.
- **FR-003**: The record MUST hold: a schema id `midigenesis.soundfont_record/1`; the sound file's name, SHA-256 and size
  in bytes; the SoundFont's file name (no folder) and SHA-256; the licence text as recorded, or `unknown`; a flag saying
  whether the licence is known; a flag saying whether the licence text was cut (Edge Cases: over 64 KiB); and the renderer name recorded with the render. The text is deterministic: fixed key order, a final newline, no
  time stamp, so equal renders give byte-identical records.
- **FR-004**: A licence that is empty or only white space MUST be written as `unknown` with the known flag false.
- **FR-005**: The record MUST NOT hold a folder path, a user name, a time stamp or the approver's name (privacy; the
  record travels with the sound).
- **FR-006**: The core MUST offer a check (no new command-line verb) of a record against sound bytes: it passes when the sound's SHA-256 and size
  equal the record's, fails with `soundfont_record.mismatch` naming both hashes otherwise, and fails with
  `soundfont_record.invalid` when the text is not a record of this schema.
- **FR-007**: Renders without a SoundFont (the oscillator) MUST write no record, and every file they write MUST keep its
  bytes. The sound file bytes of a SoundFont render MUST be the same with or without the record.
- **FR-008**: The SoundFont backend MUST carry the licence text of the approval that admitted it: the studio's SoundFont
  selection and the `studio listen` host pass the approval's licence; a backend built without one reports `unknown`.
- **FR-009**: The record is built and checked in the Qt-free core; it opens no network connection and reads no
  SoundFont file (it uses the hash and name already known to the backend).

### Key Entities

- **SoundFont record**: the small JSON file beside a sound file (FR-003).
- **SoundFont use**: what a backend reports about the SoundFont it plays: file name, SHA-256, licence text (may be empty).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the test, 100% of SoundFont renders (single file and bundle) leave a record with the SoundFont name,
  hash and licence text; a backend with an empty licence gives `unknown`.
- **SC-002**: A record checked against a sound file that differs by one byte is reported as a mismatch in 100% of the
  test cases; against its own sound file it passes.
- **SC-003**: Oscillator renders and bundles write 0 record files, and their sound and manifest bytes equal a render
  made without the change (hash comparison in the test).
- **SC-004**: The sound file of a SoundFont render has the same SHA-256 with the record written as without it.

## Assumptions

- The licence text is the `license` field of the approval manifest entry (MG-294); the product does not read licence
  files inside a SoundFont.
- "Beside a sound file" means the same folder, named after the sound file plus `.soundfont.json`, so one record
  belongs to one sound file even when several sound files share a folder.
- Out of scope, recorded as reversible lead decisions: the export assistant's audio previews (its plan lists every file
  before the person confirms replacements, and the plan is made before the backend is known; adding records there
  changes that plan and is a follow-up), the blind listening packet (blinding), the release licence statement
  (MG-1247) and the preview label (MG-2925).
- No predecessors; MG-294's approval manifest and FluidSynth backend exist on proto/1217.
