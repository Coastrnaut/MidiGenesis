# Feature Specification: Paper v2 evidence pack, Results v2 tables

**Feature Branch**: `feat/mg-800-824-paper-pipeline`

**Created**: 2026-12-06

**Status**: Draft (pre-built on synthetic and development result fixtures)

**Input**: MG-821 (R6-082); kind build; cost offline; part (a) of the Paper v2 evidence pack (lead decision D1);
informs paper reasons C20-R3, C13-R4, C20-R4 (moves no claim reason). Behaviour: the paper's Round 6 numbers are
generated from results, never typed by hand (Gentleman and Temple Lang 2007, doi:10.1198/106186007X178663; Knuth 1984,
doi:10.1093/comjnl/27.2.97; Sandve et al. 2013, doi:10.1371/journal.pcbi.1003285).

## Divergence note

Pre-built before the evidence build (MG-769) and before any entry has a result of record: the renderer and its tests
run on synthetic result sets that cover every evidence weight and outcome (tests/r6/paper/tables/fixtures/). The
committed tables/ fragments are rendered by MG-826 from the real result files; until then the release folder holds no
rendered table.

## Clarifications

### Session 2026-12-06

Recorded from docs/lab/round6/prompts.md#r6-082 step 2 (no question asked).

- Q: Who puts tables into the manuscript? → A: The research lead, by pasting the marked fragments; this feature never edits docs/lab/paper/.
- Q: Rounding rule? → A: Declared per column in the spec; half to even; p values below 0.001 render as `< 0.001`.
- Q: Mock-only results? → A: There are none in Round 6 entries (the readiness entries are removed); a mock pipeline check is never a table row.
- Q: Where did the dashboard and update proposals go? → A: The claim table (R6-242) replaces them; no diff against the manuscript is generated (forking-path risk of a second analysis of the same data).
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data (R6-220 corpus loader or stored responses) labelled with model and date; the mock arm is a pipeline check.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Render the Results v2 tables from result files (Priority: P1)

The lead (or MG-826) runs the renderer on a root holding the result files, the results registry and the claim
family table. One Markdown fragment per table spec is written to
docs/lab/engineering/rounds/round6/evidence-release/tables/<table-id>.md, framed by
`<!-- r6:table <id> sha256=<content> lineage=<id> -->` and `<!-- /r6:table <id> -->`, plus a numbers file whose lines
carry `<!-- r6:num E-NN/<field> -->value`. The research lead pastes the fragments into the manuscript; the renderer
never edits docs/lab/paper/.

**Why this priority**: the deliverable.

**Independent Test**: `governance.r6_tables_render`.

**Acceptance Scenarios**:

1. **Given** a root with result files, **When** the renderer runs, **Then** every table spec yields one fragment and
   every number in a fragment equals its result-file value under the declared rounding (checked by re-parsing the
   fragment).
2. **Given** a family table, **When** the renderer runs, **Then** each family member's Holm-adjusted p is the one in
   the family table; entries without a family show `-`.
3. **Given** a planted docs/lab/paper/ folder, **When** the renderer runs, **Then** no file under it changes.

### User Story 2 - Determinism (Priority: P1)

**Independent Test**: `governance.r6_tables_deterministic`.

**Acceptance Scenarios**:

1. **Given** the same inputs, **When** the renderer runs twice (also into a fresh folder), **Then** every output file
   is byte-identical, and each fragment's marker sha256 equals the sha256 of its content.

### User Story 3 - Every outcome in the same columns (Priority: P1)

**Independent Test**: `governance.r6_tables_all_outcomes`.

**Acceptance Scenarios**:

1. **Given** entries whose outcomes are support, null, contrary, not_estimable and not_run (no result folder),
   **When** the renderer runs, **Then** every registered entry has one summary row with the same columns, the outcome
   word and, for not_estimable and not_run, the recorded reason (or `not_run` when there is no result).
2. **Given** a reanalysis entry, **When** the renderer runs, **Then** its rows carry the label "re-analysis of units X8
   already examined".
3. **Given** an entry missing from the summary or a rendered number that differs from its result, **When** the check
   re-parses the fragments, **Then** it fails (the failure this feature must make detectable).

### Edge Cases

- A result folder whose result.json and manifest.json disagree, or a result naming another entry hash: the registry
  reports a problem and the renderer refuses (exit 5, nothing written).
