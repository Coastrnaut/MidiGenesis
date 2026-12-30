# Research: Score notes follow the key signature

## R1: which side is wrong

- **Decision**: the note names. The signature with six sharps stays.
- **Rationale**: six sharps and six flats are the same sounds and both are taught; the mistake is only the mixture. The signature is shared with the MIDI
  file (`majorSf` in `src/midi/smf.cpp`), whose bytes must stay (MG-4194, FR-005/FR-006), with the name "F#" in score.abc and with the check of MG-1529,
  which says "F instead of E#".
- **Alternatives considered**: (a) six flats in the score: the score and the MIDI file of one export would name different keys. (b) `keyPrefersFlats`
  returns sharps for these keys: this repairs six of seven names, still writes F for E#, and moves far more than the score (R3).

## R2: where the two rules disagree

Read from the two tables, not from a run. Major and natural minor: only F# major and D#/Eb minor. Also: harmonic and melodic minor on D#; major pentatonic, whole
tone, chromatic, in_sen and octatonic_hw on F#; minor pentatonic, blues and hungarian minor on D#; and several roots of the church modes, phrygian and
lydian dominant, octatonic_wh and hirajoshi. An F lydian score, for example, has one flat and writes A# where the signature has Bb.

The rule is used in nine scales only (spec, The scales). An outside reader counted that a rule for all scales changes 61 of the 276 keys, 23 of them
church modes, and that C# dorian would go from right names under a wrong signature to mixed names. Lead's ruling, 2026-12-29: modes follow with MG-4216.

## R3: why the shared naming stays

`keyPrefersFlats` names keys and chords in about 40 places: song texts (`KEY Eb_MINOR`, `KEY Gb_MAJOR`), generated chord symbols that are stored in songs,
and texts sent to an AI. A change there would move those for no gain in the score. (An earlier version of this page said that the registered harmony
tests come from it too. They don't: `src/theory/fixtures_v1.cpp` has its own table of names.)

**Open, MG-5353**: the program still says "Gb major" for a key that its files write with six sharps, and a generated song in F# major has
chord symbols such as Gb and Ebm in its own text, which the score prints as they stand (MG-2246).

## R4: pinned files and lines that move

Searched: the test folders and fixtures that read or write score.musicxml, for songs in the keys of R2. No test has run.

| Song | File, line | Moves |
|---|---|---|
| Melody in G major; synthwave seed 21 in E minor (twice) | `tests/core_standalone/musicxml_fidelity_check.cpp`, the three SHA-256 pins | no |
| Changes, C major to E flat major | the same file, D# in bar 1 and Eb in bar 3 | no |
| two notes in F# major | `tests/cmake/score_check.cmake`, "written as F instead of E#" | yes: no mistake any more; other song |
| two notes in F# major | `tests/cli/studio/album_export/studio_album_export_check.cpp`, the same words | yes, as above |
| Horn in F# major | `tests/core_standalone/mg4292_muted_part_mcp_check.cpp`, the same words | yes, as above |
| Lead in F# major | `tests/gui/test_mg4292_muted_part_window.cpp`, the same words | yes, as above |
| Horn, a foreign score with six sharps | `tests/core_standalone/musicxml_import_check.cpp`, `lint` | no: the text is given, not written by the program |

No golden song, golden state, MIDI file or registered file moves.

## R5: a song that still has a spelling mistake

- **Decision**: a note on E flat, begun in E flat major and held into a bar in E major. The held part keeps its name, the signature has D#: "1 note
  written as Eb instead of D#".
- **Rationale**: this is what the writer did before (`spelled as where it started`), so MG-1529's message can still be tested on a file that the
  program itself writes.

## Not part of this feature

- score.abc and score.ly write each black key as a sharp with its accidental, in flat keys too (`abcPitch`, `lyPitch`), and score.abc names
  the minor key on D# "Ebm", which has six flats (`abcKey`).
- A church mode in the score has its root's major signature, in the MIDI file its parent scale's (MG-4194). MG-4216 owns that; the
  modes then join the list in `spellingOf`.
