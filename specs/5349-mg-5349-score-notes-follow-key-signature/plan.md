# Implementation Plan: Score notes follow the key signature

**Branch**: `feat/mg-5349-sharp-key-spelling` | **Date**: 2026-12-29 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/5349-mg-5349-score-notes-follow-key-signature/spec.md`

## Summary

The score writer has two rules: a table gives the key signature, and `theory::keyPrefersFlats` picks sharp or flat names for the notes. They disagree
where the table says six sharps, and in some modal and symmetric scales. In major, minor and the scales built on them the writer now names a note from
the signature it has just written; notes outside the signature, and all notes in the 14 other scales, still ask `keyPrefersFlats`.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Apple Clang)

**Primary Dependencies**: none new

**Storage**: score.musicxml of an export

**Testing**: CTest `core.mg5349.score_spelling` (new), `core.mg4194.key_signature`, `core.musicxml_fidelity_standalone`,
`backlog.cap_0174.ac02_musicxml_lint_reports_three_kinds` and the four export tests of MG-1529's amendment 002

**Target Platform**: Windows x64 (of record), Linux x64, macOS arm64

**Project Type**: core library

**Performance Goals**: none; at most seven comparisons per written note

**Constraints**: no change of MIDI bytes, of the shared key naming or of a pinned hash

**Scale/Scope**: one source file, one new test program, four adapted tests

## Constitution Check

| Principle | Check |
|---|---|
| I Native toolchains | C++ only; no platform code. |
| II Offline, deterministic core | Qt-free, no process, no network; the name depends on key and pitch only. |
| III Safe optional integrations | No provider, no spend. No prompt text changes. |
| IV Verified MIDI | The MIDI writer is not touched; the existing tests of its bytes stay as they are. |
| V Honest verification | Test first, with the earlier rule as a planted fault inside the test. |
| VI No unsupported claims | The notes say which names stay different elsewhere. |
| VII Privacy and licence | Nothing personal is stored; the test songs are made up. |

No violation, before and after the design.

## Design by FR

All in `src/export/package.cpp`.

- **FR-001, FR-002**: `struct Spelling { int fifths; bool flats; }` with `spellingOf(key)`: `fifthsFor(key)` in the
  nine scales, 0 in the others (then only the natural notes come from the signature, as today), and `keyPrefersFlats(key)`.
  `spell(midi, Spelling)` walks the letters in the order F C G D A E B, gives each its accidental in the signature and takes the letter that sounds as the
  note. If there is none, the two tables of today decide by `flats`.
- **FR-003**: the names carried over a bar line (`carryFlats`, `Carry::flats`) carry the whole `Spelling`.
- **FR-004**: `chordNoteName` and `chordSymbolXml` take the `Spelling`; the branch for a text that names the note is unchanged.
- **FR-005**: `fifthsFor`, `keyXml` and `src/midi/smf.cpp` are not touched.
- **FR-006**: the octave is counted from the letter: `(midi - accidental) / 12 - 1`.
- **FR-007**: in the 99 other keys of the nine scales the signature and `keyPrefersFlats` give the same names (test case `keys`); the other scales don't
  use the signature (test case `modes`).
- **FR-008**: the four tests get a note held over a change from E flat major to E major.
- **FR-009**: the list stands in [research.md](research.md).

## Project Structure

```text
specs/5349-mg-5349-score-notes-follow-key-signature/
  spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md, checklists/
src/export/package.cpp
tests/core_standalone/mg5349_score_spelling_check.cpp   (new)
tests/core/CMakeLists.txt
tests/cmake/production_song.cmake, tests/cmake/score_check.cmake
tests/cli/studio/album_export/studio_album_export_check.cpp
tests/core_standalone/mg4292_muted_part_mcp_check.cpp
tests/gui/test_mg4292_muted_part_window.cpp
specs/1529-mg-1529-exported-midi-or-package-musician-guard/amendments/003.md
```

No contract folder: the file format doesn't change, only the names in it.

## Evidence

The build and test logs of the gate that runs the tests above. Until then nothing of this feature is proven by a run.
