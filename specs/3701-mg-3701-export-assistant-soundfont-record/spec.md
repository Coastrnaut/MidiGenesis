# Feature Specification: Export assistant audio previews record their SoundFont and licence

**Feature Branch**: `feat/mg-3701-preview-soundfont-record`
**Created**: 2026-12-18
**Status**: Draft
**Ledger**: MG-3701 (predecessor MG-3522; follow-up named by MG-3522's out-of-scope decision 1)
**Input**: "The export assistant writes the MG-3522 SoundFont record beside each audio preview it renders with a
SoundFont, listed in its plan before any file is written; oscillator previews and every other byte stay unchanged."

## Clarifications

### Session 2026-12-18

Autonomous run; each answer is a reversible lead decision with the conservative option.

- Q: Is a record its own kind of planned file, or counted as part of the audio previews? → A: Its own kind (SoundFont
  record), added after the existing kinds, so code and people that count or filter previews see the same previews as before.
- Q: When an oscillator export goes to a folder that still holds records from an earlier SoundFont export, are those
  records removed? → A: No. Files outside the plan are never touched (MG-524 rule); the old records stay and still name
  the old preview's hash, so the MG-3522 check of an old record against a new preview fails (mismatch).
- Q: What does the studio dialog show for a record line? → A: The same as any planned file: its relative path, and
  "(exists: will be replaced)" when it exists.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A SoundFont preview carries its record (Priority: P1)

A person exports a song with the export assistant, with audio previews selected and a SoundFont chosen as the
instrument source. Next to every preview sound file the assistant writes the MG-3522 SoundFont record (the SoundFont's
name, its SHA-256 and the licence text recorded when it was approved, or "unknown"), so anyone who later gets the
previews can see which SoundFont made them and under which licence.

**Why this priority**: it is the whole feature; MG-3522 already writes such a record for the single-file sound export
and the bundle preview, and the assistant's previews are the remaining sound files made with a SoundFont.

**Independent Test**: export with audio previews and a SoundFont backend (a test double of the FluidSynth library);
every preview has a record beside it that the MG-3522 check accepts against that preview's bytes.

**Acceptance Scenarios**:

1. **Given** audio previews are selected and the instrument source plays a SoundFont, **When** the person looks at the
   plan (the list of files before anything is written), **Then** each preview is followed directly by its record
   `<preview>.soundfont.json`.
2. **Given** that plan, **When** the export runs, **Then** each preview and its record are written, and the MG-3522
   check of each record against its preview's bytes is OK.
3. **Given** a record already exists in the destination, **When** the plan is shown, **Then** it is marked as existing and
   the person is asked before it is replaced, like every other planned file.

---

### User Story 2 - Oscillator exports stay exactly as they are (Priority: P1)

A person exports with the built-in oscillator instruments (no SoundFont), or without audio previews. The plan and every
written file are byte-identical to today: no record is planned or written.

**Why this priority**: existing exports, tests and folders must not change.

**Independent Test**: the existing export assistant tests pass unchanged; an oscillator export plans and writes no
record.

**Acceptance Scenarios**:

1. **Given** audio previews and the oscillator source, **When** the plan is made, **Then** it lists exactly today's
   files in today's order.
2. **Given** a SoundFont source but no audio previews selected, **When** the plan is made, **Then** no record is listed.

---

### User Story 3 - A record beside the wrong file is found (Priority: P2)

Someone copies a record next to a different preview (or the preview is replaced later). Checking that record against the
sound file it sits beside fails and names both sound files.

**Why this priority**: the record is only useful if a wrong pair is detectable (MG-3522 AC-2).

**Independent Test**: take the record written beside one preview, check it against another preview's bytes: the result
is `soundfont_record.mismatch`.

**Acceptance Scenarios**:

1. **Given** the record of the song preview, **When** it is checked against a track preview's bytes, **Then** the check
   fails with `soundfont_record.mismatch`.

### Edge Cases

- Rendering a preview fails: the assistant already stops rendering and reports the audio error; no record is written for
  a preview that was not written (records are written only after their preview).
- The instrument source changes between showing the plan and running it (SoundFont to oscillator or back): the planned
  files differ, so the existing changed-target rule refuses the run and nothing is written; the person sees the new list.
- Muted tracks left out (exclude muted): previews of left-out tracks are not planned, so neither are their records.
- The record cannot be written: the export stops with `export.io`, naming the record and the write error; a preview
  this run created is removed again so no preview is left without its record (a replaced preview cannot be restored).
- Unknown licence: the record says "unknown" (MG-3522 rule), it is still written.
- Records left from an earlier SoundFont export in a folder now exported with oscillators are not planned and not
  touched; checked against the new preview they fail with `soundfont_record.mismatch`.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When audio previews are selected and the instrument source plays a SoundFont, the assistant's plan MUST
  list, directly after each preview, a record named `<preview file name>.soundfont.json` in the same folder.
- **FR-002**: The plan is made before anything is written; the records it lists MUST take part in the existing-file
  marking, the replace confirmation and the changed-target check exactly like the other planned files.
- **FR-003**: After writing each preview, the assistant MUST write its record with the MG-3522 record content (record
  schema, SoundFont name, SHA-256 and licence, renderer name used for that preview, and the preview's name, SHA-256 and
  size), atomically, and list it among the written (and, when it existed, replaced) files. Like every MG-3522 record it
  holds no folder path and no time stamp, so equal inputs give equal bytes.
- **FR-004**: With the oscillator source, or without audio previews, the plan and every written byte MUST be identical
  to the behaviour before this feature.
- **FR-005**: A record is written only for a preview that was written; when rendering stops early, the records of the
  previews not written are not written.
- **FR-006**: The person's view of the plan (the studio dialog) MUST list the same files as the run, so that a SoundFont
  export is not refused as changed.
- **FR-007**: The MG-3522 check of a record against a different preview's bytes MUST fail with
  `soundfont_record.mismatch` (no change to the check itself).

### Key Entities

- **Planned file**: one entry of the assistant's plan (relative path, kind, exists, state). New kind: SoundFont record,
  added after the existing kinds; a record is never counted as a preview.
- **SoundFont record**: the MG-3522 `midigenesis.soundfont_record/1` file (contract in
  specs/3522-mg-3522-audio-export-soundfont-licence/contracts/soundfont-record.md).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In a SoundFont export of a song with N previews, the plan lists N records, each directly after its preview,
  and 100% of the N written records pass the check against their own preview.
- **SC-002**: The existing export assistant, export guard and audio integration tests pass unchanged (oscillator plans and
  files byte-identical).
- **SC-003**: Checking a written record against another preview's bytes fails in 100% of tried pairs with
  `soundfont_record.mismatch`.

## Assumptions

- The instrument source is the one the studio already passes to the assistant (the instrument preview panel's backend);
  the dialog asks the same source when it builds the plan it shows.
- The record name follows MG-3522: the sound file name plus `.soundfont.json`, so `audio/Song.wav` gets
  `audio/Song.wav.soundfont.json`.
- The renderer name in each record is the one the backend reports for that preview's render (song or soloed track).
- No Music-lane number, score or chart output is touched; the change is confined to the export assistant, its studio
  dialog and tests. The core stays Qt-free.
- Out of scope: the listen packet and blind listening sets (blinding, MG-3522 decision), the release licence statement
  (MG-1247), the preview label (MG-2925).
