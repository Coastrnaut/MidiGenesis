# Implementation Plan: Version record chain checked from the first version (MG-2178)

**Branch**: `feat/spec-ahead-1` (spec ahead; a build agent implements later) | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Every version saved through `WorkspaceService` (the root at `create`, src/workspace/service.cpp:471, and every commit,
service.cpp:832, which also carries merges and restores of one version) gets a `recordHash`: SHA-256 over its record
fields in a fixed order plus its parents' recorded hashes, written in the same store transaction. `midigenesis_ws
validate` (src/cli_ws/ws_cli.cpp, beside the MG-1718 audit-chain block) reads every version in sequence order from the
first, recomputes each chained hash and reports a version-chain section. Versions written before the migration stay
unchained (old route). The design copies the MG-1718 provider audit chain (include/midigenesis/workspace/provider_audit.h
`verifyAuditChain`, migration 0011).

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang dev builds)
**Primary Dependencies**: mg_core workspace (`store.h` RevisionRecord, `service.cpp`, `store.cpp` MemoryWorkspaceStore,
`content_hash.h` SHA-256 helper); mg_workspace_qt `sqlite_store.cpp` (column read/write, migration); `mg_ws_cli`
`ws_cli.cpp` validate
**Storage**: new migration `NNNN_revision_record_chain.sql` (next free number at implement time; 0012 and 0013 are
planned by MG-2529 and MG-2449): one nullable column `revisions.record_hash` with the 0011 CHECK (64 lowercase hex or
NULL)
**Testing**: new Qt-free program `revision_chain_check` (tests/core_standalone/) registered as
`backlog.cap_0542a.ac01_verify_revision_and_provenance_hashes` in tests/workspace/CMakeLists.txt; a folder-level slot
`revisionChainDetectsEdit` added to tests/workspace_qt/test_ws_cli_audit_chain.cpp registered as
`backlog.cap_0542a.ac01_validate_folder` in tests/workspace_cli.cmake; existing `backlog.cap_0262.ac01_audit_chain_detects_edit`,
`workspace.rescue_procedure`, `core.workspace_service_standalone` unchanged
**Target Platform**: Windows x64 of record; Linux/macOS dev builds
**Project Type**: desktop app with a Qt-free core and CLI
**Performance Goals**: validate of 1,000 versions at most 2 s slower (one SHA-256 per version)
**Constraints**: mg_core Qt-free; validate read-only and offline; no fingerprint ever recomputed into the store
**Scale/Scope**: ~150 lines core, one migration, ~40 lines SQLite, ~40 lines validate, one test program

## Constitution Check

- I/II Qt-free core: hash rule and verifier in mg_core (`revision_chain.h/.cpp`). PASS
- Studio 2.0 single durable service: the hash is written inside the service's existing commit transaction. PASS
- Migration rule: additive nullable column in a new numbered migration; 0001..0011 untouched. PASS
- VI honest claims: the trusting-reader limit is stated in docs (FR-006). PASS
- VII privacy: hashes over existing fields only; nothing new stored that is personal. PASS
Post-design re-check: PASS.

## Project Structure

```text
include/midigenesis/workspace/revision_chain.h      # revisionRecordHash(), RevisionChainReport, verifyRevisionChain()
src/workspace/revision_chain.cpp
include/midigenesis/workspace/store.h               # RevisionRecord.recordHash (optional); StoreReader::revisionsInSequence()
src/workspace/store.cpp                             # MemoryWorkspaceStore keeps recordHash, lists revisions by sequence
src/workspace/service.cpp                           # set recordHash before both insertRevision calls (parents read in the same tx)
src/workspace/schema/NNNN_revision_record_chain.sql, src/workspace/schema.cpp   # pinned SHA-256
src/workspace_qt/sqlite_store.cpp                   # read/write record_hash; revisionsInSequence
src/cli_ws/ws_cli.cpp                               # validate: revisionChain section, problems
tests/core_standalone/revision_chain_check.cpp, tests/workspace/CMakeLists.txt
tests/workspace_qt/test_ws_cli_audit_chain.cpp, tests/workspace_cli.cmake
docs/cli/README.md (validate row, line ~4081), docs/architecture/README.md (migration table, line ~783)
```

**Structure Decision**: one new core unit beside provider_audit; no GUI. Shared with: MG-2529 and MG-2449 (migration
numbering, schema.cpp list); MG-1718 owners (validate output block, append-only).

## Splits

None (validate is a CLI; no studio window part).

## Complexity Tracking

None.
