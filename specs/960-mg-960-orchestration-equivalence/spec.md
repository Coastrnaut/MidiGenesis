# Feature Specification: Orchestration equivalence report section and path-map rows

**Feature Branch**: `feat/mg-960-965-equivalence-removal` (groups OD and R, MG-960..MG-965, one chain group)

**Created**: 2026-12-07

**Status**: Draft

**Input**: User description: "MG-960 Orchestration equivalence report section and path-map rows (group OD, Round 7).
Collects the old-vs-new evidence of OA-OC (MG-950..MG-959) and the evidence-core rows (O1, O3, O4, O6, O8 from G1, G2,
G6) into the orchestration section docs/lab/engineering/rounds/round7/equivalence/orchestration.md of the Track C
equivalence report, with the rule 5.3 record-identity field list and the proposed path-map rows; rows O1-O9 each with
verdict, inputs, planted cases; governance.r7_equivalence_report. Docs only."

Scope source: docs/lab/engineering/rounds/round7/round7-plan.md, entry MG-960 (group OD) and conditions (b), (e), (g).
Acceptance source: research's docs/lab/paper/v2/equivalence-checklist.md section 1 (conditions 1-10) and section 5
(inputs 5.1, rows O1-O9, record identity 5.3, scope 5.4, no-peek 5.5); deviation-log rows of 2026-12-06 ("All 42
entries", M-4) and 2026-12-07 (old silent defaults, condition 10).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Research checks the orchestration move at one place (Priority: P1)

Research, at merge of the orchestration groups and before any removal (group R), opens one file, the orchestration
section of the Track C equivalence report, and sees for each row O1-O9 of equivalence-checklist.md section 5.2: the
features that deliver it, the inputs used with their classes (5.1), the compared files, the per-field verdict
(identical, within tolerance, different) from the mechanical comparator, every planted case of the row with its old and
new verdict and record, the failure-path cases, and the row's verdict (pass, or a named deviation).

**Why this priority**: the equivalence report must be committed before any removal (plan condition (b)); an unproven
move is a logged deviation and M-4 gives "holds" for every entry the orchestration touches.

**Independent Test**: open the section and check that rows O1-O9 each have a verdict, inputs with classes, compared
files and the full planted-case list of section 5.2; run `governance.r7_equivalence_report` and see it pass.

**Acceptance Scenarios**:

1. **Given** the orchestration features MG-950..MG-959 and the evidence-core features named for rows O1, O3, O4, O6
   and O8, **When** their equivalence logs exist, **Then** the section has one block per row O1-O9 naming the delivering
   features, the inputs and classes, the compared files, the per-field verdicts, each planted case with both verdicts,
   and the row verdict.
2. **Given** a row whose delivering feature has no passing proof yet, **When** the section is written, **Then** the row
   says `pending` (before group R) or `deviation` with its deviation-log row named, never `pass`.
3. **Given** row O9 (thin wrappers), **When** the section is first written, **Then** it lists the argument and
   exit-code contract table to be proven by MG-961, MG-963 and MG-964 and is marked `pending` until those features add
   their evidence.

---

### User Story 2 - Only declared record-identity fields may differ (Priority: P1)

Before any orchestration group merges, research sees the full rule 5.3 list: every manifest or journal field whose
value changes only because the code moved (script hashes, tool version, executable identity, the runner command
string), with the feature that declared it, the file it lives in and its effect on any hash that covers it. Every other
difference returns the group.

**Why this priority**: rule 5.3 is the only permitted difference in rows O2, O6 and O8; a field added to the list after
the comparison was run would hide a real difference.

**Independent Test**: compare the 5.3 list in the section with the declarations in the specs of MG-950..MG-959 and the
evidence-core features; each declared field appears once, with its declaring commit, and the commit that declared it
precedes the merge of its group.

**Acceptance Scenarios**:

1. **Given** the declarations of each orchestration feature (none, or a named field), **When** the section is written,
   **Then** the 5.3 table lists each declared field with file, field path, declaring feature, declaring commit and hash
   effect, and states "none" for features that declared none.
2. **Given** a comparison that differs in a field not in the 5.3 table, **When** the section records it, **Then** the
   row verdict is `different` and the group is listed as returned.

---

### User Story 3 - Path-map rows are proposed for research to commit (Priority: P2)

Research receives one table of proposed rows for docs/lab/round6/experiments-path-map.md covering every orchestration
function that moved (old path, new command, commit, test names), so research can commit them in one change before
MG-963 starts.

**Why this priority**: a moved function counts as a path rename under M-4 only with its path-map row; research owns
that file.

**Independent Test**: every function named in the "moves" lists of MG-950..MG-959 (evidence.py run-all, journal, plan;
run_experiment.py Context and rendering; studio.py op verbs, transcript chain, replay, new-experiment, freeze and lint)
appears exactly once in the proposed table.

**Acceptance Scenarios**:

1. **Given** the moved functions of OA-OC and the evidence-core rows, **When** the table is built, **Then** each has one
   row with old path, new command, the delivering commit and the CTest names that prove it.
2. **Given** a function already proposed by its own feature's log, **When** the table is consolidated, **Then** the row
   is copied, not rewritten, and a mismatch between two proposals is listed as an open item.

---

### User Story 4 - A governance check keeps the section honest (Priority: P2)

A maintainer runs `governance.r7_equivalence_report` and it fails if the orchestration section lacks a row, a verdict,
an input class, the planted-case list or the 5.3 table, if a row claims `pass` while its planted-case list is shorter
than the checklist's, or if the section names an input outside the allowed classes or names the holdout.

**Why this priority**: a report that drifts from the checklist would let a group merge on an incomplete proof.

**Independent Test**: run the check on the repository (passes) and on each planted copy (each fails with its reason).

**Acceptance Scenarios**:

1. **Given** the committed section, **When** the check runs, **Then** it prints `r7_equivalence_report: OK` and exits 0.
2. **Given** a planted copy with row O4 removed, a row `pass` with a missing planted case, a row without inputs, an
   input class outside D/S/P/I-intermediate, or a holdout path, **When** the check runs on it, **Then** it prints a line
   starting `FAIL ` naming the row and the reason, never the OK line, and the CTest fails.

---

### Edge Cases

- A delivering feature part is not yet on main (drift 2026-12-08: MG-954b, the reproduce `--track` layer, and
  MG-959b, the reproducibility lint, are being finished in another slot): its rows (O7; O1 for the MG-959 freeze part;
  O5) are `pending` with the open part named; the check accepts `pending` but MG-962 refuses to mark the report complete
  while any row is `pending`.
- Two features prove parts of one row (O1: MG-914, MG-908, MG-959; O4: MG-908, MG-956..MG-958): the row lists every
  part, and the row passes only when every part passes.
- A feature declared "none" for 5.3 but its comparison later shows a difference in a code-identity-looking field: the
  row is `different`; the field cannot be added to the 5.3 list after the comparison (5.3 "before the group merges").
- A comparison prints an estimate on S inputs: the section records only the comparator verdict per field, never the
  value (condition 4).
- A planted case gives the same rejection but a different record (for example a different line number in O4): the row
  is `different`.
- An old raise in the Python (for example a missing catalog result in op) maps to a technical failure or refusal with a
  different exit code: the section shows the mapping table; an unmapped raise is `different`.

## Clarifications

### Session 2026-12-07

- Q: Where does the governance check live and what does it check here versus in MG-962? -> A: A cmake -P script
  (tests/governance/r7/equivalence_report_test.cmake) registered as `governance.r7_equivalence_report`; MG-960 adds the
  orchestration-section rules, MG-962 extends the same script with the per-entry rules. The check reads only committed
  Markdown under docs/lab/engineering/rounds/round7/ and the checklist row list it embeds; no build, no Python, no
  network (reversible lead decision: CMake tooling per CLAUDE.md, no new C++ for a Markdown check).
- Q: How does the check know the planted cases each row needs? -> A: The script embeds the row ids and the minimum
  planted-case count per row taken from equivalence-checklist.md section 5.2 (O1 4, O2 3, O3 10, O4 5, O5 one per rule
  plus one per banned wording, O6 2, O7 4, O8 4, O9 one per exit code); a change of the checklist is a change of the
  script in the same commit.
- Q: What verdict values are allowed? -> A: `pass`, `pending`, `different` and `deviation` (with a deviation-log row
  reference). `pending` is allowed only before MG-962 marks the report complete.
- Q: Which inputs may the section cite? -> A: Section 5.1 only: `--dry-run` or `--mock` runs on D and S inputs, dev
  operator transcripts and planted copies, bundles built from those runs and planted copies, and the registry and
  entries file read in full. Never registered mode, the holdout, its backup or the sealed briefs.
- Q: Does this feature run any comparison itself? -> A: No. It consolidates the logs that MG-950..MG-959 and the
  evidence-core features produce (each by `mg_evidence equiv`); where a log is missing at implementation time the row is
  `pending`.
- Q: Row O5 needs "one planted lint case per rule"; how many rules count? -> A: The rule list of MG-959's
  reproducibility lint and of the wording lint, copied into the O5 block with one planted case per listed rule plus one
  null-result sentence per banned wording; the check counts the O5 cases against the rule list in the block itself, and
  a rule listed without a case keeps the row from `pass` (autonomous default).
- Q: How is "declared before the group merged" (rule 5.3) checked? -> A: Each 5.3 row carries the declaring commit and
  the group merge commit; the check verifies both are 9-40 hex digits and different, and research verifies the order at
  merge with `git merge-base --is-ancestor`; the check itself runs no git (autonomous default, keeps the check
  build- and git-free).
- Q: How does MG-962 tell an in-progress section from a complete one? -> A: The section starts with a line
  `Section status: in-progress` or `Section status: complete`; `complete` is refused by the check while any row is
  `pending`; MG-960 commits it as `in-progress` when any delivering feature is still open (autonomous default).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The orchestration section MUST be the file docs/lab/engineering/rounds/round7/equivalence/orchestration.md
  and hold one block per row O1-O9 of equivalence-checklist.md section 5.2, in that order.
- **FR-002**: Each row block MUST name: the delivering features (O1 MG-914, MG-908, MG-959; O2 MG-950, MG-952; O3
  MG-915, MG-951; O4 MG-908, MG-956, MG-957, MG-958; O5 MG-952, MG-959; O6 MG-908, MG-910; O7 MG-953, MG-954; O8 MG-910,
  MG-911, MG-955; O9 MG-961, MG-963, MG-964), the inputs with their 5.1 class, the compared files, the per-field verdicts
  from `mg_evidence equiv`, the old and new revision compared, and the row verdict.
- **FR-003**: Each row block MUST list every planted case of section 5.2 for that row with the old verdict and record,
  the new verdict and record, and whether they match; a row with fewer planted cases than the checklist requires MUST
  NOT be `pass`.
- **FR-004**: The section MUST carry the rule 5.3 table: every declared record-identity field (file, field path,
  declaring feature, declaring commit, effect on covering hashes, for example the run manifest's `scripts_r6_sha256`
  and the runner-run.json `command`), with "none" for each feature that declared none; a field appears only if its
  declaring commit precedes the merge of its group.
- **FR-005**: The section MUST list the volatile fields declared before migration for the journal (clock time,
  duration, process id, host) separately from the 5.3 code-identity fields.
- **FR-006**: The section MUST carry the proposed path-map rows for every orchestration function that moved (old path,
  new command, commit, test names), consolidated from the delivering features' logs without rewriting, with any
  conflict between two proposals listed as an open item.
- **FR-007 (condition 10)**: The section MUST carry, per orchestration command, the table of every key the new code
  reads from studio or runner output, classed required or optional from the product emitter with its src/ (or, for
  runner output still produced by the Python, scripts/experiments/) file:line citation; for optional keys the old
  default value kept exactly; and every old silent default of the replaced Python (`.get(..., default)`, `(x or {})`)
  listed as required (a declared difference seen only on planted missing-key inputs, exit 5 naming the key and the
  file) or optional (kept, with the citation). A required-key failure in a run of record means fix and rerun, never
  exclusion; the section states this.
- **FR-008 (condition 5)**: The section MUST carry, per orchestration command, the mapping of each raise of the old
  Python to the new record (technical_failure, refusal or usage error with its exit code and error code); an unmapped
  raise makes the row `different`.
- **FR-009**: The section MUST state the inputs rule: comparisons ran only on 5.1 inputs; it MUST NOT name, list or hash
  out/r6-holdout, its backup or the sealed briefs, and it MUST NOT contain an estimate, interval, p or outcome computed
  on S inputs (comparator verdicts only).
- **FR-010**: The section MUST list research's checks at merge (path-map rows, the report with inputs and classes and
  per-field verdicts, the planted cases, the failure-path cases, `freeze --check` OK) and the registration rule: the
  orchestration move changes no byte of frozen.json, its pinned files (claim-table rules, multiplicity registry, entry
  texts) or the deviation-log registration rows.
