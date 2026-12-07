# Implementation Plan: `studio stats validate` and the re-binding (MG-905)

**Branch**: `feat/mg-903-905-stats-parity-2` | **Date**: 2026-12-07 | **Spec**: [spec.md](spec.md)

## Summary

Ports MG-721's method validation (`check_reference`, `REFERENCE_CALLS`, `_close`, `_mass_check`, `validated_methods`)
and the cluster-bootstrap coverage simulation (`sim_replication` with betavariate and gauss, `coverage`,
`min_validated_clusters`, `summarise_simulation`, `run_simulation`) to the Qt-free core over the G7a C++ functions.
Adds `studio stats validate [--simulate]` (both hosts) writing the validated-methods document with the C++ bindings and
one deviation entry per id. Then, in one commit, re-binds scripts/experiments/validated_methods.json to the C++
functions, adds `governance.r7_stats_binding`, and moves test_validation.py's byte check to the binding test.
`core.r7_stats_validate` (20/20 ids, planted failure, simulation bytes); `governance.r6_stats_parity` reports coverage.

## Technical Context

**Language/Version**: C++20 (MSVC x64 primary); CMake script mode for governance.r7_stats_binding; Python 3.12 only for
the oracle side of test_validation.py and test_stats_parity.py

**Primary Dependencies**: every G7a function bound by an id (mcnemarExact, binomialExact, signTest,
wilcoxonSignedRank, hodgesLehmann, percentileBootstrapCi, clusterBootstrapCi, clusterMeanT, holm, bh, wilson,
ruleOfThree, spearman, kendallTauB, tostPaired, aucMannWhitney, permutationTest, fisherExact, icc1, cohenKappa);
PyRandom (random, gauss, port of gammavariate/betavariate added here); the Python-compatible JSON writer of MG-904
(indent and compact forms); std::thread (at most 4)

**Storage**: scripts/experiments/validated_methods.json (regenerated), tests/r6/stats/cluster_bootstrap_coverage.json
(read; `--simulate` re-creates it equal)

**Testing**: `core.r7_stats_validate`, `governance.r7_stats_binding`, `governance.r6_stats_parity`,
`governance.r6_runner_refuses_unvalidated_method`, `governance.r6_stats_reference_values` (test_validation.py, oracle
side), `governance.r6_runner_method_gate`

**Target Platform**: Windows x64 dynamic C runtime

**Project Type**: core library + studio command + governance tests + one generated data file

**Performance Goals**: full simulation under 5 minutes with 4 threads (SC-003)

**Constraints**: `_close`: `abs(got - want) <= tol` with Python float semantics, lists compared element-wise, `None`
expected means undefined (None or NaN); failure text `f"{name}: {key} = {got!r}, expected {want!r} (tolerance {tol:g})"`
(repr of lists as `[a, b]`, of None as `None`, of ints and floats by Python rules); mass check sums in list order with
CPython `sum`; the reference case's `args` read with REFERENCE_CALLS defaults; simulation draw order exactly
sim_replication (rates first, then units; or effects first, then units in cluster order); record serialization
`json.dumps(record, indent=1, sort_keys=True)`; document `json.dumps(doc, indent=2, sort_keys=True)`

**Scale/Scope**: about 400 lines library, 200 lines command, 100 lines check, 80 lines cmake test, 60 lines Python
changes

## Constitution Check

| principle | status |
|---|---|
| I Native Windows toolchain | pass: C++/CMake; Python only on the oracle side |
| II Offline, deterministic core | pass: seeded draws only; threads change no result (each replication owns its seed) |
| III Modular engines | pass |
| IV Verified MIDI correctness | n/a |
| V Test-first, evidence | pass: 20/20 ids against the independent reference files, planted failure, simulation bytes |
| VI Honest quality claims | pass: failures reported in the document, never hidden; not_validated note kept |
| VII Provenance, privacy | pass: reference and simulated data only |

Post-design re-check: pass. Risk R3 (no window): the re-binding is one commit after the validation command is green;
the runner gate reads `status` and `min_clusters` only, so its behaviour is the same before and after.

## Project Structure

### Documentation (this feature)

```text
specs/905-mg-905-studio-stats-validate-and-rebind/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/stats-validate.md
└── checklists/requirements.md, review.md
```

### Source Code (repository root)

```text
include/midigenesis/analysis/experiment_stats.h      # + validation and simulation declarations (MG-905 block),
                                                     #   PyRandom::gammavariate / betavariate
src/analysis/experiment_stats_validate.cpp           # new: referenceCall per id, close, massCheck, checkReference,
                                                     #      validatedMethodsDocument, simulation, bindings table
src/analysis/experiment_stats_base.cpp (G7a)         # + gammavariate, betavariate beside gauss (small addition)
src/cli/studio_stats_validate.cpp                    # new: `stats validate` command and catalog record
src/cli/studio_stats.cpp, src/cli/studio_core.cpp    # registration line; --reference-dir, --record, --simulate,
                                                     #   --record-out, --out mapping
scripts/experiments/validated_methods.json           # regenerated by `studio stats validate --out` (re-binding commit)
tests/r6/stats/r7/r7_stats_check.cpp                 # + mode validate (and validate_simulate inside it)
tests/r6/stats/r7/binding.cmake                      # new: governance.r7_stats_binding
tests/core/CMakeLists.txt, tests/governance/CMakeLists.txt, tests/cli/CMakeLists.txt
tests/r6/stats/test_validation.py                    # oracle comparison of status/cases/failures instead of bytes
tests/r6/runner/test_stats_parity.py                 # coverage report of every id and ported function
docs/lab/reference/cli/command-catalog.md, scripts/experiments/studio.py   # regenerated
```

**Structure Decision**: validation library in its own file per the round plan; the bindings table (id -> C++ function,
command, stats.py oracle) lives next to the reference calls so one place names each binding.

## Complexity Tracking

None.
