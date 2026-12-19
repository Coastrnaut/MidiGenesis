# Tasks: The export writes the song as LilyPond and ABC notation (MG-1524)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/text-notation.md
**Tests**: requested (FR-008): `backlog.cap_0173.ac03_export_lilypond_and_abc`.

## Phase 1: Setup

- [X] T001 Reconfigure the slot so the new source under src/export is globbed into mg_export

## Phase 2: Foundational

- [X] T002 Declare `struct TextNotation { std::string abc, ly; int voices, movedToGrid, drumsLeftOut; bool keyChanged; }` and `Result<TextNotation> toTextNotation(const Composition&)` (errors `notation.empty`, `notation.meter`) in include/midigenesis/export/notation_text.h
- [X] T003 Implement the voice model in src/export/notation_text.cpp: unit = ppq/4 ("1 unit = ppq/4 ticks"), rounding "start' = round(start/unit), end' = round(end/unit), end' >= start'+1", drums (channel 9 or role Drums/Percussion) left out, greedy voices per part, bar table from the TimeMap ("a bar of n/d has n*16/d units (must be whole, else notation.meter)"), clef by average pitch < 60, key mapping per data-model.md

## Phase 3: User Story 1 - Notation files beside the MIDI (P1)

- [X] T004 [US1] ABC printer in src/export/notation_text.cpp per contracts/text-notation.md (header order, K: last, V: per voice with name and clef, explicit accidentals, integer lengths, `|` per bar, `-` ties, `z` rests, inline [M:] [Q:] at changes)
- [X] T005 [US1] LilyPond printer in src/export/notation_text.cpp (version 2.24.0, header, one Staff per voice, \clef \key \time \tempo, absolute pitches with sharps `is`, durations 1 2 4 8 16 with dots, `~` ties, `r` rests, ` |` bar checks, \time/\tempo at changes)
- [X] T006 [US1] `BundleOptions::textNotation` and `BundleResult::textNotation` (optional counts) in include/midigenesis/export/package.h; in src/export/package.cpp compute it before any write (refusal writes nothing) and write `score.abc` and `score.ly` when set
- [X] T007 [US1] `--text-notation` flag for `export --dir` in src/cli/main.cpp (option table, usage line, BundleOptions, `text_notation:` line after the bundle line)
- [X] T008 [P] [US1] tests/core_standalone/notation_text_check.cpp: modes `abc FILE SONG` (header order, exactly one K:, read back with `mgl::importSong(text, ImportFormat::Abc)` and compare pitch/start/length with the song on the grid) and `ly FILE` (balanced braces and << >>, bar sums per staff, version line); register the program in tests/core/CMakeLists.txt
- [X] T009 [US1] tests/cli/export_text_notation.cmake: a D minor 3/4 96 BPM song with melody (incl. a tie over a bar line, two overlapping notes), bass and drums; export with and without the option; check files, the `text_notation:` line, abc and ly modes, LilyPond engraving when `LILYPOND` is set, byte equality of the shared files without the option, and `notation.empty`/`notation.meter` refusals (exit 6, no folder); register `backlog.cap_0173.ac03_export_lilypond_and_abc` in tests/cli/CMakeLists.txt with `find_program(MG_LILYPOND lilypond)`

## Phase 4: Polish

- [X] T010 Update generated command references if a governance test asks for it (CLI reference / command catalogue), and run the feature test plus export and CLI targeted tests

## Dependencies

T001 → T002 → T003 → T004/T005 → T006 → T007 → T008 → T009 → T010. T008 can be written in parallel with T004-T007. MVP = US1.

## Run notes (2026-12-19)

- Built targets only (owner rule of 2026-12-18): mg_core_tests, midigenesis, mg_oracle_smf, mg_qt_tests (mg_gui compiled with it). Ran this group's own tests (backlog.cap_0172.ac01, cap_0172.ac05, cap_0173.ac03, cap_0497.ac01/ac02/ac03) and the cli.* suite (src/cli changed): all pass after the fixes listed in git history; the wider touched-area runs named above were replaced by that rule and are left to the gate.
