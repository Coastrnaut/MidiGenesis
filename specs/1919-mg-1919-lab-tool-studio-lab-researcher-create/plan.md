# Implementation Plan: Rank-biserial effect size in `studio stats paired`

**Branch**: `feat/g-lab-2` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/1919-mg-1919-lab-tool-studio-lab-researcher-create/spec.md`

## Summary

`studio stats paired` gains one optional key, `rank_biserial` (or `rank_biserial_pratt` under the Pratt zero method),
computed from the existing signed-rank helper of the Qt-free statistics module. The Python parity reference adds the
same key from stats.py, and the independent native stats oracle gains a `rank_biserial` method compared by new
three-way parity rows (research.md D1-D4).

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang); Python 3 only in the existing parity reference test
**Primary Dependencies**: none new (mg_core statistics, `studio` CLI host)
**Storage**: N/A
**Testing**: CTest: `cli.r7_stats_paired` (captures re-recorded), `governance.r6_stats_parity_native` (three-way
parity), `governance.r6_stats_parity` (Python reference), `core.r7_stats_paired`
**Target Platform**: Windows x64 (record), Linux, macOS
**Project Type**: CLI command of the studio host plus a test oracle
**Performance Goals**: no measurable change (one O(n log n) ranking already done by the test)
**Constraints**: mg_core stays Qt-free; the oracle links no product code; no locked CHART metric touched
**Scale/Scope**: one command, one oracle method, about 4 parity rows

## Constitution Check

- I Native toolchains: C++/CMake only; no new language. PASS
- II Local-first deterministic core: pure computation in mg_core, no I/O. PASS
- V Proportionate verification: hand-checked values plus independent oracle and a planted defect. PASS
- VI Honest quality: an effect size only; no quality claim; null rather than 0 when undefined. PASS
- Metric versioning (owner decision 325): no CHART metric is read or changed. PASS

## Project Structure

### Documentation (this feature)

```text
specs/1919-mg-1919-lab-tool-studio-lab-researcher-create/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md  tasks.md
├── contracts/stats-paired-rank-biserial.md
└── checklists/
```

### Source Code (repository root)

```text
src/cli/studio/studio_stats.cpp                  # cmdPaired + pairedCatalog: the new key
tests/r6/stats/r7/captures/paired-*.json         # re-recorded (new key only)
tests/r6/runner/test_stats_parity.py             # paired_expected adds the key
tests/oracles/stats_methods/paired.{h,cpp},main.cpp, PROTOCOL.md   # oracle method rank_biserial
tests/oracles/stats_methods/parity/cases.json    # rows + one planted value
```

**Structure Decision**: existing files only; no new source file.

## Complexity Tracking

None.
