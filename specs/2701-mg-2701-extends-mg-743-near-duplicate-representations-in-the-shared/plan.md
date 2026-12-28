# Implementation Plan: MG-2701 Near-duplicate grouping, suppression, flag rates, section queries (extends MG-743)

**Branch**: `feat/spec-ahead-10` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/2701-mg-2701-extends-mg-743-near-duplicate-representations-in-the-shared/spec.md`

## Summary

New read-only functions on top of the MG-743 representations: note-identity groups of ranked candidates, top-kept
near-duplicate suppression, a similar-section query with a verse-repeat flag, a flag-rate table over four planted copy
types, and three per-representation goldens. Nothing existing changes behaviour.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core `analysis` (similarity_representations, ranking, diversity), MGL writer | **Storage**: committed goldens and MGL fixtures under tests/r6/autonomy/similarity_repr/

**Testing**: CTest; new check program `mg2701_near_dup_check` with cases ac01..ac07; existing `core.r6_simrepr_*` stay green

**Target Platform**: Windows x64 of record; Linux and macOS | **Project Type**: Qt-free core library

**Performance Goals**: grouping and suppression of 240 candidates under 1 s (SC-007; pairwise resemblance over kept candidates only)

**Constraints**: `rankCandidates`, its archive, `representation`, `compareRepresentations`, `analyzeBatchDiversity`, `explainArchiveMerges` unchanged; no metric row; Qt-free

**Scale/Scope**: about 5 h; split proposed in the spec Notes (a: ac01-03, b: ac04 + ac07, c: ac05 + ac06)

## Constitution Check

II PASS (deterministic, seeded shuffle); V PASS (planted faults); VI PASS (measurement only, "similar" wording, not a legal determination); Qt-free PASS; no copied music (copies are transforms of frozen project fixtures). Post-design PASS.

## Files (opened and checked)

| File | Change |
|------|--------|
| `include/midigenesis/analysis/near_duplicates.h` (new) | `FingerprintGroup`, `groupIdenticalCandidates(const RankingResult&, const std::vector<NamedComposition>&)`; `SuppressionEntry`, `SuppressionOptions { SimRepr repr = Interval; int n = 0; double threshold = 0.8; }`, `suppressNearDuplicates(...)`; `SectionPair`, `similarSections(const Composition&, double verseThreshold = 0.8)`; JSON and text forms |
| `src/analysis/near_duplicates.cpp` (new) | note-identity key: per track in order, notes sorted by (start, pitch, duration, velocity), hashed with the existing SHA-256 helper; suppression and sections call `representation` / `compareRepresentations` from `include/midigenesis/analysis/similarity_representations.h:70-73` with `SimVoices::All`; section spans from `Composition::sections` (`include/midigenesis/core/score.h:76`) through `ReprSelection{track=-1, spanStart, spanEnd}`; errors `originality.bad_options` (threshold outside (0, 1]) |
| `tests/r6/autonomy/similarity_repr/mg2701_near_dup_check.cpp` (new) | cases ac01..ac07, plant switch `MG2701_PLANT`, "mg2701 acNN: OK" |
| `tests/r6/autonomy/similarity_repr/copies.tsv` (new) | the altered copies (transposed, retimed, shuffled, altered) of the frozen fixture songs are written as MGL by the test and read back; `copies.tsv` fixes them (96 rows with hashes); there is no `fixtures/copies/` folder |
| `tests/r6/autonomy/similarity_repr/golden/simrepr-interval.json`, `-contour.json`, `-onset.json` (new) | per-representation goldens (same pairs as `golden/simrepr-songs.json`, one representation each) |
| `tests/core/CMakeLists.txt` | after line 894 (`core.r6_simrepr_*` block): `mg_test_program(mg_core_tests mg2701_near_dup_check ...)` and `backlog.r8_428.ac01..ac07` |
| mg_core source list | add `src/analysis/near_duplicates.cpp` |

## Design

- Groups follow rank order; a group is named by its best-ranked member; candidates without music are single, `fingerprintKnown=false`; metric ties are never merged (grouping reads notes only).
- Suppression walks `RankingResult::ranked`; kept set starts with rank 1; a later candidate is dropped when its resemblance to any kept one is >= threshold (first such kept one, by rank, is named); unknown resemblance keeps the candidate.
- Flag rates: for each frozen fixture song and copy type, whole-song resemblance per representation; flagged when >= 0.8; table rows ordered by (copy type, representation).
- Similar sections: all section pairs (i < j) in start order; verse pairs flagged by interval resemblance >= threshold; text says "similar"; a guard in the check asserts no "copy" substring.
- Per-representation goldens: each case recomputes its representation's pairs and compares its own file byte-for-byte.

## Planted faults

- ac01/ac02: grouping disabled (every candidate its own output, MG-743 state) -> 9 outputs -> fails.
- ac03: suppression by objective distance (the archive) instead of resemblance -> wrong shortlist -> fails; also a variant that drops rank 1 is caught by the top-kept assertion.
- ac04: copy transforms skipped (copies equal sources) -> all rates 1.0 -> fails the "< 1.0 somewhere" assertion.
- ac05/ac06: wording "copy" or no flag -> fails.
- ac07: contour n changed from the default -> only the contour case fails.

## Complexity Tracking

None.
