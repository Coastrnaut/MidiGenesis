# Feature Specification: A pentatonic or blues key is written with its minor or major signature

**Feature Branch**: `fix/export-key-muted`

**Created**: 2026-12-23

**Status**: Draft

**Input**: MG-4194 (no dependency; docs/lab/engineering/backlog/plan.md, research RP-318). Scope: "KEY A_MINOR_PENTATONIC
and A_BLUES are exported with three sharps; compile says approximated, but A minor without sharps would be right."
Acceptance: "AC-1: each scale the grammar allows gets the signature of the major or minor key with the same third and
root, and the remark names it [planted: the present choice] | AC-2: no note changes | AC-3: files that change are listed;
golden files of recorded runs are not touched".

Fault confirmed by reading the code at 86b04d6225: the MIDI writer (src/midi/smf.cpp, the version 3 key signature) treats
a scale as minor only when its name is minor, aeolian, harmonic_minor or melodic_minor; the church modes have their own
rule (F3-03). Every other scale gets the major signature of its root, so A minor_pentatonic and A blues are written as
A major (three sharps) and the export remark says "written as a major key signature (A major, 3 sharps)".

**AC-1 amended (lead, 2026-12-23)**: the ledger's AC-1 now reads "each scale the grammar allows that has no exact
signature gets the signature of the major or minor key with the same third and root, and the remark names it; the church
modes keep the exact signature of their parent scale" (ledger note of 2026-12-23). It covers the five church modes:
dorian, phrygian, lydian, mixolydian and locrian.

**The score too (lead, 2026-12-23, after the independent reading)**: the bundle of `export` also writes score.musicxml,
and its key had the same fault (three sharps for A minor_pentatonic) while the MIDI file and score.abc already said A
minor. The score now uses the same rule of the third (FR-009). In the score the church modes keep the signature the score
gave them before (the root's major key); aligning them is a separate change, listed in research.md R4.

**What changes for a person**: songs exported in one of five scales (minor_pentatonic, blues, hungarian_minor, hirajoshi,
octatonic_wh), as the song's key, a key change or an MG Chart's declared key, get a different key signature in the MIDI
file and in the score; their notes do not change. Every other song exports the same bytes as before.

## Clarifications

### Session 2026-12-23

Autonomous run: each question was answered with the recommended default (lead standing rule), recorded here.

- Q: Do the church modes change to the root's minor or major signature too? → A: No. They keep F3-03's parent-scale
  signature, which holds all seven notes of the mode (FR-003); AC-1 is read for the scales that no signature can hold.
- Q: Which export versions change? → A: Version 3 only, the current writer; versions 1 and 2 keep their bytes (FR-007).
- Q: Is a minor pentatonic key still reported as written with a nearby signature? → A: Yes. It has no exact signature,
  so the remark and the export report's key_change item stay; they now name the minor key (FR-004).
- Q: Does the MG Chart MIDI writer follow the same rule? → A: Yes. It writes its declared key through the same signature
  writer, so a chart in a minor pentatonic key gets the same minor signature (FR-001).
- Q: How is a file written before this change read? → A: Its three-sharp signature beside "mg:key A minor_pentatonic"
  is still matched with the text, so the exact key comes back (FR-006).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A minor-type scale is written with the minor signature of its root (Priority: P1)

A person writes a song in A minor pentatonic (or A blues) and exports MIDI. The file's key signature is A minor (no sharps
or flats), as a reader of the score would write it, and the export remark says that A minor_pentatonic was written as
A minor with no sharps or flats. The exact key is still kept beside it, as today.

**Why this priority**: the reported fault; a DAW or notation program shows three sharps for a song with C, D, E, G and A.

**Independent Test**: export a song whose key is A minor_pentatonic and read the key signature from the file bytes.

**Acceptance Scenarios**:

1. **Given** a song in A minor_pentatonic, **When** it is exported as MIDI, **Then** the key signature is 0 sharps or
   flats, minor, and the remark reads "key A minor_pentatonic at bar 1 written as a minor key signature (A minor, no
   sharps or flats); the exact key is kept in an mg:key text event".
2. **Given** a song in A blues, **When** it is exported, **Then** the same signature and a remark naming A blues.
3. **Given** the same songs, **When** the file is read back, **Then** the song's key is A minor_pentatonic (A blues) again.

