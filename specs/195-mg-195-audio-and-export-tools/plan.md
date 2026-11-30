# Implementation Plan: MG-195 Audio and export tools

**Branch**: `worktree-agent-a6be11ea8ebfa5468` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Add the `export` side-effect class and the `export.render` capability to the MG-183 registry, and three export tools over workspace
targets: `export.midi` (`midi::writeSmf(compositionToSmf(score))` as base64), `export.musicxml` (`exporter::toMusicXml` as text,
with the MG-102 structure check) and `export.audio_preview` (excerpt of the first seconds, `audio::render` with the built-in
oscillator synthesizer at 16 kHz, mono mix-down, `audio::describe` metadata, optional short `encodeWav16` clip as base64). Every tool
first checks the user's launch-time confirmation carried in `ToolContext::exportAllowed` (server option set by
`midigenesis_mcp --grant export.render`), returns content of at most 180000 bytes with SHA-256 and provenance, and never writes,
plays or connects. A new process-level test validates MCP-returned MusicXML against the vendored MusicXML 4.0 XSD.

## Technical Context

**Language/Version**: C++20 / MSVC x64, /W4 /WX

**Primary Dependencies**: `mg_mcp` (registry, support), `mg_core` (`midi::compositionToSmf`, `midi::writeSmf`,
`exporter::toMusicXml`, `exporter::checkMusicXmlStructure`, `audio::render`, `audio::describe`, `audio::encodeWav16`,
`audio::parseWav`, `sha256Hex`)

**Storage**: none

**Testing**: `tests/unit/test_mcp_export.cpp` (QtTest); MG-195 step in `tests/core_standalone/mcp_check.cpp`; CTest
`mcp.export_musicxml_xsd` (CMake script: helper `tests/tools/mcp_export_dump.cpp` writes the tool's MusicXML into the build tree,
`scripts/validate_musicxml.ps1` validates it against `tests/fixtures/musicxml/xsd-4.0`, negative control rejected)

**Target Platform**: Windows x64 Debug/Release/core-only

**Constraints**: no Qt, no I/O in `mg_mcp`; ASCII tool text; content <= 180000 bytes; preview 1..30 s, WAV <= 3 s at 16 kHz mono

**Scale/Scope**: 1 new source, registry/schema/doc changes, 1 QtTest, 1 test helper + CMake script, goldens, threat register

## Constitution Check

I native PASS. II offline (no connection; content returned to the local client only after the user's confirmation), deterministic
(render and export are deterministic for a score) PASS. III `mg_mcp` still links only `mg_core`; the original oscillator synth is the
only renderer (no SoundFont, no external player) PASS. IV MIDI export verified against the library writer and re-read; exports are
never written by MCP PASS. V test-first with red log PASS. VI metadata are measurements only PASS. VII no third-party assets; the XSD
is already vendored PASS. Post-design: PASS.

## Project Structure

```text
include/midigenesis/mcp/tool_registry.h  # SideEffect::Export, ToolContext::exportAllowed
src/mcp/tool_registry.cpp                # export class name/annotations, capability set + consistency rule; registers export tools
include/midigenesis/mcp/server.h         # ServerOptions::grantExport (passed to ToolContext)
src/mcp/server.cpp                       # ctx.exportAllowed = options.grantExport
src/mcp/main.cpp                         # --grant export.render
include/midigenesis/mcp/music_tools.h    # registerExportTools, kMaxExportBytes, kPreviewSampleRate, kMaxPreviewWavSeconds, base64Encode
src/mcp/export_tools.cpp                 # NEW
docs/mcp/tool-registry.schema.json       # sideEffect enum + export, capability enum + export.render
tests/support/mcp_workspace_fixture.h    # setExportAllowed()
tests/unit/test_mcp_export.cpp           # NEW
tests/tools/mcp_export_dump.cpp          # NEW helper (test only; writes into the build tree)
tests/cmake/mcp_musicxml_xsd_test.cmake  # NEW
tests/CMakeLists.txt                     # helper + mcp.export_musicxml_xsd
tests/core_standalone/mcp_check.cpp      # MG-195 step
tests/fixtures/mcp/interop/*.expected.jsonl  # tools/list: added tools only
docs/mcp/protocol.md, docs/security/threat-register.json
```

## Migration

Additive: new enum value, capability and tools; existing tools and their schemas unchanged; registry export schema enums widened (old
exports still valid). Goldens: only added tool entries.

## Fixtures and oracles

Plans: `mgtest::kSmallPlan` (bass only) and a three-part plan with drums, bass and lead. Oracles: library export of the same score
(byte equality after base64 decoding), `midi::readSmf` round trip, `audio::render`/`describe` of the same excerpt, `audio::parseWav`
of the clip, MusicXML XSD validation (MSXML 6, offline) with a negative control, recursive file snapshot of the fixture folder.

## Negative tests

Not confirmed (all three tools) -> `mcp.export.not_confirmed`, nothing rendered; extra `path`/`destination` argument; seconds 0/31;
include_wav with seconds 4; unknown session/candidate; registry refuses `export.render` on a read-only tool and an export tool
without it; source scan for file-writing APIs in `src/mcp`.

## Research citations

MG-015 SMF writer, MG-100 offline renderer, MG-102 MusicXML exporter and XSD validation (MusicXML 4.0 schema, W3C Music Notation
Community Group), MCP tools page (P6): binary content is returned as base64 data; RFC 4648 base64 alphabet (see research.md).

## Gate

No arbitrary file write and explicit confirmation: `test_mcp_export::noFileWritten`, `test_mcp_export::confirmationRequired`,
`test_mcp_export::noFileWriteInSource`, `mcp.export_musicxml_xsd`, `core.mcp_standalone`; Debug/Release; Release + core-only CTest.

## Complexity Tracking

No violations.
