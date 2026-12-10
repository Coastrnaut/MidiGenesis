# Implementation Plan: Independent statistics oracle, part a (MG-1047, F33-a)

**Branch**: `round8/mg-1047-1050-oracles` | **Date**: 2026-12-09 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/1047-mg-1047-stats-oracle-independence-paired-exact/spec.md`

## Summary

Add a new independent oracle program `mg_oracle_stats_methods` (standard C++20 plus the oracle family's own JSON
reader) with eleven methods: exact Wilcoxon signed-rank by full sign enumeration over doubled mid-ranks, sign test,
Hodges-Lehmann by sorted Walsh averages and its normal-approximation Wilcoxon-inverted interval, Wilson,
Clopper-Pearson, rule of three, exact binomial, exact McNemar, Fisher's exact test and the paired Newcombe interval
(method 10). The two interval methods were added on the research objection of 2026-12-09 (via PM, NS-10-1). It reads the MG-721 case layout, prints canonical JSON, refuses invalid input with exit 5, and
has a `--check` mode that compares results with golden expectations under per-field tolerances, plus a planted
tie-handling defect switch. Hand-worked goldens (written before the code), planted wrong expectations and refusal
cases live under `tests/oracles/stats_methods/contract/`, pinned by a sha256 manifest and run by a CMake driver as
CTest `oracle.stats_methods_contract` (judged by its exit code, as MG-1037's `oracle.smf_contract`). The independence
guard `cmake/OracleIndependence.cmake` gains three rules for "strict" oracle folders (forbidden product header file
names, shared long numeric constants with a cited allow-list, authorship record), each proven by a planted target;
`governance.oracle_independence` then reports 6/6 planted cases. No product file changes.

## Technical Context

**Language/Version**: C++20, standard library only (oracle rule R1); CMake 3.25 script mode for the driver and guard
**Primary Dependencies**: `tests/oracles/metric_family/json.cpp` (oracle-side JSON reader, shared oracle
infrastructure, not product)
**Storage**: committed files under `tests/oracles/stats_methods/` (sources, protocol, allow-list, contract goldens,
planted expectations, refusal cases, sha256 manifest); planted guard cases under `tests/oracles/planted/strict_*`
**Testing**: CTest `oracle.stats_methods_contract` (new), `governance.oracle_independence` (extended: 6/6 planted),
plus the targeted `^(governance|docs)\.` and `oracle\.` sets through the test token
**Target Platform**: Windows x64 of record; Linux/macOS build the same portable code (`-ffp-contract=off` from
`mg_add_oracle_target`)
**Project Type**: test oracle (tests/ tree) and a CMake governance check
**Performance Goals**: contract run under 60 s (SC-006); the polynomial method's worst case is m = 500 (about
250,000 doubles, 500 shifted adds, about 1.3e8 additions), and the large-n goldens use m <= 60 (research protocol
review S2); the worst enumeration is n = 25 (2^25 sign vectors,
incremental Gray-code sums), only reached by the refusal boundary test, which stops before enumerating
**Constraints**: no product include, link or constant; the author does not read product statistics bodies or
`stats.py` (FR-016); goldens and planted rows exist before the oracle code (constitution V, tasks order); exact
values compared exactly, continuous values at relative 1e-12 or at the stated rounding of a published table, never
widened (R6)
**Scale/Scope**: 11 methods (Wilcoxon with two exact algorithms after the research protocol review, S2), about 37 goldens, about 10 planted expectations, about 8 refusal cases, 3 guard rules, 3
planted guard targets

## Constitution Check

| Principle | Status |
|-----------|--------|
| I Native toolchains | Pass: portable C++20 and CMake script; no shell, no Python. |
| II Offline, deterministic | Pass: no randomness in this part (Monte Carlo is MG-1048), no network, no clock. |
| III Modular engines | Pass: test-only program; no product module touched. |
| IV Verified correctness | Pass: independent oracle with hand goldens and negative cases. |
| V Test-first with evidence | Pass: goldens, planted rows and refusal cases are written first (Phase 2 of tasks); evidence logs under the feature's evidence folder. |
| VI Honest quality | Pass: exact where exact; undefined reported as null with a reason, never invented. |
| VII Provenance | Pass: every formula and constant cites its source in the file; MIT license unchanged. |
| Qt-free core / product untouched | Pass: no `src/`, `include/`, `scripts/experiments/` change (FR-015). |
| Holdout and spend rules | Pass: no provider, no out/ read; synthetic and hand inputs only. |

Post-design re-check (after Phase 1): unchanged, Pass.

## Project Structure

### Documentation (this feature)

```text
specs/1047-mg-1047-stats-oracle-independence-paired-exact/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md
├── contracts/oracle-stats-methods-cli.md
├── contracts/independence-rules.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
tests/oracles/stats_methods/
├── main.cpp                  # CLI: method dispatch, --in, --check, --plant, exit codes
├── paired.h, paired.cpp      # mid-ranks, Wilcoxon enumeration, sign test, Hodges-Lehmann estimate and interval
├── proportion.h, proportion.cpp  # Wilson, Clopper-Pearson, rule of three, binomial, McNemar, Fisher, paired Newcombe
├── exact.h, exact.cpp        # binomial and hypergeometric probabilities, tails, small-p two-sided sums
├── out.h, out.cpp            # canonical JSON writer (sorted keys, shortest round-trip numbers via std::to_chars)
├── PROTOCOL.md               # authorship record (author, date, sources read, files not read, R2 case per method)
├── constants.txt             # cited-constant allow-list (literal | citation | reason)
├── Register.cmake            # target + oracle.stats_methods_contract
├── StatsMethodsContract.cmake  # CTest driver
└── contract/
    ├── README.md             # provenance of the goldens, how to add a case
    ├── goldens/<method>.json # hand-worked cases with expect + tol + working
    ├── planted/<name>.json   # wrong expectations (one field changed), each must be rejected
    ├── invalid/<name>.json   # refusal cases with the expected field text
    └── manifest.sha256       # sha256 of every goldens/planted/invalid file
tests/oracles/planted/strict_header/     # planted: includes "portable_math.h" from a local stub
tests/oracles/planted/strict_constant/   # planted: a long literal also present in product stats sources
tests/oracles/planted/strict_noprotocol/ # planted: strict folder without PROTOCOL.md
tests/oracles/CMakeLists.txt             # include stats_methods/Register.cmake; three planted targets
cmake/OracleIndependence.cmake           # three strict-folder rules (S18 first writer)
tests/oracles/OracleIndependenceTest.cmake  # expects mg_oracle_stats_methods; 6 planted cases
```

**Structure Decision**: a new oracle family folder beside `stats/` (MG-863 stays separate: different scope and
authorship, plan Q1). Strict-folder rules apply only to folders whose last path segment is `stats_methods` or
`theory` or that sit under `planted/strict_*`, so older oracles are not re-judged by rules they were not written
under (research note R5 applies to new oracles; recorded as a reversible default for R7 review).

## Phase 0 / Phase 1 outputs

- [research.md](research.md): R1-R10 decisions (algorithms, sources, tolerances, guard rule design).
- [data-model.md](data-model.md): case, golden, planted, refusal, protocol and allow-list records.
- [contracts/oracle-stats-methods-cli.md](contracts/oracle-stats-methods-cli.md): CLI, inputs, outputs, exit codes.
- [contracts/independence-rules.md](contracts/independence-rules.md): guard rules, messages, planted cases.
- [quickstart.md](quickstart.md): build and run through the token wrappers.

## Complexity Tracking

None: no constitution violations.
