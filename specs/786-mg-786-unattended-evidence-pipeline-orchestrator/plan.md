# Implementation Plan: Unattended evidence pipeline orchestrator

**Branch**: `feat/mg-776-786-evidence-pipeline` | **Date**: 2026-12-05 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/786-mg-786-unattended-evidence-pipeline-orchestrator/spec.md`

## Summary

One stdlib Python command, `python -I scripts/experiments/evidence.py run-all`, reads the evidence registry
(`scripts/experiments/evidence_registry.json`), checks it against the preregistered entry list, orders the entries
topologically (ties by entry id), decides per entry run / reuse / not_run / blocked / entry_hash_mismatch, runs each
`run` entry through the R6-002 runner (`scripts/experiments/run_experiment.py`, which calls only the studio CLI) and
writes one JSON summary (stdout and `<out>/summary.json`). Pre-built before MG-769: only dry and development runs here.

## Technical Context

**Language/Version**: Python 3 (`python -I`, standard library only)
**Primary Dependencies**: the R6-002 runner and its `freeze` module (entry texts, hashes); the studio CLI binaries
reached only through the runner
**Storage**: files: registry JSON, run folder `out/r6-pipeline/<run-id>/` (gitignored) with summary.json, plan.json,
run.log and one runner output folder per entry; committed results read from
docs/lab/engineering/rounds/round6/results/E-NN/
**Testing**: CTest, four Python governance tests in tests/r6/pipeline/orchestrator/ on planted roots
**Target Platform**: native Windows x64
**Project Type**: research tooling in a desktop application repository
**Performance Goals**: each named test under 300 s on the slot machine
**Constraints**: offline, 0 USD, R6-061 exit classes only (0, 2, 3, 5), deterministic plan bytes, no home-directory
path in the plan or summary, mg_core untouched
**Scale/Scope**: 42 registered entries; one script, one registry, four tests

## Constitution Check

- I Native Windows toolchain: Python is the owner's experiment-pipeline exception (scripts/experiments/). PASS
- II Local-first, offline, deterministic: no socket, no provider; order by dependencies then id. PASS
- III Safe optional integrations: paid and live-local arms are not in the registry; non-offline cost is `not_run`. PASS
- IV MIDI correctness: not affected; songs kept by the runner (owner 2026-12-05). PASS
- V Test-first: each named test written and seen failing first. PASS
- VI Honest quality: every entry gets a status; failures are reported, never retried silently. PASS
- VII Provenance: summary records manifest sha256 and matched reuse keys; no credentials; MIT unchanged. PASS
- Round 6: studio CLI only through the runner; no new exit code; verdicts in `outcome`. PASS

## Design

### Commands (contracts/evidence-cli.md)

- `evidence.py check [--root DIR] [--registry FILE]`: registry against docs/lab/round6/experiments-r6.md.
- `evidence.py registry --write [--root DIR]`: regenerates the registry from the experiments Index, the id map
  (R6 -> MG), the `Studio steps (owning feature)` lines of docs/lab/round6/prompts.md and the curated dependencies.
- `evidence.py run-all [--out DIR] [--dry-run] [--only Exx] [--rerun-all] [--jobs N] [--bin-root DIR | --dev-bin DIR]
  [--root DIR] [--registry FILE] [--clock UTC]`.

### Order and decisions

Kahn's algorithm over `depends_on`, the ready set kept sorted by entry id. Per entry, in order: registry sha256 !=
computed entry sha256 -> `entry_hash_mismatch`; cost != offline -> `not_run` (`cost_class_<c>: needs a new owner cap or
LM Studio`); a dependency not `reused`/`ran` -> `blocked_by`; reuse key matches (unless `--rerun-all`) -> `reused`;
otherwise `run`. Summary outcome precedence: `selfcheck_failed` (the registry check failed; nothing runs) >
`entry_hash_mismatch` > `run_failed` (any entry `failed`, or `blocked_by` an entry that failed) > `complete`. A cost
class `not_run` is a recorded decision, not a failure: `complete` allows `reused`, `ran` and cost-class `not_run`
(and `blocked_by` such an entry).

### Reuse key

Committed `results/E-NN/manifest.json` with `of_record` true and a result.json whose outcome is not `not_run`; equal on
entry_sha256, evidence_source_commit, preset, compiler, seeds, fixture_set_sha256, scripts_r6_sha256 (the historical
key name for the sha256 of scripts/experiments/**), runner_version; driving_commit must equal or be an ancestor of the
current HEAD (see Assumptions). Binary sha256 is never compared.

### Running an entry

`python -I scripts/experiments/run_experiment.py Exx --root ROOT --out <run>/E-NN (--bin-root B | --dev-bin D)
[--clock C]`. Additive runner change: a registered run with `--out` writes into that folder (refused, exit 7, if it
already holds a result.json) instead of results/E-NN/, so a pipeline re-run never overwrites a committed result.
Status `ran` when the runner exits 0 with outcome support, null, contrary or not_estimable; otherwise `failed` with the
runner exit code and reason. The summary copies the manifest's songs block (folder, index sha256, count).

### Files

- scripts/experiments/evidence.py (new), scripts/experiments/evidence_registry.json (generated, committed)
- scripts/experiments/run_experiment.py (additive `--out` in registered mode), scripts/experiments/README.md (row)
- tests/r6/pipeline/orchestrator/: pipeline_plant.py, test_pipeline_plan.py, test_pipeline_order.py,
  test_pipeline_not_run.py, test_pipeline_reuse.py, fixtures/ (entries.md, analyses/), plan-golden.json
- tests/r6/experiments.cmake (registration of the Round 6 experiment-pipeline tests), included from
  tests/governance/CMakeLists.txt

## Data and fixtures

Synthetic registry and planted entries E81..E86 in tests/r6/pipeline/orchestrator/fixtures/ (analyses call the studio
CLI `info` on the planted song); the real registry covers the frozen R6-004 sets through each entry's analysis.

## Assumptions

- A failed experiment keeps its attempt log and exit code; dependants are `blocked_by`; others still run; outcome
  `run_failed`; never retried silently.
- Committed results are reused only on an exact reuse-key match; any drift forces a re-run (the pipeline stays the
  source of record).
- Reversible lead decision (driving commit): a committed result is always committed after its run, so its manifest's
  driving_commit can never equal a later HEAD; the key component matches when the recorded driving commit equals or is
  an ancestor of the current HEAD (`git merge-base --is-ancestor`); script drift is still caught by the scripts sha256.
- Reversible lead decision (runner `--out` in registered mode): additive; MG-666 tests unchanged.
- Curated dependencies (with reasons in the registry): E26 after every other entry (end-to-end rerun), E39 after every
  contrast entry (specification curve over the final primaries), E63 after E57 (its comparator is the E57b tuning rate).
- `run-all` without `--dry-run` needs binaries: `--dev-bin` (dry runs, never of record), `--bin-root`, or the
  evidence-build record's bin root; with none it exits 2.
- The plan golden is the planted three-entry registry's dry-run plan (stable); the real registry's plan changes as
  results land and is recorded as evidence instead.

## Known issues

- Pass needs the frozen-build run after MG-769 (divergence note in spec.md).
- E26 itself calls the pipeline with `--rerun-all` (MG-825); recursion is avoided by E26's analysis passing
  `--only` for every other entry, which is MG-825's concern.
