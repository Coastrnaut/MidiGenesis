# Implementation Plan: Chord-conflict refusal proven through the full regeneration path (MG-1062b)

**Branch**: `round8/mg-1062b-1092b` | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1116-mg-1062b-chord-conflict-full-path/spec.md`

## Summary

Selective regeneration (`mg::edit::regenerateRegion`) always runs strategies from the built-in catalog. Add an overload
that takes the strategy registry; the existing two-argument form forwards `gen::GeneratorRegistry::builtin()`, so every
caller is unchanged. The motif continuity check builds a local registry holding one fixed-note test strategy and drives
the MG-1062 fixture through the overload: register [63,66] is refused with `regen.context_conflict` and the song is
unchanged; register [60,67] succeeds and the final note lands on 62.

## Technical Context

**Language/Version**: C++20 (MSVC record; GCC/Clang development)

**Primary Dependencies**: Qt-free `mg_core` generators (`include/midigenesis/generators/edit.h`, `src/generators/edit.cpp`,
`include/midigenesis/generators/math.h` registry)

**Storage**: N/A (in-memory song)

**Testing**: `core.motif_continuity` (extended); regression: `core.region_context*`, `core.variant_jobs`,
`evidence.r8_kit_regen_arms`, `evidence.r8_kit_ops_parity`, regeneration area `core\.(edit|regen|selective)`,
`cli\..*regen`, and `^(governance|docs)\.`, through the test token

**Target Platform**: Windows x64 record; Linux/macOS development

**Project Type**: desktop application with a Qt-free core library

**Performance Goals**: none (one extra reference parameter)

**Constraints**: built-in catalog untouched; every existing caller byte-identical; no CLI/MCP/studio/MGL change

**Scale/Scope**: one declaration, one forwarding function, one test block

## Constitution Check

- I Native toolchains: unchanged. PASS
- II Local-first, deterministic, Qt-free core: the seam is in the Qt-free core; the test strategy is seed-independent. PASS
- III Modular engines and safe optional integrations: registries are already first-class (`GeneratorRegistry::add`);
  the seam only lets a caller choose one; no runtime candidate added to the product catalog. PASS
- IV Verified MIDI correctness: no MIDI output change. PASS
- V Test-first, evidence-backed: the test is written against the overload, then the overload is added; runs recorded. PASS
- VI Honest quality: the test strategy is declared as hand-chosen notes, not musical evidence. PASS
- VII Provenance, privacy, licence: nothing copied; no data leaves the process. PASS

Post-design re-check: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/1116-mg-1062b-chord-conflict-full-path/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/regenerate-region-registry.md
├── checklists/
├── evidence/targeted-tests.md   # implement
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/generators/edit.h          # overload declaration
src/generators/edit.cpp                        # body takes the registry; two-argument form forwards builtin()
tests/core_standalone/motif_continuity_check.cpp  # local registry, test strategy, full-path cases
```

**Structure Decision**: existing files only; no CMake change.

## Design steps

1. Test (first): in `motif_continuity_check.cpp`, a local `gen::GeneratorRegistry` with strategy `test_final_beat_64`
   (roles Lead, category `test`, provenance "MG-1062b test fixture, hand-chosen notes") returning, for the input's
   `startBar` and `bars`, pitch 64 at the region start (one beat) and pitch 64 at the region's last beat (one beat).
   Requests: `contextSpec(c, false)` with `strategy = "test_final_beat_64"`; register [63,66] -> refusal checks and
   hash/project text equality; register [60,67] -> ok and the note starting at `b - 480` has pitch 62; an unknown
   strategy name through the overload -> `regen.unknown_strategy`.
2. Seam: declare `Result<RegenReport> regenerateRegion(Composition&, const RegenSpec&, const gen::GeneratorRegistry&)`
   in `edit.h`; rename the body's `reg` source to the parameter; the two-argument form calls it with `builtin()`.
3. Evidence: `evidence/targeted-tests.md` with the build and the runs listed above.

## Complexity Tracking

None.