- A table spec naming an entry that is not in the experiments file or a field the row model does not define, a spec
  whose schema is not `midigenesis.r6.table_spec.v1`, or two specs with the same id: exit 5, nothing written.
- A text cell holding `|` or a line break: `|` is written as `\|` and a line break as a space, so the table stays one
  row per entry.
- No family-table.json: exit 3 (run `evidence.py claims holm` first).
- p below 0.001 renders `< 0.001` (the threshold is tested on the recorded value, before rounding); a missing value
  renders `-`; an output folder that cannot be written: exit 3.
- Census, check and by_construction entries print their counts with no interval.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Table specs are JSON files, one per paper table, under
  docs/lab/engineering/rounds/round6/evidence-release/table-specs/: `results-summary` (every registered entry, entry
  order), `recorded-llm-a10` (the recorded-LLM study of block a10), `concession-reruns` (the paper-concession reruns)
  and `mechanism-results`. Each names its entries (or `all`), its columns (heading, source field, precision) and the
  numbers to publish inline.
- **FR-002**: Inputs are read only: the result files (results/E-NN/result.json and manifest.json) through the R6-058
  results registry, the experiments file for weight and family, and the R6-242 family table
  (evidence-release/family-table.json). No provider, no network, no studio call, no recomputation of a statistic.
- **FR-003**: Columns available to a spec: entry id, title, weight, family, outcome, n, estimate, interval `[lo, hi]`,
  MDE, raw p, Holm-adjusted p (from the family table), reason, label. Rounding is round half to even (`decimal`) at the
  spec's declared places; p values below 0.001 render `< 0.001`; missing values render `-`; intervals print only for
  contrast and reanalysis entries (entries that sample), never for census, check or by_construction ones.
- **FR-004**: Output: tables/<table-id>.md per spec, content framed by `<!-- r6:table <id> sha256=<content sha256>
  lineage=<id> -->` and `<!-- /r6:table <id> -->` (sha256 over the LF-normalised UTF-8 content between the markers;
  the lineage id is `r6:table/<table-id>`, the id of the record `evidence.py lineage` (MG-796) writes for that table);
  tables/numbers.md with one line per published number `- E-NN/<field>: <!-- r6:num E-NN/<field> -->value` under the
  same rounding,
  for every field a spec publishes and every entry of that spec whose outcome is support, null or contrary (sorted by
  entry, then field; a number appears once even when two specs publish it).
  Default output folder docs/lab/engineering/rounds/round6/evidence-release/tables/; never docs/lab/paper/.
- **FR-005**: A registered entry is an entry of the experiments file (the frozen preregistration); every registered
  entry appears in `results-summary`, including null, contrary, not_estimable and not_run
  rows, with the same columns; reanalysis rows carry the label "re-analysis of units X8 already examined".
- **FR-006**: Command `python -I scripts/experiments/evidence.py tables [--root DIR] [--out DIR] [--family-table FILE]`
  prints a JSON summary (`outcome: tables_written`, table and number counts). Exit codes R6-061 only: 0 written, 2
  usage, 3 io (missing family table or spec folder, output folder not writable), 5 validation (registry problem,
  unknown entry or field, wrong spec schema, repeated spec id); on any non-zero exit nothing is written.
- **FR-007**: Rendering is deterministic: same inputs, identical bytes (sorted keys, LF, no timestamps or paths).
- **FR-008**: No manuscript diff and no dashboard are generated (the claim table, R6-242, replaces them); no mock
  pipeline check is ever a table row.

### Key Entities

- **Table spec**: id, title, entries (`all` or ids), columns [{heading, field, places}], numbers [field].
- **Row**: the registry row of an entry plus `adjusted_p` and `label`.
- **Fragment**: marker line, Markdown table, closing marker.
- **Number**: entry folder, field, rendered value.

## Success Criteria *(mandatory)*

- **SC-001**: 100% of rendered numbers re-parse to the declared rounding of their result-file values.
- **SC-002**: Two renders of the same inputs are byte-identical.
- **SC-003**: Every registered entry (all five outcome kinds) appears once in the summary table.
- **SC-004**: 0 files under docs/lab/paper/ written; 0 provider or network contacts.

## Assumptions

- MG-826 runs `claims holm` before `tables`; the bundle's content part carries the same result files, so rendering from
  the results folder reads the same bytes the bundle holds.
- The table membership of recorded-llm-a10, concession-reruns and mechanism-results is data in the specs; the research
  lead may adjust it without a code change.
