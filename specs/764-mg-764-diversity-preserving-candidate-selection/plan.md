# Implementation Plan: Diversity-preserving candidate selection

**Branch**: `feat/mg-758-764-auto-loop` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/764-mg-764-diversity-preserving-candidate-selection/spec.md`

## Summary

`ArchiveSelector` (orchestration, Qt-free) implements the MG-758 `CandidateSelector` interface (name `archive`). It
keeps an archive (default 4) of candidates that are feasible-first and musically distinct: after a recurrence guard,
candidates are ordered by the loop's R6-010 objective (MG-761 `loopObjective`: satisfied hard checks, guard
violations, Chebyshev score), the best is kept first, and further songs are admitted tier by tier by maximal marginal
relevance with similarity from the one detector library (MG-687 all-voices invariant fingerprints, `compareFingerprints`
Jaccard). The loop stages the archive's best when it beats the current song; the rest are fallbacks. A pure function
`buildArchive` does the work so tests can call it on constructed pools; a greedy flag reduces the archive to one.

## Technical Context

**Language/Version**: C++20 (MSVC, Windows x64)

**Primary Dependencies**: mg_core: orchestration (CandidateSelector, LoopCandidate, LoopEvaluation, loopObjective),
analysis (`invariantFingerprint`, `compareFingerprints`, FingerprintVoices::All), evo (`exactRecurrence`, for tests)

**Storage**: none; the archive lives in the selector object for one run

**Testing**: CTest `core.r6_auto_select_archive`, `core.r6_auto_select_guard` (mg_core_tests programs; every preset)

**Target Platform**: Windows x64 | **Project Type**: library + tests

**Performance Goals**: each test under 120 s in Release; fingerprints are computed once per candidate and cached by
revision

**Constraints**: Qt-free, offline, deterministic (pool order never matters), no new fingerprint code

**Scale/Scope**: archive 1..16, pools of up to a few dozen candidates

## Constitution Check

I toolchain (MSVC, CMake, mg_core Qt-free) PASS; II offline deterministic, 0 USD PASS; III loop default (greedy) and
the GUI variant ranking unchanged PASS; IV n/a (no MIDI change) PASS; V test-first (two named tests) PASS; VI honest
records (every rejection named with a code, greedy ablation labelled) PASS; VII no private data PASS. Post-design: PASS.

## Project Structure

```text
include/midigenesis/orchestration/autonomy_select.h    (new: ArchiveSettings, ArchiveEntry, ArchiveReport, buildArchive, ArchiveSelector)
src/orchestration/autonomy_select.cpp                  (new)
tests/r6/autonomy/select/select_common.h               (pool builders: frozen songs, transposed copy, looping exploit)
tests/r6/autonomy/select/select_archive_check.cpp      (core.r6_auto_select_archive)
tests/r6/autonomy/select/select_guard_check.cpp        (core.r6_auto_select_guard)
tests/core/CMakeLists.txt
docs/lab/engineering/rounds/round6/contracts/autonomy-archive-selection.md   (copy of the contract)
```

## Design

Contract: [contracts/archive-selection.md](contracts/archive-selection.md). Data model: [data-model.md](data-model.md).

1. `ArchiveSettings{size=4, lambda=0.7, threshold=0.6, optional recurrenceCeiling, greedy=false}`;
   `validateArchiveSettings` gives a reason (size 1..16, lambda/threshold/ceiling 0..1). `CandidateSelector` gains
   `virtual std::optional<std::string> invalid() const` (default none, like MG-761's `StopPolicy::invalid`);
   `validateLoopOptions` refuses a selector's reason with `orch.auto.loop.options` ("selector: ...") before any step.
2. Guard: reject when `evaluation.guardFlagged`, or a ceiling is set and recurrence is unknown or above it -> code
   `orch.auto.select.recurrence`.
3. Order: `loopObjective` (satisfied desc, guard violations asc, chebyshev asc), then revision asc. Duplicate
   revisions are merged (the first in order is kept).
4. Admission: archive = [best]. Remaining candidates are taken tier by tier (same satisfied count, descending). In a
   tier, repeat: for each remaining candidate compute similarity to every kept song (Jaccard of all-voices
   fingerprints, unit 4 steps); unknown -> `similarity_unknown`, >= threshold -> `near_duplicate` (both rejected); the
   admitted one has the highest MMR score lambda x relevance - (1 - lambda) x maxSim, relevance =
   (satisfied + (1 - chebyshev)) / (hardTotal + 1), ties by revision. Stop at `size` (`archive_full` for the rest).
   Greedy: size 1, no admission step.
5. `ArchiveSelector::select(current, pool, reason)`: the held archive, the current song and the pool are merged
   (archive songs are kept as `LoopCandidate` copies) and the archive is rebuilt; if the archive's best is a pool
   candidate strictly better than the current song under the same order (a tie is no improvement) -> its index,
   `better`; else -1 with `guard` when every pool candidate was rejected by the guard, or `not_better`.
   `fallbacks()` lists the archive's revisions after the first; `lastReport()` gives the report.

## Assumptions

- The loop offers one repair candidate per iteration, so the archive accumulates across iterations; its value shows on
  multi-candidate pools and in the fallbacks. Because the selector compares by the R6-010 order (Chebyshev) and the
  greedy selector by failed distance, the two may stage different songs on ties of the satisfied count; the loop test
  therefore checks that the staged objective never gets worse and that the archive's best is the last staged song.
- Fingerprints use 4-step units and all voices (MG-687), the same settings as the diversity report.

## Known issues

- Repairing from a fallback (rather than the best) when the best stalls is left to a later feature; the archive only
  exposes the fallbacks.
- Analyze round 1 (2026-12-06): 0 critical, 0 high, 0 medium, 3 low (empty-pool edge case not named in T005: covered
  there at implement time; FR-010 and FR-011 covered structurally by T010 and the greedy-equality case of T005;
  "guard-free ordering" in T006 means the ordering step itself, the guard runs first per T009). No spec change.

## Complexity Tracking

None.
