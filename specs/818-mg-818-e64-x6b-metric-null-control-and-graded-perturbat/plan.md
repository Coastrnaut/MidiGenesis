# Implementation Plan: E64 X6b metric null control and graded perturbations on varied material

**Branch**: `feat/mg-866-e64` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

## Summary

Run E64 through the R6-002 runner (`python -I scripts/experiments/run_experiment.py E64`): a new registered analysis
scripts/experiments/e64/analysis.py scores each of the 24 R6-004 songs with `studio analyze --all` (R6-069, the R6-005
registry report), runs the null control (project round trip and SMF round trip through `studio export`, both re-imported
by `studio analyze`) and nine perturbed SMF versions per song (three kinds x three strengths, written by the analysis with
a small SMF writer added to scripts/experiments/smf.py), and reports the number of metrics that move under the null
control (primary) and the graded responses of the pre-listed expected metrics (secondaries, Spearman via
scripts/experiments/stats.py). Pre-built before MG-769: the test drives the analysis on a simulated studio CLI (two
songs, one planted perturbation each, plus planted violations) and runs a bounded dry run of the real entry on a planted
root with the slot's binaries; never of record.

## Technical Context

**Language/Version**: Python 3 standard library, `python -I` (scripts/experiments only)
**Primary Dependencies**: run_experiment.py Context; scripts/experiments/smf.py (reader, plus a writer added here);
scripts/experiments/stats.py `spearman` (MG-721, validated); studio CLI binaries (`analyze`, `export`)
**Storage**: results/E-64/ (result.md, perturbations.json) on the run of record; every written song kept as .mid under
the runner's songs folder with its sha256 index (owner 2026-12-05)
**Testing**: `research.r6_e64` (tests/r6/e64/test_e64.py, tests/r6/experiments.cmake)
**Target Platform**: Windows x64
**Project Type**: experiment analysis
**Performance Goals**: bounded dry run within the 300 s test timeout (2 songs, 1 perturbation cell each)
**Constraints**: no src/ change (no product change at all; checkers_harmony.*, key_estimate.*, metric_interval.cpp,
metric_pitch.cpp, metric_families.h and seam files untouched); offline; no process/socket module in the analysis
**Scale/Scope**: about 170 lines of analysis, about 40 lines of SMF writer, about 160 lines of test

## Constitution Check

- Qt-free core: PASS (no product change). Offline, 0 USD: PASS. Python only in scripts/experiments and its tests: PASS
  (one new analysis file, writer added to the existing smf.py).
- No fabricated evidence: PASS (dry runs never of record; the run of record stays open until MG-769).
- Holdout: never read (R6-004 main songs only).

## Registered analysis (from E64, entry sha256 `a357893fba1419b38e7794d5d982624a73a8d5eb8768f68361f22fc0e38ae926`)

The 24 R6-004 songs. Null control: re-serialise only (export and re-import without edits); no registry metric may move.
Graded perturbations: three strengths of note displacement, transposition of single voices and rhythmic jitter, with the
metrics expected to move listed per perturbation before the run. Scores from `studio analyze` (R6-069) and the R6-005
report on the evidence build. Units 24 x (1 null + 3 x 3). Primary: count of registry metrics whose value moves under
the null control on any song (invariant 0). Secondaries: per expected metric the share of songs with monotone response
across the three strengths and the Spearman rank correlation between strength and change (descriptive); unexpected
movers named. Descriptive census: no tests, no intervals. Methods: spearman; fallback descriptive. Support predicate:
`metrics_moved_under_null == 0`; falsifier: any metric moves under the null control. Exclusions: crash or timeout only,
counted and listed in attempts.jsonl. Seeds: 20261203 family. Fixed n, single pass.

## Project Structure

```text
scripts/experiments/e64/analysis.py      (new: registered analysis)
scripts/experiments/smf.py               (adds write(); reader unchanged)
tests/r6/e64/test_e64.py                 (new)
tests/r6/experiments.cmake               (registers research.r6_e64)
tools/repo_check/checks/no_python_tooling.cpp   (allows tests/r6/e64/)
specs/818-.../contracts/e64-check.md
```

## Design

1. Catalog (`--help`): `analyze` and `export` must be present, else `not_estimable` with a coverage row per cell.
2. Per song S (main-NN.mgl): `analyze --all --input S` -> base values V0.
3. Null control: `export --input S --format mgproj --out D1` then `analyze --all --input D1/song.mgproj` -> must equal
   V0; `export --input S --format mid --out D2` (M1), `analyze` M1 -> V1; `export --input M1 --format mid --out D3` (M2),
   `analyze` M2 -> must equal V1. Moves are counted per metric id; V0 vs V1 differences are described as format loss.
4. Writer identity: smf.write(smf.read(M1)) -> W0; `analyze` W0 must equal V1, else every perturbation cell of the song
   is `writer_moved` (not observed).
5. Perturbations on the notes of M1 (smf.notes), written with smf.write: displace (share 0.05/0.15/0.30 of non-drum
   notes, +-1 or +-2 semitones), transpose (highest mean-pitch non-drum track +1/+3/+6), jitter (onset shift uniform in
   +-ppq*{1/24,1/12,1/6}, clamped at 0, durations kept); random.Random(20261203 + song number). Each scored with
   `analyze`; change = value - W0 value per metric (null on either side -> moved if states differ, change undefined).
6. Secondaries per kind and expected metric: monotone share; Spearman(strength, |change|) over songs x strengths
   (stats.spearman; NaN -> null); unexpected movers = moved metrics not in the kind's expected list, with song counts.
7. Outcome: any cell not observed -> `not_estimable`; null movers > 0 -> `contrary` (named, `invalid_until_fixed`);
   else `support`. Writes perturbations.json in ctx.out_dir; keeps every written song with ctx.keep_song.

## Complexity Tracking

None.
