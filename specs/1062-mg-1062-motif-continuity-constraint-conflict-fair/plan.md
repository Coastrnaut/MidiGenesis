# Implementation Plan: Motif continuity, constraint conflict and fair two-arm comparison

**Branch**: `round8/mg-1062-1093-faults` | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

## Summary

The MG-1061 context arm of selective regeneration gains a motif step (the hook of the bar before the region repeated as
rhythm and interval shape from the generator's first pitch) and a hard register with typed refusal
(`regen.context_conflict`) instead of silent relaxation. The offline variant generator gets a context mode with the same
options. The kit registry gets `regen_basic/1` and `regen_context/1`, which differ only in the context options, and a dev
run test records both arms, a planted conflict and an anonymous listening pair.

## Technical Context

**Language/Version**: C++20 (MSVC of record)
**Primary Dependencies**: `mg_core` (`edit::regenerateRegion`, `buildRegionContext`, `applyContext`), `mg_orchestration`
(variant jobs), `mg_evidence_lib` (kit registry)
**Storage**: none (kit artifacts in the run folder)
**Testing**: new core-standalone check `motif_continuity_check` (core runner), kit CMake script mode
**Target Platform**: Windows x64 of record
**Constraints**: options off -> byte-identical to MG-1061; Qt-free; offline
**Scale/Scope**: one fixture song, 3 dev briefs x 1 seed x 2 arms

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchains | Pass |
| II Offline, deterministic | Pass: seeded, no provider |
| III Modular engines, Qt-free core | Pass: new code in generators (mg_core) and tools |
| IV Locks and transactions | Pass: refusals leave the song unchanged; locks never rewritten |
| V Test-first | Pass: independent motif oracle written from the spec |
| VI Honest quality | Pass: no preference claim; failures recorded; listening owner-only |

Post-design re-check: Pass.

## Project Structure

```text
include/midigenesis/generators/edit.h           # RegenSpec: motif, registerLow/High; RegenReport motif fields (edit)
include/midigenesis/generators/motif_context.h  # hook, motif placement, register step (new)
src/generators/motif_context.cpp                # (new)
src/generators/edit.cpp                         # call the step in the context arm; validation (edit)
include/midigenesis/orchestration/variant_jobs.h, src/orchestration/variants/variant_jobs.cpp
                                                # NativeVariantOptions, nativeVariantGenerator(options) (edit)
tools/evidence/kit/ops/regen_arms.cpp           # fixture song + the two operations (new)
tools/evidence/kit/ops/registry.cpp             # two rows (edit); tools/evidence/CMakeLists.txt (source)
tests/core_standalone/motif_continuity_check.cpp  # US1, US2, US4 (new) + registration
tests/evidence/kit/regen_arms.cmake, runs/regen-arms-dev.json  # US3 (new) + registration
tests/evidence/kit/old_runner/approved.json     # two approved operation_versions differences (edit)
```

## Design

1. Validation in `regenerateRegion`: motif or register without `contextAware` -> `regen.context_required`; bad register
   -> `regen.bad_register`; both before any change.
2. Order in the context arm per track: MG-1061 `applyContext` (with low/high narrowed to the register when set) ->
   motif step -> register fold -> final-beat conflict check -> the existing protection and `resolveFreshNotes`.
3. Motif step (FR-003/FR-004): hook = own notes in `ctx.before` window; k = min(hook, fresh); placed notes as FR-003;
   with a register, shift s in {0, +12, -12, +24, -24, ...} (smallest |s|, ties upward) such that all placed pitches fit;
   none -> `regen.context_conflict` "motif spanning <lo>-<hi> does not fit register [a,b] in any octave". Drum tracks:
   rhythm only.
4. Register fold: other fresh notes outside the register move by whole octaves to the nearest fit; no fit -> left out.
5. Final-beat check (FR-005): last fresh note in the final beat whose pitch is not a chord tone: nearest chord tone
   within 6 inside the register -> retarget; none -> `regen.context_conflict` "chord <symbol> at <bar.beat> has no tone
   within 6 semitones inside register [a,b]".
6. Kit fixture (Clarifications): C major, chords C F G C, hook pitches from the brief seed (one of 4 fixed shapes),
   cadence note in bar 4 locked; region bars 2-3 (`startBar` 1, `endBar` 3), track `lead`, strategy `contour_arch`.
   Params: basic accepts none of motif/register; context accepts `motif` (bool) and `register_low/high` (ints).
7. Listening pair in the CMake test: copies the two artifacts of brief 1 to `<work>/pair/A.mid`, `B.mid` by brief-seed
   parity, key in `<work>/pair-key.json`.

## Complexity Tracking

None.
