# Feature Specification: Migrate E13, E60 and E14 to the CLI with equivalence proofs (MG-947)

**Feature Branch**: `feat/mg-947-948-migration-wave7` (Round 7 group M7; spec folder `947-mg-947-migrate-e13-e60-e14-to-cli`)

**Created**: 2026-12-07

**Status**: Draft

**Input**: User description: "MG-947: migrate E13 telemetry census, E60 stale-base refusal census and E14 mocked
provider fault grid to the CLI with their equivalence proofs (round7-plan.md M7 MG-947; equivalence-checklist.md rows
E13, E60, E14, section 1 conditions 1-10, section 5.5, row O10; shared M1 design D1-D9 in
specs/930-mg-930-migrate-e02-to-cli/research.md)."

## Clarifications

### Session 2026-12-07

Autonomous run: each answer is the recommended default, recorded as a reversible lead decision (no question asked).

- Q: Which revision is the oracle for the old side of the comparison? → A: main before the M7 script rewrites
  (99dda71f1, the branch base), exported with `mg_evidence equiv export --old-rev`; each report names the sha.
- Q: Does E60 check its frozen case set with an extra `studio lab lock-cases` call or in the analysis command? → A: in
  the analysis command (`entry step --step cases`), through the same core case generator `studio lab lock-cases` wraps
  (MG-922), so the call log stays the old one (row O10: same calls); the path map names `studio lab lock-cases` as the
  product command for the same function.
- Q: How does the analysis read files a studio call wrote with `--out` (E60 snapshot, E14 run manifest), which are not
  stdout recordings? → A: the step list keeps a copy in the run folder (inputs/) and names it in the steps file with
  its sha256; the analysis reads it only when the hash matches (else `kept_file.hash_mismatch`, a technical-failure
  record), as E17 does with its kept SMF.
- Q: How does E13 learn which recorded sources are absent, given the old script asked the in-process loader? → A: the
  step list calls corpus.py `missing_local_sources` (the one reader of the source list,
  governance.r7_corpus_single_reader) and writes the absent paths in list order into steps.json `absent`; with any
  absent it makes no corpus call (lead revision 2026-12-08: first an `entry step --step sources`, removed because it made
  mg_evidence a second reader of the source list).
- Q: What are the not_run and no-binaries cases, given the new step list needs `mg_evidence` from the binaries? → A:
  not_run is the runner's record for the entry on a planted root with a missing predecessor, compared old and new; the
  old no-binaries branches (dry run without `--dev-bin`) cannot occur in the new path, which needs the release folder
  for `mg_evidence`; this is a declared difference in each report, as in the M1-M4 waves.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - E13 telemetry census as a step list (Priority: P1)

The research lead runs E13 through the repository runner. Today scripts/experiments/e13/analysis.py (196 lines) loads
the recorded provider calls in process through the R6-220 loader (corpus.py), classifies them per provider and call
class, builds the cost table, checks parity with the loader's census, compares the optional paper figures and reads the
field completeness of `studio audit export` on the committed mock audit. After the migration the script is a step
list: it asks the E13 analysis command which listed recorded sources are absent, reads the loader's census and records
through `studio corpus census` and `studio corpus read` (the loader moved to the studio, MG-913), keeps the
`audit export` call, and the E13 analysis command of `mg_evidence entry` computes every table and the outcome exactly
as before.

**Why this priority**: E13 is the telemetry census the paper's cost and cap-hit statements rest on.

**Independent Test**: on the old test's synthetic recorded corpus (class S/P) planted in a temporary root, old and new
give identical result.json; on the current checkout's recorded sources only class I fields (counts loaded per source,
provider and call class plus file manifest hashes) are compared, never a stop-reason, cap-hit, refusal or malformed
tally.

**Acceptance Scenarios**:

1. **Given** the synthetic corpus and the mock audit on a planted root, **When** old and new run, **Then** result.json
   is byte-identical and the call log differs only by the two declared `studio corpus` calls.
2. **Given** a root whose source list names folders that are absent, **When** E13 runs, **Then** both give the same
   not_estimable record listing every absent path and the `recorded_sources` check.
3. **Given** a corpus without call results, **When** E13 runs, **Then** both give null; **Given** paper figures that
   differ from the census, **Then** both give contrary with the same differences.

### User Story 2 - E60 stale-base refusal census as a step list (Priority: P1)

