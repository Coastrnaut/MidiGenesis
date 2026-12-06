# Implementation Plan: E13 telemetry and stored-attempt mining

**Branch**: `feat/mg-776-786-evidence-pipeline` | **Date**: 2026-12-05 | **Spec**: [spec.md](spec.md)

## Summary

A stdlib analysis `scripts/experiments/e13/analysis.py`, run by the R6-002 runner, takes every record from the R6-220
loader (`corpus.load(ctx.root)`), classifies calls per provider and call class (cap stop, refusal, malformed reply,
stop reason, usage completeness, cost), checks per-source parity with the loader's census, adds the RT-C12-1 verdict
from the census and the field completeness of `studio audit export` on a committed mock audit fixture. Two research
tests run it on planted roots holding the real E13 entry and a synthetic recorded corpus.

## Technical Context

**Language/Version**: Python 3 (`python -I`, standard library only)
**Primary Dependencies**: scripts/experiments/run_experiment.py (R6-002), scripts/experiments/corpus.py (R6-220),
`midigenesis_studio_core studio audit export` (R6-043)
**Storage**: result folder docs/lab/engineering/rounds/round6/results/E-13/ (registered) or out/r6-dry/E-13 (dry)
**Testing**: CTest research.r6_e13, research.r6_e13_loader_parity (registered in tests/r6/experiments.cmake)
**Target Platform**: native Windows x64
**Project Type**: experiment (kind experiment, cost offline)
**Performance Goals**: each test under 300 s
**Constraints**: no file read in the analysis besides the loader and the studio CLI; no transcript text; census only
(no interval, no p); offline, 0 USD
**Scale/Scope**: the loader's record set (hundreds of records); one analysis module, one fixture, two tests

## Constitution Check

- I toolchain: stdlib Python in the experiment pipeline (owner rule); no C++ change. PASS
- II offline, deterministic: recorded data and a mock audit only; sorted output. PASS
- III integrations: no provider; the studio CLI is the only product entry. PASS
- IV MIDI correctness: not touched (no songs produced). PASS
- V test-first: both tests written before the analysis. PASS
- VI honest quality: falsifier mapped to `contrary`; absent sources `not_estimable`; paper comparison stated when not
  made. PASS
- VII provenance/privacy: counts, model and date labels; no prompt, reply or request id. PASS

## Registered analysis (from E13, unchanged)

Descriptive census of a frozen set: counts and proportions, no inferential test, no interval. Primary: share of
recorded provider calls whose stop reason is the token cap, per provider and call class. Secondaries: refusal and
malformed-reply counts per provider, stop-reason table, tokens/USD/wall time per arm, share without complete usage,
RT-C12-1 (threshold 20%), cost table. Falsifier: a recorded cap hit missing from the table (counts differ from the
source census) or paper figures differing from the census. Exclusions: only technical failures (crash with exit code,
timeout), listed in attempts.jsonl. No comparison across providers.

## Design

- Outcome: `not_estimable` when a listed source is absent (coverage: one row per source with `present`); `contrary`
  when parity fails or a provided paper figure differs; `support` otherwise (C11/C12 may cite the counts); classes
  with fewer than 5 calls are listed under `too_few` with their counts (the entry's null rule, reported without
  changing the outcome unless no call has a result at all, which gives `null`).
- Primary block: estimate = pooled cap-hit share over call records with a result; `mde`: "not_applicable: census of
  a frozen set"; `by_provider_class` table.
- Classification (reversible definitions, research.md): cap stop = a stop reason in max_tokens/length (the loader's
  CAP_STOPS); refusal = stop reason `refusal` or status `refused`; malformed = loader reason stage_unusable or
  stage_file_mismatch, or a status starting with invalid/malformed/parse; usage incomplete = input or output tokens
  absent.
- Parity: per source and kind, counts of the classified records equal `census()["sources"][sid]["records"]`.
- Audit arm: `ctx.studio("release", "midigenesis_studio_core", ["audit", "export",
  <root>/tests/fixtures/r6/e13/mock-session-audit.json, "--out", <out>/audit-calls.jsonl, "--dry-run"])`; completeness
  of provider, model, class, stop_reason, millis, usd and tokens.reported over the exported calls.
- Paper figures: optional `scripts/experiments/e13/paper_figures.json` (`{provider: {cap_hits, refusals}}`); absent
  -> `paper_comparison: not_made` in the result.

## Files

scripts/experiments/e13/analysis.py, tests/fixtures/r6/e13/mock-session-audit.json (transcript-free copy of the
MG-677 check's in-process mock audit), tests/r6/e13/e13_fixture.py, tests/r6/e13/test_e13.py,
tests/r6/e13/test_e13_loader_parity.py, tests/r6/experiments.cmake, scripts/experiments/README.md.

## Known issues

- Pass needs the registered run on the evidence build after MG-769 (the recorded sources are local only).
