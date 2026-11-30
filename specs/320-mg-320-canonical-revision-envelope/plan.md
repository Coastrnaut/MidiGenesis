# Implementation Plan: MG-320 Canonical revision envelope

**Branch**: `worktree-agent-abdf3ed4e67dba437` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Add `content_hash.h` (blob kinds, `contentHash` = SHA-256 of `"mgblob1 <kind> <size>\0" + bytes` via the existing
`mg::sha256Hex`) and `envelope.h` (RevisionEnvelope, canonical encode/decode, invariants, revision token, manual-edit /
attach / constraint transitions) to the core `workspace` module. Reuse instead of re-implementing: expose
`orch::lockSummaryOf`, `orch::lockSummaryToJson`, `orch::validateConstraints` and `orch::constraintFromJson` from the
existing `state.cpp` (refactoring `buildSnapshot`/`snapshotToJson` to use them, behaviour unchanged), reuse
`orch::lockViolations` for manual edits, `mgl::toJson/fromJson/sameAst` for the plan, `toJson/compositionFromJson`
and `validateComposition` for the score. No MGL compilation anywhere in the envelope.

## Technical Context

**Language/Version**: C++20 MSVC /W4 /WX; Python 3 stdlib for the hash oracle
**Primary Dependencies**: mg_core (core, mgl, orchestration); no new third-party code
**Testing**: `core.workspace_envelope_standalone` (C++); `governance.workspace_envelope_oracle` (Python hashlib
recomputes every dumped component name; independent SHA-256 implementation)
**Constraints**: Qt/network/I-O free; deterministic; existing orchestration tests must stay green after the refactor
**Scale/Scope**: 2 headers, 2 sources, small state.h/state.cpp refactor, 1 C++ test, 1 Python oracle

## Constitution Check

| Principle | Status |
|---|---|
| II Deterministic core | Pass: encoding is deterministic; golden hash pinned |
| III Modular | Pass: reuses orchestration/MGL contracts; no new compiler |
| V Test-first | Pass: red build before implementation |
| VI Honest | Pass: JCS conformance not claimed; "independent" = separate SHA-256 implementation in the oracle |
| Studio 2.0 | Pass: no silent recompilation; detached state explicit |

## Project Structure

```text
include/midigenesis/workspace/content_hash.h, envelope.h
src/workspace/content_hash.cpp, envelope.cpp
include/midigenesis/orchestration/state.h, src/orchestration/state.cpp   # expose lock/constraint helpers
tests/core_standalone/workspace_envelope_check.cpp
tests/scripts/test_workspace_envelope.py
tests/CMakeLists.txt
```

## Complexity Tracking

| Item | Why | Alternative rejected |
|---|---|---|
| Edit to shared orchestration/state.* | reuse the existing lock-summary and constraint validation (autocreator.md: reuse state logic) | copying the logic would create a second, drifting definition |