E60 imports eight workspaces and runs 120 frozen cases (control, stale_disjoint, stale_conflict) with `studio info`,
`studio snapshot --out` and `studio edit apply --ops FILE --base-revision BASE`. The step list keeps that loop (each
case's next call depends on the earlier ones); per case the E60 analysis command answers which notes to edit and with
which velocity from the recorded `info` reply and the kept snapshot file, and at the end builds cases-result.json, the
refusal rates, refusal codes, per-workspace counts, coverage and the outcome.

**Why this priority**: E60 is the by-construction check of the workspace's stale-revision refusal.

**Independent Test**: on the old test's simulated workspace host (class S/P: two workspaces, two cases per class) old
and new give the same result, cases-result.json and call log; on a planted root with development songs under the
`main-NN` names and one workspace and one case per class, old and new run the real binaries and compare mechanically.

**Acceptance Scenarios**:

1. **Given** the simulated host, **When** old and new run, **Then** result, run files, exclusions, checks and call log
   are identical (support).
2. **Given** a planted stale edit that commits, a refused control, a crashed edit, a failed import and a workspace with
   one editable note, **When** E60 runs, **Then** both give the same contrary or not_estimable record.
3. **Given** a cases.json that differs from the frozen case set, **When** E60 runs, **Then** both give the same
   not_estimable record and make no studio call.

### User Story 3 - E14 mocked provider fault grid as a step list (Priority: P1)

E14 runs 7 faults x 3 retry policies through the catalogued provider command with a mock script, once plus 10 repeats
per cell. The step list keeps the catalog call and the cell loop; the E14 analysis command discovers the adapter and
builds the cell arguments and mock scripts (a step answer), and at the end observes each run (envelope plus the kept
`--out` run manifest), judges each cell against the frozen expected table, checks determinism and computes the
secondaries and the outcome.

**Why this priority**: E14 is the check of the no-silent-switch and no-automatic-resend rules on the mock provider.

**Independent Test**: on the old test's simulated studio (class S) old and new give identical results for every
planted case (support, silent switch, resend, wrong state, missing key, nondeterministic repeat, crash, form check, no
provider command, no policy parameter); on a planted root with the real binaries old and new compare mechanically.

**Acceptance Scenarios**:

1. **Given** the simulated studio, **When** old and new run, **Then** results, exclusions, checks and call log are
   identical.
2. **Given** each planted violation, **When** E14 runs, **Then** both give contrary with the same reason.
3. **Given** a catalog without a provider command or without a policy option, or a crashed cell, **Then** both give the
   same not_estimable record.

### User Story 4 - Evidence the research lead checks at merge (Priority: P2)

Per entry: the equivalence report (inputs, classes, per-field verdicts), the failure-path cases, the constants census,
the required-versus-optional key census, the pinned-behaviour tests, the proposed path-map rows (E13 with its own row
and section for the loader move to `studio corpus`) and `freeze --check`.

**Why this priority**: a group with any different field or an input outside the allowed classes is returned before
merge.

**Independent Test**: read equivalence/e13.md, e60.md and e14.md and run the named CTests.

**Acceptance Scenarios**:

1. **Given** the merged branch, **When** `research.r7_equiv_e13`, `research.r7_equiv_e60`, `research.r7_equiv_e14`,
   `research.r6_e13`, `research.r6_e13_loader_parity`, `research.r6_e60` and `research.r6_e14` run, **Then** they pass
   and `freeze --check` prints OK.
2. **Given** a result with an `overrides` block, **When** it is checked as registered, **Then** it is rejected; a
   registered-mode run asking for the override test mode is refused.
3. **Given** a planted difference in the new result, **When** the failing-verdict guard runs, **Then** the comparison
   fails.

### Edge Cases

- A recorded file unlisted, from another run id, missing or with a different sha256, or no listing: the analysis
  refuses with the MG-909 reason and a technical-failure record.
- A kept file named in the steps file (E60 snapshot, E14 `--out` run manifest) whose sha256 differs from the one the
  step list recorded: a technical-failure record (`kept_file.hash_mismatch`) and the unit is treated as the old script
  treated a missing file.
- A studio call that times out or crashes (no envelope): the unit is excluded and listed exactly as the old script did
  (E13 `audit_export` with `timeout` or `crash exit N`; E60 the case or `CASE|intervening` or `import SONG`; E14
  `CELL#i`).
- E60: a workspace with fewer than two editable notes leaves its cases not observed and no edit is made; locked notes
  and locked tracks are never edited.
- E14: a run manifest found anywhere in the envelope wins over the `--out` file (depth-first, the old order); a key the
  product omits leaves the cell unobservable with the old status text.
- A recorded studio result that lacks a required key: technical failure (exit 5) naming the key and the recorded file;
  an optional key (per the emitter citation) keeps the old default.
- Where an old entry raised, the new technical-failure record matches the unit class the old raise produced.
- No registered entry runs on registered inputs; the holdout, its backup and the sealed briefs are never read; the
  recorded MG-286/375/642 sources being regenerated (deviation item 23) are never treated as current.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: scripts/experiments/e13, e60 and e14 analysis.py MUST each become a plain step list of 50-120 lines that
  keeps the runner interface (`analyze(ctx)`) and contains no classification, census, judging or tally code; a source
  check fails on a planted analysis function in any of them.
- **FR-002**: E13 MUST keep the `studio audit export MOCK --out audit-calls.jsonl --dry-run` call with the same argv,
  and MUST read the loader's census and records only through `studio corpus census --root ROOT` and `studio corpus read
  --root ROOT`, two declared calls listed in the entry's expected call plan and in the path map (old path
  scripts/r6/corpus/loader.py as named in the entry); with absent sources it makes no corpus call.
- **FR-003**: The E13 analysis command MUST compute every record as the old script: the per provider and class rows
  (calls, with result, cap stops, refusals, malformed, usage incomplete, stop reasons, labels, by source, cap share),
  census parity with differences, the pooled cap-hit primary, refusals and malformed per provider, usage completeness,
  the cost table (token sums, recorded USD, wall-time median and total, unknown counts), RT-C12-1 from the census, the
  too-few list, the audit-export completeness, the paper comparison and the outcome (not_estimable on absent sources;
  contrary on a parity failure or a differing paper figure; null with no call result; support otherwise) with the old
  reason texts.
- **FR-004**: E60 MUST keep the old calls with the same argv, order and count: per workspace the runner's
  `workspace_import` setup, per case `studio info`, `studio snapshot --out song.json --overwrite`, the intervening
  `edit apply` for stale classes and the case's `edit apply`; the frozen case set MUST be checked against the ported
  `make_cases()` (the same Python random draws) before any call.
- **FR-005**: The E60 analysis command MUST compute the edit plan of each case (notes a and b from the sorted editable
  notes, the velocities, the base) and every record as the old script: the case rows, cases-result.json and the cases.json
  copy, the stale_disjoint refusal primary, the stale_conflict refusal and control commit secondaries, refusal codes,
  per-workspace counts, coverage and the outcome (not_estimable on no binaries, a differing case set or an unobserved
  case; contrary on a defect; support otherwise) with the old reason texts.
- **FR-005a**: The old no-binaries branches (E13 audit arm not run, E60 and E14 not_estimable) MUST stay in the
  analysis commands with the old texts; they are unreachable from the new step list, which needs the release folder
  for `mg_evidence`, and each report lists this as a declared difference (Clarifications).
- **FR-006**: E14 MUST keep the catalog call and, per fault and policy, 1 + 10 provider requests with the same argv, the
  same mock script files and the same `--out` files; the loop stops a cell at the first timeout or crash as before.
- **FR-007**: The E14 analysis command MUST discover the adapter and the cell arguments as the old script and compute
  every record: the observation per run (exit, terminal state, label, provider calls, form check, budget reserved,
  missing keys), the judgement against the frozen table (exit, state, calls, label, resend), determinism over the
  repeats, the policy-column identity, RT-C12-2, the coverage and the outcome (not_estimable on an unobserved cell;
  contrary on a violation or a nondeterministic repeat; support otherwise) with the old reason texts.
- **FR-008**: Every studio call MUST go through the runner's recording step (MG-909), listed with run id, path, sha256,
  argv and exit code; the call-log check reports an extra, missing, reordered or changed call.
- **FR-009**: Each analysis command MUST read only recorded files listed in the same run's listing whose sha256 matches,
  refusing otherwise with `recorded.no_manifest`, `recorded.unlisted`, `recorded.other_run`, `recorded.missing` or
  `recorded.hash_mismatch` and a technical-failure record; kept files named in the steps file are read only when their
  recorded sha256 matches.
- **FR-010**: Each entry's registered constants MUST have one source reported by `describe` (E13: AUDIT_FIXTURE,
  AUDIT_FIELDS, TOO_FEW, MALFORMED_REASONS, MALFORMED_STATUS, CAP_STOPS; E60: SONGS, SONG_IDS, CLASSES, PER_CLASS, SEED,
  DEVIATIONS; E14: FAULTS, POLICIES, REPEATS, FAULT_OF_CODE, AUTO_RESENDABLE, SAME_COLUMNS); step lists and new tests
  read constants only from it.
- **FR-011**: Overrides MUST exist only in a test mode that writes an `overrides` block into the result and the run
  manifest (E60 SONG_IDS and PER_CLASS; E14 REPEATS); the runner refuses the mode in registered mode and the registered
  result check rejects a result carrying `overrides`, with one planted case each per entry.
- **FR-012**: tests/r6/e13 (test_e13.py, test_e13_loader_parity.py), e60 and e14 test files MUST be pointed at the
  pre-migration analysis exported by `mg_evidence equiv export --old-rev` with a diff that changes only the load path;
  new tests MUST cover each pinned behaviour (E13: the loader census counts and manifest hashes; E60: stale-base
  refusal; E14: the 21 fault cells plus the 10-repeat determinism check) and each old assertion about moved logic.
- **FR-013**: The equivalence comparison MUST be mechanical (`mg_evidence equiv compare` and the call-log check) on the
  classes the rows allow only: E13 S/P (the old test's synthetic corpus) for every field and I (loader census counts and
  manifest hashes) on the recorded data; E60 S (the old test's simulated host, development songs under planted names);
  E14 S (the old test's simulated studio, a planted root with the real binaries); never registered mode, the holdout,
  its backup or the sealed briefs, and estimates on S inputs are never written into a summary, message or report.
- **FR-014**: The feature MUST deliver docs/lab/engineering/rounds/round7/equivalence/e13.md, e60.md and e14.md:
  inputs and classes, per-field verdicts, failure-path records (technical failure, not_estimable, not_run), constants
  census, required-versus-optional key census, declared differences and proposed path-map rows.
- **FR-015**: Every field the analyses read from studio output MUST appear in at least one fixture captured from the
  real studio on a D or S input; a key-presence test fails if an analysis reads a key no real capture contains.
- **FR-016**: Every key read from studio output MUST be classed from the product's emitter (condition 10): a missing
  required key is a technical-failure record with exit 5 naming the key and the file; an optional key keeps the old
  default with its emitter citation; each entry gets one planted missing-key case.
- **FR-017**: Each equivalence CTest MUST print its OK line only when every check passes and has a failing-verdict guard
  that fails on a planted difference.
- **FR-018**: Entry text, claim-table rules, the multiplicity registry, decision-rules.md and the pre-run rows MUST stay
  byte-unchanged and `freeze --check` MUST pass.
- **FR-019**: The feature MUST make no provider, network or paid call (E14 is mock only) and MUST keep the Qt-free core
  rule (`mg_evidence` links the core only).

### Key Entities

- **Provider class row** (E13): provider, class, counts, stop reasons, labels, by source.
- **Case row** (E60): case, workspace, class, note rank, status, committed, exit, error code, refused.
- **Cell observation** (E14): exit, state, label, calls, form check, budget reserved, missing keys.
- **Recorded input**, **steps file**, **kept file**, **constants description**, **equivalence report** as in the shared
  design.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The three scripts are 50-120 lines each with zero classification, census or judging functions.
- **SC-002**: 100% of compared fields on the allowed inputs are identical; 0 fields different.
- **SC-003**: Per entry 3 of 3 failure-path cases (technical failure, not_estimable, not_run) match old and new; 5 of 5
  recorded-input refusals give their record; 1 of 1 planted missing-key case names the key and the file.
- **SC-004**: 100% of registered constants of each entry appear in `describe` with the old value; 2 of 2 planted
  override cases per entry are refused.
- **SC-005**: Each pinned behaviour has its own passing test; the named tests pass, each failing-verdict guard fails on
  its planted difference, and `freeze --check` passes.

## Assumptions

- MG-907 (equivalence tool), MG-909 (recording step), MG-913 (`studio corpus census` and `read`) and MG-922 (`studio
  lab lock-cases`, the ported E60 case set) are on main; the M1 shared entry files and the M4 helpers are on main.
- The recorded MG-286/375/642 sources are being regenerated (deviation item 23); no comparison here reads them as
  current. Comparisons use the old test's synthetic corpus; a task that needs the regenerated sources stays open with a
  divergence note.
- E13's optional paper figures come from `paper_figures.py` beside the step list, read by the step list and passed in
  the steps file, as the old script imported it.
- docs/lab/round6/experiments-path-map.md is research-owned; rows are proposed in the equivalence reports.
