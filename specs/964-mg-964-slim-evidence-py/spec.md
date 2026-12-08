# Feature Specification: evidence.py becomes a thin wrapper over mg_evidence (MG-964)

**Feature Branch**: `feat/mg-960-965-equivalence-removal`

**Created**: 2026-12-07

**Status**: Draft

**Input**: User description: "MG-964 evidence.py becomes a thin wrapper over mg_evidence run-all, cleanroom, reproduce,
release and the pack commands (registry, bundle, selfcheck, lineage, claims, tables, drift, results, cards, build)
(group R, Round 7). evidence.py keeps argument parsing only; cli-reference is removed in favour of the catalog
generator; row O9 contracts; research.r7_evidence_slim, governance.r6_journal_resume, governance.r6_bundle_canonical;
run-all dev dry run byte-identical apart from 5.3 fields; governance.r7_thin_wrappers reports no logic site in
evidence.py."

Sources: round7-plan.md MG-964 and rows O1, O2, O6, O7, O8, O9 of research's equivalence-checklist.md section 5
(5.1 inputs, 5.3 record identity); the run-all contract of MG-950, the clean-room, reproduce and release contracts of
MG-953..MG-955, the pack commands of MG-908 and MG-910..MG-912, the checks and build record of MG-915 and MG-916; the
owner rule that old Python is removed only after its equivalence is proven.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The evidence pipeline is still started the same way (Priority: P1)

The person running the evidence pipeline types `python -I scripts/experiments/evidence.py run-all --dry-run --dev-bin
DIR` (or `--resume RUN-DIR`, `bundle`, `verify`, `selfcheck`, `check`, `registry --write`, `results ...`,
`cleanroom ...`, `lineage ...`, `claims ...`, `tables ...`, `reproduce ...`, `drift-check ...`, `validity ...`,
`release ...`, `build-freeze`, `build-check`, `wording`). evidence.py parses the arguments and hands the work to the
matching `mg_evidence` command; stdout, stderr, exit code and every written file are what they were.

**Why this priority**: the run of record, the clean-room and reproduction runs, and the release all start here; any
changed contract changes the evidence the paper cites.

**Independent Test**: run every subcommand form old and new on development dry runs, planted bundles and synthetic
registries; outputs compare identical apart from the declared 5.3 fields.

**Acceptance Scenarios**:

1. **Given** the slim evidence.py, **When** `run-all --dry-run --dev-bin DIR` runs old and new, **Then** the plan
   document, journal.jsonl, summary, selfcheck.json, bundle.zip and bundle-manifest.json are byte-identical apart from
   the declared 5.3 fields.
2. **Given** a run folder whose journal is damaged before its last record, or a run paused at stage N with the
   test-only pause options, **When** `run-all --resume` runs old and new, **Then** the outcome (`stale_journal` or the
   resumed summary) and the journal are the same; `governance.r6_journal_resume` and `governance.r6_bundle_canonical`
   pass unchanged.
3. **Given** each refusal (`--jobs 5`, `--bin-root` with `--dev-bin`, `--resume` with `--out`, an unregistered
   `--only`, a non-empty output folder, a malformed registry), **When** it runs old and new, **Then** exit code and
   message form are the same.

---

### User Story 2 - Clean-room, reproduce, release and the pack commands give the same verdicts (Priority: P1)

A maintainer runs `evidence.py cleanroom`, `reproduce`, `release assemble|check`, `lineage`, `claims`, `tables`,
`drift-check`, `results`, `validity` and `build-check` on planted inputs and gets the same verdict documents and
report files as before, now made by mg_evidence.

**Why this priority**: these verdicts are rows O6, O7 and O8; two implementations could disagree on the record.

**Independent Test**: each verb old vs new on its planted fixtures (identical bundles, one-byte content difference,
environment-only difference, invalid bundle; planted lineage chains; a planted claim family; a planted manuscript
fragment; a planted release folder) with identical verdicts and files.

**Acceptance Scenarios**:

1. **Given** two planted bundles that differ in one content byte, **When** `cleanroom --reference A --candidate B`
   runs old and new, **Then** both report `content_differs` with the same file and first differing offset.
2. **Given** a planted release folder with one missing table, **When** `release check` runs old and new, **Then** the
   same failing row and exit code result; no tag, upload or release is made.
3. **Given** a manuscript fragment with a drifted number, **When** `drift-check` runs old and new, **Then** the same
   drift rows result.

---

