# Implementation Plan: MG-2214 Library facts per location

**Branch**: `feat/r7-g026-workspace` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

`LibraryEntry` gains an optional `locations` list (`LocationFacts`: path, head sequence, versions, branches, last commit,
interrupted, reason), filled by `rebuildLibrary` only for identities sighted at two or more paths (one record per path,
newest sighting per path, sorted by path). The library file writes the key `locations` only when the list is non-empty,
so files and entries without it keep their exact bytes; the reader accepts its absence and refuses a malformed one. A
found or moved resolution clears it with the ambiguity; a missing entry keeps it as last known data. `midigenesis_ws
library list` prints each copy's facts after its `copy:` line; `--json` carries `locations` through the same writer.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core workspace library (MG-334) | **Storage**: the library
JSON file `mg.workspace.library/1` (optional key) | **Testing**: `tests/core_standalone/workspace_library_locations_check.cpp`
as CTest `backlog.cap_0573.ac01_library_facts_per_location` (tests/workspace_import.cmake) | **Target Platform**: Windows
x64; Linux/macOS CI | **Project Type**: desktop application, core library and CLI | **Constraints**: Qt-free core; schema
name unchanged; older files byte-identical on re-save | **Scale/Scope**: about 80 lines of code, one test

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free core | Pass: library index is mg_core |
| V Verification | Pass: hand oracle for facts per location; independent old-format fixture text; planted fault (newest-only) |
| Studio 2.0 / workspace rules | Pass: optional field, older records and hashes unchanged, never writes a workspace, never chooses a copy |
| VII Privacy | Pass: paths under folders the musician chose to index, as before; no song content |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/workspace/library_index.h   (LocationFacts, LibraryEntry::locations)
src/workspace/library_index.cpp                 (rebuild, writer, reader, resolve)
src/cli_ws/ws_cli.cpp                           (printEntry: facts after each copy line)
tests/core_standalone/workspace_library_locations_check.cpp (new)
tests/workspace_import.cmake                    (register backlog.cap_0573.ac01_library_facts_per_location)
```

**Structure Decision**: existing modules; no new schema name.

## Goldens

No golden changes. The CLI text for entries without per-location records is unchanged; the interface index lists
schemas and commands only (no new schema literal or command).