### User Story 2 - Every scale follows one rule (Priority: P1)

For every scale the song language allows, the signature is that of the major or minor key with the same root and the
same third: a scale with a minor third and no major third gets the root's minor signature, a scale with a major third
gets the root's major signature.

**Why this priority**: AC-1 asks for every scale, not only the two reported.

**Independent Test**: export one song per scale and compare each written signature with the rule.

**Acceptance Scenarios**:

1. **Given** each scale of the scale list, **When** a song in that scale on each of the 12 roots is exported, **Then** the
   signature follows the rule above (church modes: see FR-003).
2. **Given** a copy of the writer that keeps the present choice, **When** the same check runs, **Then** it fails on
   minor_pentatonic, blues, hungarian_minor, hirajoshi and octatonic_wh (planted fault).

### Edge Cases

- A scale with no third at all (in_sen: 0 1 5 7 10) or with both thirds (chromatic, octatonic_hw): the root's major
  signature, as today.
- Key changes inside the song follow the same rule as the song's key, and so does the declared key of an MG Chart.
- Files written before this change (three sharps beside "mg:key A minor_pentatonic") still read back as A
  minor_pentatonic.
- Export versions 1 and 2 (kept for reproducing earlier runs) write the same bytes as before.
- Known limit (FR-006): a person who changes the key signature of such an exported file in a DAW (to A major, say) and
  leaves the mg:key text gets A minor_pentatonic back on import, because the text is matched against the signature
  written before this change too.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: In export version 3 (the current one), a key whose scale has a minor third above the root (3 semitones) and no
  major third (4 semitones) MUST be written with the minor key signature of its root; a key whose scale has a major third MUST be written with
  the major key signature of its root.
- **FR-002**: A scale with neither or both thirds MUST be written with the major key signature of its root (no change).
- **FR-003**: The church modes (dorian, phrygian, lydian, mixolydian, locrian) MUST keep the signature of their parent
  scale (F3-03): that signature already holds every note of the mode, which no minor or major signature of the root does.
- **FR-004**: The export remark MUST name the written key and its sharps or flats, as it does today for every key that has
  no exact signature, and the exact key MUST still be kept in its mg:key text.
- **FR-005**: No note, controller, tempo or other event MUST change; only the key signature bytes of the affected keys.
- **FR-006**: Reading a file MUST give back the exact key both for files written with the new signature and for files
  written before this change.
- **FR-007**: Export versions 1 and 2 MUST write the same bytes as before.
- **FR-008**: The files of the repository whose content changes MUST be listed in this feature's notes; golden files of
  recorded runs MUST NOT change.
- **FR-009**: The score of the same export (score.musicxml) MUST write a key whose scale is not a church mode with the same
  rule of the third as FR-001/FR-002, so that the MIDI file, score.musicxml and score.abc of one bundle name the same key.
  Church modes in score.musicxml keep their earlier signature.

### Key Entities

- **Written key signature**: sharps or flats (-7..7) and the minor flag of a MIDI key signature event.
- **Export remark**: the line "midi_key_approximated: key ... written as a ... key signature (..., ...)" that export
  commands print and the export report keeps.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: A minor_pentatonic and A blues are written with 0 sharps or flats, minor.
- **SC-002**: For all 23 scales on all 12 roots (276 keys), the written signature matches the rule of FR-001..FR-003.
- **SC-003**: The notes of the exported file are identical before and after the change for every one of those keys.
- **SC-004**: A file written before the change with "mg:key A minor_pentatonic" and three sharps reads back as A
  minor_pentatonic.
- **SC-005**: Zero golden files of recorded runs change.
- **SC-006**: For the same 276 keys, score.musicxml follows FR-009 (the 216 keys that are not church modes by the rule of
  the third, the 60 church-mode keys as before), and an export of A minor_pentatonic gives A minor in full_composition.mid,
  score.musicxml and score.abc.

## Assumptions

- "The grammar allows" means the scale list the song language accepts after KEY (src/theory/scales_chords.cpp, 23
  scales); MGL, its grammar and its schema stay as they are.
- The church modes stay as F3-03 decided, because AC-1's rule would remove notes of the mode from the signature; the lead
  agreed (2026-12-23) and AC-1 in the ledger says so (see the note above).
- Recorded runs reproduce with their own frozen binaries and versions; this changes the current writer (version 3) only.
