# Implementation Plan: reproduce: rebuild every reported number on the evidence build

**Branch**: `feat/mg-800-824-paper-pipeline` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

## Summary

A `reproduce` subcommand in scripts/experiments/evidence.py: check the given build against the evidence-build record
(the runner's `check_evidence_build`, every configuration of the record), run `evidence.py run-all --rerun-all
--bin-root <build>` into a fresh run folder, render `claims holm`, `claims table` and `tables` from the re-run results
in a shadow root (the committed experiments file, frozen.json, claim-table rules, inventory and table specs plus the
re-run results), and compare result.json, manifest.json, claim-table.md and tables/*.md with the committed ones under
three frozen tolerance classes. Tests in tests/r6/pipeline/reproduce/ use the MG-786 planted pipeline (entries E81 and E82, the
slot binaries recorded as the planted evidence build) with results and renders committed in the planted root.

## Technical Context

**Language/Version**: Python 3 standard library, `python -I`
**Primary Dependencies**: evidence.py (`run-all`, `claims`, `tables`, `strip_volatile`/`VOLATILE_KEYS`, `Fail`,
`atomic_write`), run_experiment.py (`check_evidence_build`), the evidence-build record (MG-769)
**Storage**: run folder `<root>/out/reproduce/<commit>-<n>` (or `--out`) with run-all's files, `shadow/` and
`reproduce-report.json`
**Testing**: governance.r6_reproduce_rebuilds, _planted_difference, _timing_tolerated, _wrong_build (one test file
`tests/r6/pipeline/reproduce/test_reproduce.py <case>` with the slot binaries, registered in tests/r6/experiments.cmake)
**Target Platform**: Windows x64
**Project Type**: script tooling for the evidence pack
**Performance Goals**: the planted cases finish in under 5 minutes each; the real reproduction takes as long as one
pipeline run
**Constraints**: no src/ change; offline; never writes a committed file; never reuses a committed result
**Scale/Scope**: about 150 lines in evidence.py, one test file

## Constitution Check

- Qt-free core untouched, no C++ change: PASS. Python only in scripts/experiments and tests: PASS. Offline, 0 USD,
  recorded data only: PASS. Binaries never committed; never compared on binary sha256: PASS.

## Design

1. `reproduce_main(args)`: `--build-dir` (required, exit 2 without), `--root`, `--out`. Record missing or build folder
   missing: exit 3.
2. Build check: `RX.check_evidence_build(record, build_dir, sorted(record["configurations"]))`; not ok -> report with
   outcome `wrong_build`, exit 5, before any run.
3. Re-run: subprocess `evidence.py run-all --rerun-all --bin-root <build> --out <run>/pipeline --root <root>`; its
   summary is kept in the report (run-all's own exit 0/non-zero: non-zero -> exit 3, tool failure).
4. Shadow root `<run>/shadow`: copies of the experiments file, scripts/experiments/frozen.json, the claim-table rules,
   the inventory and the table specs (those present), and `results/E-NN/{result.json,manifest.json}` from the re-run;
   then in-process `family_table`, `claim_table`/`claim_table_md` and the tables renderer write to
   `<run>/shadow/evidence-release/`.
5. `compare_json(committed, rebuilt, path, timing_all)`: dict keys in sorted union; a key in TIMING_KEYS (or any value
   when the entry is E46, or a key ending `_s`/`_ms` under `stages`) -> timing; a key in VOLATILE_KEYS or a
   volatile string (ISO time, absolute path) -> volatile count; lists by length then element; scalars exact.
6. `compare_text(name, committed, rebuilt)`: LF-normalised lines; first differing line -> difference; a line naming
   only E46 (a row `| E46 |` or `r6:num E-46/`) -> timing.
7. Order: entries in experiments order (result.json, manifest.json), then claim-table.md, then tables/*.md sorted;
   `first_difference` is the first exact one. Committed rendered files that do not exist -> `not_committed` list.
8. Report `reproduce-report.json` (schema `midigenesis.r6.reproduce.v1`) and the same JSON on stdout.

## Project Structure

```text
scripts/experiments/evidence.py          reproduce subcommand (MG-823)
tests/r6/pipeline/reproduce/test_reproduce.py     the four named cases
tests/r6/experiments.cmake               registration (with the slot binaries)
```

Placement note (reversible lead decision): the prompt names tests/r6/reproduce/; the tests sit in
tests/r6/pipeline/reproduce/ beside the clean-room and bundle tests whose planted pipeline they reuse, and that folder is
already allowed by the no_python_tooling check (no C++ change).