- **FR-011**: `governance.r7_equivalence_report` MUST check the section: every row O1-O9 present once and in order; each
  row has a verdict in {pass, pending, different, deviation}, at least one input with an allowed class, the compared
  files, and, for `pass`, at least the checklist's planted-case count with every case matching; `deviation` names a
  deviation-log row; the 5.3 table and the condition 10 and condition 5 tables exist; no holdout path appears.
- **FR-012 (OK-line rule)**: The check MUST print `r7_equivalence_report: OK` only when every rule passes, print each
  problem on a line starting `FAIL `, and be registered with PASS_REGULAR_EXPRESSION on the OK line and
  FAIL_REGULAR_EXPRESSION `(^|\n)FAIL `; its self-test MUST run at least five planted copies (missing row, `pass` with a
  missing planted case, a row without inputs, a disallowed input class, a holdout path) and fail on each.
  Neither the script nor any committed planted copy contains the holdout path text: the script assembles the
  forbidden strings from parts at run time and writes the holdout planted copy into its work folder from a committed
  copy with a placeholder token, so `governance.r7_tests_no_holdout_names` (MG-966) stays clean.
- **FR-013**: The check MUST run with no build target, no Python and no network, read only files under
  docs/lab/engineering/rounds/round7/ and its planted copies under the test's work folder, and never walk out/.
