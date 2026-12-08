# Feature Specification: Track C equivalence report and the experiments-path-map rows, committed before any removal

**Feature Branch**: `feat/mg-962-965-equiv-removal` (group R, MG-962..MG-965, one slot group; specs pre-written on
`feat/mg-960-965-equivalence-removal`)

**Created**: 2026-12-07

**Status**: Draft

**Input**: User description: "MG-962 Track C equivalence report and the experiments-path-map rows, committed before any
removal (group R, Round 7). Consolidates the per-entry logs (docs/lab/engineering/rounds/round7/equivalence/eNN.md from
MG-930..MG-949) and the orchestration section (MG-960) into docs/lab/engineering/rounds/round7/equivalence-report.md;
all 42 entries with passing verdict or named deviation (M-4); hands path-map rows to research;
governance.r7_equivalence_report checks every migrated eNN has a log and a report row; research's path-map commit named
before MG-963. Docs only."

Scope source: docs/lab/engineering/rounds/round7/round7-plan.md, entry MG-962 (group R), conditions (a), (b), (e), (f)
and the freeze readiness list item 2. Acceptance source: research's docs/lab/paper/v2/equivalence-checklist.md
sections 1 (conditions 1-10), 2 (per-entry rows), 4 (what research checks at merge) and 5; deviation-log rows of
2026-12-06 ("All 42 entries", M-4) and 2026-12-07 (old silent defaults); research's inventory review I1-I3, draw order
and pinned paths.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Research reads one report covering all 42 entries (Priority: P1)

Before any old Python is removed, research opens docs/lab/engineering/rounds/round7/equivalence-report.md and finds a
row for each of the 42 entries of equivalence-checklist.md section 2: the migration feature, the per-entry log, the
inputs used with their classes, the compared files, the identity or float_order fields with their proof, the
failure-path checks (technical failure, not_estimable where defined, not_run), the pinned-behaviour tests, and a
verdict that is either `pass` or `deviation` with its deviation-log row (M-4 then gives "holds" for that entry).

**Why this priority**: plan condition (b): the equivalence report is committed before any removal (MG-963..MG-965);
the RP-182 path-rename exemption of M-4 holds for an entry only with a passing proof and a path-map row.

**Independent Test**: count the report rows (42), check each has a log file, a verdict in {pass, deviation}, inputs
with classes, and failure-path entries; run `governance.r7_equivalence_report`.

**Acceptance Scenarios**:

1. **Given** the 42 per-entry logs from MG-930..MG-949, **When** the report is written, **Then** it has exactly one row
   per entry E01..E65 of the checklist, each naming its log, feature, inputs and classes, compared files, field
   verdict counts, failure-path results, pinned tests and verdict.
2. **Given** an entry whose log shows any field `different`, an input outside D/S/P/I-intermediate, or a missing
   failure-path case, **When** the report is written, **Then** its verdict is `deviation` with the deviation-log row
   named, never `pass`.
3. **Given** the orchestration section of MG-960, **When** the report is completed, **Then** it is included (linked
   and summarised by row O1-O10) and every orchestration row is `pass` or `deviation`; none is `pending`.

---

### User Story 2 - Research commits the path-map rows before removal starts (Priority: P1)

Research receives one consolidated table of proposed rows for docs/lab/round6/experiments-path-map.md (old path, new
command, commit, test names) for every function moved by MG-917..MG-959 and the entry migrations, including the pinned
moves (E02 segment_notes, MG-930; E13 loader, MG-947), commits them, and the report names that research commit before
MG-963 starts.

**Why this priority**: a moved function counts as a path rename only with its path-map row; removal without the rows
would turn every migrated entry into a deviation.

**Independent Test**: the report's "Path-map commit" line names a commit on main that touches
docs/lab/round6/experiments-path-map.md; every proposed row appears in that file.

**Acceptance Scenarios**:

1. **Given** the proposals of every log, **When** they are consolidated, **Then** each moved function has one row, and
   two different proposals for one function are listed as an open item for research to settle.
2. **Given** research's path-map commit, **When** the report is completed, **Then** the commit id is written in the
   report and MG-963 may start; until then the report status is `in-progress`.

---

### User Story 3 - The check guards completeness (Priority: P2)

