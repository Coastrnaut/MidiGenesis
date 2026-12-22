# Implementation Plan: MG-2965 FluidSynth additions: proofs and a render evidence report

**Branch**: `feat/g-engines-7` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free core function `exporter::renderEvidence(backend, song, options)` renders a song twice and returns a
`RenderEvidence` (two fingerprints, backend name, SoundFont record, reproducible flag, reason) with a JSON form
(schema mg.render_evidence/1). A new Qt unit test `test_render_evidence` proves it with the in-process FluidSynth
stand-in (fresh per synthesizer, and carried over as the planted differing case), a planted backend, the oscillator and an
unavailable backend, and proves the manifest refusal of a licence-less approval. The proof table maps every AC-1 and name
item to its test.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core (export, core/project sha256Hex) | **Storage**: none
**Testing**: CTest `test_render_evidence`; existing `test_fluidsynth_backend`, `test_fluidsynth_loader` for the proofs
**Target Platform**: Windows x64 of record, Linux, macOS | **Project Type**: desktop app with Qt-free core
**Performance Goals**: two renders of a short song; the test runs in under 30 s
**Constraints**: mg_core stays Qt-free; no file, network or provider access; existing outputs unchanged
**Scale/Scope**: about 80 lines of core code, 200 lines of test

## Constitution Check

- I native toolchains: existing presets. PASS
- II offline deterministic core: pure function in mg_core; no network. PASS
- III optional integrations: FluidSynth stays optional and user-installed; tests use the stand-in table only. PASS
- IV/V verification: planted differing renders; proportionate single test. PASS
- VI honest quality: the report claims reproducibility only, not sound quality. PASS
- VII provenance and licence: SoundFont name, SHA-256 and licence are recorded; nothing bundled. PASS
- New schema literal mg.render_evidence/1: the interface index is regenerated and checked (governance.interface_index).

## Project Structure

```text
include/midigenesis/export/render_evidence.h   (new)
src/export/render_evidence.cpp                 (new; picked up by the src/export glob)
tests/unit/test_render_evidence.cpp            (new; picked up by the tests/unit glob)
tests/resources/generated/reference/interfaces/interface-index.json  (regenerated if the schema literal is indexed)
```

**Structure Decision**: next to fluidsynth.h in the export module, which already owns SynthBackend.

## Complexity Tracking

None.
