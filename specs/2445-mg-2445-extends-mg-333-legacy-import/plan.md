# Implementation Plan: Importing a very large project is refused cleanly (extends MG-333)

**Branch**: `feat/r7-g028-song` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Two early refusals in the Qt-free legacy reader (`readLegacy`), both before the command creates the target folder: a
project file over the project file limit (256 MiB) and a song whose stored form is over the stored-song limit (64 MiB)
give `ws.import.too_large` with one plain sentence naming the limit. The command line is unchanged: it already reads every
source before touching the target and prints the code and sentence; an unlisted `ws.import.*` code exits 3.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core (legacy_import, project limits, blob limit), mg_ws_cli
(test only) | **Storage**: temp folder | **Testing**: `mg_qt_tests mg2445_large_import ac01` as `backlog.r8_172.ac01`
**Constraints**: mg_core stays Qt-free; old projects import byte-identically; no change to the exit table (slot 3 owns
the studio CLI); keep away from the MIDI writer (slot 5) | **Scale**: 2 source edits, 1 header comment, 1 test, 1 CMake block

## Constitution Check

Qt-free core (no Qt in legacy_import.cpp): pass. Preserve fixture hashes (fitting imports unchanged): pass. Offline: pass.
Spec Kit: pass. Post-design: pass.

## Project Structure

```text
include/midigenesis/workspace/legacy_import.h   # error list: ws.import.too_large
src/workspace/legacy_import.cpp                 # Project io.too_large mapping; stored-size check in finish()
tests/workspace_qt/mg2445_large_import.cpp      # new: ac01
tests/qt/CMakeLists.txt                         # registration after the MG-2482 block
```

## Design

- Project case: when `readText` fails with `io.too_large`, return `ws.import.too_large` "The project file is larger than
  256 MiB, the most a project file may hold; nothing was imported." (the limit from `kMaxProjectFileBytes`).
- `finish()`: after the score is final, if `toJson(score).dump().size() > kMaxBlobBytes`, return `ws.import.too_large`
  "The song is larger than 64 MiB once stored, the most one song may hold; nothing was imported." The size is the stored
  score blob's bytes (the same text `scoreHash` hashes).
- Test ac01 (in-process `mg::wscli::run`): (1) a 257 MiB project file (header line then the file extended to size,
  never parsed): exit 3, `ws.import.too_large`, "256 MiB", no temp path in out/err, target absent, source size and hash of
  the first 4 KiB unchanged, file deleted at once; (2) a ~600k-note project under 256 MiB whose stored song is over
  64 MiB (asserted in the test): same refusal with "64 MiB", target absent; also with `--json`; (3) a 50k-note project
  imports, exit 0, stored head equals the project's song; (4) a small ordinary project imports, score hash equals
  `readLegacy` scoreHash as before; (5) an existing empty target stays empty after a refusal.
- Planted control: remove the stored-size check → case (2) fails (late storage error after the target was created, or a
  different code); revert.

## Complexity Tracking

The 257 MiB file is the only way to reach the file limit without a seam; it lives in the temp folder for a moment and
is extended, not written (no data written beyond the header).
