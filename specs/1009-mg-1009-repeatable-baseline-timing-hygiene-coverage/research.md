# Research: MG-1009

## R1 Event comparison through the independent reader

- **Decision**: Event hash = SHA-256 of `mg_oracle_smf --dump FILE.mid` stdout (the oracle's JSON dump: format,
  division, every track's events with tick, kind, channel, key, velocity, value, meta type and data).
- **Rationale**: The oracle is the MG-861 independent reader (no product code, `governance.oracle_independence`), and its
  dump is deterministic for identical input. Comparing dumps catches event differences even if a byte difference were
  only in chunk layout, and vice versa the file hash catches non-event bytes.
- **Alternatives**: the product's own reader (rejected: not independent); a custom canonical event list in CMake
  (rejected: re-implements a reader).

## R2 Build identity

- **Decision**: `midigenesis --version --json` line (engine version, compiler, build type, source commit with a
  `-dirty` suffix) plus SHA-256 of the executable file. Two records are the same build only when both are equal.
- **Rationale**: The provenance line alone could repeat for two dirty builds; the binary hash alone cannot be read by a
  person. Together they make "different version never claimed equal" exact.
- **Alternatives**: git revision only (rejected: dirty trees and rebuilds).

## R3 Timing statistics

- **Decision**: median of the included raw values (mean of the two middle values for an even count), min, max; no p95
  (the master plan allows p95 only with enough samples, and a quiet-window sample set will be small). Clean minimum 3,
  warm minimum 5, other kinds minimum 3, below which a ratio is flagged `insufficient samples`.
- **Rationale**: round8-master-plan.md section 4.2: "Compare clean >=3 and warm >=5 samples separately, median/range".
- **Alternatives**: mean and standard deviation (rejected: sensitive to one slow outlier with so few samples).

## R4 Comparability refusal

- **Decision**: refusal fields in order: `host_id`, `preset`, `configuration`, `jobs`, then for `list`/`test` kinds the
  `test_set` (count and sha256). A refusal names the first differing field and prints no ratio. Groups only on one side
  are reported `only in baseline` / `only in candidate`.
- **Rationale**: R8F06-AC02 negative ("no mix of different hardware or competing build"); R8F28-AC01 ("different
  host/load excluded"). Load is handled upstream by the manifest's `comparable` flag (excluded samples never reach a
  comparison).

## R5 CTest JUnit states

- **Decision**: CTest's `--output-junit` writes `<testcase name status>` with status `run`, `fail`, `notrun` or
  `disabled`, a `<failure>` child for failures and a `<skipped>` child for notrun/disabled. Mapping per the spec
  clarification; the test name is the `name` attribute.
- **Rationale**: That is the only machine-readable per-test result CTest writes without parsing logs.

## R6 Mutation map

- **Decision**: `# schema mg.mutation_map/1`, header `group	killers	note`, killers separated by `;`. No real map exists;
  the planted fixture proves the format. Planted-fault execution and measured branch coverage are F24 (R8F24) and
  the denominator prints `deferred: branch coverage and planted-fault runs (F24)`.
