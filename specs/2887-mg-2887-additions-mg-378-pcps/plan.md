# Implementation Plan: MG-2887 An edited AI draft is tracked through approval

**Branch**: `feat/r7-g026-workspace` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

`ChangeRequest` gains an optional `draftSource` (a version id), accepted only for kind approval and only when the version
exists (`ws.service.draft_source` otherwise). The commit record of that approval gains the key `draft_source`
`{"revision": <id>, "hash": <the draft version's envelope hash>}`, written only when set, like MG-1236's `plan_origin`, so
every other record keeps its bytes. `RevisionMetadata` gains `draftSource` (revision and hash) and `editedBeforeApproval`
(the draft hash differs from the approval's result hash). The reader accepts the key in the known-key list, checks its
shape and, when the draft version exists, that the stored hash matches it (damaged record otherwise).

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: MG-378 revision metadata, workspace service | **Storage**: one
optional key in the `revision.committed` event payload | **Testing**: the MG-378 fixture
`tests/core_standalone/workspace_revision_metadata_check.cpp` (CTest name as registered in tests/workspace_versions.cmake),
new rows for the edited and unedited approval, refusals, a damaged record and the planted faults | **Target Platform**:
Windows x64; Linux/macOS CI | **Constraints**: Qt-free core; older records byte-identical; no prompt stored |
**Scale/Scope**: about 60 lines of service code, fixture additions

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free core | Pass |
| Workspace rules | Pass: one service, the same transaction, optional key, older records unchanged |
| VII Privacy | Pass: ids and hashes only; the sentinel prompt check is extended to the new rows |
| V Verification | Pass: hand oracle rows; planted faults |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/workspace/service.h   (ChangeRequest::draftSource, DraftSource, RevisionMetadata fields)
src/workspace/service.cpp                 (validate, write, read)
tests/core_standalone/workspace_revision_metadata_check.cpp (rows and refusals)
```

## Goldens

None: the key is written only by approvals naming a draft; no stored fixture contains one.
