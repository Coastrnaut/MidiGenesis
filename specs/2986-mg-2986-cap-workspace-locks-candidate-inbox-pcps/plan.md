# Implementation Plan: Provider alternate kept in the candidate inbox (MG-2986)

**Branch**: `feat/r7-g029-song` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

`ReceiptInput` (the request journal's landing, MG-339) gains `nativeFallback` and an optional `alternate` (a complete
proposed version and its provenance). With an alternate, `RequestJournal::recordReceipt` validates the alternate with
the same checks as the main result, then in the same write transaction stores a second candidate (same task and
attempt) and a second pending proposal; it writes `source`/`alternate` into the main candidate's provenance and
`source`/`alternate_of` into the alternate's, and names the alternate in the `candidate.received` event. `Receipt` gains
the alternate's candidate and proposal ids. Without an alternate nothing changes.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets)
**Primary Dependencies**: mg_core workspace (request_journal, envelope, store), orchestration lock checks
**Storage**: existing candidates/proposals rows and blobs (no schema change)
**Testing**: Qt-free mg_core_tests program over the memory store (pattern of workspace_receipt_check)
**Target Platform**: Windows x64 (Linux/macOS dev builds)
**Project Type**: library
**Performance Goals**: one extra candidate write per landing with an alternate
**Constraints**: Qt-free; one transaction; locks and stale base refused; new-songs-only (no alternate = byte-identical behaviour); no provider; no metric rows
**Scale/Scope**: request_journal.h/.cpp edits, one test, registration

## Constitution Check

- Single durable workspace service and atomic commits: both candidates in one transaction. PASS
- Locks enforced and transactional: the alternate passes the same lock and heard-as-before checks. PASS
- Persist every validated output before display: the alternate is stored, not dropped. PASS
- No silent fallback: the pair is explicit and marked by source. PASS
- Qt-free core; offline. PASS

## Project Structure

```text
include/midigenesis/workspace/request_journal.h   (ReceiptInput.nativeFallback/alternate, Receipt alternate ids)
src/workspace/request_journal.cpp                  (validation, second candidate/proposal, links, event)
tests/core_standalone/mg2986_provider_alternate.cpp (new)
tests/workspace/CMakeLists.txt                     (registration)
tests/governance/gate_core_step/core-step-dropped-tests.tsv (row)
```

**Structure Decision**: extend the existing landing path; no new component.

## Complexity Tracking

None.
