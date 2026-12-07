# Implementation Plan: `studio stats power` (MG-903)

**Branch**: `feat/mg-903-905-stats-parity-2` | **Date**: 2026-12-07 | **Spec**: [spec.md](spec.md)

## Summary

Ports the power section of scripts/experiments/stats.py (MG-705) and `size_entry` / `freeze_problem` to the Qt-free
core in the MG-898 port namespace, beside the `powerWilcoxon` and `mde` that MG-899 already ported. Adds
`studio stats power` (entry, units-text and design forms) on both studio hosts; `core.r7_stats_power` (the
power_reference.json cases within their tolerance plus pinned hand values); `cli.r7_stats_power` (real captures, key
presence, refusals); grows `governance.r6_stats_parity` with every design kind and `size_entry` over every entry of the
experiments file. Pipelined start: specify..tasks run on G7a's contracts (read through git); implement waits for G7a on
main.

## Technical Context

**Language/Version**: C++20 (MSVC x64 primary); Python 3.12 standard library for the parity oracle only (`python -I`)

**Primary Dependencies**: MG-898 base (pymath, PyRandom with gauss, pyRepr, PyInt); MG-899 (wilcoxonSignedRank,
signedRanks, powerWilcoxon, mde, phi, phiInv, binomCdf); MG-900 (wilson, mcnemarExact, powerBinomialLess,
binomialMde); mg::Json; studio registry (CommandRow, CatalogInfo, the stats input helpers of studio_stats.cpp)

**Storage**: none; captures under tests/r6/stats/r7/captures/, cases in tests/r6/stats/r7/cases/power.txt

**Testing**: `core.r7_stats_power`, `cli.r7_stats_power`, `governance.r6_stats_power` (unchanged, stats.py),
`governance.r6_stats_parity`

**Target Platform**: Windows x64 dynamic C runtime (bit-exact against the pins on the machine of record); elsewhere under docs/lab/paper/v2/reproduction-rules.md rule 2a (C++ vs live Python bit-equal on the same machine; vs the pins at most 4 ULP for erfc/exp/log/lgamma, 1e-12 relative for derived values; every decision identical)

**Project Type**: core library + studio command + tests

**Performance Goals**: one entry sized with searches under 30 s (SC-003)

**Constraints**: stats.py operation order (`_wilcoxon_critical` greedy sign vector and bisection, `rng.gauss` per
difference in order, `sum(1 for ...)` integer counts, `hits / reps` true division, `math.comb(n, d) * pd ** d *
(1 - pd) ** (n - d)` as PyInt to float with the overflow error, `max(0.0, ...)` and `min(1.0, total)` argument order,
`math.floor(effective_n + 1e-9)`); text matching equal to Python `re.search` on the patterns of size_entry; no std::
distribution (governance.r7_stats_no_std_distributions)

**Scale/Scope**: about 350 lines library, 250 lines command, 120 lines check, 120 lines parity growth

## Constitution Check

| principle | status |
|---|---|
| I Native Windows toolchain | pass: C++/CMake; Python only as the parity oracle |
| II Offline, deterministic core | pass: Qt-free, no network, seeded MT19937 draws only, no clock or path in output |
| III Modular engines | pass: no engine touched |
| IV Verified MIDI correctness | n/a |
| V Test-first, evidence | pass: reference cases, parity on every design kind and every entry, planted perturbation |
| VI Honest quality claims | pass: not_sized, problem and label_problem kept; overflow reported, not hidden |
| VII Provenance, privacy | pass: synthetic designs and entry text only |

Post-design re-check: pass.

## Project Structure

### Documentation (this feature)

```text
specs/903-mg-903-studio-stats-power/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/stats-power.md
└── checklists/requirements.md, review.md
```

### Source Code (repository root)

```text
include/midigenesis/analysis/experiment_stats.h   # + power section declarations (MG-903 block)
src/analysis/experiment_stats_power.cpp           # new: powerSign, powerMcnemar, powerTost, halfwidths, retrodesign,
                                                  #      designEffect, effectiveN, nForPower, sizeEntry, freezeProblem,
                                                  #      entry-text reader (entry_texts + field pattern)
src/cli/studio_stats_power.cpp                    # new: `stats power` command and catalog record
src/cli/studio_stats.cpp                          # addStatsCommands calls the G7b registration functions (one line each)
src/cli/studio_core.cpp                           # --entry, --experiments option mapping
src/CMakeLists.txt (mg_core / studio sources)     # the new files
tests/r6/stats/r7/r7_stats_check.cpp              # + mode power (power_reference.json, pinned values)
tests/core/CMakeLists.txt                         # core.r7_stats_power
tests/r6/stats/r7/cases/power.txt, data/power-*.md, captures/power-*.json
tests/cli/CMakeLists.txt                          # power in the cli.r7_stats_ foreach
tests/r6/runner/test_stats_parity.py              # power designs and size_entry over every entry vs stats.py
docs/lab/reference/cli/command-catalog.md, scripts/experiments/studio.py   # regenerated
```

**Structure Decision**: library in its own file per the round plan (src/analysis/experiment_stats_power*); the command
in its own studio file so that G7a's studio_stats.cpp changes only by one registration line.

## Complexity Tracking

None.