### User Story 3 - The CLI reference comes from one generator (Priority: P2)

`evidence.py cli-reference write|check|deterministic` is removed; the reference page is an output target of the
existing catalog page generator (MG-916), and the test that guarded it checks the generator's output instead.

**Why this priority**: two generators of the same page can drift.

**Independent Test**: the catalog generator writes the page; its check passes on the committed page and fails on a
planted page with one command missing.

**Acceptance Scenarios**:

1. **Given** the committed reference page, **When** the generator's check runs, **Then** it passes; **Given** a
   planted copy missing one command, **Then** it fails naming the command.
2. **Given** `evidence.py cli-reference ...`, **When** it is typed, **Then** it exits 2 with a message naming the
   generator target that replaced it.

---

### Edge Cases

- A function with no mg_evidence home yet (a verb whose porting feature kept part of it in Python, for example the
  validity self-test planting helpers): it is not removed; it stays with a named exemption in
  tests/governance/r7/thin_wrappers_retained.txt (reason and owning feature), and the equivalence log says so.
- In-process importers of evidence.py names: tests/evidence/registry/oracle.py (the MG-908 oracle: `generate`,
  `check`, `order`, `current_key`, `reuse_check`, `load_registry`, `dumps`, `Fail`), tests/r6/paper/** (`family_table`,
  `drift_check`, `drift_fragments`, drift constants), tests/r6/pipeline/** (`dumps`, `generate`, `REGISTRY`,
  `REUSE_KEY`, `VOLATILE_KEYS`, `ABS`, `ISO`), tests/r6/release/test_release.py (`release_rows`),
  tests/r6/evidence_build (`config_record`, `absolute_paths`, `CONFIG_FIELDS`, `RECORD_FIELDS`), tests/r6/e26/test_e26.py
  (`bundle`, `Fail`) and scripts/experiments/e26/analysis.py (`bundle`, `bundle_entries`, `compare_bundles`,
  `cleanroom_build`, `checkout_state`, `git`, constants). Each is converted, pointed at the `mg_evidence equiv export
  --old-rev` oracle export with a load-path-only diff, or keeps the name as a named exemption; an oracle test never
  loses its oracle (the old code stays reachable through the export).
- scripts/experiments/e26/analysis.py: if its migration feature (MG-948) already moved it to mg_evidence, nothing to
  do; otherwise the names it uses stay as named exemptions until it migrates; it is not edited here.
- evidence.py imports run_experiment helpers (`RESULTS, git, read_json, scripts_sha256, sha256, sha256_lf, ...`): the
  import goes with the slimming; nothing in run_experiment.py is kept for evidence.py's sake after this feature.
- `freeze.RUNNER_VERSION` is part of the reuse key: the value is read by mg_evidence as before and unchanged.
- Behaviour the ported commands add that evidence.py never had (MG-950's secret-like refusal of every option, exit 5
  `evidence.validation.secret_like`): it is a declared addition listed in the path-map proposal before merge; the
  O9 cases that trigger it are compared new-only against the MG-950 contract and are excluded from the old == new
  comparison by id, never silently; no other difference is allowed.
- The test-only options (`--test-no-verify`, `--test-pause-file`, `--test-pause-at`, `--test-probe-cmd`) are passed
  through unchanged; MG-950 accepts them and they stay inert unless given.

## Clarifications

### Session 2026-12-07

- Q: What may remain in evidence.py? -> A: Argument parsing for every existing subcommand form (the forms listed in
  User Story 1, with their options and the test-only options), locating mg_evidence, a verb-to-command table and the
  forwarding call that passes stdout, stderr and the exit code through unparsed. Nothing that hashes, orders,
  journals, bundles, compares, renders, assembles or checks, save named exemptions (reversible lead decision within the
  plan scope).
- Q: Which mg_evidence command takes each verb? -> A: check and registry -> `registry check|write` (MG-908); run-all
  and --resume -> `run-all` (MG-950); bundle and verify -> `bundle write|verify` (MG-910); selfcheck -> `selfcheck`
  (MG-908); wording -> the wording lint of `result check` (MG-915); results -> `results write|check` (MG-912);
  validity -> `cards fold|check` (MG-912); lineage -> `lineage write|query|check` (MG-910); claims -> `claims
  holm|table` (MG-911); tables and drift-check -> `tables render|drift` (MG-911); cleanroom -> `cleanroom` (MG-953);
  reproduce -> `reproduce` (MG-954); release -> `release assemble|check` (MG-955); build-freeze and build-check ->
  `build freeze|check` (MG-916); cli-reference -> removed (catalog generator target, MG-916).
- Q: How is mg_evidence located? -> A: the same rule as MG-963: `--evidence-bin DIR`, else `MG_EVIDENCE`, else the
  `--dev-bin`/`--bin-root` folder, else the repository build trees; absent: exit 3 naming the folders searched.
- Q: What is `research.r7_evidence_slim`? -> A: a CTest (cmake -P driver, registered only where midigenesis_ws and
  mg_evidence exist, TIMEOUT 900) that runs one case per subcommand form and listed exit code old (the oracle export
  of evidence.py) vs new, plus one dev `run-all --dry-run` and one planted-bundle cleanroom comparison, and prints
  `r7_evidence_slim: OK` only when every comparison is identical (or a declared 5.3 field) and its planted failing
  case failed.
- Q: When may the removal start? -> A: only after equivalence-report.md is `complete` with its path-map commit
  (MG-962) and the predecessor commands (MG-950, MG-953..955, MG-910..912, MG-915, MG-916) are merged; a verb whose
  command is missing at implement keeps its Python as a named exemption.
- Q: Does evidence.py ask mg_evidence for the JSON envelope? -> A: No. It forwards without `--json`, so mg_evidence
  prints evidence.py's own document bytes (the MG-950 rule "without --json the document is evidence.py's bytes", the
  same for every forwarded verb); `--json` is not added and an operator-typed `--json` is refused as today (exit 2).
- Q: What happens to the self-test forms (`results self-test|test`, `validity self-test`) and `wording`? -> A: Each
  forwards to the mg_evidence form that its porting feature (MG-912, MG-915) defines with the same output; a form
  with no such counterpart at implement keeps its Python as a named exemption (owner MG-965 follow-up), and its O9
  cases compare old against the kept code (reversible lead decision).
- Q: Is there a time bound on the slim wrapper? -> A: Yes: a dev `run-all --dry-run` through the slim file takes at
  most 2x the old wall time, enforced when the old run took at least 60 s and logged otherwise (same rule as MG-963).
- Q: Is the feature small enough for one slot? -> A: about 3 h (forwarding table plus importer dispositions; the
  logic already moved in the predecessors); no split proposed.

### Session 2026-12-08 (slot-1 group agent, reversible lead decisions)

- Q: Does the removal still wait for the report's `complete`? -> A: No: removal follows MG-962's `Removal gate:` line
  (every entry row, hex path-map commit ed4c34198845, passing `governance.r7_equivalence_report`; every oracle is a git
  export); recording waits for `complete`. This replaces the 2026-12-07 answer "only after equivalence-report.md is
  `complete`".
- Q: How does evidence.py find mg_evidence? -> A: It reuses run_experiment.py's `find_evidence` (MG-963 step 1a, the
  same O9 rule), so both wrappers share one location rule; evidence.py's import of run_experiment narrows to that one
  name once MG-963 step 1b lands.
- Q: Which predecessors are merged but not recorded on 23a10f5ba? -> A: MG-954 (reproduce, Parts 1 and 2 merged) and
  MG-956..959 (op) are merged and not recorded; divergence note, not a blocker.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: evidence.py MUST keep every subcommand form it has today except `cli-reference` (User Story 1 list) with
  the same arguments, exit codes, stdout and stderr contract and written files, and hand each to the mg_evidence
  command of the verb table.
- **FR-002**: evidence.py MUST forward stdout, stderr and the exit code unchanged, call mg_evidence without `--json`
  and read no key of the mg_evidence output; the test-only options pass through.
- **FR-003**: `evidence.py cli-reference ...` MUST exit 2 with a message naming the catalog generator target; the
  reference page and its guard come from that generator.
- **FR-004**: The removal MUST start only after equivalence-report.md is `complete` with the path-map commit (MG-962);
  every removed function MUST have a passing equivalence row (O1, O2, O6, O7 or O8) and a path-map row; a function
  without one stays as a named exemption.
- **FR-005 (row O9)**: For every subcommand form one planted case per exit code (0, 2, 3, 5, 7 where the form has it;
  1 listed with its reason) MUST give the same exit code, error code and output form old and new; the only cases
  exempt from old == new are the declared additions of the ported commands (edge case on the secret-like refusal),
  each listed by id.
- **FR-006 (rows O1, O2, O6, O7, O8)**: run-all plan, journal, summary, resume and `stale_journal` outcomes,
  selfcheck lines, bundle content and environment roots, verify verdicts, cleanroom and reproduce verdicts, release,
  lineage, claims, tables and drift outputs MUST be the same old and new on the inputs of FR-012.
- **FR-007 (5.3)**: Only declared code-identity fields may differ: manifest `scripts_r6_sha256` and `driving_clean`
  (MG-907), runner-run.json `command` (MG-952), the transcript header `skills[].sha256` (MG-961), and any journal or
  bundle field this feature declares in the path-map proposal before merge (expected: the journal records of the
  evidence.py source hash, if any); every other difference fails.
- **FR-008 (condition 10)**: evidence.py reads no key of mg_evidence output, so it classes none; the equivalence log
  lists every old silent default of the removed Python (`.get(..., default)`, `(x or {})`) with its class
  (required or optional) as taken from the C++ emitter that replaced it, with file:line; optional keys keep the old
  default exactly; a missing required key fails with exit 5 naming the key and the file; in a run of record that means
  fix and rerun, never exclusion.
- **FR-009 (condition 5)**: Each raise of the removed Python (`Fail` with its exit code, ValueError, OSError paths)
  MUST map to the same technical_failure, refusal or usage record and exit code from mg_evidence; the map is in the
  equivalence log.
- **FR-010**: Every in-process importer of a removed name MUST be converted, pointed at the oracle export with a
  load-path-only diff, or keep the name as a named exemption, in the same commit; no test is deleted or weakened, and
  an oracle test (tests/evidence/registry/oracle.py) keeps the old code as its oracle.
- **FR-011**: `governance.r7_thin_wrappers` MUST report no logic site in evidence.py (MG-961's definition), named
  exemptions apart.
- **FR-012 (inputs)**: All comparisons MUST use development dry runs (`--dev-bin`, `--dry-run`), planted bundles,
  planted release folders, synthetic registries and planted manuscript fragments only; never `--bin-root` in tests,
  registered inputs, the holdout, its backup or the sealed briefs; nothing walks out/; committed fixtures never name the
  holdout path.
- **FR-013 (OK-line rule)**: `research.r7_evidence_slim` MUST print its OK line only when every comparison is identical
  (or a declared 5.3 field) and its planted failing case failed; FAIL_REGULAR_EXPRESSION `(^|\n)FAIL ` is set.
- **FR-014 (registration)**: frozen.json, its pinned files, multiplicity_registry.json, evidence_registry.json, the
  prereg locks and the Python files they pin by hash, and the deviation-log registration rows MUST stay
  byte-identical (owner 2026-12-07: "dont touch the experiment regrestration"); freeze.py, stats.py,
  theory_reference/ and citations.py are not edited; RUNNER_VERSION is unchanged.
- **FR-015 (build split)**: `research.r7_evidence_slim` is registered only where midigenesis_ws and mg_evidence
  exist; mg_evidence stays Qt-free with no network connection; the clean-room and release verbs make no tag, upload
  or release.

### Key Entities

- **Subcommand form**: verb, options, exit codes, written files, mg_evidence command.
- **Moved function**: name, owner feature, mg_evidence command, equivalence row, path-map row.
- **Named exemption**: name, reason, owner feature.
- **Importer**: file, names, disposition (converted, oracle export, exemption).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: `governance.r6_journal_resume`, `governance.r6_bundle_canonical` and 100% of the tests under
  tests/r6/pipeline, tests/r6/paper, tests/r6/release and tests/evidence pass with the slim file.
- **SC-002**: Every subcommand form has one planted case per listed exit code and 100% match old and new.
- **SC-003**: A dev `run-all --dry-run` gives 0 differing bytes outside the declared 5.3 fields.
- **SC-004**: 0 logic sites in evidence.py, named exemptions apart.
- **SC-005**: 0 bytes change in the registration files of FR-014.
- **SC-006**: A dev `run-all --dry-run` through the slim file takes at most 2x the old wall time (enforced when the
  old run took at least 60 s; logged otherwise).

## Assumptions

- MG-950, MG-953..MG-955, MG-908, MG-910..MG-912, MG-915, MG-916, MG-961 and MG-962 are merged before implement;
  MG-963 may land before or after (disjoint files apart from run_experiment.py's helpers, which evidence.py stops
  importing here).
- The harness groups HA-HE may convert some in-process importers first; whichever lands first, FR-010 holds.
- evidence.py is about 4,183 lines today; after slimming it is expected to be a few hundred lines (no line target).
