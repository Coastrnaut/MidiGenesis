# Implementation Plan: MG-1129 Newcombe paired interval, method-8 label and a true method-10 function

**Branch**: `round8/mg-1129-newcombe` | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/1129-mg-1129-newcombe-paired-method-10/spec.md`

## Summary

Relabel the existing paired Newcombe interval (Python `paired_risk_difference`, C++ `pairedRiskDifference`) as method 8
with its numbers and method id unchanged; add `paired_risk_difference_m10` / `pairedRiskDifferenceM10` (corrected phi
numerator max(ad - bc - n/2, 0) when ad > bc) through one shared body per language; expose method 10 behind an
optional `newcombe_method` (8 default) in `tost_paired_proportions` and the paired form of `studio stats proportion`;
make the Round 8 oracle's `newcombe_paired_score` method 10 with the §36 goldens and add `newcombe_paired_score_m8`
for the unchanged product function; fix the effects test's hand check; parity through `governance.r6_stats_parity`
and `governance.r6_stats_parity_native`.

## Technical Context

**Language/Version**: C++20 (MSVC, Qt-free mg_core and the studio core CLI), Python 3 standard library (experiments
package and its tests, `python -I`)
**Primary Dependencies**: none new
**Storage**: JSON golden and parity files under tests/
**Testing**: CTest: `governance.r6_stats_effects`, `governance.r6_stats_tost`, `governance.r6_stats_parity`,
`governance.r6_stats_parity_native`, `oracle.stats_methods_contract`, `governance.r8_stats_oracle_coverage`, the
`core.r7_stats_*` and `cli.r7_stats_*` proportion tests (default bytes), `^(governance|docs)\.`
**Target Platform**: Windows x64 of record; Linux/macOS builds unaffected (no platform code)
**Project Type**: library plus CLI
**Performance Goals**: n/a (closed forms)
**Constraints**: default outputs byte-identical; no recorded capture rewritten; mg_core Qt-free; oracle independent of
the product; Python brief
**Scale/Scope**: about 12 files, 2 new functions, 1 new oracle method

## Constitution Check

- I Native toolchains: C++/CMake only, no new tooling. PASS
- II Offline deterministic core: pure arithmetic in mg_core, no Qt, no network. PASS
- V Test-first evidence: goldens are written (from exact arithmetic) before the code; planted swaps prove the tests
  bite. PASS
- VI Honest claims: the label is corrected to what the code computes; method 10 is anchored to the published table.
  PASS
- VII Provenance: source paper, page and table cited in goldens and code comments; no copied text beyond short
  definitions. PASS
- Experiments-Python rule (CLAUDE.md): the Python change is a few lines in stats.py and the existing tests; no new
  Python file. PASS
- Round 8 rules: branch-only, no frozen binary, registered script or RC1 output touched. PASS

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/1129-mg-1129-newcombe-paired-method-10/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/newcombe-paired.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
scripts/experiments/stats.py                 paired_risk_difference (m8 label), paired_risk_difference_m10, tost_paired_proportions(newcombe_method)
scripts/experiments/README.md                wording (line 153)
include/midigenesis/analysis/experiment_stats.h   pairedRiskDifferenceM10 declaration
src/analysis/stats/experiment_stats_proportion.cpp  shared body, m8 label, M10
src/cli/studio_stats.cpp                      proportion paired form: optional newcombe_method
tests/r6/stats/test_effects.py, effects_reference.json, test_tost.py
tests/r6/runner/test_stats_parity.py          proportion_expected + cases with newcombe_method
tests/oracles/stats_methods/{proportion.cpp,proportion.h,main.cpp,PROTOCOL.md,Register.cmake}
tests/oracles/stats_methods/contract/{goldens,planted,manifest.sha256}
tests/oracles/stats_methods/parity/cases.json  existing paired rows -> newcombe_paired_score_m8; new m10 entries
tests/governance/r8/stats_oracle_coverage.tsv
```

**Structure Decision**: existing files only; no new source file.

## Complexity Tracking

None.
