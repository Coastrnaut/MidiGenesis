# Feature Specification: `studio stats multiverse` (specification curve and its SVG)

**Feature Branch**: `feat/mg-903-905-stats-parity-2` (spec directory `904-mg-904-studio-stats-multiverse`)

**Created**: 2026-12-07

**Status**: Draft

**Input**: MG-904, Round 7 group G7b, predecessor MG-902 (G7a, pipelined start). Scope and acceptance:
docs/lab/engineering/rounds/round7/round7-plan.md section 6, MG-904; research conditions (a), including the E39 pinned
behaviour (raw.json with its sha256 in the manifest `raw_tables`, chore C13); docs/lab/paper/v2/equivalence-checklist.md
section 1. Replaces the MG-714 multiverse part of scripts/experiments/stats.py: `sign_test` and `permutation_test`
(ported in MG-899), `multiverse_dimensions`, `validate_multiverse`, `enumerate_specifications`,
`sample_specifications`, `failure_value`, `analyse_specification`, `robustness_label`, `specification_curve`,
`curve_svg` and the checks of `multiverse_main`.

## Clarifications

### Session 2026-12-07

Autonomous run (CLAUDE.md "never stop a run to ask"): recommended defaults, recorded as reversible lead decisions.

- Q: How does a `frozen_estimate` param combine with one in the declaration? → A: When both are given they must be
  equal (else exit 2 "frozen_estimate param differs from the declaration"); result.json, when given, still wins as in
  stats.py; frozen_source is "result.json", "declaration" or, for the param alone, "declaration" too, because stats.py
  names only those two sources and the curve must stay byte-equal for the same estimate (FR-002, FR-003).
- Q: Does the command apply E39's sign-zero rule (frozen estimate within 1e-12 of zero)? → A: No; that rule belongs to
  the E39 script (MG-942); the command computes the curve as stats.py does (FR-003).
- Q: Is the declaration's `raw` field required when `--raw` is given? → A: Yes, it must be a string as stats.py
  requires ("declaration names no raw table"), but it is not resolved as a path (FR-002).
- Q: Is the raw table accepted inline? → A: No; only as a file, so its sha256 is over the exact stored bytes (FR-001).
- Q: What JSON indent does the caller write? → A: None is imposed: the command returns `curve` as a JSON value; the
  caller writes it (stats.py uses indent 2, E39 indent 1), so the numbers are what matter (FR-003).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Specification curve of a frozen primary from its raw table (Priority: P1)

E39 and any multiverse analysis has a declaration (mg.multiverse.declaration/1: entry, primary, dimensions with their
options and preregistered option, optional failure value, resamples, min_clusters, frozen estimate and the raw table's
sha256) and a stored raw table (mg.multiverse.raw/1). It needs the specification curve (mg.multiverse.curve/1: every or
the sampled specification with its estimate, interval, raw p and agreement, and the summary shares, median, range, most
influential dimension and robustness label) exactly as `stats.specification_curve` gives it.

**Why this priority**: E39's sensitivity claim is this curve; the entry migrates (MG-942) only once the command equals
stats.py.

**Independent Test**: on the planted tables of tests/r6/stats/multiverse_reference.json the command's curve equals
stats.py's field for field and bit for bit, the labels match construction (robust, fragile, mixed), and the
preregistered specification reproduces the frozen estimate (baseline identity).

**Acceptance Scenarios**:

1. **Given** the robust planted table and its declaration, **When** `studio stats multiverse --declaration D --raw R`
   runs, **Then** `result.curve` equals `stats.specification_curve(decl, rows, frozen, source)` and its label is
   robust with same_sign_share 1.0 and n 144.
2. **Given** a declaration whose full factorial exceeds 512 specifications, **Then** exactly 512 are analysed, the
   preregistered one included, with the stats.py stratified sample (random.Random(20261203)).
3. **Given** a planted table built so the preregistered specification equals the frozen estimate, **Then** that
   specification's estimate equals the frozen estimate exactly.

### User Story 2 - The same SVG, byte for byte (Priority: P1)

The analysis stores the curve as an SVG beside the JSON. The command returns the SVG text that `stats.curve_svg`
draws, byte-identical, so the stored figures do not change when E39 migrates.

