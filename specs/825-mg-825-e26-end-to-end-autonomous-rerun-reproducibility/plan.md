# Implementation Plan: E26 end-to-end autonomous rerun reproducibility

**Branch**: `feat/mg-807-826-evidence-pack` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/825-mg-825-e26-end-to-end-autonomous-rerun-reproducibility/spec.md`

## Summary

A registered analysis `scripts/experiments/e26/analysis.py`, run by `run_experiment.py E26` (R6-002 runner, entry hash
checked), produces three bundles: arm A (`evidence.py run-all --rerun-all --bin-root <evidence build>` in the main
checkout, bundled by MG-791), arm A' (the same command again in the same build tree, fresh run folder) and arm B
(`evidence.py cleanroom --commit <evidence source commit>`, MG-795: fresh detached worktree, fresh configure and Release
build, fresh run). It then compares A-B and A-A' with the MG-795 bundle comparison (`compare_bundles`), counts every
content file (census), classifies each mismatch by entry and stage, and checks the positive control: two copies of arm
A's run folder that differ only by a planted token file are bundled and compared, and exactly that file must differ.
It writes result.json, result.md and census.json to results/E-26/. Pre-build on planted bundles only; the run of record
waits for MG-769 and every other registered entry (Run hold).

## Technical Context

**Language/Version**: Python 3.10+ (`python -I`, standard library), experiments pipeline
**Primary Dependencies**: scripts/experiments/evidence.py (`run-all`, `bundle`, `verify`, `compare_bundles`,
`cleanroom`, `lineage query`), run_experiment.py
**Storage**: docs/lab/engineering/rounds/round6/results/E-26/ (RUN_FILES plus census.json); arm run folders and the
clean-room worktree under out/ (gitignored)
**Testing**: research.r6_e26 (`tests/r6/e26/test_e26.py`, registered in tests/r6/experiments.cmake like
research.r6_e39): planted run folders bundled with MG-791's `bundle`; identical arms -> support; one changed content file
-> contrary naming it with its offset; environment-only differences -> support; failed arm -> not_estimable; control
missed or with an extra file -> not_estimable; control file in a release bundle refused; `not_run` count difference
reported; then a dry run of the real entry through the runner (no evidence build: arms not run, not_estimable)
**Target Platform**: Windows x64, offline
**Project Type**: registered experiment (scripts, tests, docs)
**Performance Goals**: comparison and census of three bundles of the full round in under 5 minutes (the pipeline runs
themselves are bounded by MG-786's per-entry timeouts)
**Constraints**: entry unchanged; no p-value; a failed arm is reported and never repeated; main checkout unchanged
(MG-795 guarantees); 0 USD; never reads out/r6-holdout
**Scale/Scope**: every registered entry (offline ones run, others `not_run` as records)

## Constitution Check

- Python only in scripts/experiments/ (plus its test): PASS (one analysis.py and one test, as for E39 and E59).
- Offline, recorded data only, no provider: PASS (FR-009; the pipeline's self-check checks zero outbound connections).
- No fabricated evidence; null/contrary/not_estimable recorded: PASS (FR-007, FR-008).
- Core stays Qt-free; no product source change: PASS (scripts, tests, docs only).
- Preregistration: PASS with the deviations below, written to deviations.md before any analysis.

## Registered analysis (compared with E26 in analyze)

| E26 field | Plan |
|---|---|
| Arms A (main checkout, evidence build), B (clean room at the evidence source commit and preset), baseline A' (same build repeat); `--rerun-all` | `run_arm(A)`, `run_arm(A')` call `evidence.py run-all --rerun-all --bin-root <build> --out <run>` then `bundle`; arm B repeats the clean-room steps with `--rerun-all` (D4) and keeps its bundle |
| Positive control: test-only stage writing a random token, the only reported mismatch; excluded from the release bundle | `plant_control(run, token)` writes `control/e26-token.txt` into two copies of arm A's run folder with different tokens; both bundled and compared; exactly `control/e26-token.txt` must differ; `release_problems(bundle)` refuses a bundle holding `content/control/` |
| Volatile fields frozen, compared descriptively | MG-791's environment part and canonical form; `compare_bundles` lists environment differences by field; never part of the verdict |
| Secondaries: same-build repeat identity, environment differences by field, wall time per stage, `not_run` count per arm, control detection | `census` pair A-A_repeat; environment fields; `stage_times(bundle)` from each entry manifest's `started_utc`/`ended_utc` (environment part, raw copy) per entry stage; `not_run` per arm; control record |
| Census of every content file; content root identity and file identity rate; no test, no interval | `census(cmp, entries_a)`: per pair content file count, identical count, rate, mismatch list |
| Every mismatch classified by entry, stage and first differing byte, traced through lineage | `classify(path)`: entry from the `E-NN/` path prefix, stage from the run-folder file name; `lineage query` names the writer when a lineage folder exists (D2) |
| Support predicate: content_root(A) == content_root(B) == content_root(A') and control detected | `outcome()` exactly so; `contrary` on any mismatch; `not_estimable` on a failed arm, invalid bundle or a control not cleanly detected |
| Stopping rule: both runs and the census, no early stop; a failed run reported with exit code, never repeated | each arm runs once; its step exit codes recorded |
| Exclusions: pre-declared technical failures only | an arm's crash or timeout is listed in attempts.jsonl via `ctx.exclude` and gives not_estimable |
| Weight check, no family, no p, moves nothing | result `family: null`, `moves: []`, no `p_raw`; primary estimate = file identity rate A vs B, `mde` "not_applicable (census)" |

## Deviations (recorded in deviations.md before any analysis)

- **D1 (control stage, lead decision 2026-12-06, reversible)**: the entry describes the control as a pipeline stage;
  the pipeline (MG-786) has no test-only stage hook, so E26 plants the token file into two copies of arm A's run folder
  after the run and bundles both. The comparison path (MG-791 bundle, MG-795 compare) is the same one the arms use.
- **D2 (lineage)**: a mismatch's entry and stage come from its path (`E-NN/` prefix, file name); the writing engine or
  script is added from `evidence.py lineage query` when the arm's lineage folder exists, else marked `lineage: absent`.
- **D4 (arm B, lead decision 2026-12-06, reversible)**: `evidence.py cleanroom --commit` runs `run-all` without
  `--rerun-all`, so in a fresh worktree of the evidence commit it would reuse committed results while arm A reruns them.
  E26 builds arm B with the clean-room's own steps (`git worktree add --detach`, `cleanroom_build`, then `run-all
  --rerun-all`, bundle, `git worktree remove` and prune, main checkout state compared before and after) so all three
  arms rerun every entry as the entry requires.
- **D3 (primary estimate)**: the runner needs a numeric primary estimate; E26 reports the file identity rate A vs B with
  `mde` "not_applicable (census)"; the verdict is the support predicate, not the rate.

## Project Structure

```text
scripts/experiments/e26/analysis.py        # registered analysis (new)
scripts/experiments/README.md              # E26 row
tests/r6/e26/test_e26.py                   # research.r6_e26 (new)
tests/r6/experiments.cmake                 # registration
docs/lab/engineering/rounds/round6/results/E-26/   # run of record only (after MG-769 and every other entry)
```

## Complexity Tracking

None.
