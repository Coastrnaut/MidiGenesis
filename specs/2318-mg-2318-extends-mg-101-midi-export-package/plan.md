# Implementation Plan: MG-2318 export package disclosure sidecar, tempo lead-in and DAW warnings

**Branch**: `feat/r7-g091-export` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/2318-mg-2318-extends-mg-101-midi-export-package/spec.md`

## Summary

Three Qt-free extensions of the passed MG-101 export package. (1) `BundleOptions::disclosureSidecar` (CLI
`export --ai-disclosure`) writes ai_disclosure.json from `BundleOptions::aiProvenance` and the written MIDI bytes,
before manifest.json so the manifest lists it. (2) The undeclared-tempo route of the V3 writer (chore OPP-14) already
keeps the lead-in; a named test proves it for song.mid and full_composition.mid, with the V2 writer as planted contrast.
(3) `exporter::dawExportWarnings(const Composition&)` (new export/daw_warnings) gives the warning lines;
`ProductionResult::dawWarnings` and `BundleResult::dawWarnings` carry them; both CLIs print "daw_warning: ".

## Technical Context

**Language/Version**: C++20 (MSVC primary, GCC/Clang CI)

**Primary Dependencies**: mg_core only (no Qt, no network)

**Storage**: files of the export package (ai_disclosure.json, manifest.json)

**Testing**: CTest, drivers in mg_core_tests: tests backlog.r8_045.ac01..ac03

**Target Platform**: Windows x64 of record; Linux, macOS CI

**Project Type**: library + CLI

**Performance Goals**: one extra hash per MIDI file only when the sidecar is on

**Constraints**: default output byte-identical; deterministic; Qt-free core; no prompts, transcripts or names in the sidecar

**Scale/Scope**: about 150 lines of product code, three test drivers in one file

## Constitution Check

- II Local-first, deterministic: no network, no clock. PASS.
- IV Verified MIDI correctness: the lead-in is proven by read-back of both files. PASS.
- VII Provenance, privacy and licence: the sidecar repeats the opt-in MG-1225 mark only, never prompts, credentials or
  person names; with no mark it says none_recorded. PASS.
- Historical bytes: every new output is opt-in or printed only. PASS.
- Post-design re-check (after data-model and contract): no new violation. PASS.

## Project Structure

### Documentation (this feature)

```text
specs/2318-mg-2318-extends-mg-101-midi-export-package/
├── plan.md, research.md, data-model.md, quickstart.md, contracts/export-package.md, tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/export/daw_warnings.h    # new: DawWarning, dawExportWarnings
src/export/daw_warnings.cpp                  # new
include/midigenesis/export/package.h         # BundleOptions::disclosureSidecar, BundleResult::dawWarnings, disclosureSidecar()
src/export/package.cpp                       # writes ai_disclosure.json, fills dawWarnings
include/midigenesis/export/production_midi.h # ProductionResult::dawWarnings
src/export/production_midi.cpp               # fills dawWarnings
src/cli/main.cpp                             # export --ai-disclosure; daw_warning lines in export and midi-export
tests/core_standalone/mg2318_export_package_check.cpp  # one driver, cases ac01 ac02 ac03
tests/core/CMakeLists.txt                    # registration
```

**Structure Decision**: one driver program with a case argument, as other backlog drivers do (reproduce_identities_check).

## Complexity Tracking

None.
