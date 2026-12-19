# Implementation Plan: MG-2112 locked tracks, older version export, bend centre

**Branch**: `feat/w1-g021-export` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

## Summary

Two checks in the production MIDI build (`buildProductionSmf`, src/export/production_midi.cpp): before writing, a writer
rewrite that touches a locked track or note refuses with `production.locked_track`; a track whose last bend is not
centre gets a centre bend in the export-time copy (song file, stems, clips) and a `bendsCentred` line. AC-2 is a test on
the existing version store: a new slot in the MG-564 corruption test damages the newest version's stored content in a
copy and exports the second newest.

## Technical Context

**Language/Version**: C++20 (MSVC), CMake
**Primary Dependencies**: mg_core (export, midi), mg_workspace_qt (SQLite store, test only)
**Testing**: CTest; CMake script test with mg_oracle_smf (independent reader) and a Qt test function (offscreen not needed: GUI-less)
**Target Platform**: Windows x64 (Linux, macOS dev)
**Constraints**: mg_core stays Qt-free; songs without locked rewrites or off-centre last bends export byte-identically

## Constitution Check

- Qt-free core: changes are in src/export (mg_core); the Qt test only reads the store. PASS
- Locks enforced (CLAUDE.md "Enforce track/chord/note locks"): this feature extends it to export. PASS
- Offline, no network. PASS
- Preserve fixture hashes: only songs with locked rewrites (now refused) or off-centre last bends change. PASS (documented)

## Project Structure

- include/midigenesis/export/production_midi.h: `ProductionSmf::bendsCentred`, `ProductionResult::bendsCentred` (lines)
- src/export/production_midi.cpp: locked check after `compositionToSmf`; centring before it
- src/cli/main.cpp: `midi_bend_centred:` lines in `midi-export`
- tests/cli/export_locked_bend.cmake + registration in tests/cli/CMakeLists.txt (AC-1, AC-3)
- tests/workspace_qt/test_fault_corruption.cpp: slot `olderVerifiedRevisionExports`; tests/fault_storage.cmake registration (AC-2)

## Phase 0/1

See research.md, data-model.md, contracts/export-rules.md, quickstart.md.
