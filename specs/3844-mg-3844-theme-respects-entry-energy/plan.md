# Implementation Plan: Theme recurrence respects the theme track's entry energy

**Branch**: `feat/g-theme-findings` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

`composeSong` (`src/generators/song.cpp`) keeps every step as it is: the theme sections, the recurrence random stream,
the span erase, groove, humanization and the note ids. As its last note step (after the ids, before the metadata), unless
the new opt-in `ComposeRequest::themeBelowEntryEnergy` asks for the earlier route, it leaves out every theme-track note
whose section (the MG-2964 rule: start plus 1/8 beat) is a theme section with energy below the theme track's minimum
energy; the lyric's verse (opt-in lyric) is kept. Leaving the notes out last keeps every other note and id unchanged,
because humanization draws random values note by note along a track. The report counts the kept statements and names each
dropped section. Packages write `themeBelowEntryEnergy` only when true; `reproduce` falls back to the earlier route for a
request without the key when the new MIDI differs. A new Qt-free check composes all 59 default songs by both routes,
proves the difference is only the removed theme-track notes in the named sections, prints old and new hashes, and
rejects a planted early theme.

## Technical Context

**Language/Version**: C++20
**Primary Dependencies**: mg_core (generators, export); no Qt
**Storage**: package JSON (`request` object) gains one optional key
**Testing**: CTest `core.mg3844_theme_entry_energy` (driver mg_core_tests); existing goldens rerun
**Target Platform**: Windows x64 of record; Linux, macOS CI
**Constraints**: byte-identity outside the named sections; no CHART lock or Music folder change
**Scale/Scope**: ~25 lines in song.cpp, ~10 in package.cpp, 1 header field, 1 check (~250 lines)

## Constitution Check

- II Deterministic core: same random stream, deterministic output; Qt-free. PASS.
- IV MIDI correctness: only removals of notes; no new events. PASS.
- V/VI Honest verification: every changed song and golden listed with old and new hash. PASS.
- VII Provenance: packages written before still reproduce (fallback, stated). PASS.

Post-design re-check: PASS.

## Project Structure

```text
include/midigenesis/generators/song.h        # ComposeRequest::themeBelowEntryEnergy (opt-in earlier route)
src/generators/song.cpp                      # filter recurrence notes by the theme track's entry energy
src/export/package.cpp                       # key written only when true; reproduce fallback
tests/core_standalone/theme_entry_energy_check.cpp  # new check
tests/core/CMakeLists.txt                    # registration next to core.genre_profiles.blocks_and_energy_entry
specs/3844-mg-3844-theme-respects-entry-energy/evidence.md  # changed songs and goldens, old/new hashes
```

## Complexity Tracking

None.
