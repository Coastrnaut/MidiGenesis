# Tasks: MG-2742 import warnings on legacy commands, tolerated missing End Of Track, assumed defaults

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/import-warnings.md, quickstart.md
**Tests**: requested by the ledger acceptance (`backlog.r8_469.ac01..ac03`).

## Phase 1: Setup

- [X] T001 Create the test driver `tests/core_standalone/mg2742_import_warnings_check.cpp` with a `write <dir>` mode that writes the planted files lyric.mid (one note and a lyric meta event, tempo/meter/key at tick 0), no_eot.mid (format 1, conductor track with End Of Track, note track of 3 notes without End Of Track, chunk length right), defaults_none.mid (notes only), defaults_key.mid (tempo and 4/4 at tick 0, no key) and defaults_all.mid (all three at tick 0), and register it in tests/core/CMakeLists.txt

## Phase 2: Foundational

- [X] T002 Add `ReadLimits::acceptMissingEot` (default false) and `SmfFile::tracksWithoutEot` (0-based file track indexes, "set by readSmf, never written") in include/midigenesis/midi/smf.h
- [X] T003 In readSmf (src/midi/smf.cpp) keep a chunk read to its declared end without error and without End Of Track when the limit is set, recording its index; otherwise refuse with midi.missing_eot as before

## Phase 3: User Story 1 - legacy commands print the import warnings (P1)

**Independent test**: `backlog.r8_469.ac01`

- [X] T004 [US1] Add an optional `std::ostream* warnings` parameter to openSongForAnalysis (include/midigenesis/analysis/metrics_batch.h, src/analysis/metrics_batch.cpp): for a MIDI file print each non-open-note warning, the MG-879 form `warning <describeImportWarning>` for plausibility codes and `warning [<code>] <message>` for the others
- [X] T005 [US1] Pass `&std::cerr` from loadAny in src/cli/main.cpp
- [X] T006 [US1] Write tests/cli/mg2742/import_warnings.cmake case ac01: render and analyze of lyric.mid print one `warning [import.meta_unsupported]` line on stderr; analyze of tests/fixtures/r6/smf_plausibility/tempo_1us.mid prints the MG-879 tempo line; a generated clean song prints no `warning` line; stdout of analyze is identical between the clean song and itself rendered twice; register backlog.r8_469.ac01 in tests/cli/CMakeLists.txt

## Phase 4: User Story 2 - missing End Of Track tolerated on workspace import (P2)

**Independent test**: `backlog.r8_469.ac02`

- [X] T007 [US2] In smfToComposition (src/midi/smf.cpp) add one warning `import.missing_eot` per listed track: track = file track, tick = its last event tick, message `track <N> has no End Of Track; its chunk was read to its end at tick <T>`
- [X] T008 [US2] Add `OpenOptions::acceptMissingEot` in include/midigenesis/midi/song_open.h; openSong (src/midi/song_open.cpp) passes it to readSmf
- [X] T009 [US2] Turn it on in `midigenesis_ws import` (src/cli_ws/ws_cli.cpp)
- [X] T010 [US2] Case ac02 in tests/cli/mg2742/import_warnings.cmake: ws import of no_eot.mid succeeds with `import.missing_eot x1` in text and `--json`, `midigenesis validate` refuses it with midi.missing_eot; the core driver case ac02 checks 3 notes imported and the strict reader's refusal; register backlog.r8_469.ac02

## Phase 5: User Story 3 - assumed defaults named (P3)

**Independent test**: `backlog.r8_469.ac03`

- [X] T011 [US3] Add `kDefaultsAssumed = "import.defaults_assumed"` (an open note) and `OpenOptions::noteDefaults` in include/midigenesis/midi/song_open.h; openSong scans the file's tick-0 meta events (0x51, 0x58, 0x59) on every track and adds one note `the file sets no <list> at tick 0; the import assumed <values>` (order tempo, time signature, key signature; values 120 qpm, 4/4, no key; joined by " and " for two, ", " then " and " for three)
- [X] T012 [US3] Turn it on in `midigenesis_ws import` (src/cli_ws/ws_cli.cpp)
- [X] T013 [US3] Case ac03 (core driver and tests/cli/mg2742/import_warnings.cmake): defaults_none, defaults_key and defaults_all give 1, 1 and 0 notes naming 3, 1 and 0 defaults, and the song is identical with the option off; register backlog.r8_469.ac03

## Phase 6: Polish

- [X] T014 Document import.missing_eot, import.defaults_assumed and the legacy-command warning lines in docs/cli/README.md beside the MG-879 codes
- [X] T015 Build mg_core_tests, midigenesis and midigenesis_ws; run `^backlog\.r8_469\.ac0[123]$`, the MG-879 tests, export.smf_contract and test_midi; plant each fault (warning removed) and record that its test fails
- [X] T016 Regenerate the interface index if needed and run the governance checks named in the brief

## Dependencies

T001-T003 first; US1 (T004-T006), US2 (T007-T010) and US3 (T011-T013) are independent of each other after T002-T003; polish last.

## Parallel opportunities

T004/T005 (analysis, cli) and T007/T008 (midi) touch different files; the three test cases share one script and are written in turn.

## Implementation strategy

MVP is US1 (the legacy commands stop being silent). Then US2 and US3, each with its test.

## Implementation notes (2026-12-22)

- T015: `^backlog\.r8_469\.ac0[123]$` 3/3 pass; with MG-879 tests, backlog.r8_449.*, export.smf_contract and test_midi 11/11.
  Planted faults (warnings stream not printing, workspace options off) fail ac01, ac02 and ac03 with the expected
  messages. `^(cli|ws)\.` without history/full: 553/554; the one failure, cli.r6_version_json, compares the commit stamped
  in midigenesis_ws_mcp, which this targeted build did not relink (stale binary, not this change).
- T016: no new command, MCP tool, schema literal or studio action, so the interface index is unchanged; the new tests pass
  on their exit code (no PASS_REGULAR_EXPRESSION), so no honesty entry; they are registered only with midigenesis_ws,
  like cli.r6_smf_plausibility_warnings, so no core-step row; the new CMake script starts with cmake_minimum_required.