- **FR-014**: The section MUST start with `Section status: in-progress` or `Section status: complete`; the check MUST
  refuse `complete` while any row is `pending`, and every 5.3 row MUST carry its declaring commit and its group merge
  commit (hex ids, different from each other).

### Key Entities

- **Row block**: one of O1-O9; delivering features, inputs and classes, compared files, per-field verdicts, planted
  cases with old and new verdicts and records, row verdict.
- **Record-identity field (5.3)**: file, field path, declaring feature and commit, hash effect.
- **Path-map proposal**: old path, new command, commit, CTest names.
- **Key class row (condition 10)**: command, key, source file, class, emitter citation, old default.
- **Raise mapping (condition 5)**: old raise site, new record, exit code, error code.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 9 of 9 rows O1-O9 are present, each with a verdict, inputs with classes and compared files.
- **SC-002**: Every row marked `pass` lists at least the checklist's planted-case count, and 100% of its cases match.
- **SC-003**: Every declared record-identity field of MG-950..MG-959 and the evidence-core features appears exactly once
  in the 5.3 table, with a declaring commit earlier than its group's merge.
- **SC-004**: Every moved orchestration function has exactly one proposed path-map row.
- **SC-005**: The governance check passes on the committed section and fails on 5 of 5 planted copies, never printing
  the OK line on a failing copy.
