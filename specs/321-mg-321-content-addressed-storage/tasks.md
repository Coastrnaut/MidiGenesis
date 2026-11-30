# Tasks: MG-321 Content-addressed storage

**Input**: specs/321-mg-321-content-addressed-storage/ (plan, spec, data-model, contracts/blob-store.md)
**Tests**: required, written first.

## Phase 1: Setup

- [X] T001 Confirm MG-320 content_hash.h is available in the core module

## Phase 2: Foundational (tests first)

- [X] T002 Write tests/core_standalone/workspace_blob_check.cpp (dedupe, kind separation, verified reads, expected kind, bad hash, not found, empty payload, corruption on read and verifyAll, re-put over corrupt copy refused, simulated collision refused, putExpected mismatch, other store does not answer, size bound 16/17 bytes and 64 MiB constant, 8-thread dedupe, envelope components stored once and decoded from the store)
- [X] T003 Register CTest `core.workspace_blob_standalone`; red phase log .autonomy/evidence/MG-321/red-phase-build.log

## Phase 3: User Story 1 - dedupe (P1)

- [X] T004 [US1] Implement BlobRef/PutResult/BlobStats/BlobProblem, BlobStore interface and MemoryBlobStore::put (dedupe with byte comparison) in include/midigenesis/workspace/blob_store.h and src/workspace/blob_store.cpp

## Phase 4: User Story 2 - corruption (P1)

- [X] T005 [US2] Implement verified get (ws.blob.bad_hash|not_found|corrupt|kind), verifyAll and the corruptForTest hook

## Phase 5: User Story 3 - hashes are not authorization (P1)

- [X] T006 [US3] Implement putExpected (ws.blob.hash_mismatch), collision refusal (ws.blob.collision), size bound (ws.blob.too_large) and document the no-authorization rule in the header

## Phase 6: Polish

- [X] T007 Build Release (Debug skipped per lead speed rule 2026-11-30), targeted ctest, core-only build/ctest; logs to .autonomy/evidence/MG-321/
- [X] T008 Commit MG-321 scoped

## Dependencies

T001 -> T002 -> T003 (red) -> T004 -> T005 -> T006 -> T007 -> T008.
