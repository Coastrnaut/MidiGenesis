# Tasks: MG-1492

**Tests**: requested by the ledger acceptance.

## Phase 1: User Story 1 (P1)

- [X] T001 [US1] `fill_before` input and region in `rhythm.apply`, src/mcp/tools/rhythm_tools.cpp (FR-001, FR-004)
- [X] T002 [US1] Engine restore op so only the fill bar changes, src/mcp/tools/rhythm_tools.cpp (FR-002, FR-005)
- [X] T003 [US1] Catalog and boundary rows, tests/resources/generated/mcp/tool-catalog.md, tests/ai/boundary/free-text-fields.tsv (FR-001)
- [X] T004 [US1] Slot `TestMcpRhythm::fillBeforeSectionLastBarOnly`, tests/unit/test_mcp_rhythm.cpp, registered as backlog.cap_0161.ac01_drum_fill_last_bar_only (FR-001..FR-005)
- [X] T005 [US1] Keep the previewed change and undo it in the same test, tests/unit/test_mcp_rhythm.cpp (FR-003)

## Phase 2: Checks

- [ ] T006 Run backlog.cap_0161.ac01_drum_fill_last_bar_only and the MCP suite (SC-001, SC-002)
- [ ] T007 Fail check: let the fill reach the bar before, see the test fail, restore, record in quickstart.md (SC-001)

## Dependencies

T001 before T002 and T004; T005 after T004; T006 and T007 last. The window route is not a task here (spec, Out of scope).
