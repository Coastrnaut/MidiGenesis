# Implementation Plan: Weight profile and kit keymap chosen by song genre (MG-3688)

**Branch**: `feat/mg-3683-3688` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

## Summary

One pinned genre table (`resources/factory/genre-selection.json`, manifest id `factory.genre.selection`, kind
`factory.genre`, embedded in mg_core) maps funk and industrial to dialect, weights, weights version, judge profile and
kit keymap id (funk: none). A Qt-free core function turns a genre into the selection record or a named refusal. The
factory post gains `--genre-keymap`; accept.py gains `--genre` (single and batch). Both write the selection record;
parity is one committed expected file that the core test and the script test both match.

## Technical Context

**Language/Version**: C++20, CMake; Python 3 (accept.py, the review oracle)
**Primary Dependencies**: mg_core (embedded resources, must_sound keymaps, weight profiles)
**Storage**: the pinned table and the existing keymap resources
**Testing**: core test (selection records, refusals, table consistency), accept_test.py cases, a factory post CLI case
**Target Platform**: Windows x64 (record), Linux, macOS
**Project Type**: library + CLI + review script
**Performance Goals**: n/a (a table lookup)
**Constraints**: every existing path byte-identical without genre selection; no fallback keymap
**Scale/Scope**: 2 genres

## Constitution Check

- Qt-free core, offline, no network: PASS (table lookup in mg_core).
- Python stays in the review oracle only (accept.py already exists): PASS.
- Preserve existing behaviour: genre selection is opt-in; old flags unchanged: PASS.

## Project Structure

```text
resources/factory/genre-selection.json                 # the table (mg.genre_selection/1)
resources/MANIFEST.json, cmake/MidiGenesisResources.cmake  # kind factory.genre, embedded beside the guides
include/midigenesis/analysis/genre_selection.h         # selection record and refusals
src/analysis/genre_selection.cpp
include/midigenesis/orchestration/factory_post.h       # PostOptions.genreKeymap
src/orchestration/factory_post.cpp                     # keymap from the table; record["selection"]
src/cli/factory_post_cli.cpp                           # --genre-keymap
scripts/experiments/review/accept.py                   # --genre; select_genre(); verdict["selection"]
tests/fixtures/genre/selection-expected.json           # the parity oracle file
tests/analysis/genre_selection_check.cpp, tests/analysis/CMakeLists.txt
scripts/experiments/review/tests/accept_test.py        # genre cases + parity with the expected file
```

## Design notes

- Selection record: {genre, table_version, dialect, weights, weights_version, judge_profile, keymap, keymap_sha256}.
  keymap_sha256 is the manifest sha256 of the keymap file (LF form), which is what the core computes from the embedded
  text. The core also checks the table's weights_version against `profileVersion(weightProfileFor(weights))` and
  refuses an inconsistent table (genre.table).
- Refusals: genre.unknown ("unknown genre G (known: funk, industrial)"), genre.no_keymap ("genre funk has no pinned kit
  keymap"). The factory post maps genre.no_keymap to factory.genre_no_keymap.
- accept.py reads the same file from resources/, checks its manifest sha256 (stale table is an error), and puts the
  record in the verdict as `selection`. With --genre the contract weights and dialect must equal the genre's.
- The expected file holds the industrial record and the funk refusal message; both tests compare to it field by field.
