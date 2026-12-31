# Implementation Plan: MG-1458 Name what bound two near-identical variants (CAP-0137, AC-1)

**Branch**: `feat/spec-ahead-7` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

New Qt-free header `include/midigenesis/orchestration/variant_binding.h` + `src/orchestration/variants/variant_binding.cpp` (beside `variant_jobs.cpp`):

1. **Pure check** `std::vector<NearPair> variantBinding(const BindingInput&)`, where `BindingInput` holds the base `Composition`, the base plan (`std::optional<mgl::Document>`, from the envelope's `plan`), the base constraints (`std::vector<IntentConstraint>`, `include/midigenesis/orchestration/state.h`), the scope (track names, `fromBar..toBar` 1-based inclusive) and the stored variants as `(index, Composition)`.
   - **Near identical** (FR-001): notes of the scope tracks whose start lies in the scope bars, equal when track, pitch, start and duration are, whatever their ids; difference share = per track the larger number of notes that only one side has, summed, / max(count a, count b), so a changed note counts once; near when share <= 0.10 or both are empty. Same candidate → share 0.
   - **lock** (FR-002): share of scope notes in the base with `Note::locked`, on a `Track::locked` track, or covered by a region lock (`regionLocksOf`, `regionLockCovers` in `include/midigenesis/core/region_locks.h`, notes kind) or a locked section (`lockedSectionRegions`) >= 0.50. Detail "14 of 16 notes in bars 5-8 are locked".
   - **plan field**: in the plan, the varied track's `TrackStmt` (`include/midigenesis/mgl/ast.h`) has a `SectionOverride` for a section overlapping the scope with `theme` or non-empty `anchors` or `variation == 0`, or the track's own `theme` / `variation == 0`. Detail names the field: "Lead plays theme A in verse".
   - **range**: the allowed span of the varied track from a `ConstraintKind::Range` constraint naming the track (value parsed as `<Track> <low>-<high>`; unreadable values are ignored, never guessed) or the plan's `registerLow`/`registerHigh` <= 7 semitones. Detail "Lead may use C4-E4 (4 semitones)".
   - Order lock, plan field, range; none found → `bound = {}` with the information text "nearly identical; no lock, plan field or range explains it". A plan field or range is named only when the tracks and bars it holds have at least half of the scope's notes (`holdsScope`).
2. **Service view** `VariantJobService::binding(const ws::EventId& job) -> Result<std::vector<NearPair>>` in `include/midigenesis/orchestration/variant_jobs.h` / `src/orchestration/variants/variant_jobs.cpp`: loads the job (`load`), its stored rows' candidates (`loadCandidate`, `candidate_store.h`), the task's base envelope and scope, and calls the pure check. Stores nothing (FR-004).
3. `NearPair::text()` and `nearPairsJson(...)` give the report text and JSON view (clarification 3).

Thresholds are named constants in the header (`kNearShare = 0.10`, `kLockShare = 0.50`, `kNarrowSpan = 7`); they read no metric registry row and nothing the CHART reads.

## Technical Context

**Language/Version**: C++20 · **Primary Dependencies**: mg_core (orchestration, core score and region locks, mgl AST) · **Storage**: read only · **Testing**: CTest driver with an in-code table of 14 planted cases · **Target Platform**: Windows record, Linux/macOS dev · **Project Type**: core library · **Performance Goals**: O(pairs x scope notes); jobs have at most 8 variants (28 pairs) · **Constraints**: no store writes, no provider · **Scale/Scope**: up to 8 variants per job

## Constitution Check

I PASS · II deterministic PASS · III no provider PASS · IV nothing stored, old records read unchanged PASS · V one test, planted fault PASS · VI no metric rows, nothing the CHART reads PASS · VII nothing leaves the machine PASS. Post-design: PASS.

## Project Structure

```text
specs/1458-mg-1458-candidate-chooser-musician-present/ plan.md research.md data-model.md quickstart.md contracts/variant-binding.md tasks.md
include/midigenesis/orchestration/variant_binding.h
src/orchestration/variants/variant_binding.cpp
include/midigenesis/orchestration/variant_jobs.h        # VariantJobService::binding
src/orchestration/variants/variant_jobs.cpp
tests/core_standalone/variant_binding_check.cpp
tests/composer_controls.cmake                           # core.variant.binding_constraint_named
```

src/CMakeLists.txt globs sources: re-run the configure preset after adding files.

## Complexity Tracking

None.
