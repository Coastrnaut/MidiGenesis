# Implementation Plan: E07 MIDI roundtrip with two comparison methods

**Branch**: `feat/mg-772-816-experiment-prebuild` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

## Summary

Run E07 through the R6-002 runner (`python -I scripts/experiments/run_experiment.py E07 --bin-root
<main>/out/r6-evidence/<commit>`): a new registered analysis scripts/experiments/e07/analysis.py exports each census unit
(26 engine fixtures, 24 R6-004 songs, seed 20261203) with `studio export --input PLAN --format package --out DIR --seed S`
(SMF full_composition.mid, score.musicxml and the drop report export_report.json in one call), re-imports the SMF with
`studio snapshot --input SMF --out SMF2`, compares the two SMF files with method 1 (exact note/tempo/metre multiset diff)
and method 2 (onset/pitch F1) using scripts/experiments/smf.py, and checks every method-1 difference against the drop
report's SMF items. Secondaries: the accepted recorded plans (corpus loader) and the R6-004 songs on the export path and
the decompile path (the latter `not_estimable` while no studio command decompiles), RT-C08-2, RT-C19-2. Pre-built
before MG-769: the test drives the analysis on a simulated studio CLI with a synthetic recorded corpus and dry-runs the
real entry, bounded to two units, on a planted root (never of record).

## Technical Context

**Language/Version**: Python 3 standard library, `python -I` (scripts/experiments only)
**Primary Dependencies**: run_experiment.py Context; corpus.py (R6-220 loader); smf.py (MG-772)
**Storage**: results/E-07/ (result.md, result.json (fields named in FR-009), deviations.md) on the run of record
**Testing**: `research.r6_e07` (tests/r6/e07/test_e07.py, registered in tests/r6/experiments.cmake)
**Target Platform**: Windows x64
**Project Type**: experiment analysis
**Performance Goals**: about 0.5 s per package export; registered run a few minutes; test within 600 s
**Constraints**: no src/ change; offline; no process/socket module in the analysis; package outputs in a temporary
folder removed after each unit (the 13 MB preview.wav never enters the results folder)
**Scale/Scope**: about 200 lines of analysis, 200 lines of test

## Constitution Check

- Qt-free core: PASS (no product change). Offline, 0 USD: PASS. Python only in scripts/experiments and tests: PASS.
- Recorded data only through the R6-220 loader; missing sources -> not_estimable, never synthesised: PASS.
- No fabricated evidence: PASS (dry runs never of record; run of record open).

## Registered analysis (copied unchanged from E07, entry sha256 `79f8a9bcdb244cf50994b76673fa46ff25a92b0ec714c857e210e5d329d54c2c`)

- **Primary metric**: Fraction of notes round-tripped exactly (SMF).
- **Analysis plan**: Descriptive census of a frozen set checked against an invariant frozen in this entry: no
  inferential test and no interval; any single violation of the invariant fails the check; counts and proportions are
  reported.
- **Stopping rule**: Census.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout) are excluded;
  every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; run on the R6-230 evidence build
  (source commit, preset, compiler full version and flags, engine version; binary sha256 informational, R6-003);
  fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.

Cited from the entry (not restated): weight check, family none, moves none, methods none, fallback descriptive, support
predicate `unreported_differences == 0`, falsifier, secondaries and Back-to-the-paper fields.

## Project Structure

```text
scripts/experiments/e07/analysis.py     registered analysis (new); DEVIATIONS names the RP-169 U1 MusicXML deviation
scripts/experiments/README.md           E07 row
tests/r6/e07/test_e07.py                research.r6_e07 (new)
tests/r6/experiments.cmake, tests/r6/end_user_paths/honesty-reasons.json, tools/repo_check/checks/no_python_tooling.cpp
```

## Design

1. Catalog (`--help`): `export` and `snapshot` required, else `not_estimable`; a decompile command is any catalog id or
   summary containing "decompile" (none on main).
2. `roundtrip(unit, plan, seed)`: package export into a temporary folder; read song/full_composition.mid (bytes A) and
   song/export_report.json (items); `snapshot --input A --out B.mid --overwrite`; compare A and B.
3. Method 1: Counter of note tuples, tempo map, metre map; differences per kind: `notes:<track>` (lost + added),
   `tempo`, `metre`; exact-match count = notes of A minus lost. Method 2: Counter of (onset, pitch); TP, FP, FN,
   precision, recall, F1, unmatched = FP + FN.
4. Reported: an item whose `target` ends `.mid` and whose `track` is null or equals the difference's track; tempo and
   metre differences are covered only by an SMF item of kind tempo/metre (or null track). Every other difference is
   unreported.
5. RT-C08-2 per unit: d1 = method-1 note differences, d2 = method-2 unmatched; upheld when max(d1, d2) > 2 * min(d1, d2)
   on any unit. RT-C19-2: no reference or licence label exists in the package manifest or the SMF on main, so it is
   reported `not_estimable` with that reason (lead decision, reversible); the MCP path is not a studio CLI path.
6. Secondary export path over the R6-004 songs and the accepted recorded plans (cell seed, plan file checked by the
   loader; X8 plans `local-llm-tools` P012 seed 2026 and P025 seed 7 first); per path: items with a lost/added note,
   items with a tempo/metre difference; onsets+pitches (method 2) separate from durations (method 1 minus method 2).
   Missing recorded sources -> that part `not_estimable` with the sources listed (corpus.missing_local_sources).
7. Outcome over the census only: unobserved unit -> `not_estimable`; any unreported difference -> `contrary`; else
   `support`. Primary estimate = exact / notes over the census; `mde` = "not_applicable: census of a frozen set".
8. Outputs: the result.json fields named in FR-009 (coverage, primary, secondary.paths, secondary.drop_report); no separate units.json or roundtrip-paths.json (lead decision 2026-12-22, owner decision 322).

## Assumptions

- Engine fixtures as in E01 (26 plans); one seed (20261203) per census unit; recorded plans use their cell seed.
- Re-import through `studio snapshot --input FILE.mid` uses the studio's legacy MIDI import (the same path a person
  uses to open a MIDI file).
- The comparison is on notes, tempo and metre (the entry's question); other meta events (track names, end of track)
  are not part of the census.

## Known issues

- The entry names `studio reproduce` for compile, decompile, compile, but `reproduce` only re-realises a plan; no studio
  command decompiles on main. The decompile path stays `not_estimable` (reported as a preregistration mismatch).
- RT-C19-2 cannot be evaluated: no label field to lose on the export path.

## Complexity Tracking

None.

## Analyze (2026-12-06)

/speckit-analyze: 0 CRITICAL, 0 HIGH, 0 MEDIUM; one LOW (tempo/metre drop items carry no track, compatible with FR-005).
