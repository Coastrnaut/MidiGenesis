# Implementation Plan: Shared experiment helpers over `studio stats` and the recording step (MG-909)

**Branch**: `feat/mg-906-909-evidence-core` | **Date**: 2026-12-07 | **Spec**: [spec.md](spec.md)

## Summary

One helper block at the end of the Context section of scripts/experiments/run_experiment.py:

- **`clean`, `write`**: the e02/e43 byte form, unchanged.
- **`S`**: one studio call through `Context.studio`, the result or None.
- **`paired_test`, `one_sample_test`, `proportion_test`**: write the input to `stats-inputs/NNNN-<command>.json` in the
  run folder and call `studio stats paired|proportion --data FILE` on `midigenesis_studio_core`. The test is `sign`
  when `ctx.fallback_active`, else `wilcoxon`. They return the studio result unchanged.
- **Views** `one_sided_of`, `shift_of`, `mde_of`, `tost_row_of`: the old helpers' shapes from that result.
- **Recording step** (row O10) inside `Context.studio`: after the call, the stdout bytes go to
  `recorded/call-NNNN.json` and one line goes to `recorded/index.jsonl`. `Run.manifest` gets the `recorded_inputs` block (D7).
- **Reader** `read_recorded(run_dir, path, run_id)` and `Context.recorded(path)`: refusals in the order
  no_manifest, unlisted, other_run, missing, hash_mismatch; the Context form appends a technical-failure line.
- **Call-log check** `call_log_difference(expected, listing)`.
- The runner aliases itself as module `run_experiment` in `main` so an analysis importing the helpers gets the same
  module object (not a second copy).

Two Python tests under tests/r6/r7/ prove it against the stats.py oracle, the MG-899/900 real captures, a real E35
development dry run compared with the pinned baseline runner through `mg_evidence equiv run`, and a planted entry that
calls the helpers against the real slot studio.

## Technical Context

**Language/Version**: Python 3 (`python -I`) in scripts/experiments/run_experiment.py (the retained runner) and two
test scripts; no C++ change.
**Primary Dependencies**: `studio stats paired` (MG-899) and `studio stats proportion` (MG-900) on
midigenesis_studio_core; `mg_evidence equiv run` (MG-907) for the baseline comparison; the MG-666 planted-root helper
(tests/r6/runner/plant.py); stats.py only inside the test as the oracle of the old copies.
**Storage**: the run folder only: `recorded/` (files and index.jsonl), `stats-inputs/`, and the manifest block.
**Testing**: `research.r7_helpers` (tests/r6/r7/test_helpers.py) and `research.r7_recording_step`
(tests/r6/r7/test_recording_step.py), registered in tests/r6/experiments.cmake when midigenesis_studio_core and
mg_evidence are built.
**Target Platform**: Windows x64 (runs of record); the Python is portable.
**Project Type**: experiment runner (retained Python, owner rule: brief and readable).
**Performance Goals**: helper overhead one process start per statistics call; tests under 15 minutes (old `mde_at`
power search in stats.py dominates; planted n kept small).
**Constraints**: no statistics in the helper block; byte-identical old outputs; recording changes no existing manifest
value or attempt line; D/S/P inputs only; no registered mode; helper block about 150 lines.
**Scale/Scope**: about 150 lines in run_experiment.py, two test scripts (about 250 lines each), one planted analysis,
one key list.

## Constitution Check

| principle | status |
|---|---|
| I Native Windows toolchain | pass: Python stays only in the experiment pipeline (CLAUDE.md); statistics move to C++ `studio stats` |
| II Offline, deterministic | pass: studio calls are local programs; recorded files are byte copies; no clock in recorded data |
| III Modular, safe integrations | pass: one studio path; the reader refuses files of other runs (section 5.5) |
| IV Verified MIDI correctness | n/a |
| V Test-first, evidence | pass: oracle comparison with the old copies; real-studio captures (condition 9); baseline equivalence |
| VI Honest quality | pass: refusals are technical-failure records, never silent; failed calls give None, never a computed value |
| VII Provenance, license | pass: no copied content |

Post-design re-check: unchanged (no new dependency, no network, no Qt).

## Project Structure

```text
scripts/experiments/run_experiment.py   # helper block, recording in Context.studio, manifest block, module alias
tests/r6/r7/
├── test_helpers.py         # research.r7_helpers
├── test_recording_step.py  # research.r7_recording_step
├── planted_e93.py          # planted analysis: S, paired_test, proportion_test, write, ctx.recorded (several calls)
└── keys.txt                # condition 9 keys read from studio output
tests/r6/experiments.cmake  # registers the two tests (label research)
```

**Structure Decision**: Everything in the existing runner file (owner few-files rule); tests beside the other r6
research tests.

## Complexity Tracking

| Deviation | Why needed | Simpler alternative rejected because |
|---|---|---|
| `sys.modules` alias of the runner as `run_experiment` | analyses import the helpers while the runner runs as `__main__` | a second module copy would split globals and double the import cost |
| Baseline runner pinned by commit in the test | O10 needs "the same calls as today's path" | a switch to turn recording off would leave an untested second path in the runner |
