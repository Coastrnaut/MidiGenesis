# Implementation Plan: Native parity coverage, second slice

**Branch**: `round8/mg-1083k-stats-parity2` | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1083k-mg-1083k-stats-native-parity-2/spec.md`

## Summary

Add six methods to the independent statistics oracle `mg_oracle_stats_methods` (MG-1047/1048/1083j), written from the
literature: `permutation_test_exact` (paired family, new source `permutation.cpp`), `power_mcnemar` (reusing the
oracle's own exact McNemar), `known_groups_estimate` (reusing the MG-1083j pair-count AUC and Cliff's delta) and the
sizing half-widths `wilson_halfwidth`, `newcombe_halfwidth`, `spearman_halfwidth` (new source `sizing.cpp`). Each gets
goldens with working, one planted golden and refusal cases in the contract (method count 26 -> 32, manifest
rewritten). `parity/cases.json` gains paired (permutation), power (McNemar power, half-widths) and association (known
groups) entries with one planted product value per new family. The coverage TSV names the covering methods (17 -> 23 of
64); PROTOCOL.md gains the method rows, the reading list and updated "Not in the oracle" rows; the evidence file records
findings and the remaining functions. No product, stats.py or reference file changes.

## Technical Context

**Language/Version**: C++20 standard library only (oracle rule: no product link or header); CMake 3.25 script mode for
the drivers; JSON data files.

**Primary Dependencies**: the oracle family's own JSON reader (`tests/oracles/metric_family/json.cpp`).

**Storage**: committed case files under `tests/oracles/stats_methods/contract/` and `parity/`.

**Testing**: CTest `oracle.stats_methods_contract`, `governance.r6_stats_parity_native`,
`governance.r8_stats_oracle_coverage` (+ `_selftest`), the pins manifest test if counts change, plus
`^(governance|docs)\.` targeted runs through the test token.

**Target Platform**: Windows x64 (record); the oracle is portable standard C++.

**Project Type**: test oracle (CLI program) and governance data.

**Performance Goals**: permutation enumeration at most 2^20 vectors per case; McNemar power O(n^2) exact McNemar
calls (n <= 2000); parity run within its 900 s CTest timeout.

**Constraints**: oracle independence (no stats.py or src/analysis bodies read; PROTOCOL.md lists what was read);
tolerances declared before first run, never widened; no product or stats.py change; no Python added to the repository.

**Scale/Scope**: 6 methods, ~18 goldens, 6 planted, ~8 refusals, ~20 new parity rows, 4 new plants.

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

- I Native toolchains: C++/CMake only, no MinGW, no new Python (PASS).
- II Offline, deterministic core: oracle reads only named files; mg_core untouched (PASS).
- III Modular: new oracle sources registered in the oracle's own Register.cmake (PASS).
- IV MIDI correctness: not touched (PASS).
- V Test-first, evidence: goldens written before the oracle code, planted golden and planted product value per method
  family, refusals; evidence file records findings (PASS).
- VI Honest quality: partial coverage stated per function ("exact branch only", "estimate only"); divergences
  recorded, not hidden (PASS).
- VII Provenance and licence: methods from cited literature, no copied code; reading list recorded (PASS).
- Scope constraint (stats.py stays the oracle until parity covers every method): nothing removed (PASS).

Post-design re-check: unchanged (PASS).

## Project Structure

### Documentation (this feature)

```text
specs/1083k-mg-1083k-stats-native-parity-2/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/oracle-methods.md
├── checklists/
├── evidence/findings.md (+ parity-logs/)
└── tasks.md
```

### Source Code (repository root)

```text
tests/oracles/stats_methods/
├── permutation.h/.cpp        # new: permutation_test_exact, power_mcnemar
├── sizing.h/.cpp             # new: wilson_halfwidth, newcombe_halfwidth, spearman_halfwidth, known_groups_estimate
├── main.cpp                  # method table and argument readers (songs)
├── Register.cmake            # sources, METHODS=32
├── PROTOCOL.md               # method rows, Not-in-the-oracle rows, reading list
├── contract/goldens|planted|invalid/*.json, README.md, manifest.sha256
└── parity/cases.json, divergences.json (only if a disagreement), ThreeWayParity.cmake (messages)
tests/governance/r8/stats_oracle_coverage.tsv
```

**Structure Decision**: extend the existing oracle in place (two new source files), one program, one contract driver.

## Complexity Tracking

None.
