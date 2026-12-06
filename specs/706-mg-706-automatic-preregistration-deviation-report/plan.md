# Implementation Plan: Automatic preregistration-deviation report

**Branch**: `706-mg-706-automatic-preregistration-deviation-report` (work branch `feat/mg-685-provider-consent-budget`) | **Date**: 2026-12-05 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/706-mg-706-automatic-preregistration-deviation-report/spec.md`

## Summary

Add a deviation checker to the preregistered experiment runner (`scripts/experiments/run_experiment.py`, MG-666).
A pure function compares the frozen entry (methods, fallback), an optional committed declaration file
(`scripts/experiments/eNN/declared.json`), the run manifest, the attempt log and the result. It returns findings
D1-D10 and X1-X6, each with a fixed severity. The runner writes a marked, generated section into every
`deviations.md` it finishes, and it never changes the outcome or the exit code. Two runner sub-commands regenerate
the section for a run folder (hand notes kept) and write a round summary. The statistics package
(`scripts/experiments/stats.py`) logs the outermost call of each analysis method. The runner copies the log into
`attempts.jsonl` as `stats` lines without importing the package.

## Technical Context

**Language/Version**: Python 3 standard library, run with `python -I`

**Primary Dependencies**: none (the runner's own modules `freeze` and, for analyses only, `stats`)

**Storage**: run folders (manifest.json, attempts.jsonl, result.json, deviations.md); read-only `git log` for D6

**Testing**: two Python tests registered in tests/governance/CMakeLists.txt (LABELS governance)

**Target Platform**: Windows x64 (any Python 3.9+)

**Project Type**: experiment tooling (scripts/experiments, the only Python allowed by CLAUDE.md)

**Performance Goals**: a report in well under one second; the planted suite in seconds

**Constraints**: offline, 0 USD, no studio call, no provider; no C++ change except ctest registration lines; mg_core untouched; at most 4 helper processes; the runner never imports the statistics package (`governance.r6_runner_raw_p_only`)

**Scale/Scope**: 16 classes, two sub-commands, one declaration format, two tests

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass: no build change beyond two `add_test` lines; Python only in scripts/experiments (CLAUDE.md rule), added to existing files |
| II Offline deterministic | Pass: file reads and a read-only `git log`; findings sorted; no clock in the report except the manifest's recorded start time |
| III Optional integrations | Pass: no provider, no network |
| IV Verified MIDI correctness | Not affected |
| V Test-first, evidence | Pass: the two named tests first; evidence `.autonomy/evidence/MG-706/deviation-selftest.json` |
| VI Honest claims | Pass: the report discloses deviations and states the registry is internal (no third-party preregistration claimed) |
| VII Provenance, privacy | Pass: findings hold ids, counts and repository-relative paths only |

Re-check after design: no violation.

## Design

### Placement (lead decision, reversible)

The plan prompt lists `scripts/experiments/stats.py` as the file. The checker goes into `run_experiment.py`
instead: the runner owns `deviations.md` and writes it at the end of every run, and the MG-666 test
`governance.r6_runner_raw_p_only` refuses `import stats` in the runner. `stats.py` gets only the call log
(FR-009). The runner reads the log through `sys.modules.get("stats")`, which an analysis has already imported.
This keeps the Python in the existing files (CLAUDE.md: as few files as reasonable).

### Class table

| Id | Name | Severity | Inputs |
|---|---|---|---|
| D1 | comparison_not_run | major | declared.arms vs result.achieved.arms (n 0 or absent; a not_run outcome counts every arm) |
| D2 | truncated_diagnostics | minor | result.achieved.diagnostics shown < total |
| D3 | promised_interval_missing | major | declared.intervals (metric names; "primary" = result.primary) vs interval present |
| D4 | unit_mismatch | major | declared.unit `cluster:<x>` vs result.primary.interval_unit (missing = case) |
| D5 | fault_class_shift | major | declared.fault_classes predicates vs result.achieved.fault_cases |
| D6 | analysis_committed_after_start | major | git commit time of scripts/experiments/eNN vs manifest.started_utc |
| D7 | unlogged_analysis_run | major | manifest.studio_calls vs `call` lines; attempt seq 1..n contiguous |
| D8 | impossible_direction | major | declared.predictions vs declared.invariances |
| D9 | set_vs_effective | minor | declared.parameters vs result.achieved.effective_parameters |
| D10 | registration_unrecorded | minor | declared.registration kind external without record |
| X1 | n_short | minor | achieved n < planned n per arm (n > 0) |
| X2 | undeclared_exclusion | major | `exclusion` lines whose reason is not in declared.exclusion_rules |
| X3 | undeclared_method | major | `stats` lines whose method is not in entry methods or fallback |
| X4 | metric_not_computed | major | declared primary/secondary metrics vs result.primary.metric and achieved.metrics |
| X5 | stopping_rule_exceeded | major | sum of achieved n > declared.max_units |
| X6 | seeds_differ | minor | declared.seeds vs manifest.seeds |

A check whose declared field is absent is listed under "not declared" in the section. D6 without history is listed as
"not checked". Predicates: `{"field", "op", "value"}` with op in `== != < <= > >= in`. A missing field, an unknown op or a type error
makes the case fail (D5), as does a case whose class is not declared. D6 compares the `git log -1 --format=%cI` time of
`scripts/experiments/eNN` with `manifest.started_utc`, both converted to UTC.

### Generated section

Between `<!-- mg-deviation-report:begin -->` and `<!-- mg-deviation-report:end -->`. It contains: the heading `## Generated
deviation report`, the registry statement, the findings as `- D7 (major) unlogged_analysis_run: ...`, or `none`,
then "not declared" and "not checked" lines. The runner appends it after its own lines and notes. Regeneration
replaces only the marked text, or appends it when the markers are missing.

### Sub-commands (before the entry argument, so `Exx` parsing is unchanged)

- `run_experiment.py deviations <run_dir> [--root DIR] [--write]`: prints the findings JSON (`midigenesis.r6.deviations.v1`);
  `--write` merges the section into `<run_dir>/deviations.md`.
- `run_experiment.py deviation-summary <run_dir>... [--out FILE] [--root DIR]`: the round summary markdown (stdout or file).
- Exit 0 with or without findings, 2 usage, 3 unreadable folder (FR-012).

### Stats call log (stats.py)

A `CALLS` list and a wrapper on the analysis methods (wilson, mcnemar_exact, wilcoxon_signed_rank, bootstrap_ci,
bootstrap_rank_biserial, spearman, spearman_bootstrap_ci, kendall_tau_b, holm). The wrapper records the method id of
the outermost call only, so nested calls are not logged. Results are unchanged, so the parity test is unaffected.

### Tests

- `governance.r6_deviation_planted` (tests/r6/runner/test_deviation.py `planted`): one JSON per class
  (tests/r6/runner/planted_deviations/D1.json .. D10.json) plus clean.json. Each fixture holds entry, declared,
  manifest, attempts, result and analysis_committed_utc. Each one must give exactly its class and severity. Clean
  must give none. The X classes are covered by an extra fixture, extras.json.
- `governance.r6_deviation_report` (`report` mode): on a planted runner root (tests/r6/runner/plant.py) it checks:
  the clean dry run section says none plus the registry statement, with outcome and exit unchanged; the `stats`
  lines are present; a declared.json planting D1 yields D1 while the outcome stays; regeneration keeps the hand notes
  and restores a deleted finding; markers are appended to an earlier file; the summary table and statement; exit
  codes 0/2/3; and no network module is imported.
- Evidence: `test_deviation.py planted --evidence FILE` writes `deviation-selftest.json` (per fixture: expected class,
  found classes, pass). The implement step runs it with `.autonomy/evidence/MG-706/deviation-selftest.json`. The
  ctest registration does not pass `--evidence`, so ctest writes nothing outside the build tree.

## Project Structure

```text
scripts/experiments/run_experiment.py   # checker, section, sub-commands, stats lines
scripts/experiments/stats.py            # call log
tests/r6/runner/test_deviation.py        # both tests (mode argument)
tests/r6/runner/planted_deviations/      # D1..D10, extras, clean
tests/governance/CMakeLists.txt         # two add_test lines
```

## Known issues

/speckit-analyze 2026-12-05: 0 critical, 0 high; coverage FR-001..012 and SC-001..004 100%.

- U1 (medium, accepted): X3 applies to every entry. A census or check that declares `none` and still calls a logged
  method is flagged, because a method it did not declare is a deviation. Descriptive helpers are not logged.
- U2 (low, accepted): declared arms with no `achieved` block give D1 for every arm (spec Assumptions, the conservative
  reading). Analyses that declare arms must report them.
- I1 (low, lead decision): the R6-126 prompt lists stats.py as the file; the checker is in the runner (Placement above).
- Implement 2026-12-05 (lead decision, reversible): the tests live in tests/r6/runner/ (test_deviation.py and
  planted_deviations/) instead of the prompt's tests/r6/stats/. governance.r6_no_python_tooling allows Python tests only
  in the listed folders, and tests/r6/runner/ is the allowed folder for the runner's tests. The planted manifests use
  a non-hex placeholder entry hash, because governance.r6_pin_manifest classes every 64-hex literal under tests/.
- C1 (low, accepted): only an unreadable folder (manifest.json missing or not JSON) exits 3. Other missing or malformed
  files are named in the section and give no finding.