- **SC-006**: 0 references to out/r6-holdout, its backup or the sealed briefs, and 0 estimates computed on S inputs, in
  the section.

## Assumptions

- The orchestration features (OA MG-950..952, OB MG-953..955, OC MG-956..959) and the evidence-core features (MG-908,
  MG-910, MG-911, MG-914, MG-915) deliver their own equivalence logs and path-map proposals; this feature consolidates
  them. Their specs are read from their branches until they merge; implementation waits until they are reported done.
- Drift recorded 2026-12-08 (re-check against main 20f04eb27): OA (merge 30ee2d011), OB (merge 17022c2d2: MG-953,
  MG-955 and MG-954 Part 1) and OC (merge a4448821a: MG-956..MG-959 without the lint) are merged with their logs; OA
  and OB already wrote a per-group summary into orchestration.md, which this feature restructures into the contract
  layout and keeps as the per-group notes (nothing deleted). MG-954b and MG-959b stay `pending` until the lead reports
  them on main. The OC features have no separate equivalence.md: their evidence is the op_check.py harness cases and
  their plan.md path-map, condition 10 and condition 5 sections, which the section cites. Lineage is proven inside
  `evidence.r7_bundle` and tables/drift inside `evidence.r7_claims` (the ledger's `evidence.r7_lineage` and
  `evidence.r7_tables` names were folded at implement by MG-910/911); the section names the real tests.
- research added row O10 (recorded studio inputs) to section 5.2 after this spec was written; it belongs to MG-909 and
  the entry migrations, not to MG-960, so the section names it once as out of scope and the check counts O1-O9 only.
- docs/lab/round6/experiments-path-map.md is research-owned; engineering only proposes rows.
- The check is CMake tooling under tests/governance/r7/; no product code and no mg_evidence code change.
- Only D, S, P and intermediate-only inputs exist in the logs being consolidated; the section never introduces a new
  comparison.
