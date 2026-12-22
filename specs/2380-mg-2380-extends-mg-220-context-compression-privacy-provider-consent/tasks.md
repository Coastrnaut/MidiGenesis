# Tasks: Output headroom before a long request (MG-2380)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/output-headroom.md

## Phase 1: Setup

- [X] T001 Write RESUME.md in specs/2380-mg-2380-extends-mg-220-context-compression-privacy-provider-consent/RESUME.md

## Phase 2: Foundational

- [X] T002 Add `OutputHeadroom` and `outputHeadroom(window, estimatedInput, requestedOutput)` ("absent or <= 0 = not stated"; left = max(0, window - input); fits unknown when the window or the output limit is not stated; shortfall = max(0, requested - left)) with the contract lines in include/midigenesis/orchestration/context_compression.h and src/orchestration/context_compression.cpp

## Phase 3: User Story 1 (P1)

**Independent test**: backlog.r8_107.ac01 and backlog.r8_107.ac02

- [X] T003 [US1] Check program tests/core_standalone/mg2380_output_headroom_check.cpp: mode `headroom` (the 4 spec scenarios, no-limit and non-positive window edges, planted input-only statement refused); mode `schema` (compressContext of a minimal snapshot: schema "midigenesis.context", version 1, and a stated headroom leaves the summary text byte-identical)
- [X] T004 [US1] Register backlog.r8_107.ac01 (headroom) and backlog.r8_107.ac02 (schema) in tests/privacy_provider.cmake

## Phase 4: Polish

- [ ] T005 Build, run the quickstart regex plus `^governance\.(interface_index|r6_test_honesty)$`, fill plan Results, delete RESUME.md

## Dependencies

T002 -> T003 -> T004 -> T005.

## Strategy

Single story; the whole part is the MVP.
