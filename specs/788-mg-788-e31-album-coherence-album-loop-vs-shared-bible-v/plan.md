# Implementation Plan: E31 album coherence: album loop vs shared bible vs independent songs (MG-788, pre-build)

**Branch**: `feat/mg-763-788-auto-album-impl` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

## Summary

`scripts/experiments/e31/analysis.py` implements E31's registered analysis for the R6-002 runner on 24 album briefs
derived from the R6-004 songs (album i = songs i..i+5 mod 24). Arm A runs `studio auto album` (MG-768); arms B and C
build the album in a fresh workspace with `studio album create` and `studio album add-track` (shared bible, or no
bible) so the songs are realised independently; every arm is then measured with the album commands (`album
motif-map`, `album relations`, `album sequence`, `album arc --order-profile classic-v1`, `album duplicates`).

**Blocker found while planning (parked, reported to the lead)**: the build has no studio command that measures the
E31 primary, the motif-agnostic pairwise all-voice fingerprint links between tracks (R6-019 finder) against the R6-099
chance procedure: `studio lab detect` searches one song for a motif from that song's own window, `album motif-map`
searches declared bible motifs only and `album duplicates` masks declared motif uses and compares whole-song
representations without a chance baseline. Arm A's repaired songs also live only on `auto-album/run-N/<track>`
branches with no album record, so the album commands cannot read them. Until a product feature adds both (proposed:
a new Round 6 MG id for `studio album links` with a chance baseline and the R6-219 contour variant, and an album record
written by `studio auto album` for its final track branches), the analysis records the primary as `not_estimable`
with the reason "the build has no cross-track link command" and computes every secondary it can measure. This is a
reversible lead decision: no product change inside an experiment feature (plan boundary P2).

## Technical Context

**Language/Version**: Python 3 (`python -I`), scripts/experiments only (CLAUDE.md tooling rule)
**Primary Dependencies**: scripts/experiments/run_experiment.py (R6-002 runner), stats.py
**Storage**: run folder under out/experiments/E-31/ (gitignored); results committed under
docs/lab/engineering/rounds/round6/results/E-31/ by the run of record only
**Testing**: `research.r6_e31` (simulation of the studio CLI plus a bounded real-entry dry run with `--dry`)
**Target Platform**: Windows x64, slot binaries (`midigenesis_ws`)
**Project Type**: experiment analysis (no product source)
**Performance Goals**: bounded dry run (1 album brief, 1 seed) within the 900 s ctest timeout
**Constraints**: offline, 0 USD, zero outbound connections; no network or process module in the analysis
**Scale/Scope**: 24 album briefs x 3 seeds x 3 arms (A, B, C) x 6 tracks; D = 720 orders per arm-A album

## Registered analysis (E31, entry sha256 ceabaae6...2d03)

Copied unchanged from the entry:

- **Primary metric**: Held-out cross-track motif link rate minus its chance baseline (R6-099 chance procedure
  applied to the R6-019 detector), A minus B.
- **Units**: 24 album briefs x 3 seeds x 6 tracks per arm; unit = album brief (seed mean); paired by album brief,
  n = 24; MDE d 0.55 (family) and 0.83 (round); every null states the MDE.