A maintainer runs `governance.r7_equivalence_report` and it fails when a migrated entry (one whose analysis.py calls
the CLI) has no log or no report row, when a row lacks inputs, classes, failure-path cases or a verdict, when a `pass`
row's log shows a `different` field, or when the report says `complete` without a path-map commit.

**Why this priority**: removal (MG-963..MG-965) relies on the report being complete; a missed entry would lose its
oracle without proof.

**Independent Test**: run the check on the repository and on planted copies (missing row, missing log, `pass` with a
`different` field, `complete` without the path-map commit).

**Acceptance Scenarios**:

1. **Given** the committed report and logs, **When** the check runs, **Then** it prints `r7_equivalence_report: OK`.
2. **Given** each planted copy, **When** the check runs on it, **Then** it prints a `FAIL ` line naming the entry or
   section and never prints the OK line for that copy.

---

### Edge Cases

- An entry not migrated or with a failed proof when MG-962 is implemented: its row is `deviation` (`not migrated` or the
  failing field) and MG-965 keeps the old helpers it imports; the report never marks it `pass`.
- An entry migrated in two features (for example E57 in MG-936 with E63): one row, both features named.
- E46 timing values: excluded from comparison by the checklist (structure only); the row says so.
- E42 and E13 class I inputs: the row records only that the diff reported identical or different per record, never a
  count or value (rulings 2026-12-07).
- A float_order difference: allowed only within reproduction-rules.md Track B tolerances and only where floating-point
  order changes; the row names the field and the proof.
- Draw order: the stats group proof (first 1,000 resampling indices on an MG-721 fixture) is cited once and every
  resampling entry row points to it.
- `realise` variants: each entry's row states whether its own `realise` variant output is identical (required before
  MG-965 may merge the variants).
- A per-entry log names an input under the holdout: the row is `deviation` and the check fails (the report never
  repeats the path).
