# Feature Specification: Exported MIDI says who made it, under which licence, what it lost and what it cannot carry (MG-2120)

**Feature Branch**: `feat/g-misc-small`
**Created**: 2026-12-19
**Status**: Draft
**Input**: MG-2120 AC-1..AC-4 (source CAP-0503, drafted by research, full review keep): the AI-involvement mark and a
licence mark are present in an exported file and survive import; each loss of a MIDI export is counted and the
re-imported file is checked by an independent SMF reader; the export says that MIDI carries no sound (the sound depends on
the synth chosen); the polymeter limit is stated.

## Clarifications

### Session 2026-12-19

Answered with documented, reversible defaults (autonomous run, no owner question).

- Q: Does the production export (`midi-export`, `studio export --format production`) take `--licence` too? → A: No, not
  in this feature; `--licence` is for mid, musicxml and package (the formats that carry the AI mark). Production gets the
  notices only.
- Q: What are the exact notice texts? → A: `midi_no_timbre`: "MIDI holds notes and controllers but no sound: how this
  song sounds depends on the synth or instrument you choose in your player or DAW." `polymeter`: "One meter applies to
  all tracks at a time: MGL and the MIDI export cannot write tracks in different meters at once (polymeter)."
- Q: Where in the conductor track does the copyright event go? → A: At tick 0, before the AI mark when both are written
  (SMF convention puts the copyright first), so a mark-only file is unchanged.
- Q: Which files of a package carry the licence? → A: Every MIDI file the package writes (song and per-track files) and
  its score, like the AI mark.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The licence travels with the file (Priority: P1)

A musician exports a song as MIDI (or MusicXML, or the package) and names its licence, for example "CC BY 4.0". The file
carries the licence as its copyright text; when the opt-in AI provenance mark (MG-1225) is also written, the mark names
the same licence. A DAW or another reader that opens the file sees both; importing the file back into MidiGenesis keeps the
licence in the song's information.

**Why this priority**: a mark that says a model helped, without the terms under which the music may be used, leaves the
person who receives the file guessing.

**Independent Test**: `backlog.cap_0503.ac01_mark_ai_involvement_exported_file` writes a song file with the AI mark and
a licence, reads it with the independent SMF reader (`mg_oracle_smf --dump`) and with the product's import, and exports
the fixture song with `studio export --format mid --licence`.

**Acceptance Scenarios**:

1. **Given** a song file written with the AI mark and the licence "CC BY 4.0", **When** the independent reader dumps it,
   **Then** the conductor track holds the mark text ending in `; licence=CC BY 4.0` and a copyright event `CC BY 4.0`.
2. **Given** that file, **When** MidiGenesis imports it, **Then** the song's information holds `ai_provenance` (the mark
   text) and `licence` (`CC BY 4.0`), and the copyright event is not reported as an unsupported meta event.
3. **Given** `studio export --format mid --licence "CC BY 4.0"` on a song with no model-written version, **When** the file
   is dumped, **Then** it holds the copyright event and no AI mark (the mark rules of MG-1225 are unchanged).
4. **Given** `--licence` with a format other than mid, musicxml or package, **When** the export runs, **Then** it is the
   usage error `studio.usage.licence` (exit 2) and nothing is written.
5. **Given** a MusicXML export with a licence, **When** the score is read, **Then** its identification holds
   `<rights>CC BY 4.0</rights>`.
6. **Given** `studio export --format package --licence "CC BY 4.0"`, **When** its MIDI files are dumped, **Then** each
   holds the copyright event and its score holds the rights.

---

### User Story 2 - What the MIDI file lost, checked by an independent reader (Priority: P1)

The export report of a MIDI export (MG-830, MG-1517) counts each loss by kind. A second, independent reader of the
written file confirms every listed loss: a note shortened before a same-key note really ends at the stated tick in the
file, and the count of shortened notes equals the number of listed items.

**Why this priority**: a loss list that names changes the file does not have misleads the musician as much as one that
leaves changes out.

**Independent Test**: `backlog.cap_0503.ac02_show_losse_midi_export` exports the planted song (same-key overlaps) with
`studio export --format mid --export-report`, then reads the file with `mg_oracle_smf --spans` and compares each
`same_pitch_overlap` item and the counts.

**Acceptance Scenarios**:

1. **Given** a song with two same-key overlaps, **When** it is exported with the report, **Then** the report counts 2
   `same_pitch_overlap` items, and for each the independent reader finds the earlier note ending at the reported tick.
2. **Given** a planted report with one extra item that the file does not show, **When** the comparison runs, **Then** it
   fails naming that item.

---

### User Story 3 - The export says what MIDI cannot carry (Priority: P2)

Every MIDI export states two known limits in words the musician reads: MIDI holds notes and controller data but no sound,
so how the song sounds depends on the synth or instrument chosen in the player or DAW; and the song has one meter for all
tracks at a time (polymeter, tracks in different meters at once, cannot be written by MGL or the MIDI export).

**Why this priority**: both limits surprise people who expect the file to sound like the preview or to keep a polymeter.

**Independent Test**: `backlog.cap_0503.ac03_show_midi_carrie_no_timbre` and `backlog.cap_0503.ac04_show_polymeter_known_limit`
run `midi-export` and `studio export --format mid` and check the notices in the output, `daw_import_checklist.md` and the
MGL language reference.

**Acceptance Scenarios**:

1. **Given** `midigenesis midi-export`, **When** it finishes, **Then** it prints `notice: midi_no_timbre: ...` and
   `notice: polymeter: ...` lines and `daw_import_checklist.md` holds a "Known limits" section with both.
2. **Given** `studio export --format mid` (or production), **When** it finishes, **Then** the JSON result holds `notices`
   with the codes `midi_no_timbre` and `polymeter`.
3. **Given** the MGL language reference, **When** it is read, **Then** it states the polymeter limit (not only a code
   comment).

### Edge Cases

- A licence text longer than 256 bytes is refused (`studio.usage.licence`); an empty licence is a usage error.
- A licence with a comma or semicolon is written unchanged in the copyright event; in the mark text `;` becomes `,`
  so the mark's fields stay separable.
- A file with several copyright events imports the first.
- Without `--licence`, every export is byte-identical to before; the notices change only the printed output, the
  checklist and the result JSON, never the music files.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The studio export MUST accept `--licence TEXT` (1..256 bytes) for mid, musicxml and package; any other
  format is `studio.usage.licence` (exit 2, nothing written).
- **FR-002**: With a licence, the song MIDI file (and every MIDI file of a package) MUST hold one copyright meta event
  (FF 02) with the text at tick 0 on the conductor track, before the AI mark; MusicXML MUST hold `<rights>` in its identification.
- **FR-003**: When the AI mark is written together with a licence, the mark text MUST end in `; licence=<text>`.
- **FR-004**: MIDI import MUST keep the first copyright event as the song information `licence` and not count it as an
  unsupported meta event.
- **FR-005**: A test MUST read the written file with the independent SMF reader and confirm every `same_pitch_overlap`
  item of the export report and its count; a planted extra item MUST fail it.
- **FR-006**: `midi-export` MUST print the notices `midi_no_timbre` and `polymeter`, one line each, and
  `daw_import_checklist.md` MUST list them under "Known limits"; `studio export` with mid or production MUST return them
  in `notices`.
- **FR-007**: The MGL language reference MUST state the polymeter limit.
- **FR-008**: Without `--licence`, exported music files MUST be byte-identical to before.

### Key Entities

- **Licence mark**: free text naming the terms of use, written as the SMF copyright and the MusicXML rights.
- **Export notice**: `{code, text}`; codes `midi_no_timbre` and `polymeter`.

## Success Criteria *(mandatory)*

- **SC-001**: The independent reader finds both the mark with the licence and the copyright event; re-import keeps both.
- **SC-002**: For the planted song, 2 of 2 reported overlap losses are confirmed by the independent reader; the planted
  extra item is caught.
- **SC-003**: Both notices appear in all three places (output, checklist, studio result) for every MIDI export path tested.
- **SC-004**: Exports without `--licence` keep their file hashes (existing tests unchanged).

## Assumptions

- "Survives DAW import" is checked with the independent SMF reader and the product's import; no DAW is run (no tested-DAW
  claim; the owner's REAPER automation is outside the build and tests).
- The licence is chosen by the person per export; MidiGenesis neither suggests nor checks a licence.
- Predecessors, all passed: MG-1225 (AI mark), MG-830 and MG-1517 (export report), MG-295 (production export), MG-861
  (independent SMF reader).
