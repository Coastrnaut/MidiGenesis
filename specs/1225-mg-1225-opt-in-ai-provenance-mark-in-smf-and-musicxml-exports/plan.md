# Implementation Plan: Opt-in AI provenance mark in SMF and MusicXML exports

**Branch**: `feat/mg-1266-1269-musicxml` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1225-mg-1225-opt-in-ai-provenance-mark-in-smf-and-musicxml-exports/spec.md`

## Summary

A new core value `exporter::AiProvenanceMark` (models, roles, app version, revision token) renders the one-line mark
text and writes it into an SMF (one text meta event 0x01 at tick 0 on track 0) and a MusicXML score (one
`<miscellaneous-field name="midigenesis-ai-provenance">` inside `<identification>`). `ws::aiProvenanceMark(service,
snapshot)` derives it from the exported revision's ancestry: a version counts as model-written when its author is an
agent role or a provider (model label) is recorded with it (an approved proposal); no such version means no mark.
`studio export --ai-provenance` (mid, musicxml, package) applies it; the result JSON and the manifest list
`ai_provenance`; a package passes it through `BundleOptions.aiProvenance`, marks every MIDI file and the score, and adds
`aiProvenance` to `export_report.json` (only when a mark is written, so default bytes are unchanged).

## Technical Context

**Language/Version**: C++20 (MSVC on Windows of record; GCC/Clang/Apple Clang development platforms)

**Primary Dependencies**: none new; mg_core (export, midi, workspace) and mg_studio_cli

**Storage**: reads workspace revision metadata only (no writes)

**Testing**: new `core.ai_provenance_mark` (`tests/core_standalone/ai_provenance_mark_check.cpp`, mg_core,
`MemoryWorkspaceStore`): agent composer version with model "claude-x" -> mark text, SMF event, MusicXML field,
read-back with `readSmf`, user-only history -> no mark, approval with provider -> mark, setting off -> bytes equal;
new `cli.studio_export_ai_provenance` (`tests/cli/studio/export/studio_export_ai_provenance.cmake`, midigenesis_studio_core):
fixture song (person-only history) with the flag -> exit 0, `ai_provenance.marked` false with the reason, bytes equal to
the run without the flag; `--format mgproj --ai-provenance` -> exit 2 `studio.usage.ai_provenance`, nothing written.

**Target Platform**: Windows x64 (record), Linux and macOS (development)

**Project Type**: desktop application with CLI and core library

**Performance Goals**: ancestry walk linear in the number of versions (each read once)

**Constraints**: opt-in, off by default (owner PG-01); offline; no prompts, transcripts, credentials, paths or person
names in the mark; Qt-free core

**Scale/Scope**: one new core header/source pair, one workspace function, one CLI flag, two tests

## Constitution Check

| Principle | Status |
|-----------|--------|
| I Native toolchains | Pass |
| II Offline deterministic core | Pass: reads stored records; same revision gives the same mark |
| III Modular engines / safe integrations | Pass: no provider contact; opt-in, off by default |
| IV Verified MIDI correctness | Pass: one standard text meta event; read back by the project's own reader in the test |
| V Test-first evidence | Pass: both tests fail before implementation (no flag, no event) |
| VI Honest quality | Pass: the mark states only recorded facts (labels as recorded, "unknown model" when absent) |
| VII Provenance/privacy/license | Pass: minimised content (roles, labels, version, token); no secrets |

Post-design re-check: Pass on all.

## Project Structure

### Documentation (this feature)

```text
specs/1225-mg-1225-opt-in-ai-provenance-mark-in-smf-and-musicxml-exports/
├── plan.md, research.md, data-model.md, quickstart.md, contracts/ai-provenance.md, tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/export/ai_provenance.h      # AiProvenanceMark, text(), addToSmf()
src/export/ai_provenance.cpp
include/midigenesis/export/package.h            # toMusicXml(c, const AiProvenanceMark*), BundleOptions.aiProvenance
src/export/package.cpp                          # identification field, bundle MIDI files, export_report field
include/midigenesis/workspace/ai_provenance.h   # ws::aiProvenanceMark
src/workspace/ai_provenance.cpp
src/cli/studio/studio_album_export.cpp          # --ai-provenance flag, result/manifest entry, catalog schema
tests/core_standalone/ai_provenance_mark_check.cpp, tests/core/CMakeLists.txt
tests/cli/studio/export/studio_export_ai_provenance.cmake, tests/cli/CMakeLists.txt
```

**Structure Decision**: mark value and writers in export; derivation in workspace (it reads the revision graph); the
CLI only wires them.

## Complexity Tracking

None. The Qt window's export dialog and the MCP export tool are left for a later feature (spec Assumptions).
