# Feature Specification: Validity studio commands: metamorphic, levels and matrix

**Feature Branch**: `feat/mg-708-722-stats-validity`

**Created**: 2026-12-06

**Status**: Draft

**Input**: User description: "MG-722 (R6-139) Validity studio commands: `midigenesis_ws studio validity
metamorphic|levels|matrix` registered in the R6-061 command table: JSON in and out through the mg.studio.cli/1 envelope,
outcomes mapped onto the R6-061 table with no command-specific codes (a completed check returns `result.outcome`
pass|violations|incomplete and the ok code, a usage error the usage code, unreadable input the io code and unparsable
input the parse code); `--seed`, `--cases`, `--relation`, `--component`, `--metrics`, batch mode, and a run manifest
with the build identity; `levels` and `matrix` emit per-piece and per-song metric tables for the Python construct
statistics. Acceptance: each subcommand runs headless with fixed seeds and gives byte-identical JSON twice; the
planted-bug build of R6-137 exits 0 with `outcome: violations` and the counterexample path; usage errors exit 2; no
outbound connection is opened; `cli.r6_validity_metamorphic`, `cli.r6_validity_outcomes`, `cli.r6_validity_batch` pass."

## Clarifications

### Session 2026-12-06

- Q: Which metrics run when `--metrics` is not given? → A: Every registered metric except the audio family (it renders
  the whole piece and cannot run under the harness or per piece); the audio ids are listed under `skipped` only when
  they are requested by name, so a default run is not made `incomplete` by them.
- Q: What is the default case count? → A: 100 per (metric, relation) pair (E41 states its own count with `--cases`);
  the bound 1..10000 keeps one call finite.
- Q: Does any output carry a path, a user name or a time? → A: No. Counterexample files are named relative to `--out`
  and the output-file record is {format, bytes, sha256, written}; the manifest names the build, never the machine.
- Q: How are rows of a batch ordered? → A: Metrics in registry order (not the order typed), relations in the declared
  relation-key order, constructs in the planting library's order, levels ascending; duplicates are removed.
- Q: Does the feature contact a provider or the network? → A: No. Offline only, zero outbound connections, 0 USD.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Run the metamorphic census from the studio CLI (Priority: P1)

An experiment runner (E41) or an agent scripting the studio CLI asks `midigenesis_ws studio validity metamorphic` to
check registered metrics against their declared behaviour under the metamorphic relations (transpose, tempo scale,
time shift by bars and ticks, track reorder, channel remap, enharmonic respell, section reorder, velocity scale). The
command generates seeded songs, applies each relation, judges each metric against its declaration and reports, per
metric and relation, the cases tried, inapplicable, unknown and not-checkable counts, passes, violations, the first
violating case and, when none is found, the rule-of-three bound on the violation rate the run could detect.

**Why this priority**: E41 (MG-798) runs the census only through this command; without it the harness of R6-137 is
reachable from tests alone.

**Independent Test**: `cli.r6_validity_metamorphic` runs the command on two registered metrics and on the harness
self-check, twice each, and compares the JSON byte for byte.

**Acceptance Scenarios**:

1. **Given** `studio validity metamorphic --metrics <id> --relation transpose --cases 20 --seed 7 --json`, **When** it
   runs twice, **Then** both runs exit 0 with byte-identical JSON whose `result.runs` holds one row for that metric and
   relation and whose `result.outcome` is `pass` when no violation was found.
2. **Given** `--component canary` (the R6-137 planted bug: mean absolute pitch declared transposition-invariant) and
   `--out DIR`, **When** the command runs, **Then** it exits 0 with `result.outcome` = `violations`, the run row names
   the first violating case and its seed, and the counterexample files (MGL, SMF, JSON record) are written into DIR,
   their file names (relative to DIR) listed in the row.
3. **Given** a violation and no `--out`, **Then** the counterexample record stays in the JSON result and no file is
   written.

---

### User Story 2 - Construct level and metric tables for the construct statistics (Priority: P1)

E43 and E44 (MG-800, MG-801) need, per song, the metric values of each graded construct level (R6-145 planting library,
levels 0 to 5) and the metric values of the untouched song, as tables the Python construct statistics read.

**Why this priority**: the construct statistics (MG-718) and E43/E44 have no other source for these tables.

**Independent Test**: `cli.r6_validity_outcomes` runs `levels` and `matrix` on a fixture song twice and checks the
table shape and byte identity.

**Acceptance Scenarios**:

1. **Given** a song (`--input FILE` or `--project DIR`) and `studio validity levels --construct repetition --metrics
   <ids> --seed 7`, **When** it runs, **Then** `result.pieces` holds one row per construct and level (0 to 5) with the
   planted label, the piece's sha256 and one value per requested metric (null when the metric is unknown for that
   piece), `result.song` holds the same values per construct as one list per metric in level order, and
   `result.outcome` is `pass` when every planted label is consistent with its piece.
2. **Given** a construct that cannot be planted on the song at some level, **Then** that row is marked `inapplicable`
   with reason `no_eligible_units` and the outcome is `incomplete`; when a planted label is not consistent with its
   piece, the row is marked and the outcome is `violations`.
3. **Given** `studio validity matrix --metrics <ids>`, **Then** `result.columns` lists the metric ids, `result.pieces`
   holds the song head as one row of values in column order and `result.song` the per-song row.

---

### User Story 3 - Batch and outcomes through the one exit-code table (Priority: P2)

A script runs several metrics and relations in one call and through a request file, and relies on the R6-061 exit
codes: 0 when a check completed (verdict in `result.outcome`), 2 for usage errors, 3 for unreadable input, 4 for
unparsable input.

**Why this priority**: the experiment runner (R6-002) and the coming script mode (MG-697) drive the command through
request envelopes; verdicts must never be confused with failures.

**Independent Test**: `cli.r6_validity_batch` and `cli.r6_validity_outcomes`.

**Acceptance Scenarios**:

1. **Given** `--metrics a,b --relation transpose,velocity_scale`, **Then** `result.runs` holds four rows: metrics in
   registry order, then relations in declared key order.
2. **Given** the same parameters as a request file (`--request FILE` with `{"command": "validity metamorphic",
   "params": {...}}`), **Then** the JSON equals the word-form JSON byte for byte.
3. **Given** an unknown relation, metric, component or construct, a case count or level out of range, or `--metrics`
   with `--component canary`, **Then** the command exits 2 with a `studio.usage.*` code and runs nothing.
4. **Given** a missing input file, **Then** exit 3; **given** a request envelope that does not parse, **then** exit 4;
   **given** a song file whose MGL plan does not parse, **then** exit 5 (`ws.import.plan`, the import's existing R6-061
   mapping, unchanged by this feature).

### Edge Cases

- A metric of the audio family (it renders the whole piece) cannot run under the harness: when requested by name, its rows are listed under
  `result.skipped` with reason `audio_family`, and the outcome is `incomplete` unless a violation was found.
- A declaration of kind `known-change` or `undeclared` is not checkable: its row reports every case as not checkable
  and does not make the outcome incomplete (the declaration says no invariant is claimed).
- An `invariant` or `equivariant` row in which no case could be checked (every case inapplicable or unknown) makes the
  outcome `incomplete`, because nothing was tested.
- Violations take precedence: any violation gives `violations`, whatever else is incomplete.
- `--out DIR` that does not exist: exit 3, nothing written; an existing counterexample file without `--overwrite`:
  exit 7 (the R6-061 refusal code for output files, unchanged); `--dry-run`: every check runs, nothing is written.
- `levels` and `matrix` without a song: exit 2 (`studio.usage.song`); `metamorphic` needs no song.
- An empty list (`--metrics ,`, `--relation ""`) or an id repeated only as blanks is a usage error (exit 2).
- Huge requests: `--cases` is bounded to 1..10000; `--metrics all` runs every registered non-audio metric.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The studio command table MUST contain `validity metamorphic`, `validity levels` and `validity matrix`,
  each with a complete catalog record (parameter schema, output schema, outcomes, side effect `read`, examples), so
  `studio --help --json` lists them and the command catalog, studio action audit and their counts are regenerated.
- **FR-002**: `validity metamorphic` MUST run the R6-137 property harness for every requested (metric, relation) pair,
  judging each registered metric against its R6-138 declaration, and report per pair: metric, relation, kind, map,
  tolerance, seed, cases, applied, identity, unknown, not checkable, passed, violations, inapplicable reasons, first
  violation, the rule-of-three bound and the counterexample record when one is found (the harness report schema
  `midigenesis.r6.property_run.v1`, unchanged).
- **FR-003**: Options: `--metrics` (comma-separated registry ids or `all`, default `all` = every non-audio registered metric), `--relation`
  (comma-separated relation keys or `all`, default `all`), `--component` (`metric`, default, or `canary`), `--cases`
  (1..10000, default 100), `--seed` (default 20261203), `--out DIR` (counterexample files) and `--overwrite`.
- **FR-004**: `--component canary` MUST run the harness self-check, the R6-137 planted bug (mean absolute pitch of the
  pitched notes declared transposition-invariant, id `canary.mean_pitch`), default relation `transpose`; it is a
  self-check of the harness, never a registered metric.
- **FR-005**: With `--out DIR` every violating pair MUST write its counterexample as `<metric>__<relation>.mgl`,
  `.mid` and `.json` (a `:` in the relation key written as `_`) through the studio output rules, and list the relative
  file names in its row (`counterexample_files`).
- **FR-006**: `validity levels` MUST plant each requested construct (default all R6-145 constructs) at each requested
  level (default 0..5) on the song head with the given seed through the R6-145 planting library, check each label
  for consistency with its piece (the label's output sha256 equals the piece's sha256, level 0 leaves the song
  unchanged, and the planted count follows the library's level rule: round half up of level x eligible / 5, motif
  recurrence min(level, eligible); the direct recount of planted units stays MG-717's test), mark a level with no
  eligible unit `inapplicable` (reason `no_eligible_units`), and emit `pieces` (one row per construct and level: construct, level, status, label,
  piece sha256, values in column order) and `song` (per construct, per metric, the values in level order).
- **FR-007**: `validity matrix` MUST emit `columns` (the requested metric ids in registry order), `pieces` (the song
  head: piece name, sha256, values in column order, null for unknown) and `song` (the per-song values: the mean over the
  song's pieces of each column, null when every piece is unknown).
- **FR-008**: Every completed check MUST exit 0 with `result.outcome` one of `pass`, `violations`, `incomplete` (rules
  in Edge Cases and FR-006); usage errors exit 2 (`studio.usage.*`), unreadable input 3, an unparsable request 4, a song
  plan with errors 5 (the existing `ws.import.plan` mapping), refused output 7, through the one R6-061 exit table, with no command-specific exit code.
- **FR-009**: Every result MUST carry a `manifest`: schema `midigenesis.r6.validity_manifest.v1`, command, the build
  identity of the running binary (source commit, compiler full version, build type, engine version, fp mode), `preset`
  null with the note that the experiment runner records it from the evidence-build record, `binary_sha256` null
  (informational, computed by the runner), the seed, cases, the relation-declaration sha256 (R6-138) and the metric
  registry size; nothing in the result depends on the clock, a path or the machine.
- **FR-010**: The same parameters given as a request envelope (`--request FILE` or `-`) MUST give byte-identical JSON
  to the word form; lists of metrics, relations, constructs and levels run as one batch in a fixed order (metric then
  relation; construct then level).
- **FR-011**: The commands MUST stay offline: no provider, no network, no process launch; they read only the given song
  and write only under `--out`. `cli.r6_validity_outcomes` checks that the handler source includes no network,
  process or provider header and that the commands declare side effect `read` with no consent or budget need.

### Key Entities

- **Run row**: one (metric, relation) result of the harness (FR-002) plus `counterexample_files`.
- **Piece row**: one planted or untouched piece with its label, sha256 and metric values.
- **Validity manifest**: the build identity and run parameters of one call (FR-009).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Each of the three subcommands gives byte-identical JSON on two runs with the same seed (3 of 3); runs that
  read a song also fix `--clock` (the envelope's revision id of the imported song is minted from the clock, as for
  every studio command).
- **SC-002**: The harness self-check exits 0 with outcome `violations` and writes 3 counterexample files whose names
  appear in the result.
- **SC-003**: 100% of the listed usage errors exit 2, a missing input exits 3, an unparsable request exits 4 and a song
  plan with errors exits 5.
- **SC-004**: The request-file form equals the word form byte for byte, and a 2 x 2 batch gives 4 rows in the declared
  order.
- **SC-006**: Each named test writes its transcript (commands, exit codes, JSON) to
  `<build>/tests/cli/r6_validity_<name>/transcript.log`, the evidence of SC-001..SC-004.
- **SC-005**: `ctest -R "^(cli\.r6_validity_metamorphic|cli\.r6_validity_outcomes|cli\.r6_validity_batch)"` passes;
  the studio action audit reports 0 defects with the new rows.

## Assumptions

- `studio run --script` is MG-697 (not built yet); batch mode here is the list parameters in one call and the request
  envelope, which is exactly what a script line will carry.
- The build preset is not known inside the binary (only build type, compiler and commit are); the runner records the
  preset from evidence-build.json (MG-769), so the manifest leaves it null and says so.
- `matrix` covers one song per call (the head); E44 calls it per realisation, and per-song means over several pieces
  are the runner's join of those calls.
- Metric cards stay with `studio metrics card` (MG-730); this feature adds no card output.
