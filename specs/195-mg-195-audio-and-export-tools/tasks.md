# Tasks: MG-195 Audio and export tools

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/export-tools.md, quickstart.md
**Tests**: required (test-first; red phase recorded before implementation)

## Phase 1: Setup

- [X] T001 Declare `registerExportTools(ToolRegistry&)`, `kMaxExportBytes` (180000), `kPreviewSampleRate` (16000), `kMaxPreviewWavSeconds` (3) and `base64Encode` in include/midigenesis/mcp/music_tools.h with a stub src/mcp/export_tools.cpp registered from `builtinRegistry()` in src/mcp/tool_registry.cpp (FR-006)

## Phase 2: Foundational

- [X] T002 Write failing tests tests/unit/test_mcp_export.cpp: tools registered (class export, capabilities `export.render` + `score.read`, ASCII text, annotations readOnly/idempotent, no destination property); `confirmationRequired` (each tool refused with `mcp.export.not_confirmed` without the grant, before target resolution, no content); `noFileWritten` (recursive snapshot of the fixture folder before/after all exports equal; extra `path`/`destination` argument refused); `noFileWriteInSource` (no `ofstream`, `fopen`, `writeFileAtomic`, `renderWav`, `exportBundle`, `create_directory`, `rename(`, `remove(` in src/mcp/*.cpp other than read-only workspace code); `midiEqualsLibrary` (decoded base64 == `writeSmf(compositionToSmf)`, SHA-256, `readSmf` round trip, candidate export); `musicXmlEqualsLibrary` (text == `toMusicXml`, percussion listed unsupported, no structure issues); `previewEqualsLibrary` (metadata equals render+describe of the same excerpt; WAV clip parses to the reported frames; `seconds` 4 + `include_wav` -> `mcp.export.too_large`; silent window -120 dBFS); registry refuses `export.render` on read_only and export class without it; MG-195 step in tests/core_standalone/mcp_check.cpp; red log .autonomy/evidence/MG-195/red-phase-build.log (SC-001..SC-004)
- [X] T003 Add `SideEffect::Export` ("export"; annotations readOnlyHint true, idempotentHint true, destructiveHint false), capability `export.render` in `capabilitySet()` and the consistency rule (export class requires `export.render`, forbids `candidate.write`/`project.mutate`; other classes forbid `export.render`) in include/midigenesis/mcp/tool_registry.h and src/mcp/tool_registry.cpp; widen docs/mcp/tool-registry.schema.json enums (FR-006)
- [X] T004 Add `ToolContext::exportAllowed` (default false), `ServerOptions::grantExport`, pass it in `McpServer::toolsCall` (src/mcp/server.cpp), `--grant export.render` in src/mcp/main.cpp (unknown capability -> usage error, exit 2), and `setExportAllowed` in tests/support/mcp_workspace_fixture.h (FR-005)

## Phase 3: User Story 1 - Export as content (P1)

- [X] T005 [US1] Implement `export.midi` and `export.musicxml` (bytes <= 180000 else `mcp.export.too_large`; sha256; provenance `written_to_disk: false`) in src/mcp/export_tools.cpp (FR-001, FR-002, FR-004)
- [X] T006 [US1] Add test helper tests/tools/mcp_export_dump.cpp (writes the `export.musicxml` text for several plans into the build tree), tests/cmake/mcp_musicxml_xsd_test.cmake (validate with scripts/validate_musicxml.ps1 and the vendored XSD, negative control) and CTest `mcp.export_musicxml_xsd` in tests/CMakeLists.txt (SC-003)

## Phase 4: User Story 2 - Explicit confirmation (P1)

- [X] T007 [US2] Check `ctx.exportAllowed` first in every export handler (`mcp.export.not_confirmed`, message says how the user enables it) in src/mcp/export_tools.cpp (FR-005)

## Phase 5: User Story 3 - Audio preview (P2)

- [X] T008 [US3] Implement `export.audio_preview` (`seconds` 1..30 default 8, `include_wav` only when seconds <= 3, excerpt, 16 kHz oscillator render, mono, describe, optional WAV base64) in src/mcp/export_tools.cpp (FR-003)

## Phase 6: Polish

- [X] T009 Regenerate and review tools/list golden lines in tests/fixtures/mcp/interop/{legacy_2025-11-25,modern_2026-07-28}.expected.jsonl (export tools added only)
- [X] T010 [P] Document export tools, confirmation and bounds in docs/mcp/protocol.md (Running the server: `--grant export.render`); add a T04 mitigation citing the export tests in docs/security/threat-register.json; `python scripts/threat_check.py --write`
- [X] T011 Build Debug/Release, Release CTest `mcp|export`, core-only preset; save .autonomy/evidence/MG-195/feature-check.log (SC-004)

## Dependencies

T001 -> T002 (red) -> T003 -> T004 -> T005 -> T006 -> T007 -> T008 -> T009 -> T010 -> T011.

## Parallel Opportunities

T006 (test helper) and T010 (docs) touch separate files.

## Implementation Strategy

MVP = US1 + US2 (content-only export behind the user's confirmation); then the audio preview.

## Phase 7: Convergence

- [X] T012 Test through `McpServer` (`tools/call` of `export.midi`) that the export is refused with `mcp.export.not_confirmed` without `ServerOptions::grantExport` and succeeds with it, in tests/unit/test_mcp_export.cpp per FR-005 and US2/AC1-2 (partial)
- [X] T013 Add CTest `mcp.stdio_bad_grant` (`--grant shell.exec` exits 2 with nothing on stdout) in tests/CMakeLists.txt per plan T004 (partial)
- [X] T014 Test that `export.musicxml` of a long plan above 180000 bytes is refused with `mcp.export.too_large` and returns no content in tests/unit/test_mcp_export.cpp per Spec Edge Cases (partial)
