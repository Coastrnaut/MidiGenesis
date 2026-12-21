# Tasks: Melody generation keeps fixed anchor notes

**Tests**: written and compiled under the owner's 2026-12-12 order; T007 is the run, done on 2026-12-21.

## Phase 1: User Story 1 (P1) MVP

- [X] T001 [US1] Declare `MelodyAnchor` and `anchoredMelody` in `include/midigenesis/generators/melody_search.h` (contract)
- [X] T002 [US1] Implement them in `src/generators/melody_search.cpp` (FR-001..FR-006); search_* strategies untouched
- [X] T003 [P] [US1] Write `tests/core_standalone/melody_anchor_check.cpp` and register `backlog.cap_0180.ac03_melody_keeps_anchor_notes` in `tests/generators/CMakeLists.txt`; compiles

## Phase 2: Requests and polish

- [X] T004 Post requests (anchor input surface, audit rows) in docs/lab/macos.md
- [X] T005 Build both macOS trees with warnings as errors
- [X] T006 Read the whole diff
- [X] T007 Test run on 2026-12-21 (batch D build): backlog.cap_0180.ac03_melody_keeps_anchor_notes passes

## Phase: Wiring (lead 2026-12-12 19:43 EST: done means reachable)

- [X] T008 MCP `melody.constrained` takes `anchors` (start, duration, pitch, velocity default 96; 1-64 items inside the span) and calls `gen::search::anchoredMelody` in `src/mcp/tools/melody_tools.cpp`; without anchors the route is unchanged; `tests/resources/generated/mcp/tool-catalog.md` lists the new optional parameter
- [X] T009 Test slot `constrainedAnchors` in `tests/unit/test_mcp_melody.cpp` (CTest `test_mcp_melody`): anchors kept exactly, leaps bounded, an anchor outside the span refused; written and compiled, not run
- T010 moved to MG-3812 (anchor notes in an MGL track section; this spec leaves MGL out)

## Phase 3: Convergence

- [X] T011 Plant an anchor that starts inside the last bar and ends past it in `tests/core_standalone/melody_anchor_check.cpp` and expect `melody.anchor_out_of_range`, written, not run, per amendment 001 anchor span (partial)
- [X] T012 Plant anchors covering every beat of the four bars in the same test and expect the result to equal the anchors (no free note, not an error), written, not run, per amendment 001 whole-span anchor (partial)
