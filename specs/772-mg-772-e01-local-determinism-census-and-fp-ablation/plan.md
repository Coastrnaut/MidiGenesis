# Implementation Plan: E01 local determinism census and /fp ablation

**Branch**: `feat/mg-772-816-experiment-prebuild` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

## Summary

Run E01 through the R6-002 runner (`python -I scripts/experiments/run_experiment.py E01 --bin-root
<main>/out/r6-evidence/<commit>`): a new registered analysis scripts/experiments/e01/analysis.py realises every census
unit (26 engine fixtures and 24 R6-004 songs, three seeds each) with `studio snapshot --input PLAN --seed S --out
FILE.mid` in four arms (release, release repeat, core-release through `midigenesis_studio_core`, fp-fast-probe), compares
SMF sha256, reads metric values with `studio metrics --mgl PLAN --seeds S` in release and core-release, runs the RT-C20-1
environment perturbations in the release arm, classifies every mismatch by track (engine) and first differing event,
and writes one hash table per configuration. Pre-built before MG-769: the test drives the analysis on a simulated
studio CLI (planted mismatches) and dry-runs the real entry, bounded to two units, on a planted root with the slot's
binaries in every arm (never of record).

## Technical Context

**Language/Version**: Python 3 standard library, `python -I` (scripts/experiments only)
**Primary Dependencies**: run_experiment.py Context (studio CLI caller); a small SMF reader scripts/experiments/smf.py
(shared with E07 and E58)
**Storage**: results/E-01/ (result.md, hashes-release.tsv, hashes-core-release.tsv, hashes-fp-fast-probe.tsv,
mismatches.json) on the run of record
**Testing**: `research.r6_e01` (tests/r6/e01/test_e01.py, registered in tests/r6/experiments.cmake)
**Target Platform**: Windows x64, one machine, the installed MSVC toolchain
**Project Type**: experiment analysis
**Performance Goals**: registered run about 1,500 studio calls (minutes); test within its 600 s timeout
**Constraints**: no src/ change; offline; no process/socket module in the analysis (the runner owns processes)
**Scale/Scope**: about 170 lines of analysis, 60 lines of SMF reader, 170 lines of test, a 10-line runner extension

## Constitution Check

- Qt-free core: PASS (no product change; the core-release arm uses the existing Qt-free studio host).
- Offline, 0 USD, no outbound connection: PASS. Python only in scripts/experiments and its tests: PASS.
- No fabricated evidence: PASS (dry runs never of record; the run of record stays an open task).
- No attribution, MIT licence untouched: PASS.

## Registered analysis (copied unchanged from E01, entry sha256 `206e81e7d4cad3c4402fff8c6dfc4d6e92a607a6c1cac594f8ce65ee77ceedba`)

- **Primary metric**: SMF sha256 identity rate arm 1 vs arm 2 (two build configurations, same toolchain).
- **Analysis plan**: Descriptive census of a frozen set checked against an invariant frozen in this entry: no
  inferential test and no interval; any single violation of the invariant fails the check; counts and proportions are
  reported. Mismatches are classified by engine and first differing event.
- **Stopping rule**: Stop after the full census; no early stop.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout) are excluded;
  every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; run on the R6-230 evidence build
  (source commit, preset, compiler full version and flags, engine version; binary sha256 informational, R6-003);
  fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.

Cited from the entry (not restated): weight check, claim family none, moves none, methods none, fallback descriptive,
support predicate `identity_rate(arm1, arm2) == 1.0 and identity_rate(arm1, arm1 repeat) == 1.0`, falsifier, and the
Back-to-the-paper fields.

## Project Structure

```text
scripts/experiments/e01/analysis.py     registered analysis (new)
scripts/experiments/smf.py              minimal SMF reader: events per track, first differing event (new, shared)
scripts/experiments/run_experiment.py   Context.studio gains optional env and cwd (RT-C20-1 perturbations)
scripts/experiments/README.md           E01 row
tests/r6/e01/test_e01.py                research.r6_e01 (new)
tests/r6/experiments.cmake              registration
tests/r6/end_user_paths/honesty-reasons.json, governance allow-list for tests/r6/e01/
specs/772-.../contracts/e01-census.md
```

## Design

1. Catalog: `--help` of `midigenesis_ws` (release) and `midigenesis_studio_core` (core-release); both must list
   `snapshot` and `metrics`, else `not_estimable` with the missing command named.
2. Units: sorted engine fixtures then `main-01..main-24`, each with seeds `ctx.seeds[:3]` (the manifest's first three run
   seeds). Arms: `release`, `release-repeat` (same tree, second pass), `core-release`, `fp-fast-probe`; an arm whose
   configuration has no binaries is reported as not run (`fp-fast-probe` -> ablation not estimable; `core-release` ->
   outcome not_estimable).
3. Realisation per unit and arm: `snapshot --input PLAN --seed S --out <out>/smf/<arm>/<unit>_s<S>.mid`; the sha256 is
   read from the written file (and checked against the envelope's `output.sha256`). Crash or timeout -> excluded,
   counted, listed.
4. Metric identity: `metrics --mgl PLAN --seeds S` in release and core-release; values compared as JSON (null stays null).
5. Mismatch rows: unit, seed, arm pair, both sha256, first differing track (engine = track name) and event (track index,
   event index, absolute tick, both events) from smf.first_difference.
6. RT-C20-1 (release tree): perturbations `cwd` (another working directory), `env` (extra variables), `locale`
   (LANG/LC_ALL set to de_DE.UTF-8), `threads` (NUMBER_OF_PROCESSORS=1, OMP_NUM_THREADS=1) and `space_path` (plan copied
   to a folder whose name holds spaces); each compared with the release bytes; upheld by one counterexample.
7. Outcome: unobserved unit in release, repeat or core-release -> `not_estimable` (coverage table); any mismatch release
   vs core-release or release vs repeat -> `contrary`; else `support`. Primary estimate = identity rate release vs
   core-release; `mde` = "not_applicable: census of a frozen set".
8. Outputs: hashes-<configuration>.tsv (unit, kind, seed, sha256; header names configuration and compiler from the
   provenance), mismatches.json.

## Assumptions

- Engine fixtures = tests/fixtures/mgl/corpus/songs, tests/fixtures/mgl/corpus/exercises, tests/fixtures/mgl/genres
  (lead decision, reversible; 26 plans).
- `snapshot --seed` gives the same bytes as `reproduce --seed` (checked on main dde65554a for main-01, seeds
  20261203/20261204).
- RT-C20-1 runs in the release arm only, on every census unit (the entry names no arm; release is arm 1).
- The `threads` perturbation sets environment variables only; no process affinity is changed (the runner offers no
  affinity control).
- The dry run in the test is bounded to two units by editing the planted copy of the analysis (the E65 pattern); the
  frozen analysis keeps the full census.

## Known issues

- Mapping "engine" to the differing track's name is the closest product-level label the SMF carries.
- In a dry run all four arms use the same slot binaries, so the dry run shows identity by construction; only the
  simulated CLI exercises mismatches.

## Complexity Tracking

None.