- An entry whose migration feature is still in flight (its log is not yet on main, for example E06 of MG-931 on
  2026-12-08): its row is `pending`, names the feature, and the report cannot be `complete`; the row is filled in when
  the log reaches main (at the latest at this group's final merge of main).
- A log that lists coverage not yet run (a "Not yet proven" or "Open" section: bounded D instead of the full D set, an
  I comparison waiting on the regenerated corpus, an unexposed record): the row is `deviation` naming that item, never
  `pass`, because condition 8 says unproven means deviation.

## Clarifications

### Session 2026-12-07

- Q: Which entries count as "migrated" for the check? -> A: Every entry with a folder scripts/experiments/eNN/ whose
  analysis.py calls the studio client or an mg_evidence entry command; at MG-962 time that is all 42. The check reads
  the entry list from the report's own table and the logs folder, and fails on an eNN folder with no row.
- Q: What does the check verify inside each log? -> A: Only that the log file named in the row exists. The logs come
  from 20 features in slightly different layouts, so the report row carries the copied facts (field counts, inputs and
  classes, failure-path results, log commit) and the check applies its rules to the row; research compares rows with
  logs at merge. A `pass` row with `different` > 0 in its copied counts fails. No comparison is rerun.
- Q: Where do the per-entry rule sets live? -> A: In the same cmake -P script MG-960 adds
  (tests/governance/r7/equivalence_report_test.cmake), extended with the per-entry rules and three more planted copies
  (reversible lead decision).
- Q: Who decides a `deviation`? -> A: The log's comparator verdicts decide it mechanically; the deviation-log row is
  written by research (research-owned file); engineering lists the proposed row text in the report's open items.
- Q: What happens to an entry whose migration did not land or whose proof failed? -> A: MG-962 is implemented only after
  every M-wave feature (MG-930..MG-949) is reported done. An entry whose own feature recorded a failed proof, or that
  stayed on the old Python, gets a `deviation` row (`not migrated` or the failing field), its deviation-log row text is
  proposed to research, and MG-965 keeps every old helper that entry still imports.
- Q: Is the orchestration section copied into the report? -> A: Linked and summarised per row (O1-O10 verdicts and
  links); the section file stays the source.

### Session 2026-12-08 (slot-1 group agent, reversible lead decisions)

- Q: The predecessors MG-940/942/948/949/960 are merged on main but not recorded, and MG-931 (E06) is not merged. Is
  that a blocker? -> A: No (lead brief): a divergence note in the report and the ledger notes; rows are copied from the
  logs on main; E06 stays `pending` until its log lands.
- Q: Who commits the path-map rows to docs/lab/round6/experiments-path-map.md? -> A: Engineering commits the
  consolidated rows in this feature, as MG-950..MG-955 already did on main (commits 7636b606e, 3f4ab6f77, 7af8f9592,
  943f1dfdd, c8caa4c34), under a section headed with MG-962; research confirms them at merge (checklist section 4) and
  may move or reword rows. The `Path-map commit:` line names that commit. Reversible: if research prefers to commit
  the rows itself, the line is re-pointed to research's commit.
- Q: May a row be `pending`? -> A: Yes, only while `Report status: in-progress` and only for an entry whose log is not
  on main; `complete` refuses any pending entry or orchestration row.
- Q: Who writes the deviation-log rows for `deviation` entries? -> A: Research (registration file, byte-frozen for
  engineering). The report proposes the row text under `Open items` and the row's verdict cell names it as
  `deviation (deviation-log: proposed, Open items Dn)`; `complete` requires every deviation row to name a committed
  deviation-log row (`deviation-log: <date> row`), so `complete` waits for research.
- Q: Does the removal in MG-963..MG-965 wait for `complete`? -> A: Each removal keeps its oracle as a git export
  (`mg_evidence equiv export --old-rev <rev>`), so removing a file from the head loses no proof. Removal may start once
  the report is committed with every entry row, the path-map rows are committed and the check passes; `complete` (after
  research's confirmation and deviation-log rows) is required before the group is recorded `pass`. Recorded in the
  report's `Removal gate` line.
- Q: A log quotes values computed on S inputs (E50's hand-run contrast). Does the report copy them? -> A: No. The row
  says only that the extra run was identical and that its values stay in the log as not of record (condition 4).
- Q: What does the Realise cell say for an entry with no `realise` helper? -> A: `n/a`; entries with a helper say
  `identical` (with the comparison that showed it) or `differs` (then MG-965 keeps that entry's variant).
- Q: How is the Failure paths cell written so the check can read it? -> A: the comma-separated record kinds the log
  proves old = new, from `technical_failure`, `not_run`, `not_estimable`, `refused`; `not_estimable` only where the entry
  defines one. A `pass` row must list at least `technical_failure` and `not_run`.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The report MUST be docs/lab/engineering/rounds/round7/equivalence-report.md and start with `Report
  status: in-progress` or `Report status: complete`, followed by a `Path-map commit:` line (a hex commit id, or
  `none` while in-progress) and a `Removal gate:` line stating the rule of the 2026-12-08 clarification.
- **FR-002**: The report MUST have one row per entry of equivalence-checklist.md section 2 (42 rows: E01-E11, E13-E15,
  E17, E26, E29, E31, E32, E34-E36, E39, E41-E44, E46-E52, E56-E60, E63-E65), each with: migration feature(s), log
  path (docs/lab/engineering/rounds/round7/equivalence/eNN.md), inputs and classes, compared files, field verdict
  counts (identical, within tolerance, different), float_order fields with their proof, failure-path results
  (technical_failure, not_run, not_estimable where defined), pinned-behaviour tests (CTest names), old and new
  revisions, and verdict (`pass`, `deviation` with the deviation-log row or its proposal, or `pending` for an entry
  whose log is not yet on main, allowed only while in-progress).
- **FR-003**: A row MUST NOT be `pass` if its log has any `different` field, an input outside D, S, P or
  I-intermediate, a missing failure-path case, a missing pinned test from section 2, no path-map row, a missing
  condition 10 silent-defaults list (FR-007), or an unmapped old raise (FR-008).
- **FR-004**: The report MUST include the orchestration section of MG-960 by link and a per-row summary O1-O10; no row
  may be `pending` when the report is `complete`.
- **FR-005**: The report MUST cite the shared proofs once: the stats parity and draw-order proof (MG-898..MG-905, first
  1,000 resampling indices), the generator independence proof (I1, I3, `governance.r7_generator_independence`), the
  pinned-path sections (E02 segment_notes MG-930, E13 loader MG-947), and the pinned behaviours of condition (a)
  (E17 C14, E39 C13, E43 v1 manifest, E44 480 rows, E59 trivial controls).
- **FR-006**: The report MUST list per entry whether its `realise` variant output is identical between old and new.
- **FR-007 (condition 10)**: The report MUST carry, per entry, the old silent defaults list from its log: each key the
  new code reads from studio output classed required (exit 5 naming key and file on absence, a declared difference
  seen only on planted missing-key inputs) or optional (old default kept exactly, emitter src/ file:line and
  condition); an entry log without this list makes its row `deviation`. It MUST state that a required-key failure in a
  run of record means fix and rerun, never exclusion.
- **FR-008 (condition 5)**: The report MUST carry, per entry, the map of old raises to new technical_failure records
  from the log; an unmapped raise makes the row `deviation`.
- **FR-009**: The report MUST consolidate the proposed path-map rows of every log (old path, new command, commit, test
  names) into one table, list conflicting proposals as open items, and name the commit that adds them to
  docs/lab/round6/experiments-path-map.md on a `Path-map commit:` line; `complete` requires a hex id there and
  research's confirmation recorded under `Research checks at merge`.
- **FR-010**: The report MUST state the inputs rule (D, S, P, I-intermediate only; never registered evaluation inputs,
  the holdout, its backup or the sealed briefs), contain no estimate, interval, p or outcome computed on S or I inputs,
  and never name the holdout path.
- **FR-011 (registration)**: The report MUST state, and the change MUST keep, frozen.json, its pinned files (claim-table
  rules, multiplicity registry, entry texts) and the deviation-log registration rows byte-unchanged; `freeze --check`
  OK at the report's revision is listed among research's checks.
- **FR-012**: `governance.r7_equivalence_report` MUST be extended with the per-entry rules: every scripts/experiments/eNN
  folder has a row; every non-pending row's log exists; every non-pending row carries its copied field counts, inputs
  with classes, failure-path results and log commit; a `pass` row has 0 `different` in those counts; a `pending` row is
  refused when the report is `complete`; the status `complete` requires a hex path-map commit, no pending entry or
  orchestration row and no `deviation` row whose deviation-log reference is only a proposal; plus
  three planted copies (missing row, `pass` with a `different` log, `complete` without the path-map commit); MG-960's
  holdout-text rule applies to the report file too.
- **FR-013 (OK-line rule)**: The extended check MUST print `r7_equivalence_report: OK` only when the repository report,
  section and logs pass and every planted copy (MG-960's five plus these three) fails; problems print as `FAIL ` lines;
  the registration keeps PASS and FAIL regular expressions.
- **FR-014**: The check MUST read only docs/lab/engineering/rounds/round7/ files and the folder names under
  scripts/experiments; no build target, Python, git or network; never walks out/.

### Key Entities

- **Entry row**: entry, features, log, inputs and classes, compared files, field counts, float_order proofs, failure
  paths, pinned tests, revisions, realise identity, silent-defaults list, raise map, verdict, deviation reference.
- **Path-map proposal**: old path, new command, commit, CTest names, source log.
- **Shared proof**: name, features, CTest names, cited by rows.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 42 of 42 entries have a row; every row whose log is on main has a verdict of `pass` or `deviation`;
  0 rows `pending` when complete.
- **SC-002**: 100% of `pass` rows have 0 different fields, all failure-path cases and every pinned test of section 2.
- **SC-003**: Every moved function has exactly one path-map row, and the report names research's path-map commit
  before MG-963 starts.
- **SC-004**: The check passes on the committed report and fails on 8 of 8 planted copies.
- **SC-005**: 0 estimates on S or I inputs and 0 holdout references in the report.

## Assumptions

- MG-930..MG-949 each deliver a per-entry log in the agreed form; MG-960 delivers the orchestration section and the
  first version of the check. On 2026-12-08 41 of 42 logs are on main (E06, MG-931, in flight); several predecessors
  are merged but not recorded (divergence note, not a blocker).
- docs/lab/paper/v2/deviation-log.md is research-owned and a registration file: engineering only proposes rows.
  docs/lab/round6/experiments-path-map.md is research-owned; engineering appends its MG-962 section as MG-950..955 did
  and research confirms at merge.
- No comparison is rerun here; MG-962 consolidates committed logs.
