# Implementation Plan: Compact portable archive with in-house DEFLATE (MG-3851)

**Branch**: `feat/g-splits-2` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

A new Qt-free DEFLATE module in the workspace core: `deflateBytes` (LZ77 with a hash-chain matcher, fixed-Huffman
blocks, a stored block for empty input) and `inflateBytes` (stored, fixed and dynamic blocks, bounded output, named
refusals). The container writer gets an option to compress each entry (kept only when smaller and within the ratio
limit); the container reader inflates method-8 entries in `extractContainerEntry` and `readContainerEntry`; the import
gate accepts method 8. `ArchiveRequest.compact` carries the option; the workspace command line gains `export --compact`.

## Technical Context

**Language/Version**: C++20
**Primary Dependencies**: none new (owner decision 321)
**Storage**: portable archive files (ZIP method 0 or 8)
**Testing**: new `core.archive_deflate` (vectors, planted corrupt streams, round trips, compressed container entries),
new `test_workspace_archive_compact` (Qt: 200-version history compact export and import), existing archive tests
unchanged
**Constraints**: Qt-free core; archives without the option byte-identical; entries are compressed in memory per entry
(entries over 256 MiB are kept stored, so memory stays bounded)
**Scale/Scope**: a song database of a few MiB; assets up to 1 GiB stay stored above 256 MiB

## Constitution Check

- I Native toolchains: C++ only, no dependency, no download. PASS
- II Deterministic core: the writer is deterministic (same input, same bytes). PASS
- IV Verified correctness: vectors from the format description, CRC after inflation, round trips. PASS
- V Proportionate verification: small vectors every run; one Qt round trip. PASS
- VI Honest claims: "smaller than the snapshot" measured on a real 200-version history; the ratio is reported. PASS

## Project Structure

```text
include/midigenesis/workspace/deflate.h          # deflateBytes, inflateBytes
src/workspace/deflate.cpp
include/midigenesis/workspace/archive_container.h  # ContainerWriteOptions.deflate; method-8 reads
src/workspace/archive_container.cpp
src/workspace/archive_import.cpp                  # accept method 8
include/midigenesis/workspace/archive.h, src/workspace/archive.cpp  # ArchiveRequest.compact
src/cli_ws/ws_cli.cpp                             # export --compact
tests/core_standalone/archive_deflate_check.cpp, tests/workspace_qt/test_workspace_archive_compact.cpp
tests/workspace_saving.cmake
```

## Complexity Tracking

| Item | Why needed | Simpler alternative rejected because |
|---|---|---|
| In-house DEFLATE (~400 lines) | owner decision 321: no dependency | a library (zlib, miniz) is a new dependency |
