# Implementation Plan: MG-1453 Section reorder candidate (CAP-0133 part 3)

**Branch**: `feat/spec-ahead-7` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

New Qt-free service `include/midigenesis/orchestration/reorder_candidate.h` + `src/orchestration/candidates/reorder_candidate.cpp` (beside `reimport_candidate`, MG-1452):

1. `reorderSectionsCandidate(service, request)`: read the main head (`service.snapshot("main")`); validate the permutation (all indices exactly once, not identity: `cand.reorder.permutation`, `cand.reorder.identity`); apply it to a copy of the composition as a sequence of section moves with `arrange::previewSectionEdit` (`include/midigenesis/arrange/section_edit.h`, `SectionOp::Move`, `ContentPolicy::FollowSection` for notes and harmony) — selection-sort order: for target position i, move the section now holding `perm[i]` before position i; any refusal (`section.locked`, `section.meter_varies`, ...) is returned and nothing is stored.
2. Plan: when the envelope has a plan (`include/midigenesis/workspace/envelope.h`, `plan`), permute its sections with the same permutation. The section permutation for `mgl::Document` exists as the internal `permutedSections` in `src/analysis/metamorphic_relations.cpp` (its public `reorderSections` keeps the first section fixed, which this feature must not require); the plan moves `permutedSections` to a small public helper `mgl::permuteDocumentSections` in `include/midigenesis/mgl/` used by both (the metamorphic rule keeps its own first-fixed check). Plan sections not one to one with score sections → `cand.reorder.plan`.
3. Commit the result on a new draft branch `reorder/<n>` named with `freeDraftBranchName` (`include/midigenesis/orchestration/reimport_candidate.h`) from the main head; main never moves. The candidate records `permutation` and `inverse` (`analysis::invertPermutation`, `include/midigenesis/analysis/metamorphic_relations.h`).
4. `inverseReorderCandidate(service, candidateBranch)`: the same operation with the recorded inverse, from the candidate's version, on a new draft branch.
5. Byte checks in the test: `writeSmf(compositionToSmf(c))` (`include/midigenesis/midi/smf.h`) and the plan's canonical bytes (envelope component blob) of the original and the inverse result.

Risk: a move sequence could leave equal-start lists in another order. Section moves keep material ordered by onset (MG-437 lists sections in start-bar order); the canonical score and plan bytes are sorted, so the comparison is on canonical bytes, and the SMF writer orders same-tick events (export version 3).

## Technical Context

**Language/Version**: C++20 · **Primary Dependencies**: mg_core (arrange, mgl, midi, workspace, orchestration); no Qt · **Storage**: draft branches · **Testing**: CTest, fixtures · **Target Platform**: Windows x64 record, Linux/macOS dev · **Project Type**: Qt-free core service · **Performance Goals**: ≤ number-of-sections moves · **Constraints**: main never moves; byte-exact inverse · **Scale/Scope**: songs up to ~32 sections

## Constitution Check

I PASS · II deterministic, offline PASS · III no provider PASS · IV SMF bytes compared exactly PASS · V one CTest test with planted faults PASS · VI no metric claims PASS · VII nothing leaves the machine PASS. Post-design: PASS.

## Project Structure

```text
specs/1453-.../ plan.md research.md data-model.md quickstart.md contracts/reorder-candidate.md tasks.md
include/midigenesis/orchestration/reorder_candidate.h
src/orchestration/candidates/reorder_candidate.cpp
include/midigenesis/mgl/section_permutation.h + src/mgl/section_permutation.cpp   # permuteDocumentSections (moved from metamorphic_relations.cpp)
src/analysis/metamorphic_relations.cpp           # calls the moved helper; behaviour unchanged
tests/core_standalone/reorder_candidate_check.cpp
tests/candidate_comparison.cmake                 # core.candidate.section_reorder_inverse
```

src/CMakeLists.txt globs sources: re-run the configure preset after adding files.

## Complexity Tracking

None.
