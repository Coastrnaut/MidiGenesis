# Tasks: Compile recall in the revision record (MG-3053)

**Input**: Design documents from `specs/3053-mg-3053-cap-provenance-audit-revision-record-eng/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/compile-recall.md

**Tests**: requested (FR-007: `backlog.mg3053.ac01_compile_recall_stored`).

## Phase 1: Setup

- [X] T001 Register program `mg3053_compile_recall` (mg_core_tests, tests/core_standalone/mg3053_compile_recall.cpp) and test `backlog.mg3053.ac01_compile_recall_stored` (PASS_REGULAR_EXPRESSION "mg3053_compile_recall ac01: OK") in tests/workspace/CMakeLists.txt; add its sorted row to tests/governance/gate_core_step/core-step-dropped-tests.tsv

## Phase 2: Foundational

- [X] T002 Create include/midigenesis/workspace/compile_recall.h and src/workspace/compile_recall.cpp: `CompileRecall {input, source}`, `RecallRecord {input, inputHash, source, eventDigest}`, limits "source 1..128 bytes, no control characters; input 1..1048576 bytes", `validateCompileRecall` (`ws.service.recall`), `canonicalEventDigest(score)` per research R2

## Phase 3: User Story 1 - recall what a version was compiled from (P1)

**Goal**: FR-001, FR-002, FR-003, FR-006. **Independent Test**: ac01 parts 1-3.

- [X] T003 [US1] Add `std::optional<CompileRecall> recall` to `ChangeRequest` and `std::optional<RecallRecord> recall` to `RevisionMetadata` in include/midigenesis/workspace/service.h
- [X] T004 [US1] In src/workspace/service.cpp: refuse recall unless kind `mgl_compile` and valid (`ws.service.recall`); write `"recall": {input, input_hash, source, event_digest}` into the commit payload only when set; add `recall` to the reader's key set and read it back with the checks of data-model.md (else the existing damaged-history mismatch)
- [X] T005 [US1] Add an optional `recall` parameter (default none) to `DocumentBridge::commitCompiled` in include/midigenesis/workspace/document_bridge.h and src/workspace/document_bridge.cpp
- [X] T006 [US1] Add `std::optional<std::string> sourceId` to `CompileRequest` (include/midigenesis/workspace/plan_bridge.h); in src/workspace/plan_bridge.cpp pass `CompileRecall{req.source, *sourceId}` to the compiled version only (never the lock-change version)
- [X] T007 [US1] Test parts 1-3 in tests/core_standalone/mg3053_compile_recall.cpp: compile with a source -> metadata recall equals input text, source and recomputed digest; compile without -> no recall and payload has no `recall` key; a changed byte of the stored input -> damaged history; invalid values (empty/129-byte/control source, recall on a manual edit) refused with nothing stored

## Phase 4: User Story 2 - played change versus byte change (P2)

**Goal**: FR-004, FR-005. **Independent Test**: ac01 part 4.

- [X] T008 [US2] Test part 4 in tests/core_standalone/mg3053_compile_recall.cpp: rename a track and renumber note ids (digest kept); change pitch, start, length, velocity, channel, program (digest changes each time); an empty score has a digest

## Phase 5: Polish

- [X] T009 Build mg_core_tests; run `^backlog\.mg3053\.` and `^core\.workspace_(plan_origin|revision_metadata)` (unchanged)
- [X] T010 Planted fault: the service does not write `recall`; ac01 fails; record here; record the CLI/MCP split

## Dependencies

T001, T002 first; T003 -> T004 -> T005 -> T006 -> T007; T008 needs only T002; T009-T010 last.

## Parallel opportunities

T008 can be written beside T003-T006 (it uses only the digest).

## Implementation strategy

MVP is US1 (AC-1); US2 makes the digest trustworthy for comparison.

## Implementation notes (2026-12-22)

- T004: the input text is a `draft` blob of the commit transaction and the payload holds `{input: <blob hash>, source,
  event_digest}` (an event payload is capped at 16 KiB; the input may be 1 MiB). data-model.md, research.md R1, the
  contract and plan.md say so. A changed byte fails the verified blob read and is reported as `ws.service.metadata`.
- T009: mg_core_tests built; `backlog.mg3053.ac01_compile_recall_stored`, `core.workspace_plan_origin` and
  `core.workspace_revision_metadata_standalone` pass.
- T010: planted fault (the service never writes `recall`) failed ac01 at line 95; clean rebuild passes.
  Split: `studio plan apply --source-id` and an MCP field that pass `CompileRequest::sourceId` (follow-up id).
