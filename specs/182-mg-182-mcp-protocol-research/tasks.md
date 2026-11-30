# Tasks: MG-182 MCP protocol research

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/protocol.md, quickstart.md
**Tests**: required (test-first; red phase recorded before implementation)

## Phase 1: Setup

- [X] T001 Add the `mg_mcp` STATIC library (globs `src/mcp/*.cpp` except `main.cpp`, links `mg_core` only, `mg_apply_flags`) to src/CMakeLists.txt and wire `test_mcp_*` QtTests to link `mg_mcp` plus a Qt-free `mcp_core_check` (CTest `core.mcp_standalone`, PASS_REGULAR_EXPRESSION "mcp_check: OK") in tests/CMakeLists.txt (FR-004)

## Phase 2: Foundational

- [X] T002 Declare the contract API (revisions `2026-07-28`/`2025-11-25`, `_meta` key constants, six error codes, `ProtocolError`, `Message`, `Envelope`, `classifyMessage`, `parseMessageLine`, `VersionDecision`, `selectModernVersion`, `LegacyDecision`, `negotiateLegacyVersion`, `unsupportedRevisionError` with requested "clipped to 64 bytes | null", `missingMetadataError`, `errorResponse`, `resultResponse`) in include/midigenesis/mcp/protocol.h, with a stub src/mcp/protocol.cpp that returns placeholder values (FR-002, FR-003, FR-007)
- [X] T003 Write the oracle fixture tests/fixtures/mcp/version_cases.json: client message shapes adapted from the official examples (research.md P2, P3, P4, P7) with expected outcome (modern ok / -32022 with supported+requested / -32602 / legacy selected revision / envelope -32600/-32700) (FR-003, FR-005, FR-008)
- [X] T004 Write failing tests: every fixture case, envelope negatives (array batch, null id, bool id, wrong jsonrpc, missing method, client response, non-object params, unparseable line, oversized line), allowed-code set, 64-byte clipping, revision list equals the `Supported revisions:` line of docs/mcp/protocol.md, in tests/unit/test_mcp_protocol.cpp and tests/core_standalone/mcp_check.cpp; record the red build/test log in .autonomy/evidence/MG-182/red-phase-build.log (FR-002, FR-003, FR-005, FR-007, FR-008)

## Phase 3: User Story 1 - Pinned, sourced protocol decision (P1)

- [X] T005 [US1] Implement src/mcp/protocol.cpp per contracts/protocol.md (bounded parse depth 64 / 1 MiB, envelope rules, modern and legacy selection, response builders) (FR-003, FR-007, FR-008)
- [X] T006 [US1] Write docs/mcp/protocol.md: research record (official URLs P1..P10 with access date 2026-11-30 and exact facts), `Supported revisions: 2026-07-28, 2025-11-25`, transport decision (stdio only, no listener), error-code policy (FR-001, FR-002, FR-004, FR-007)

## Phase 4: User Story 2 - Compatibility matrix (P1)

- [X] T007 [US2] Add the compatibility matrix to docs/mcp/protocol.md: protocol-era rows (modern supported, modern unsupported, modern missing metadata, legacy 2025-11-25, legacy older 2025-06-18, legacy unknown, batch) each naming `test_mcp_protocol` / `core.mcp_standalone`, and Claude Desktop / Claude Code rows labelled "documented, not tested here" (FR-005)

## Phase 5: User Story 3 - Claude Desktop / Claude Code recipe (P2)

- [X] T008 [US3] Add the Windows registration recipe to docs/mcp/protocol.md (Claude Desktop `%APPDATA%\Claude\claude_desktop_config.json` `mcpServers` entry and log locations; Claude Code `claude mcp add --transport stdio <name> -- <exe>` and `.mcp.json`; output-size limits), stating it is unverified against the real apps and that the executable arrives in MG-184 (FR-006)

## Phase 6: Polish

- [X] T009 [P] Link docs/mcp/protocol.md from specs/182-mg-182-mcp-protocol-research/research.md and confirm `python -I scripts/threat_check.py` and `python -I scripts/arch_check.py` stay clean with the new src/mcp files (FR-004)
- [X] T010 Run Debug/Release/core gates; store raw logs with exit codes and test counts in .autonomy/evidence/MG-182/ (SC-004)

## Dependencies

T001 → T002 → T003 → T004 (red) → T005 → T006 → T007 → T008 → T009 → T010.

## Parallel Examples

T006-T008 (docs) can be written alongside T005 once T004 is red; T009 independent of T005.

## Implementation Strategy

MVP = US1 (constant + selection logic + record); US2 matrix proves acceptance; US3 is documentation.
