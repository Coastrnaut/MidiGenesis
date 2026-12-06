# Implementation Plan: Near-duplicate representations in the shared detector library

**Branch**: `feat/mg-695-743-album-dedup-lab` (MG-743, R6-219) | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/743-mg-743-near-duplicate-representations-in-the-shared-det/spec.md`

## Summary

Add three near-duplicate representations (`interval`, `contour`, `onset`) to the one detector library in mg_core
analysis, beside src/analysis/diversity.cpp, built on the MG-687 (R6-019) all-voices line extraction `voiceLines()`
(include/midigenesis/analysis/motif_search.h). Each representation turns a song, a track or a tick span into an exact
set of n-grams (or onset shingles); one comparison function returns exact resemblance and both containments
(Broder 1997). Results name representation, n, unit and version `mg-743/1`. Consumers (MG-695 album duplication screen,
MG-703 motif map, MG-746 duplicate guard, selection distance) call these functions and keep no n-gram code of their
own. Nothing existing changes (MG-085, MG-270, MG-669, MG-687 results stay byte-identical; a golden pins MG-270).

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets), part of `mg_core` (Qt-free)

**Primary Dependencies**: mg_core only: `analysis/motif_search.h` (voiceLines), `core/score.h`, `core/time.h`,
`core/json.h`, `core/result.h`; tests also use `analysis/transform_suite.h` (R6-018) and the MGL compiler

**Storage**: N/A (in-memory library; goldens committed under tests/r6/autonomy/similarity_repr/)

**Testing**: CTest programs in the `mg_core_tests` runner (tests/core/CMakeLists.txt), every preset including core-only

**Target Platform**: Windows x64 (Release suite and the Qt-free core build)

**Project Type**: library (mg_core analysis module)

**Performance Goals**: a whole-song representation of a frozen R6-004 song in well under 1 s; exact sets are small
(at most a few thousand n-grams per song)

**Constraints**: offline, deterministic, Qt-free, integer symbols only (no floating point in set construction)

**Scale/Scope**: songs and albums of at most 16 tracks; 24 frozen songs and the 28-planting R6-018 sets per song

## Constitution Check

| Principle | Status |
|---|---|
| I Native Windows toolchain | Pass: C++20 + CMake presets, no new tools |
| II Local-first, offline, deterministic core | Pass: pure mg_core functions, no I/O, no network, integer symbols, sorted sets |
| III Modular engines | Pass: one new analysis module; consumers call it |
| IV Verified MIDI correctness | N/A: no MIDI output |
| V Test-first | Pass: the three named tests and the MG-270 golden are written and fail before the implementation |
| VI Honest measurement | Pass: values are similarity measurements, never originality or merit judgements; `known: false` instead of a number when undefined |
| VII Provenance | Pass: fixtures are the frozen R6-004 songs and R6-018 plantings (original material) |

Post-design re-check: unchanged (Pass).

## Design

### Representations (contract: [contracts/similarity-representations.md](contracts/similarity-representations.md))

- Lines: for each selected pitched track (drums and percussion excluded), `voiceLines(track)` (MG-687: top1..top8,
  bottom1..bottom8, identical lines once, zero-duration notes ignored). Voice mode `all` (default) uses every line;
  mode `top` uses `top1` only (the skyline of the pre-existing screens; used for the inner-voice contrast).
- Span: only notes whose onset lies in [start, end) are kept before the lines are built.
- `interval` (n steps, default 6, unit `steps`): step k between notes k-1 and k of a line, for k >= 2: pitch interval
  clamped to -12..12 and the MG-270 rhythm class round(2 log2(IOI_k / IOI_(k-1))) clamped to -6..6; an n-gram is n
  consecutive steps (n + 2 notes). Transposition- and tempo-invariant; rhythm-sensitive.
- `contour` (n steps, default 6, unit `steps`): step k = sign(p_k - p_(k-1)) in {-1, 0, 1}; n-gram = n consecutive
  steps (n + 1 notes). Transposition- and rhythm-invariant.
- `onset` (width w bars, default 2, unit `bars`): per track, the distinct onsets of the kept notes of all its lines;
  for each onset t a shingle = the sorted offsets (t' - t) * 480 / ppq of the onsets t' in [t, t + w * ticksPerBar at
  t) (cut at the span end). Pitch-free, so transposition- and voicing-invariant; rhythm- and tempo-sensitive.
- A set is the sorted distinct symbol sequences (exact, `std::vector<int>` keys); `windows` counts every window that
  produced an element (for the share rule).
- Comparison: same representation and n required (`simrepr.mismatch` otherwise); resemblance |A∩B|/|A∪B|,
  containment_a_in_b |A∩B|/|A|, containment_b_in_a |A∩B|/|B|; `known` false when either set is empty.
- Validation: n in 2..16 for steps, 1..8 for bars (`simrepr.bad_n`); track index in range (`simrepr.bad_track`); span
  end > start (`simrepr.bad_span`).
- JSON: `reprSetJson` (representation, n, unit, version, voices, size, windows) and `reprComparisonJson`
  (representation, n, unit, version, known, size_a, size_b, shared, resemblance, containment_a_in_b,
  containment_b_in_a; values absent when unknown). Canonical mg::Json dump (sorted keys).

### Files

- `include/midigenesis/analysis/similarity_representations.h` (new)
- `src/analysis/similarity_representations.cpp` (new; picked up by the analysis module glob after `cmake --preset`)
- `tests/r6/autonomy/similarity_repr/simrepr_invariance_check.cpp`, `simrepr_containment_check.cpp`,
  `simrepr_deterministic_check.cpp`, `golden/simrepr-songs.json`, `golden/diversity-mg270.json`, `README.md`
- `tests/core/CMakeLists.txt`: registration of `core.r6_simrepr_invariance`, `core.r6_simrepr_containment`,
  `core.r6_simrepr_deterministic` (mg_core_tests runner, every preset)

### Tests

- `core.r6_simrepr_invariance`: compile the 24 R6-004 songs (seed 20261203); for each song and the transforms
  `transpose` (levels 1..4), `re_rhythm` (level 4), `inner_voice` (levels 1..4) and `augment` (levels 1..4) plant with
  the seeds of the golden planted set (tests/r6/transforms/labels/<song>.json); build the source passage and the
  planted occurrence from the label notes on the song's time map; compare in all three representations; check the
  invariance table of the spec for every comparison that is `known` (interval and contour at n 6 and 3, onset at 2
  bars: the labelled motifs have 4-8 notes; n 2 let one re_rhythm interval set match, n 4 leaves 6 known); require at least 10 known comparisons per
  transform and representation (otherwise the test fails, so a vacuous pass is impossible). Inner-voice contrast:
  in the output song, the host track restricted to the occurrence window: `interval` containment of the source in it
  is 1.0 with voices `all` for every inner_voice planting whose comparison is known; the `top` containment is printed
  for contrast and not asserted (R6-018 moves the copy into a middle track, often its top line). Negative: a passage shorter than one n-gram gives `known: false`.
- `core.r6_simrepr_containment`: hosts built in the test from a seeded integer walk (distinct material, varying IOIs):
  A1 + S + A2 at bar lines, one pitched track; S standalone at tick 0; checks Scenario 2.1 (interval and contour) and
  2.2 (all three, host restricted to the span of S) and 2.3 (a host without S). Also `simrepr.mismatch`,
  `simrepr.bad_n`, `simrepr.bad_track`, `simrepr.bad_span`.
- `core.r6_simrepr_deterministic`: report of the 24 songs (three representations, whole song) and the pairwise
  comparisons of songs main-01..main-04, produced twice and compared byte for byte and with
  `golden/simrepr-songs.json`; the MG-270 batch diversity report of main-01..main-06 (voices top and all, default
  options) serialised in the test and compared with `golden/diversity-mg270.json`, written from the pre-feature build.
  `--write` regenerates the goldens (documented in README.md; never in ctest).

## Assumptions

- The R6-018 golden planted sets (tests/r6/transforms/labels/) are the frozen planting seeds; the test re-plants with
  `plantTransform` and verifies the planting against the golden label (same output hash) before using it.
- The R6-004 songs are compiled with seed 20261203, as in every R6-018/R6-019 test.
- Ticks are scaled to a 480-per-quarter grid for onset shingles; songs with another ppq are compared on that grid.
- Rhythm classes follow MG-270 so that `interval` and the MG-270 fingerprint agree on what a "same rhythm" step is.
- No hash appears in the goldens (no pins-manifest rule needed); goldens hold sizes and ratios only.
- The originality screen (MG-669) is not changed (optional per R6-219).

## Known issues

- Where voices cross, a rank line follows the pitch rank, not the musical line (MG-687 limit inherited).
- The `re_rhythm` rule needs the changed inter-onset intervals to change at least one rhythm class; the test reports
  any level-4 planting whose classes stay equal instead of hiding it.

- Analyze (LOW U1): only the MG-270 batch diversity gets a new golden; the MG-085/MG-669/MG-687 results are held by
  their existing tests (core.r6_screen, core.r6_all_voices_fingerprint, core.r6_inner_voice_motif), run in T014.
- Analyze (LOW A1): "byte-identical in a new process" is proved by the committed golden rather than a second launch.

## Project Structure

### Documentation (this feature)

```text
specs/743-mg-743-near-duplicate-representations-in-the-shared-det/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/similarity-representations.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/analysis/similarity_representations.h
src/analysis/similarity_representations.cpp
tests/r6/autonomy/similarity_repr/
tests/core/CMakeLists.txt
```

**Structure Decision**: one new mg_core analysis module and one test directory; no CLI or MCP surface in this feature
(consumers expose it).

## Complexity Tracking

None.
