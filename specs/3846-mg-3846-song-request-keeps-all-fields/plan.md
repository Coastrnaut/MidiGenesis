# Implementation Plan: Stored song request keeps chord snap, section tension and end tempo

**Branch**: `feat/g-findings-2` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3846-mg-3846-song-request-keeps-all-fields/spec.md`

## Summary

`requestJsonImpl` / `requestFromImpl` in src/export/package.cpp (behind `requestToJson`, `requestFromJson` and the
reproducibility manifest's `request`) skip `ComposeRequest::tempoEnd`, `FormSection::tension` and the `chord_snap` entry
of `roleParams`. Each is written only when set (so requests without them keep their exact text) and read back when
present.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: mg_core (export/package, generators/song); no Qt

**Storage**: the request object inside package and manifest JSON

**Testing**: new Qt-free check `request_fields_check` in mg_core_tests, CTest `core.export.request_keeps_fields`; the
existing reproducibility and package tests keep passing

**Target Platform**: Windows x64 (record), Linux, macOS

**Project Type**: library

**Performance Goals**: N/A

**Constraints**: optional fields only; old text byte-identical; deterministic

**Scale/Scope**: two functions, one test program

## Constitution Check

- II deterministic core and VII provenance: the stored request becomes a more complete provenance record. PASS.
- IV verified MIDI correctness: replay compared by canonical MIDI bytes. PASS.
- V proportionate verification: one targeted check with planted drops. PASS.
- Historical fixture hashes: unchanged (requests without the fields write the same text). PASS.

Re-check after design: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/3846-mg-3846-song-request-keeps-all-fields/
├── plan.md, research.md, data-model.md, quickstart.md, contracts/stored-request.md, tasks.md
```

### Source Code (repository root)

```text
src/export/package.cpp                       # requestJsonImpl / requestFromImpl gain three optional fields
include/midigenesis/export/package.h         # comment on requestToJson names the kept fields
tests/core_standalone/request_fields_check.cpp   # new check
tests/generators/CMakeLists.txt              # registers core.export.request_keeps_fields
```

**Structure Decision**: change the one shared store/read pair so every route (package, manifest, reproduce) gains it.

## Complexity Tracking

None.
