# Implementation Plan: `studio stats multiverse` (MG-904)

**Branch**: `feat/mg-903-905-stats-parity-2` | **Date**: 2026-12-07 | **Spec**: [spec.md](spec.md)

## Summary

Ports the MG-714 specification-curve engine of scripts/experiments/stats.py (dimensions, validation, full factorial,
stratified sample, per-specification analysis, curve and SVG) to the Qt-free core, reusing MG-899's sign test,
permutation test, Wilcoxon, Walsh median and bootstrap functions and MG-902's BCa. Adds `studio stats multiverse` on
both hosts with the stats.py `multiverse_main` checks (raw sha256 against the declaration, optional manifest
`raw_tables`, schema, validation problems, frozen estimate from result.json / declaration / param); `core.r7_stats_
multiverse` (planted labels, baseline identity); `cli.r7_stats_multiverse` (captures, refusals with reasons); grows
`governance.r6_stats_parity` (curve and SVG bytes on every planted case and the edge cases).

## Technical Context

**Language/Version**: C++20 (MSVC x64 primary); Python 3.12 standard library for the parity oracle only

**Primary Dependencies**: MG-898 (PyRandom sampleIndices, pyRepr, pymath), MG-899 (signTest, permutationTest,
wilcoxonSignedRank, walshMedian, mean, median, percentileBootstrapCi, clusterBootstrapCi), MG-902 (bcaCi), core sha256,
mg::Json

**Storage**: none; planted tables generated into the test work folder from tests/r6/stats/multiverse_reference.json
and hand-built files under tests/r6/stats/r7/data/multiverse-*

**Testing**: `core.r7_stats_multiverse`, `cli.r7_stats_multiverse`, `governance.r6_stats_parity`; the stats.py test
`governance.r6_multiverse` stays unchanged

**Target Platform**: Windows x64 dynamic C runtime (bit-exact against the pins on the machine of record); elsewhere under docs/lab/paper/v2/reproduction-rules.md rule 2a (C++ vs live Python bit-equal on the same machine; vs the pins at most 4 ULP for erfc/exp/log/lgamma, 1e-12 relative for derived values; every decision identical)

**Project Type**: core library + studio command + tests

**Performance Goals**: 512 specifications under 60 s (SC-004)

**Constraints**: stats.py iteration order (declared dimensions first, then MULTIVERSE_DIMENSIONS order; itertools.product
order; `sorted(per_unit)` on unit strings by code point; first_seed key tuples (0, seed, i) / (1, 0, i) with Python
int/float comparison; stable sorts), `max(dims, key=...)` first-maximum rule, `sum(bools) / n` true division, Python
format specs `.0f`, `.2f`, `.3f`, `.3g` and `html.escape`, compact `json.dumps(sort_keys=True, separators=(",", ":"))`
with ensure_ascii for `declaration_sha256`

**Scale/Scope**: about 450 lines library, 200 lines command, 120 lines check, 150 lines parity growth

## Constitution Check

| principle | status |
|---|---|
| I Native Windows toolchain | pass |
| II Offline, deterministic core | pass: Qt-free, no network, seeded draws, no clock or path in output, reads only |
| III Modular engines | pass |
| IV Verified MIDI correctness | n/a |
| V Test-first, evidence | pass: planted labels from construction, byte-equal SVG, raw hash refusal tests |
| VI Honest quality claims | pass: descriptive note kept, no joint test, frozen primary read never written |
| VII Provenance, privacy | pass: planted tables only |

Post-design re-check: pass.

## Project Structure

### Documentation (this feature)

```text
specs/904-mg-904-studio-stats-multiverse/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/stats-multiverse.md
└── checklists/requirements.md, review.md
```

### Source Code (repository root)

```text
include/midigenesis/analysis/experiment_stats.h      # + multiverse declarations (MG-904 block)
src/analysis/experiment_stats_multiverse.cpp         # new: dimensions, validate, enumerate, sample, analyse, curve, svg,
                                                     #      pythonCompactJson (declaration hash)
src/cli/studio_stats_multiverse.cpp                  # new: `stats multiverse` command, file checks, catalog record
src/cli/studio_stats.cpp                             # one registration line
src/cli/studio_core.cpp                              # --declaration, --raw, --manifest, --result option mapping
tests/r6/stats/r7/r7_stats_check.cpp                 # + mode multiverse
tests/core/CMakeLists.txt, tests/cli/CMakeLists.txt  # core.r7_stats_multiverse, cli.r7_stats_multiverse
tests/r6/stats/r7/cases/multiverse.txt, data/multiverse-*, captures/multiverse-*.json
tests/r6/runner/test_stats_parity.py                 # curve + svg vs stats.py
docs/lab/reference/cli/command-catalog.md, scripts/experiments/studio.py   # regenerated
```

**Structure Decision**: one library file, one studio file (as MG-903).

## Complexity Tracking

None.
