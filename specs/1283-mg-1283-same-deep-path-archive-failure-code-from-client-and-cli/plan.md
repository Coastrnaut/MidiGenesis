# Implementation Plan: Same deep-path archive failure code from client and CLI

**Branch**: `feat/mg-1246-1283-portability-export` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

Builds on MG-1282's `ws.archive.path_too_long`. (1) The up-front check of MG-1282 runs before the
backup snapshot and the read-back extraction and bounds every file they write, so both surfaces get the one code and
those steps keep their own codes for other causes (no extra code; revised at converge, T006). (2) A new client/CLI parity CTest `cli.studio_client_archive_deep_path` (tests/r6/operator/client) runs the
planted deep export once through the studio client and once directly, at equal depth, and compares code, exit and
message cause.

## Technical Context

**Language/Version**: C++20; the client is the existing Python studio client (scripts/experiments/studio.py), driven
from a CMake test script like the MG-752 tests (no new Python file; the script text lives in the .cmake driver as
client_parity does)
**Testing**: new `cli.studio_client_archive_deep_path`; MG-752 parity shards unchanged
**Constraints**: codes for short-path failures unchanged (FR-004)
**Names moved from spec.md on 2026-12-25**: the backup snapshot step is `createBackup`, the read-back extraction step is
`inspectArchive`; the test lives in tests/r6/operator/client (client_archive_deep_path.cmake, with the MG-752 Client
driver); the client's answer is its JSON envelope, and the parity comparison is MG-752's parity normalisation. The code
comes from the shared up-front check in src/workspace/archive.cpp:357; the test compares exit and code at
client_archive_deep_path.cmake:49-56 (exit 7 on Windows).

## Constitution Check

Studio rules (one durable service for CLI, client, MCP): one code for one cause across surfaces. Python stays a short
test script in the existing client test family (CLAUDE.md experiments exception covers the client). PASS.

## Project Structure

```text
src/workspace/archive.cpp                         # up-front refusal (MG-1282); no later-step change
tests/r6/operator/client/client_archive_deep_path.cmake  # new client vs CLI test
tests/r6/operator/client/client.cmake or CMakeLists # registration (Qt builds with Python)
```

## Complexity Tracking

None.
