# Implementation Plan: Offline song indexes in the results repository

**Branch**: `chore/mg-3456-song-index` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

One plain CMake script, `cmake/song_index.cmake`, walks each entry folder one directory at a time, skips holdout names
before entering them, hashes each `.mid` and writes or checks `songs/index.csv`. One CTest runs it on planted folders. The
real run writes to a staging folder; the lead copies the result.

## Technical Context

**Language/Version**: CMake script mode (3.25 or newer), as in `cmake/pack_recorded.cmake`

**Primary Dependencies**: none (CMake built-in file listing, size and SHA-256)

**Storage**: text files `songs/index.csv`

**Testing**: CTest `build.song_index` on planted folders; the real output is cross-checked with a second hash tool

**Target Platform**: Windows x64 (record); the script is portable

**Project Type**: repository tool script

**Performance Goals**: none; about 33,000 small files in one process

**Constraints**: read-only on the source; no network, provider call or native build; one below-normal process; not run in a
quiet window

**Scale/Scope**: 12 entries, 33,325 songs expected

## Constitution Check

- I (native toolchains), tooling rule: CMake only, no new Python. Pass.
- II (offline, deterministic): no network; byte-sorted rows and fixed line ends. Pass.
- III, IV (modules, MIDI correctness): no product code and no MIDI file changed. Pass.
- V (test first): the planted test is written before the script and fails without it. Pass.
- VI (honest results): counts are printed as found; no expected number in the script. Pass.
- VII (privacy, provenance): holdout names are skipped before they are entered; output goes only to the named folder. Pass.

Re-checked after design: no violation.

## Project Structure

```text
cmake/song_index.cmake               # the command (write and check)
tests/cmake/song_index_test.cmake    # planted-folder test
tests/build.cmake                    # registers build.song_index
specs/3456-mg-3456-offline-song-indexes/
  spec.md plan.md research.md data-model.md quickstart.md tasks.md analysis.md
  contracts/song-index.md
  checklists/requirements.md checklists/data-safety.md
```

**Structure Decision**: a script beside the other repository tool scripts in `cmake/`, its test beside theirs.

## Complexity Tracking

No violation.
