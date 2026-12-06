# Implementation Plan: E48 critique checker validity, stored-critique support and explanation consistency (MG-804, pre-build)

**Branch**: `feat/mg-747-804-critique-check` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

## Summary

`scripts/experiments/e48/analysis.py` implements E48's registered analysis for the R6-002 runner in three parts.
Stage 1 (primary): it verifies the frozen R6-211 set against its manifest and checks each of the 600 statements with
`studio critique check --critique <statement> --facts facts.json --facts-song <song>`, scoring recall of
contradicted-or-unsupported statements and the false-flag rate on supported ones against the construction labels.
Stage 2 (only when stage 1 passes, descriptive): the stored R6-160 items read through the R6-220 corpus loader and
checked against their converted fact lists (splitter recall and unsupported-or-contradicted rate), faithful and planted
mock commentary per song, and the deterministic critic's own findings rendered as text and checked in song mode.
Consistency: `studio critique consistency` per song at the five seeds 20261203..20261207. `tests/r6/e48/test_e48.py`
(CTest `research.r6_e48`) runs it on a simulated studio CLI and dry-runs the real entry with the slot binaries on a
bounded subset. The run of record stays open (MG-769).

## Technical Context

**Language/Version**: Python 3 standard library, `python -I` (experiments pipeline only)
**Primary Dependencies**: the runner's `ctx.studio`; scripts/experiments/corpus.py (R6-220 loader) and
tests/r6/critique/stored/stored_subset.py (`item_object`) for the stored arm
**Storage**: run folder written by the runner (statement and fact files under the run folder's `inputs/`)
**Testing**: CTest `research.r6_e48` (tests/r6/experiments.cmake)
**Target Platform**: Windows x64; the analysis is platform-neutral
**Project Type**: registered experiment analysis + test
**Performance Goals**: the CTest under 600 s (bounded subset in the dry run)
**Constraints**: product only through `ctx.studio`; recorded text only through the corpus loader; no network, no
subprocess in the analysis; never reads out/r6-holdout; offline, 0 USD
**Scale/Scope**: analysis about 250 lines, test about 200 lines, one frozen conversion table, one CMake block, one
allow-list line

## Registered analysis (E48, entry sha256 e418ede1...bd8c)

- Stage 1: checker recall of contradicted-or-unsupported statements (n = 200 by construction) and false-flag rate on
  supported statements (n = 200), counts and proportions on the frozen set (a census: no interval); not-checkable
  statements (200) reported as their own share and excluded from both denominators.
- Check: passes when recall >= 0.9 and false-flag rate <= 0.02 -> outcome `support`; otherwise `contrary`; no p.
- Stage 2 (described only if stage 1 passes): splitter recall on real stored text with its n; stored unsupported-or-
  contradicted count and rate with its n; faithful and planted mock rates; deterministic critic text rate (expected 100%
  supported); not-checkable share per arm. Counts and proportions, never tested.
- Secondary: flip-without-local-change rate as a count over songs (24 songs x 10 seed pairs) and repeat identity count.

## Lead decisions (reversible)

- D1 Statement verdict: a statement split into several parts is flagged when any part is contradicted or unsupported;
  not checkable when every part is not checkable or the splitter yields none. A statement in a construction class
  contradicted/unsupported that the checker calls not checkable counts as missed.
- D2 One `critique check` call per statement (600 calls) so each verdict maps to one statement id without relying on
  the splitter's boundaries; the splitter's own recall is measured on real text in stage 2.
- D3 Stored facts: each stored fact (id, text such as `register collisions 0.478 (band 0.00..0.20)`) becomes an MG-701
  metric fact through the frozen alias table tests/r6/e48/stored-fact-map.json (alias -> registry metric id; value = the
  first number after the alias). Facts without an alias are listed and left out. The item's critique text is the
  concatenation of its string fields in key order.
- D4 Splitter recall on stored text: the share of the item's cited fact ids that some split statement matches
  (`fact_id`), with n = cited facts.
- D5 Mock commentary: per song, the first five metric facts of facts.json rendered as "The <metric> of <song> is
  <value>." (faithful) and with value + 0.25 (planted); label mock.
- D6 Critic text: `studio critique run --input <song>` findings rendered as "<metric> is <value> in bars a-b." and checked
  with `critique check --input <song>`; when `critique run` refuses an input song the arm is reported not run.
- D7 Consistency: `critique consistency --input <song> --seeds 20261203,...,20261207`; song totals summed.
- D8 No interval is drawn (Q3): per-item counts are listed.

## Constitution Check

| principle | status |
|---|---|
| I Native Windows toolchain | pass: Python only in scripts/experiments and its tests; allow-list entry in the C++ repo check |
| II Offline, deterministic core | pass: no network or process module; fixed seeds; core untouched |
| III Modular engines | pass: no engine change |
| IV Verified MIDI correctness | n/a |
| V Test-first, evidence | pass: planted outcomes in research.r6_e48 before the run of record |
| VI Honest quality claims | pass: check weight, no claim moved; mock labelled mock; recorded text labelled model and date |
| VII Provenance, privacy | pass: no reply or prompt text copied into the result; repo-relative paths |

Post-design re-check: unchanged (pass).

## Project Structure

```text
scripts/experiments/e48/analysis.py
tests/r6/e48/stored-fact-map.json
tests/r6/e48/test_e48.py
tests/r6/experiments.cmake                       # research.r6_e48
tools/repo_check/checks/no_python_tooling.cpp    # allow tests/r6/e48/
```

## Divergence note (pre-build)

Open predecessor MG-769 (evidence build). Pass needs the frozen-build run with the recorded corpus present
(`run_experiment.py E48 --bin-root <evidence build>`) and its committed result under results/E-48/.

## Known issues (analyze, 2026-12-06)

- G1: mock commentary is rendered by E48 from facts.json (D5), not taken from the R6-032 scripts; it is labelled mock
  and is a pipeline check either way.
- G2: the stored-fact alias table (D3) is written from the fact texts in tests/r6/critique/stored/manifest.json only;
  the stored critique texts are not read before the run of record (the corpus is absent from the build tree).
- G3: no interval is drawn although the prompt mentions a bootstrap (D8; the registered analysis wins).