**Why this priority**: the paper's figure files are compared by hash.

**Independent Test**: for every planted table, the SVG text equals stats.py's and its sha256 is the same.

**Acceptance Scenarios**:

1. **Given** any planted table, **Then** `result.svg` is byte-identical to `stats.curve_svg(curve)` and
   `result.svg_sha256` is its sha256.
2. **Given** a curve where every estimate is equal, **Then** the y range is widened by 1 on each side as stats.py does.

### User Story 3 - A raw table that does not match its recorded hash is refused (Priority: P1)

The raw table's sha256 must equal the declaration's `raw_sha256` (copied from the run manifest) and, when a manifest is
given, its `raw_tables["raw.json"]`. A changed raw table is refused with the stats.py or E39 reason, and nothing is
computed.

**Why this priority**: the E39 pinned behaviour (condition (a)): a curve must come from the exact recorded rows.

**Independent Test**: refusal cases of cli.r7_stats_multiverse exit 2 with the reason text.

**Acceptance Scenarios**:

1. **Given** a raw file whose sha256 differs from `raw_sha256`, **Then** exit 2 with "raw table sha256 differs from the
   declaration (copied from the run's manifest)".
2. **Given** `--manifest M` without `raw_tables["raw.json"]`, **Then** exit 2 with "raw table not listed in the source
   manifest (raw_tables)".
3. **Given** `--manifest M` whose listed sha differs, **Then** exit 2 with "raw table sha256 <got> differs from the
   source manifest <want>".

### User Story 4 - Invalid declarations are refused with the stats.py problems (Priority: P2)

**Acceptance Scenarios**:

1. **Given** a declaration with an unknown dimension or option, a repeated option or a preregistered option outside
   the options, **Then** exit 2 with the stats.py problem texts joined by "; ".
2. **Given** a raw row with a status other than ok or technical_failure, or a non-numeric value, **Then** exit 2.
3. **Given** a frozen estimate in the declaration that differs from the given result.json's primary estimate, **Then**
   exit 2 "frozen_estimate in the declaration differs from result.json".

### Edge Cases

- No frozen estimate (no `--result`, none in the declaration, no `frozen_estimate` param): exit 2 "no frozen estimate:
  no result.json and no frozen_estimate in the declaration".
- A specification with no usable unit: estimate null, interval [null, null], p_raw null, reason "no usable unit".
- cluster_percentile with fewer clusters than `min_clusters`: interval null and `interval_reason`; estimate, test and
  sign unchanged.
- first_seed aggregation picks the lowest numeric seed, then row order, as stats.py (MG-822).
- A dimension with one option is skipped in the influence ranking; ties keep the first declared dimension.
- `declaration_sha256` is the sha256 of the declaration serialized as Python `json.dumps(decl, sort_keys=True,
  separators=(",", ":"))` (ASCII escapes, repr floats).
- A raw table with no rows, or several references and no reference dimension: refused with the stats.py problem.
- HTML escaping of the SVG title and ids as Python `html.escape` (&, <, >, ", ').

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `studio stats multiverse` MUST take the declaration (`--declaration FILE` or inline `declaration`
  param), the raw table (`--raw FILE`), and optionally `--manifest FILE`, `--result FILE` (a result.json) and a
  `frozen_estimate` param; it reads only and writes no file.
- **FR-002**: Before any computation it MUST check, in the stats.py `multiverse_main` order: the declaration is an
  object naming a raw table (`raw` string) — with `--raw` given the name is not resolved; the sha256 of the raw file's
  bytes equals the declaration's `raw_sha256`; with `--manifest`, `raw_tables["raw.json"]` is present and equal; the raw
  file is JSON with schema mg.multiverse.raw/1; `validate_multiverse(decl, rows)` reports no problem; and the frozen
  estimate resolves as stats.py (result.json's numeric `primary.estimate` wins and must equal a declared one; else the
  declaration's; else the param; a param and a declared value must be equal). Each failure exits 2 `studio.usage.data` with the stats.py or E39 reason text.
- **FR-003**: The result MUST hold `curve` equal to `stats.specification_curve(decl, rows, frozen, frozen_source)`
  (frozen_source "result.json" when the result file gives it, else "declaration"), every key and value as
  stats.py, NaN and infinities as null.
- **FR-004**: The result MUST hold `svg`, the text of `stats.curve_svg(curve)` byte for byte, and `svg_sha256`.
- **FR-005**: Draws MUST follow stats.py: the specification sample with the random.Random port (sample of indices
  in draw order), the permutation test with random.Random(MULTIVERSE_SEED), the percentile, cluster and BCa intervals
  with the bootstrap stream at BOOTSTRAP_SEED and the declaration's resamples (default MULTIVERSE_RESAMPLES).
- **FR-006**: The library MUST reproduce every planted case of tests/r6/stats/multiverse_reference.json (label,
  same-sign share and n from construction) and the curve and SVG of stats.py on them (`core.r7_stats_multiverse`
  checks the labels; the parity test compares everything).
- **FR-007**: `governance.r6_stats_parity` MUST compare the command with stats.py on every planted case, on a
  declaration above 512 specifications, on first_seed and cluster_percentile cases (min_clusters below and above), on
  the not-estimable case and on each refusal, field by field and exactly, with the SVG bytes compared; a planted
  perturbation is reported.
- **FR-008**: Baseline identity: on hand-built planted raw tables (tests/r6/stats/r7/data/multiverse-baseline-*)
  whose frozen estimate is written by hand from the construction (the preregistered specification's statistic of the
  constructed unit values), the preregistered specification's estimate equals the frozen estimate exactly
  (`core.r7_stats_multiverse` asserts it).
- **FR-009**: Refusals exit 2 (`studio.usage.params` for unknown or ill-typed params, `studio.usage.data` for the
  file and content checks of FR-002). An exception stats.py would also raise on a valid input exits 1
  `studio.stats.oracle_error`; nothing is written on any path.
- **FR-010**: The command MUST be in the studio catalog for both hosts (closed params schema, result schema, side
  effect read, no song, exit codes 0/1/2, executed examples), with catalog docs, action audit and generated client
  regenerated; every result-schema key appears in a committed real capture (condition 9).
- **FR-011**: stats.py and its bindings stay unchanged; code Qt-free and network-free; canonical JSON output with no
  clock, host or absolute path (no input path is echoed; the curve carries only what stats.py puts in it).
- **FR-013**: Evidence: the ctest logs of the tests named in SC-005 in the gate run, and the equivalence log
  `specs/904-mg-904-studio-stats-multiverse/equivalence-log.md` listing each ported stats.py function with its command
  and proving test (experiments-path-map rows for research, condition (a)).
- **FR-012**: `resamples` other than MULTIVERSE_RESAMPLES MUST be listed in the result's `overrides` (MG-898 FR-011).

### Key Entities

- **Declaration** (mg.multiverse.declaration/1): entry, primary, raw, raw_sha256, dimensions [{name, options,
  preregistered}], failure_value, frozen_estimate, resamples, min_clusters.
- **Raw table** (mg.multiverse.raw/1): rows [{unit, status, values {reference: number|null}, seed, cluster}],
  preregistered, skipped, reference.
- **Curve** (mg.multiverse.curve/1): as stats.py.
- **Multiverse result** (schema mg.stats.multiverse/1): `curve`, `svg`, `svg_sha256`, `raw_sha256`, `overrides`.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of planted cases give the constructed labels and the stats.py curve.
- **SC-002**: The SVG is byte-identical to stats.py on 100% of planted cases.
- **SC-003**: 100% of the raw-hash mismatch cases are refused with the stats.py or E39 reason.
- **SC-004**: A 512-specification curve finishes in under 60 seconds on the development machine.
- **SC-005**: `ctest -R "^(core\.r7_stats_multiverse|cli\.r7_stats_multiverse|governance\.r6_stats_parity)$"` passes.

## Assumptions

- The plan's `--frozen-estimate x` is the `frozen_estimate` param; result.json handling is the `--result FILE` option
  (stats.py reads results/result.json from the results folder; the command takes the file directly).
- File placement (results folder, `--out`) stays with the caller: the command returns the curve and SVG text, and the
  migrated E39 script writes them (MG-942).
- Synthetic and planted inputs only (multiverse_reference.json and hand-built tables); no registered result or holdout
  is read.
