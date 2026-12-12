---
description: "Tasks for MG-1225 opt-in AI provenance mark in SMF and MusicXML exports"
---

# Tasks: Opt-in AI provenance mark in SMF and MusicXML exports

**Input**: Design documents from `specs/1225-mg-1225-opt-in-ai-provenance-mark-in-smf-and-musicxml-exports/`

**Tests**: required (constitution V; spec SC-001..SC-003, AC-1..AC-5).

## Phase 1: Setup

- [ ] T001 Register `core.ai_provenance_mark` (program `ai_provenance_mark_check`, runner mg_core_tests, PASS_REGULAR_EXPRESSION "ai_provenance_mark_check: OK") in tests/core/CMakeLists.txt and `cli.studio_export_ai_provenance` (tests/cli/studio/export/studio_export_ai_provenance.cmake, under `if(TARGET midigenesis_studio_core)`, QT_QPA_PLATFORM=offscreen) in tests/cli/CMakeLists.txt

## Phase 2: Foundational

- [ ] T002 [P] Add include/midigenesis/export/ai_provenance.h and src/export/ai_provenance.cpp: `AiProvenanceMark{models, roles, appVersion, revisionToken}`, `text()` = `MidiGenesis AI provenance: AI-assisted; models=<sorted unique, commas -> spaces>; roles=<sorted unique or "none recorded">; app=MidiGenesis <version>; revision=<token>`, `addToSmf(SmfFile&)` inserting a text meta event (0x01) at tick 0 of track 0
- [ ] T003 [P] Add include/midigenesis/workspace/ai_provenance.h and src/workspace/ai_provenance.cpp: `aiProvenanceMark(WorkspaceService&, const Snapshot&)` walking the revision and all its first and merge parents (visited set); a version is model-written when its author is an assistant role or a provider model is recorded; label "unknown model" when an assistant version has no label; returns nothing when no version is model-written

## Phase 3: User Story 1 - A person chooses to label an AI-assisted export (P1)

**Goal**: opt-in mark in MIDI and MusicXML, listed in result/manifest/report (FR-001..FR-009).
**Independent test**: `ctest -R "core.ai_provenance_mark|cli.studio_export_ai_provenance"`.

- [ ] T004 [US1] Write tests/core_standalone/ai_provenance_mark_check.cpp with a MemoryWorkspaceStore: assistant composer version with model "claude-x" (mark text, SMF text event read back by readSmf, MusicXML `midigenesis-ai-provenance` field), person-only song (no mark), approval carrying a provider (marked, roles "none recorded"), an assistant version without a model label ("unknown model"), two assistant versions (labels and roles sorted, listed once), an assistant version reached only through a merge parent (counted), setting off (bytes equal the unmarked export)
- [ ] T005 [US1] Add the optional mark to `toMusicXml` (`<miscellaneous><miscellaneous-field name="midigenesis-ai-provenance">` inside identification after encoding) and `BundleOptions.aiProvenance` (every MIDI file and the score marked; top-level `aiProvenance` in export_report.json only when written) in include/midigenesis/export/package.h and src/export/package.cpp
- [ ] T006 [US1] Add `--ai-provenance` to `studio export` in src/cli/studio/studio_album_export.cpp: valid for mid, musicxml, package, otherwise usage error `studio.usage.ai_provenance` exit 2 with nothing written; result and manifest gain `ai_provenance {requested, marked, text, reason}` (reason `no_model_written_version` when none) only when the flag is given; `ai_provenance` boolean in the catalog schema
- [ ] T007 [US1] Write tests/cli/studio/export/studio_export_ai_provenance.cmake: person-only fixture song with the flag (marked false, reason, file bytes equal the export without the flag), `--format mgproj --ai-provenance` (exit 2, no file), default export without the flag (no `ai_provenance` key)

## Phase 4: Polish

- [ ] T008 Build Release through the build token and run `core.ai_provenance_mark`, `cli.studio_export_ai_provenance`, the studio export CLI suite and `^(governance|docs)\.`

## Dependencies

T001 -> T002, T003 (parallel) -> T004 -> T005 -> T006 -> T007 -> T008. Independent of MG-1266..1269 except that T005 edits the same `toMusicXml` (land after them).

## Implementation Strategy

US1 is the whole feature; core pieces first (T002-T005), then the CLI wiring.
