# Implementation Plan: Compile recall in the revision record (MG-3053)

**Branch**: `feat/r7-g029-song` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/3053-mg-3053-cap-provenance-audit-revision-record-eng/spec.md`

## Summary

`CompileRequest` (plan_bridge) gains an optional source identity. When it is set, `compilePlan` passes a
`CompileRecall` (the exact source text and the identity) to `DocumentBridge::commitCompiled`, which puts it on the
`ChangeRequest`. The service validates it (kind `mgl_compile` only, identity 1..128 printable bytes, input <= 1 MiB;
`ws.service.recall`) and writes a `recall` object into the `revision.committed` payload in the same transaction:
`{input, source, event_digest}`, where `input` names a `draft` blob of the same transaction holding the text. `revisionMetadata` reads it back into `RevisionMetadata::recall` after
checking the key set, the hash of the input and the kind; any mismatch is the existing damaged-history refusal. A new
Qt-free function `canonicalEventDigest(const Composition&)` computes the played-note digest. Without a source identity
nothing changes: no key is written and every existing payload reads as before.

## Technical Context

**Language/Version**: C++20, mg_core (src/workspace)
**Primary Dependencies**: workspace service and document bridge (MG-326/328), `sha256Hex` (core/project.h)
**Storage**: the existing `revision.committed` event payload (no migration, no schema change)
**Testing**: `mg_core_tests` program `mg3053_compile_recall`, test `backlog.mg3053.ac01_compile_recall_stored`
**Target Platform**: Windows x64 (record), Linux, macOS
**Project Type**: library inside mg_core
**Performance Goals**: N/A (one hash per compile)
**Constraints**: Qt-free; new-songs-only (absent field = old route, stored payloads unchanged); no provider; no metric rows
**Scale/Scope**: 1 new header/source, small edits to service.h/.cpp, document_bridge.h/.cpp, plan_bridge.h/.cpp; 1 test

## Constitution Check

- Qt-free core: all code in src/workspace and core headers. PASS.
- Single durable workspace service, atomic commits (Round 3 rules): the recall is written in the commit's transaction
  by the one commit path. PASS.
- Preserve stored projects and fixture hashes: an absent source identity writes no new key. PASS.
- Locks and stale revisions: unchanged (the commit path still refuses them before writing). PASS.
- Offline, no provider. PASS.

Re-check after Phase 1: PASS.

## Project Structure

```text
include/midigenesis/workspace/compile_recall.h    # new: CompileRecall, RecallRecord, canonicalEventDigest, limits
src/workspace/compile_recall.cpp                  # new
include/midigenesis/workspace/service.h           # ChangeRequest::recall, RevisionMetadata::recall
src/workspace/service.cpp                         # validate, write "recall", read and check it
include/midigenesis/workspace/document_bridge.h   # commitCompiled(..., recall = nullopt)
src/workspace/document_bridge.cpp
include/midigenesis/workspace/plan_bridge.h       # CompileRequest::sourceId
src/workspace/plan_bridge.cpp                     # pass the recall on the compiled version only
tests/core_standalone/mg3053_compile_recall.cpp   # new test program
tests/workspace/CMakeLists.txt                    # registration
tests/governance/gate_core_step/core-step-dropped-tests.tsv  # one row
```

**Structure Decision**: follow MG-1236 (plan origin) and MG-2887 (draft source): an optional request field, one more
payload key written only when set, checked on read.

## Complexity Tracking

None.
