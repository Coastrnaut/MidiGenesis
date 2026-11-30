# Implementation Plan: MG-321 Content-addressed storage

**Branch**: `worktree-agent-abdf3ed4e67dba437` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Add the Qt-free `BlobStore` interface and the thread-safe `MemoryBlobStore` reference implementation
(`include/midigenesis/workspace/blob_store.h`, `src/workspace/blob_store.cpp`) on top of the MG-320 `contentHash`.
Every put byte-compares dedupe hits, every get re-hashes the stored bytes, `putExpected` verifies caller hashes,
`verifyAll` re-hashes everything. Size bound 64 MiB equals the MG-319 `blobs.size` CHECK. The SQLite adapter (MG-323)
will implement the same interface over the `blobs` table.

## Technical Context

**Language/Version**: C++20 MSVC /W4 /WX
**Primary Dependencies**: mg_core (`workspace/content_hash.h`, `core/result.h`)
**Testing**: `core.workspace_blob_standalone`
**Constraints**: Qt/network/filesystem-free; thread-safe; no hash used as permission
**Scale/Scope**: 1 header, 1 source, 1 test

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free core | Pass |
| IV Bounded input | Pass: size limit, typed failures |
| V Test-first | Pass: red build first |
| VI Honest | Pass: collision handling proven with an injected hasher, not by finding a real collision |
| VII Privacy/security | Pass: hashes never authorization; store scoped to one workspace |

## Project Structure

```text
include/midigenesis/workspace/blob_store.h
src/workspace/blob_store.cpp
tests/core_standalone/workspace_blob_check.cpp
tests/CMakeLists.txt
```

## Complexity Tracking

None. The injectable hasher exists only to simulate a collision in tests; production uses `contentHash`.
