# Implementation Plan: Same deep-path archive failure code from client and CLI

**Branch**: `feat/mg-1246-1283-portability-export` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

Builds on MG-1282's `ws.archive.path_too_long`. (1) In `exportArchive`, a failure of the backup snapshot step or of
the read-back extraction whose path is at or over the Windows limit is returned as `ws.archive.path_too_long` with the
path-length message (helper `pathLengthFailure(path, folder)`), so a step the bound did not predict still gives the one
code. (2) A new client/CLI parity CTest `cli.studio_client_archive_deep_path` (tests/r6/operator/client) runs the
planted deep export once through the studio client and once directly, at equal depth, and compares code, exit and
message cause.

## Technical Context

**Language/Version**: C++20; the client is the existing Python studio client (scripts/experiments/studio.py), driven
from a CMake test script like the MG-752 tests (no new Python file; the script text lives in the .cmake driver as
client_parity does)
**Testing**: new `cli.studio_client_archive_deep_path`; MG-752 parity shards unchanged
**Constraints**: codes for short-path failures unchanged (FR-004)

## Constitution Check

Studio rules (one durable service for CLI, client, MCP): one code for one cause across surfaces. Python stays a short
test script in the existing client test family (CLAUDE.md experiments exception covers the client). PASS.

## Project Structure

```text
src/workspace/archive.cpp                         # reclassify path-length failures at snapshot / extraction
tests/r6/operator/client/client_archive_deep_path.cmake  # new client vs CLI test
tests/r6/operator/client/client.cmake or CMakeLists # registration (Qt builds with Python)
```

## Complexity Tracking

None.
