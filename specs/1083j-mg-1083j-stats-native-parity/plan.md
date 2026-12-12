# Implementation Plan: Native parity coverage for more stats methods

**Branch**: `round8/mg-1083j-stats-parity` | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1083j-mg-1083j-stats-native-parity/spec.md`

## Summary

Add nine methods to the independent statistics oracle `mg_oracle_stats_methods` (MG-1047/1048), written from the
literature: `spearman`, `mann_whitney_auc`, `cliffs_delta`, `cluster_mean_t`, `cohen_kappa` (association family, new
source `association.cpp`), `mcnemar_odds_ratio`, `newcombe_unpaired_score`, `design_effect`, `effective_n` (effects
family, new source `effects.cpp`). Each gets goldens with working, one planted golden and refusal cases in the contract
(method count 17 -> 26, manifest rewritten). The parity cases (`parity/cases.json`) gain association, proportion and a
new `power` group's rows on the MG-721 reference inputs and synthetic edge inputs, with a planted product value for the
new group; ThreeWayParity.cmake writes logs for `power`. The coverage TSV names the covering methods (10 -> 17 of 64),
PROTOCOL.md gains the method rows and updated "Not in the oracle" rows, and the evidence file records findings and the
remaining functions with estimates. No product, stats.py or reference file changes.

## Technical Context

**Language/Version**: C++20 standard library only (oracle rule: no product link or header); CMake 3.25 script mode for
the drivers; JSON data files.

**Primary Dependencies**: the oracle family's own JSON reader (`tests/oracles/metric_family/json.cpp`).

**Storage**: committed case files under `tests/oracles/stats_methods/contract/` and `parity/`.

**Testing**: CTest `oracle.stats_methods_contract`, `governance.r6_stats_parity_native`,
`governance.r8_stats_oracle_coverage` (+ `_selftest`), plus `^(governance|docs)\.` targeted runs through the token.

**Target Platform**: Windows x64 (record); the oracle is portable standard C++.

**Project Type**: test oracle (CLI program) and governance data.

**Performance Goals**: parity run stays within its 900 s CTest timeout (each new product call under 1 s).

**Constraints**: oracle independence (no stats.py or src/analysis bodies read; PROTOCOL.md lists what was read);
tolerances declared before first run, never widened; no product or stats.py change; no Python added to the repository.

**Scale/Scope**: 9 methods, ~25 goldens, 9 planted, ~10 refusals, ~25 new parity rows.

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

- I Native toolchains: C++/CMake only, no MinGW, no new Python (PASS).
- II Offline, deterministic core: oracle reads only named files; mg_core untouched (PASS).
- III Modular: new oracle sources registered in the oracle's own Register.cmake; no shared list edited beyond it (PASS).
- IV MIDI correctness: not touched (PASS).
- V Test-first, evidence: goldens written before the oracle code, planted golden and planted product value per method
  family, refusals; evidence file records findings (PASS).
- VI Honest quality: partial coverage stated per function ("estimate only"); divergences recorded, not hidden (PASS).
- VII Provenance and licence: methods from cited literature, no copied code; reading list recorded (PASS).
- Scope constraint (stats.py stays the oracle until parity covers every method, T4): nothing removed (PASS).

Post-design re-check: unchanged (PASS).

## Project Structure

### Documentation (this feature)

```text
specs/1083j-mg-1083j-stats-native-parity/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/oracle-methods.md
├── checklists/
├── evidence/findings.md
└── tasks.md
```

### Source Code (repository root)

```text
tests/oracles/stats_methods/
├── association.h/.cpp        # new: spearman, mann_whitney_auc, cliffs_delta, cluster_mean_t (+ Student t tails), cohen_kappa
├── effects.h/.cpp            # new: mcnemar_odds_ratio, newcombe_unpaired_score, design_effect, effective_n
├── main.cpp                  # method table and argument readers (text lists for kappa)
├── Register.cmake            # sources, METHODS=26
├── PROTOCOL.md               # method rows, Not-in-the-oracle rows, reading list
├── contract/goldens|planted|invalid/*.json, manifest.sha256
└── parity/cases.json, divergences.json, ThreeWayParity.cmake (power logs)
tests/governance/r8/stats_oracle_coverage.tsv
```

**Structure Decision**: extend the existing oracle in place (two new source files by family), keeping one program and
one contract driver.

## Complexity Tracking

None.
