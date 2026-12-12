# Implementation Plan: Variant distinctness, reject-all and aligned switch plan

**Branch**: `round8/mg-1072-1103-variants` | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/1072-mg-1072-variant-distinctness-reject-all-aligned/spec.md`

## Summary

Add a canonical-event distinctness key (`ev1:` + SHA-256 of sorted event lines) to the candidate store, computed for a
whole composition or inside an ingestion scope; record it and the earliest same-key index on every new stored variant
result and report distinct groups on the job view; add a one-transaction reject-all of the undecided candidates of a
variant job or task (existing MG-509 rejection records, no version change, all or none); and extend the MG-500 A/B
plan with an aligned audition plan for 2..8 variants at a selected bar (common origin through each tempo map, switch
with note releases, stop/cancel with releases, all-notes-off channels and a cleared state). Two new standalone checks
cover AC02 (`variant_distinct_check`, with the MG-1068 recipe compose as input and an event report) and AC03 core
(`audition_align_check`, a recording transport stub); the reject-all and crash cases (AC04) extend the variant job
check. Existing record bytes, keys and outputs are unchanged.

## Technical Context

**Language/Version**: C++20, Qt-free mg_core
**Primary Dependencies**: MG-363 candidate store (`loadCandidate`, `listCandidates`), MG-509 rejection records
(`ws::kCandidateRejectedEvent`, `mg.rejection/1`), MG-497 candidate browser (patch-decision status), MG-457 variant
jobs, MG-500 A/B plan (`prepareAbPair`, `planAbSwitch`), core SHA-256 (`sha256Hex` in
`midigenesis/core/hash.h`), MG-1068 recipes (`mg::gen::RecipeCatalog::builtin`, `composeRecipe`) for the AC02
test input only, MG-1059/MG-1060 proposals (unchanged)
**Storage**: workspace events (variant.result gains two optional members; candidate.rejected events); the AC02 event
report under the test's build-tree work folder
**Testing**: `core.variant_distinct` (new, R8F20-AC02), `core.audition_align` (new, R8F20-AC03 core),
`core.variant_jobs` extended with the reject-all and crash cases (R8F20-AC04 / shared R8F14-AC04), reruns of
`core.ab_audition`, `core.candidate_rejection_standalone`, the candidate store and browser tests
**Target Platform**: Windows x64 of record
**Project Type**: core library change plus core tests
**Performance Goals**: each new check under 60 s on dev fixtures (SC-006)
**Constraints**: Qt-free, no network, no provider; old variant result records parse and re-serialize byte-identically;
`sameAs` semantics unchanged; `nativeVariantGenerator` untouched (another feature's file region); no GUI change
(MG-1073); implement only after MG-1068 is converged (the test includes its header)
**Scale/Scope**: about 350 lines product, about 600 lines test

## Constitution Check

| Principle | Status |
|-----------|--------|
| II Offline deterministic core | Pass: pure functions and store writes only; key is deterministic and order-independent within a tick. |
| III Modular engines | Pass: no new engine; existing variant jobs and A/B plan extended. |
| IV Verified MIDI correctness | Pass: AC02 groups are cross-checked by an independent pairwise event comparison in the test; AC03 transport stub checks every note-on/note-off pair. |
| V Test-first | Pass: planted pairs, expected groups and expected release lists written before code. |
| VI Honest quality / no fabricated listening | Pass: no rating; the event report states events and counts only; listening stays out of scope. |
| VII Provenance/privacy | Pass: rejection records keep ids, hashes, rationale and actor only. |
| Studio 2.0 single mutable score | Pass: audition and reject-all never write a version; reject-all is one transaction. |

Post-design re-check: Pass.

## Project Structure

### Documentation (this feature)

```text
specs/1072-mg-1072-variant-distinctness-reject-all-aligned/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/
│   ├── distinctness-and-reject-all.md
│   └── aligned-audition.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/orchestration/candidate_store.h   # distinctKey, canonicalEventLines, rejectCandidatesAtomically
src/orchestration/candidates/candidate_store.cpp
include/midigenesis/orchestration/variant_jobs.h      # VariantResult.distinctKey / distinctAs, VariantJobView groups, rejectAll
src/orchestration/variants/variant_jobs.cpp           # finish(), record JSON, load(), rejectAll (not nativeVariantGenerator)
include/midigenesis/export/ab_audition.h              # AlignedAudition, planAlignedAudition, planAlignedSwitch, planAlignedStop
src/export/ab_audition.cpp
tests/core_standalone/variant_distinct_check.cpp      # new (AC02)
tests/core_standalone/audition_align_check.cpp        # new (AC03 core)
tests/core_standalone/variant_jobs_check.cpp          # extended (AC04 reject-all + crash cases)
tests/composer_controls.cmake, tests/candidate_comparison.cmake  # test registration
```

**Structure Decision**: core-only change in the three listed product files and their headers; tests are standalone
core programs registered beside the existing `variant_jobs_check` and `ab_audition_check`.

## Design notes

1. **Canonical event lines** (`canonicalEventLines(const Composition&, const std::optional<IngestScope>&, TrackKeying)`):
   one line per note `n|<track>|<ch>|<start>|<dur>|<pitch>|<vel>`, one per tempo point `t|<tick>|<micros per quarter>`,
   one per meter change `m|<bar>|<num>/<den>`; `<track>` is the stable track id (`TrackKeying::StableId`) or the
   track's position (`TrackKeying::Order`); lines sorted bytewise, joined with `\n`. With a scope: only tracks named in
   the scope (all when empty) and notes whose onset lies in the scope's bars; tempo and meter lines are kept whole (they
   define the bars). `distinctKey` = `"ev1:" + sha256Hex(lines)`.
2. **finish()**: after a stored outcome, load the candidate version (already verified), compute the key with the
   work's scope and `StableId` keying; compare with earlier stored rows of the job; set `distinctAs` to the earliest
   index with the same key. A key that cannot be computed leaves both members unset (reported as unknown).
3. **Record compatibility**: `resultToJson` writes `distinct` and `distinctAs` only when set; `resultFromJson` reads them
   when present. `load()` fills a missing key from the candidate version for the view only (never writes).
4. **Groups on the view**: `VariantJobView::distinctGroups()` and `distinctCount()`; rows without a key are counted in
   `unknownKeys`, never as distinct.
5. **Reject-all**: `VariantJobService::rejectAll(task, optional job, rationale, actor)`; statuses from
   `browseCandidates` (patch decisions) and `candidateDisposition` (MG-509); undecided or stale and not rejected →
   rejected; others skipped with `approved`, `revise`, `rejected` or `already_rejected`. The writes go through
   `rejectCandidatesAtomically` in the candidate store: one write transaction, one rejection event per candidate, one
   commit; a failed commit writes nothing. Caller and read-only checks as MG-509.
6. **Aligned audition**: `planAlignedAudition(variants, bar)` computes `originTick_i = timeMap_i.barToTick(bar - 1)` (bar is 1-based, the time map 0-based) and
   `startSeconds_i`; refuses `ab.align.count` (not 2..8) and `ab.align.bar` (bar < 1 or origin at/after the end of any
   variant). `planAlignedSwitch(plan, variants, from, to, positionSeconds, playing)` reuses `planAbSwitch` for the
   target position and lists `release` = notes of `from` sounding at the position (start <= tick < end, onset >= origin).
   `planAlignedStop(plan, variants, current, positionSeconds)` lists the releases, `allNotesOff` = sorted distinct
   channels of all variants, `cleared = true`, `resetSeconds` = the current variant's origin.

## Complexity Tracking

None.
