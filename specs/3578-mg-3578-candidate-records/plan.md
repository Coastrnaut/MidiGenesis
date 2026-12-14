# Implementation Plan: Candidate records

**Branch**: `feat/mg-3575-3579-protect-writes` | **Date**: 2026-12-14 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free candidate record and store in mg_core (generators). A scoped proposal plus its tool details becomes a record with
a content hash; the store keeps, edits, discards, approves once (with every refusal of the spec) and undoes exactly.

## Technical Context

**Language/Version**: C++20 | **Dependencies**: mg_core only (edit.h for ScopedProposal and canonicalEventHash,
core/project.h for sha256Hex) | **Storage**: in memory, owned by the caller | **Testing**: `candidate_record_core_check`,
test `core.candidate_records`, written, not run | **Constraints**: Qt-free, no I/O, no provider calls; std::map for
ordered parameters (no unspecified-order sort; rule 22 needs no row)

## Constitution Check

| Principle | Status |
|---|---|
| Qt-free core | Pass |
| User approval, transactional change, locks | Pass: the store never writes the song; the caller commits the returned result through the existing approval path (locks and base rechecked there) |
| Privacy: no credentials or transcripts in records | Pass: FR-007 fields only |
| Fixture hashes | Pass: no existing output changes |

## Project Structure

```text
include/midigenesis/generators/candidate_record.h   NEW
src/generators/candidate_record.cpp                  NEW (glob)
tests/core_standalone/candidate_record_check.cpp     NEW
tests/generators/CMakeLists.txt                      EDIT register core.candidate_records
```

## Design

- `CandidateDetails { parentIds, tool, toolVersion, parameters (std::map<string,string>), seed }`.
- `CandidateRecord { id, details fields, baseToken, baseHash, resultHash, scope, added, removed, approval }`.
- `recordText(r)`: one line per field, fixed order, approval left out; `recordHash(r)` = sha256Hex(recordText(r)).
- Hashes of compositions: `edit::canonicalEventHash(c)` (all tracks).
- `CandidateStore`:
  - `keep(proposal, details)` → id; `candidate.unchanged` when result and base have equal event hashes.
  - `edit(parentId, newResult, details)` → child id; parentIds = {parentId}; base, base token and scope of the parent.
  - `discard(id)`; `candidate.approved` for an approved one.
  - `approve(id, current, currentToken, approver, label)` → Result<Composition>; order of checks: unknown, altered, applied,
    sibling_approved, stale (token differs or the current event hash differs from the base hash).
  - `undo(id, current)` → Result<Composition> the base; `candidate.stale` unless approved and current is at the result hash.
  - `adopt(record, base, result)`: stores as given (FR-008); `candidate.duplicate` when the id is already kept.
  - `find(id)` → pointer to the record or null.
- Siblings: candidates whose parentIds share an id with the candidate's parentIds; a candidate with no parent has none.
