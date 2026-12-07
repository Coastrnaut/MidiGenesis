# Feature Specification: `studio stats adjust` and `studio stats bootstrap` (Holm, BH, percentile, cluster and BCa bootstrap)

**Feature Branch**: `feat/mg-898-902-stats-parity-1` (spec directory `902-mg-902-studio-stats-adjust-and-bootstrap`)

**Created**: 2026-12-07

**Status**: Draft

**Input**: MG-902, Round 7 group G7a (Stats parity I), predecessors MG-899 (the bootstrap engine) and MG-901 (same
branch). Scope and acceptance: docs/lab/engineering/rounds/round7/round7-plan.md section 6, MG-902; research
conditions (a) (no bound method id without a validated function) and the draw-order condition of the inventory review
(the first 1,000 resampling indices of every resampling method equal stats.py's on an MG-721 fixture);
docs/lab/paper/v2/equivalence-checklist.md section 1 (conditions 7 and 9).

## Clarifications

### Session 2026-12-07

Autonomous run (CLAUDE.md "never stop a run to ask"): each question is answered with the recommended default and
recorded here as a reversible lead decision.

- Q: What id does a list-form row carry when no `ids` are given? → A: The JSON integer index 0..n-1, as stats.py's
  `list(enumerate(p))` gives it; with `ids` the given strings (FR-003).
- Q: What label does the bootstrap row's `effect` field carry? → A: An optional `effect` string param, default
  "statistic" (stats.py's default); it changes no number (FR-005).
- Q: Are `alpha` and `q` outside (0, 1) clamped or refused, given that stats.py accepts any number? → A: Refused with
  exit 2 in both forms (registry and list); a refusal gives no value, so it never disagrees with stats.py (FR-011).
- Q: Is a registry family's `correction` text checked against its kind? → A: No; it is echoed as stats.py does, but
  it must be a string (FR-002, FR-011).
- Q: Which registry do the tests read? → A: Hand-built registries under tests/r6/stats/r7/data only; the frozen
  scripts/experiments/multiplicity_registry.json is never read by the tests, and a byte comparison before and after
  each test run proves read-only use (FR-004, SC-004).
- Q: How are params and result keys declared that the studio catalog schema subset cannot type (null entries, mixed
  shapes, exclusive bounds)? → A: (reversible lead decision, 2026-12-07, after the first full Release suite) The
  subset allows one type per value and no exclusive bounds. Inline `--params` use single-typed schemas (bounds as
  minimum/maximum; the open interval (0, 1) is still enforced by the command, exit 2); null or non-numeric list
  entries, list-form p values that are null (not run) go in a `--data FILE`, which is merged after schema validation
  and handled as stats.py does; nullable or mixed-shape result keys are named in the output schema description under
  "Keys outside the schema subset", and the condition 9 key-presence check of the cli test reads that list as well as
  the declared properties.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Multiplicity adjustment of every family of the registry in one call (Priority: P1)

An analysis has raw p values keyed by registry member and the frozen multiplicity registry. It needs Holm applied once
per confirmatory family (members that did not run enter as p = 1 and are listed as not run) and Benjamini-Hochberg per
exploratory family over the reported keys under the family's prefix, exactly as stats.py's `adjust_families` does,
without the registry file ever changing.

**Why this priority**: every confirmatory claim of the paper goes through this adjustment; entries migrate only once it
reproduces stats.py.

**Independent Test**: `studio stats adjust` on a hand-built registry and p file returns the stats.py rows (governance
parity), the committed real captures match (cli test), and the registry file's bytes are the same after the run.

**Acceptance Scenarios**:

1. **Given** a registry with a confirmatory family whose members are a, b, c and a p file with a and b only,
   **When** the command runs, **Then** the family's rows equal `stats.adjust_families(reg, raw)` for it: c has
   `run: false`, `p: 1.0`, and every adjusted p and rejection equals stats.py.
2. **Given** an exploratory family with member prefix `x.`, **When** the p file holds `x.1`, `x.2` and `y.1`, **Then**
   BH runs over `x.1` and `x.2` only, in sorted key order, with the family's q.
3. **Given** any run, **When** it finishes, **Then** the registry file is byte-identical to before (read, never written).

### User Story 2 - Holm or BH over a plain list of p values (Priority: P1)

A script or the reference check has a list of p values (some possibly not run) and needs Holm at alpha or BH at q
directly, as stats.py's `holm` and `bh` give them, so the MG-721 reference files holm and bh_fdr are reproduced.

**Why this priority**: the reference fixtures must pass before anything uses the functions (condition (a)).

**Independent Test**: core.r7_stats_adjust reproduces every case of holm.json and bh_fdr.json; the command's list form
equals stats.py in the parity test.

**Acceptance Scenarios**:

1. **Given** `{"correction": "holm", "p": [0.01, 0.04, 0.03, 0.005]}`, **When** the command runs, **Then** `rows`
   equals `stats.holm(list(enumerate(p)), 0.05)` with ids 0..3 (or the given `ids`).
2. **Given** `{"correction": "bh", "p": [...], "q": 0.1}`, **Then** `rows` equals `stats.bh(..., 0.1)`.
3. **Given** a `null` p, **Then** that row has `run: false`, enters as p = 1 and is never rejected.

### User Story 3 - Percentile, cluster and BCa bootstrap intervals (Priority: P1)

A script has independent values or values grouped in clusters and needs the percentile, two-stage cluster or BCa
interval of the mean or the median, with the resamples, seed and level it chooses, equal to stats.py's
`percentile_bootstrap_ci`, `cluster_bootstrap_ci` and `bca_ci`, including the same resampling indices in the same
order.

**Why this priority**: every resampled interval of the paper uses these functions; the draw order must match before
any entry migrates.

**Independent Test**: core.r7_stats_bootstrap reproduces percentile_bootstrap_ci.json and cluster_bootstrap_ci.json;
core.r7_stats_draw_order shows the first 1,000 indices drawn inside the C++ percentile, cluster and BCa functions (and
the permutation test) equal the stats.py pins; the parity test compares every result field.

**Acceptance Scenarios**:

1. **Given** `{"method": "percentile", "units": [...]}`, **When** the command runs, **Then** `row` equals
   `stats.percentile_bootstrap_ci(units, mean, resamples, seed, level)`.
2. **Given** `{"method": "cluster", "clusters": [[...], ...], "statistic": "median"}`, **Then** `row` equals
   `stats.cluster_bootstrap_ci(clusters, median, ...)`.
3. **Given** `{"method": "bca", "units": [...]}` or with `clusters`, **Then** `row` equals `stats.bca_ci(...)`,
   including the reason rows for fewer than 2 units or clusters and for an undefined bias correction.

### User Story 4 - Bad inputs are refused, never guessed (Priority: P2)

A caller passes a malformed registry, a p value that is not a number, an unknown method or statistic, or values that
are not finite numbers. The command refuses with exit 2 and a usage error naming the problem, and never writes any file.

**Why this priority**: silent coercion would change adjusted p values without notice.

**Independent Test**: the refusal cases of the cli tests exit 2 on both hosts.

**Acceptance Scenarios**:

1. **Given** a registry family with an unknown `kind` or without `members`/`member_prefix`, **Then** exit 2.
2. **Given** a p value `true` or `"0.1"`, **Then** exit 2.
3. **Given** `{"method": "percentile", "clusters": [...]}`, **Then** exit 2 (percentile takes units).

### Edge Cases

- Empty p list or a family with no reported keys: rows `[]`, as stats.py.
- p values above 1 or below 0 are clamped to [0, 1] as stats.py does (`min(1.0, max(0.0, p))`); they are not refused.
- Equal p values keep their input order (stable sort), as stats.py.
- Empty units or clusters: the stats.py "no units" row (estimate and interval null); empty inner clusters are dropped
  before resampling, as stats.py does.
- Registry family keys other than kind, correction, members, member_prefix, alpha and q are ignored (stats.py reads
  only those).
- A one-item unit list or a one-item cluster draws no random number (stats.py `_draw`), so the draw order still matches.
- BCa with every resample on one side of the estimate: interval null and the stats.py reason.
- A registry member key missing from the p file of a confirmatory family is listed as not run; extra p keys outside any
  family are ignored (stats.py ignores them).
- Overflow or a stats.py exception on the input: exit 1 `studio.stats.oracle_error`, never a value stats.py would not give.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `studio stats adjust` MUST accept either a registry form (`registry`: path of a multiplicity registry
  file, and exactly one of `p_file`: path of a JSON object file {key: number or null}, or `p_map`: that object inline) or a list form (`correction`:
  holm or bh, `p`: list of numbers or null, optional `ids` list of strings of the same length (row ids default to
  the integer index), `alpha` for holm,
  `q` for bh, each in (0, 1), defaults 0.05). Exactly one form; params through `--params` or `--data FILE` and the
  options `--registry`, `--p-file`.
- **FR-002**: The registry form MUST return `families` equal to `stats.adjust_families(reg, raw)`: families in sorted
  id order, each {kind, correction, rows}; confirmatory families Holm over `members` at the family's `alpha` (default
  0.05), exploratory families BH over the sorted reported keys starting with `member_prefix` at `q` (default 0.05);
  `correction` (a string) is echoed unchecked.
- **FR-003**: The list form MUST return `rows` equal to `stats.holm(cells, alpha)` or `stats.bh(cells, q)` with cells
  (id, p) where id is the given `ids[i]` or the index i.
- **FR-004**: The registry file MUST only be read: its bytes are identical after every run, and the command writes no
  file; `cli.r7_stats_adjust` compares the hand-built registry's bytes before and after its runs.
- **FR-005**: `studio stats bootstrap` MUST accept `method` (percentile, cluster, bca), `units` (list of finite
  numbers) or `clusters` (list of lists of finite numbers), `statistic` (mean or median, default mean), `resamples`
  (integer >= 1, default BOOTSTRAP_RESAMPLES), `seed` (integer >= 0, default BOOTSTRAP_SEED) and `level` (0, 1),
  default 0.95, and an optional `effect` label (string, default "statistic"). percentile takes units, cluster takes clusters, bca takes either.
- **FR-006**: The bootstrap result `row` MUST equal the stats.py function output (percentile_bootstrap_ci,
  cluster_bootstrap_ci, bca_ci) with the given options; tuples as lists, NaN and infinities as null.
- **FR-007**: Every number MUST equal its stats.py counterpart bit for bit on the primary platform.
- **FR-008**: The library MUST reproduce every case of the reference files holm, bh_fdr, percentile_bootstrap_ci and
  cluster_bootstrap_ci with the same method ids (`core.r7_stats_adjust`, `core.r7_stats_bootstrap`).
- **FR-009**: Draw order: for the percentile, cluster and BCa bootstrap and the permutation test, the first 1,000
  resampling indices drawn inside the C++ functions MUST equal the stats.py pins recorded on an MG-721 fixture
  (`core.r7_stats_draw_order`); the BCa pin is added to the pins file without changing the existing pins.
- **FR-010**: `governance.r6_stats_parity` MUST compare both commands with stats.py on every reference case of these
  methods plus synthetic cases (not-run members, ties, clamped p, exploratory prefix filtering, empty inputs, one-item
  draws, BCa reason rows), field by field and exactly, with a planted perturbation reported.
- **FR-011**: Refusals exit 2 (`studio.usage.params`, `studio.usage.data` for unreadable files): unknown params,
  both or neither form, a p value that is not a number or null (booleans refused), `ids` of another length or not
  strings, a malformed registry (no `families` object, unknown `kind`, confirmatory family without a list of string
  `members`, exploratory family without a string `member_prefix`, `correction` not a string, `alpha`/`q` not in (0, 1), in
  either form), unknown method or
  statistic, the wrong value shape for the method, values that are not finite numbers. A stats.py exception exits 1
  `studio.stats.oracle_error`.
- **FR-012**: Both commands MUST be in the studio catalog for both hosts (closed params schema, result schema,
  side effect read, no song, exit codes 0/1/2, executed examples), with the catalog docs, the action audit and the
  generated client regenerated by their generators.
- **FR-013**: (condition 9) every result-schema key MUST appear in at least one committed capture from the real
  studio on a synthetic input; the key-presence pass fails when a key never appears.
- **FR-014**: (B1) `resamples` and `seed` other than BOOTSTRAP_RESAMPLES and BOOTSTRAP_SEED MUST be listed in the
  bootstrap result's `overrides` object (registered, given), as MG-898 FR-011 requires. `alpha` and `q` are not
  registered constants (they come from the registry or the caller), so the adjust result has no `overrides`.
- **FR-015**: stats.py and its bindings MUST stay unchanged (it is the oracle until MG-905); the code stays in the
  Qt-free, network-free core; the output is canonical JSON without clock, host or absolute path.

### Key Entities

- **Multiplicity registry**: {families: {id: {kind confirmatory|exploratory, correction, members | member_prefix,
  alpha | q}}}; read only.
- **Raw p values**: {key: number or null}; null and a missing confirmatory member mean not run.
- **Adjusted row**: {id, p, run, adjusted_p, rejected} (stats.py).
- **Adjust result** (schema mg.stats.adjust/1): `form` (registry or list) and `families` {id: {kind, correction,
  rows}} or `rows`.
- **Bootstrap result** (schema mg.stats.bootstrap/1): `method`, `statistic`, `row`, `overrides`.
- **Bootstrap row**: stats.py effect row {effect, estimate, interval, level, method, n_units, n_clusters, zeros,
  resamples, seed, undefined[, bias, acceleration, reason]}.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the reference cases of holm, bh_fdr, percentile_bootstrap_ci and cluster_bootstrap_ci pass.
- **SC-002**: 100% of compared fields are identical between both commands and stats.py in the parity test, and the
  planted perturbation is reported exactly once.
- **SC-003**: 1,000 of 1,000 pinned indices match for each of percentile, cluster, BCa and permutation.
- **SC-004**: The hand-built registry file's bytes are unchanged after every adjust run in the tests.
- **SC-005**: A bootstrap call with 10,000 resamples over 200 units finishes in under 10 seconds on the development
  machine.
- **SC-006**: `ctest -R "^(core\.r7_stats_adjust|core\.r7_stats_bootstrap|core\.r7_stats_draw_order|cli\.r7_stats_adjust|cli\.r7_stats_bootstrap|governance\.r6_stats_parity)$"`
  passes.

## Assumptions

- `--data FILE` takes the place of the plan's `--input X` (MG-898 decision for every stats command); the plan's
  `--statistic` and `--method` options map to params of the same name.
- The p file and the registry are read as given by path relative to the working directory; the command echoes no path.
- Statistics offered are stats.py's `mean` and `median` (the ones the reference cases and entries pass); others are
  out of scope.
- `bootstrap_ci` (the older tuple form) and `bootstrap_rank_biserial` are out of scope (no reference file; MG-905
  decides their binding).
- Synthetic and dev inputs only; no registered evaluation input or holdout is read.