- **Analysis plan**: Exact Wilcoxon signed-rank (one-sided, A above B) on paired album means for the primary, raw p
  recorded by the runner and adjusted once in R6-090 within family C18-R2; Hodges-Lehmann shift with percentile
  bootstrap 95% CI (10,000, seed 20261203, album briefs resampled); diversity non-inferiority (secondary check) by
  one-sided bootstrap lower bound; secondaries Holm within the entry (applied in R6-090; the result carries each
  secondary's raw p once under its id); pre-named fallback: paired sign test.
- **Methods**: wilcoxon_signed_rank_exact, hodges_lehmann, percentile_bootstrap_ci, tost, holm; fallback sign_test.
- **Support predicate**: holm_p < 0.05 and hl_shift(A - B) > 0 (evaluated on the raw p here, on the Holm-adjusted p
  in R6-090).
- **Falsifier**: A not higher than B on the held-out link rate over chance (Holm-adjusted p >= 0.05 or CI includes
  0); a failed diversity non-inferiority check against C is a trade-off (secondary), not the falsifier.
- **Stopping rule**: Fixed n; no interim looks. **Exclusions**: only pre-declared technical failures (crash with a
  recorded exit code, timeout), counted and listed in attempts.jsonl.
- **Seeds and pinning**: 20261203 family from the runner (listed in the manifest); R6-230 evidence build (source commit, preset, compiler and flags, engine version); R6-004 fixture manifest hash; entry hash checked by the R6-002 runner.

## Design

1. Album briefs: for i in 1..24, songs main-i..main-(i+5) mod 24 in that order (tracks t1..t6); album keys and
   tempos from the songs' KEY and TEMPO lines; tempo band 60..180; default relation plan; bible motifs: none declared
   by the fixtures (the R6-004 songs declare no shared motif), so the bible holds keys, tempo band and an empty
   palette (method note). Albums containing main-02 with main-03 or main-13 with main-15 are flagged
   `related_by_construction` (research ruling 2026-12-06): out of the primary, in the sensitivity analysis.
2. Arm A: `studio auto album --project WS --album-brief BRIEF --provider offline --seed S` (MG-768); its result gives
   the track branches, the album checks (items, faults) and the sequence percentile.
3. Arm B: fresh workspace; `studio album create --file ALBUM.json` (the bible) and `studio album add-track --mgl SONG
   --id tK` per track; Arm C: the same with the bible emptied (no keys, no palette, no signature).
4. B and C measured with `album motif-map`, `album relations`, `album duplicates`, `album sequence`, `album arc
   --order-profile classic-v1` (percentile of the classic-v1 order among the 720 orders); A from its `auto album`
   checks (sequence percentile, relations, duplicates) until A's tracks are readable by the album commands.
5. Primary: per album brief the seed mean of (link rate - chance) for A minus B; computed only when the build offers
   the cross-track link command (probe: `studio album links --help`, exit 2 `studio.usage.unknown_command` ->
   `not_estimable` with the blocker reason and coverage).
6. Secondaries (each contrast's raw p once under its id in `secondaries`): B-C and A-C on the primary metric (same
   blocker), A-B on the contour link rate (same blocker), B's classic-v1 order percentile, A's chosen-order
   percentile, conformance per arm (relations pass share, duplicate flags, motif coverage verdicts), diversity A vs C
   (per-track pitch-class and onset profiles from the exported MIDI, mean pairwise distance; non-inferiority margin
   0.05, one-sided bootstrap lower bound), near-duplicate pairs per album, evaluations used.
7. Songs: every realised track exported (`studio export --branch`) and kept per the runner's song rule (listening
   only).
8. Outputs: result.json (outcome, reason, primary, secondary, secondaries, coverage, limitation note on detector
   independence), albums.json (briefs and the related_by_construction flags), conformance.json, orders.json.

## Constitution Check

| principle | status |
|---|---|
| I Native Windows toolchain | pass: Python only in scripts/experiments and its tests; allow-list entry in the C++ repo check |
| II Offline, deterministic core | pass: no network or process module; offline engines; core untouched |
| III Modular engines | pass: no engine change |
| IV Verified MIDI correctness | n/a |
| V Test-first, evidence | pass: planted albums in research.r6_e31 before the run of record |
| VI Honest quality claims | pass: mechanism result; detector-independence limitation stated; blocker reported as not_estimable, never imputed |
| VII Provenance, privacy | pass: no credentials; repo-relative paths |

Post-design re-check: unchanged (pass).

## Contracts

[contracts/e31-result.md](contracts/e31-result.md): the result object and the run-folder files.

## Project Structure

```text
scripts/experiments/e31/analysis.py
scripts/experiments/README.md                    # one row
tests/r6/e31/test_e31.py                         # research.r6_e31 (simulation; --dry bounded real entry)
tests/r6/experiments.cmake                       # research.r6_e31
tools/repo_check/checks/no_python_tooling.cpp    # allow tests/r6/e31/
```

## Assumptions

- Album briefs derived from the R6-004 songs (FR-002); the R6-104 prompt's "12 album briefs" is superseded by the
  entry's 24 (deviation note).
- The B arm uses `album add-track` (independent offline realisation from MGL with the shared bible in the album).

## Known issues

- Analyze 2026-12-06: 0 CRITICAL/HIGH; MEDIUM I1 (FR-001 command list) and C1 (MG-630 detector beside the
  all-voices one in T008) fixed; LOW U1 kept as a method note.

- Blocker (above): no cross-track link command with chance baseline; A's tracks not readable by the album commands.
  Proposed to the lead as a new Round 6 MG id; until then the primary is `not_estimable` and the run of record waits.

- Implement 2026-12-06: the album schema needs 1..6 keys and a 20..300 BPM band, so C's bible is the widest valid
  one (the tracks' key set, 20..300). The R6-004 songs declare no shared motif, palette or signature, so B's bible adds
  no musical constraint and `album add-track` realises the same songs in B and C: B vs C is labelled
  `b_c_by_construction` (fixture limitation, reported to research). Diversity A vs C is reported `not_estimable` until
  A's songs get an album record (same product gap as the blocker).

## Divergence note (pre-build)

Pass needs (a) the product feature that adds the cross-track link measurement and the album record of `auto album`,
and (b) the frozen-build run after MG-769. The run-of-record task stays open.
