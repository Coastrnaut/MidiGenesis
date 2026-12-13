# Implementation Plan: One album, from the automatic run to the exported files

**Branch**: `feat/b1000-album-checks` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

The command-line test of the automatic album already runs the check on the stored album and counts its tracks. It now also looks up every pair, exports the
checked album, compares the versions that both commands name, checks the files on disk and tries a second export into the same folder.

## Technical Context

**Language/Version**: CMake script

**Primary Dependencies**: the built command-line program

**Storage**: the test's own work folder

**Testing**: CTest `cli.auto_album_saves_album`, extended (written, not run)

**Target Platform**: where `midigenesis_ws` is built

**Project Type**: test only

**Performance Goals**: no second automatic run; two exports more

**Constraints**: the existing checks stay; offline; needs the track versions that MG-3008 adds to the duplicate check

**Scale/Scope**: one test script

## Constitution Check

- I, II, III, IV: no product code changes. Pass.
- V: the expected pairs are written out from the track names, not taken from the program. Running the test is left to the final test run. Pass.
- VI (honest results): no claim beyond what the script looks up. Pass.
- VII: development songs only. Pass.

Re-checked after design: no violation.

## Project Structure

```text
tests/cli/studio/auto_album/auto_album_saves_album.cmake
```

**Structure Decision**: extend the existing script, because the acceptance text asks for one album fixture. There is no new data and no new interface, so this
folder has no data model and no contract.

## Complexity Tracking

No violation.
