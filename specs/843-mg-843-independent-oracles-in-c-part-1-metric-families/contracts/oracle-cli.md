# Contract: oracle programs, drivers and tests (MG-843)

## mg_oracle_metric_family
- `plan <work> [fixture ...]` -> exit 0; writes `<work>/plan.txt`, `<work>/fixtures.txt`, `<work>/pcm/*.wav`.
  plan.txt: one step per line, TAB separated: `<output path relative to work, or ->` then the metric_tool arguments.
- `check <work> [--perturb <case>:<metric>:<delta>]... [--flip-unknown <case>:<metric>]...`
  - stdout: zero or more defect lines (`<case>: <metric> ...`), then
    `metric_family_oracle: <N> values checked over <F> fixtures, <M> mismatches`
  - exit 0 (M = 0), 1 (M > 0), 2 (usage error or unreadable/invalid input; message names the file).

## cmake -P tests/oracles/metric_family/MetricFamilyOracle.cmake
- `-DMODE=run`: exit 0 only when every product step succeeds and `check` exits 0.
- `-DMODE=parity`: exit 0 only when the 5 parity cases hold; prints `oracle metric family parity: 5/5 cases`.

## cmake -P cmake/OracleIndependence.cmake -DLIST=<file> -DROOT=<dir>
- defects: `oracle independence: <target>: links product library <lib>` | `uses product include directory <dir>` |
  `source <file> includes product header <line>` | `empty target list <file>`
- success: `oracle independence: <n> targets, 0 defects` (exit 0); any defect -> exit 1.

## CTest
| Name | Pass condition |
|------|----------------|
| oracle.metric_families | `fixtures, 0 mismatches` and exit 0 |
| governance.oracle_independence | `oracle independence test: real list clean, 3/3 planted cases detected` |
| governance.r6_oracle_metric_family_parity | `oracle metric family parity: 5/5 cases` |
