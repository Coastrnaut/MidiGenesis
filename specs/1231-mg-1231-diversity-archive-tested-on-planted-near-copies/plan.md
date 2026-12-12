# Implementation Plan: Diversity archive tested on planted near-copies

**Branch**: `feat/mg-1230-1257-ranking-auto` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1231-mg-1231-diversity-archive-tested-on-planted-near-copies/spec.md`

## Summary

`rankCandidates` (MG-274) records, for each candidate its archive loop looked at, the decision and (for a rejection) the
kept candidate it was too close to and the RMS objective distance, in a new `RankingResult::archiveDecisions` field
(the keep rule, `ranked`, `archive` and `rankingJson` stay as they are). A new Qt-free function in the MG-270 diversity
module, `explainArchiveMerges`, joins those decisions with the candidates' compositions: it computes the invariant
fingerprint similarity of each merged candidate to the kept one and classes the merge as `near_copy` (similarity at or
above the threshold, default 0.8) or `objective_vector_close`, writes the explanation text, and computes per-class
keep/drop rates from caller-given labels. A new check plants the near-copy set.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: mg_core: `src/analysis/ranking.cpp` + `ranking.h` (decisions), `src/analysis/diversity.cpp` +
`diversity.h` (explanation). Not `src/evolution/diversity_search.cpp` (other slot).

**Storage**: N/A

**Testing**: new `core.r8_archive_near_copies` (tests/core_standalone/r8_archive_near_copies_check.cpp); regression:
`core.r6_*` ranking checks, `core.ranking*`, diversity checks (`ctest -R "ranking|diversity|originality"`)

**Target Platform**: Windows x64 (record), Linux/macOS dev

**Project Type**: library (mg_core analysis)

**Performance Goals**: one fingerprint per candidate with a composition; one comparison per merge

**Constraints**: Qt-free, offline, deterministic; no change to kept candidates or existing JSON

**Scale/Scope**: two source files, two headers, one check

## Constitution Check

- I: C++/CMake. PASS. II: Qt-free deterministic core, no network. PASS. III: additive API. PASS.
- IV: compositions are only read. PASS. V: check with planted failures. PASS.
- VI: similarity is a measurement with the MG-270 disclaimer, not a legal or quality claim. PASS.
- VII: all melodies planted in the test, original. PASS.

Post-design re-check: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/1231-mg-1231-diversity-archive-tested-on-planted-near-copies/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/archive-explanation.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/analysis/ranking.h       # ArchiveDecision, RankingResult::archiveDecisions
src/analysis/ranking.cpp                     # record decisions in the archive loop
include/midigenesis/analysis/diversity.h     # ArchiveMergeOptions/Explanation/ClassRate/Report, explainArchiveMerges
src/analysis/diversity.cpp                   # explainArchiveMerges
tests/core_standalone/r8_archive_near_copies_check.cpp
tests/core/CMakeLists.txt                    # core.r8_archive_near_copies
```

**Structure Decision**: decisions live where the archive runs (ranking.cpp); the musical explanation lives in the
diversity module, which already owns the fingerprint (keeps ranking free of composition data).

## Complexity Tracking

None.
