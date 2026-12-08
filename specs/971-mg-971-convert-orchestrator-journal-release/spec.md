# Feature Specification: Convert the orchestrator, journal, release and evidence-build harnesses to C++/CTest

**Feature Branch**: `feat/mg-970-973-evidence-harnesses` (group HB; spec directory `specs/971-mg-971-convert-orchestrator-journal-release`)

**Created**: 2026-12-07

**Status**: Draft

**Input**: User description: "MG-971 (Round 7 group HB): convert the orchestrator, journal, release and
evidence-build harnesses (tests/r6/pipeline/orchestrator and resume, tests/r6/release, tests/r6/evidence_build) to
C++/CTest after their subjects moved to mg_evidence (run-all and journal MG-950, release MG-955, build freeze and check
MG-916), keeping the seventeen CTest names and verdicts, on the HA base (MG-966); the fixture analyses e81-e87 stay
Python fixtures run as subprocesses."

Plan of record: `docs/lab/engineering/rounds/round7/round7-plan.md`, acceptance item (h), group row HB and the MG-971
entry. Research acceptance: `docs/lab/paper/v2/equivalence-checklist.md` section 6 (T1, T2, T4, 6.5) and, for the
journal tests, section 5 row O2 (the run-all journal including kill and resume). Shared base: MG-966
(`specs/966-mg-966-harness-conversion-base`): registration helper with allow-lists, `tests/harness/` helpers,
assertion-map format, mutation driver with property snapshot and comparison, `governance.r7_test_oracle_allowlist`,
`governance.r7_tests_no_holdout_names`, per-feature `evidence/` folder. Sibling: MG-970 provides the C++ planted
pipeline-root helper this feature reuses.

## Clarifications

### Session 2026-12-07

Autonomous run: each answer is the recommended reversible lead default.

- Q: How does the converted kill-point census start, pause and kill the orchestrator's process tree? → A: Through a small product-free helper in the HB shared test code that starts `mg_evidence run-all` detached with the same `--test-pause-file`/`--test-pause-at` arguments, polls the pause file, and kills the whole tree with `taskkill /F /T /PID` on Windows (process-group kill on Linux), retried at most 3 times with a 300 s wait, as today; the HA run helper is used for every synchronous call.
- Q: How are the old in-process calls into migrating Python (evidence.py `generate`/`REGISTRY`, `REUSE_KEY`, `release_rows`, `config_record`, `absolute_paths`, run_experiment.py `version_json`, `check_evidence_build`, and the field lists `RECORD_FIELDS`/`CONFIG_FIELDS`) expressed? → A: Function calls become the observable result of the migrated command run as a subprocess (`mg_evidence registry check`, `run-all` reuse records, `release assemble` manifest rows, `build freeze|check`, `preflight`); constant lists become hand-written constants; each is an `equivalent` map row naming the change.
- Q: What replaces the release test's scan of evidence.py's imports for network modules? → A: A source scan of the `mg_evidence` release sources for network headers and calls (socket and WinSock headers, HTTP client libraries, Qt Network), an `equivalent` row; the scan reads source text only and is not a round trip.
- Q: Where do the release test's planted family table values (C01-R1 with the not-run E86) enter once the in-process `release_rows` call is gone? → A: The planted family table is written into the planted root where `release assemble` reads it, and the copied family and round-level adjusted p values are asserted on the assembled manifest rows with the same hand-written expected numbers (0.02, 0.04, 1.0, 1.0). *Superseded by the 2026-12-08 drift note below: assemble recomputes the family table, so the copy is asserted against the assembled family-table.json.*
- Q: Does this feature delete test_reproduce.py? → A: Yes, if MG-970 left it for test_release.py: it is deleted in the change that converts test_release.py, once no importer remains.

### Drift against main 2026-12-08 (implement start, lead-briefed re-read; reversible lead defaults)

- Chore C31 split the kill-point census into four parallel shards: `governance.r6_journal_kill_points` (shard 1/4) and
  `governance.r6_journal_kill_points_{2,3,4}`, each `--shard K/4`, PROCESSORS 2, TIMEOUT 3600, no RUN_SERIAL. The
  seventeen names are therefore pipeline 4, journal 7 (atomic, resume, torn record, kill points x4), release 3 and
  evidence build 3; the converted census keeps the shard argument and the shard properties.
- MG-950/MG-955 made the old resume, kill-point and release harnesses run each case once per tool (evidence.py and
  `mg_evidence`, `--evidence EXE`) and require both tools' reference content roots to agree. The converted tests run
  `mg_evidence` only (evidence.py's wrapper form is MG-964's); the cross-tool agreement is re-expressed as an
  `equivalent` row: two independent plantings run by `mg_evidence` reach the same reference content root.
- The tree kill uses the HA Session (tests/harness/subprocess.h): the child runs in a job object on Windows (terminating
  the job ends the whole tree, what `taskkill /F /T` did) and in its own process group on POSIX (SIGKILL to the group).
  No helper process is started for the kill, so the 3-try retry of a taskkill start failure has nothing to retry; the
  300 s wait for the pause point stays.
- tests/r6/hb (MG-970 Phase 2) is not on main: it is built on this branch first (MG-970 T005, T006, T008).
- The old plan test's `evidence.py check` and in-process registry regeneration map to `mg_evidence registry check` and
  `mg_evidence registry write --registry <scratch file>` compared with the committed file (equivalent rows).
- The registrations sit inside `if(TARGET mg_evidence)` within the existing `Python3_FOUND` block (a recorded guard
  change: main's Python form fell back to evidence.py without the target). Every command passes `--source <repo>`.
- `release assemble` never reads a family table from the planted root: its `claims holm` step recomputes
  family-table.json from the frozen entries, and the planted freeze refuses a contrast entry without a powered design,
  so the clarified "planted family table in the root" cannot reach the manifest rows. The release_rows site is
  re-expressed as an `equivalent` row on the assembled output: every manifest row's `adjusted_p` and `round_adjusted_p`
  equal the assembled family-table.json's family and round-level members (null where the entry is in no family). The
  hand-written 0.02/0.04/1.0 copy values stay MG-820's claims holm tests' (the p = 1 rule is theirs, lead decision D8).
  The release setup steps `claims holm|table` and `tables` run as `mg_evidence claims holm|table` and
  `mg_evidence tables render` (equivalent rows; the old helper ran evidence.py for them).

## User Scenarios & Testing *(mandatory)*

The "users" are the engineers and gate runs that rely on these CTests to guard the unattended evidence pipeline
(run-all order, not-run handling, reuse, the crash-resumable journal, the evidence pack assembly and the MG-769
evidence-build freeze checks), and the research reviewer who checks the group at merge.

### User Story 1 - The run-all and journal guards keep their verdicts (Priority: P1)

The orchestrator plan, order, not-run and reuse tests and the journal atomicity, resume, torn-record and kill-point
tests become C++ test programs that run `mg_evidence run-all` (and `--resume`) as a subprocess on the same planted
pipeline roots, with the fixture analyses e81-e87 still Python files run by the pipeline. The kill-point census still
kills the orchestrator's whole process tree at 60 chosen points and requires every resumed run to reach the reference
content root.

**Why this priority**: the journal and kill-and-resume behaviour is research row O2; it is the riskiest behaviour to
lose in a conversion.

**Independent Test**: run `governance.r6_pipeline_(plan|order|not_run|reuse)` and
`governance.r6_journal_(atomic|resume|torn_record|kill_points)`; each prints its OK line; the mutation log shows old and
new failing on every planted case (a torn journal record, a missing stage, a changed reuse key).

**Acceptance Scenarios**:

1. **Given** the planted root of the old plan test, **When** `governance.r6_pipeline_plan` runs, **Then** the plan
   equals plan-golden.json and the committed evidence registry passes the registry check, as the old assertions required.
2. **Given** the reference run and its kill-point labels, **When** `governance.r6_journal_kill_points` runs, **Then** the
   first point of each kind (stage start, stage completion, atomic write, bundling) plus the 56 seeded points are
   killed, each resumes to `complete`, and each resumed content root equals the reference; the summary line reports
   the count resumed.
3. **Given** a torn last journal record or an interrupted atomic write, **When** the journal tests run, **Then** the
   resume outcome and the files left equal the old expectations.

---

### User Story 2 - The evidence pack and evidence-build guards keep their verdicts (Priority: P1)

`governance.r6_release_(complete|verify|reuse)` and `governance.r6_evidence_build_(record|after_products|configurations)`
become C++ test programs that run `mg_evidence release assemble|check` and `mg_evidence build freeze|check` as
subprocesses on planted pipeline roots and planted git repositories, judged against hand-written constants.

**Why this priority**: these guard the evidence pack and the MG-769 freeze preconditions, both release-critical.

**Independent Test**: the six CTests pass with their OK lines; planted defects (a release without a bundle, two run
sources, a damaged bundle, a build input changed after the freeze, an unknown freeze commit, an incomplete record) are
caught on both sides of the mutation run.

**Acceptance Scenarios**:

1. **Given** each planted repository of the old record test, **When** `governance.r6_evidence_build_record` runs,
   **Then** the outcome (`pre_freeze`, `build_input_after_freeze` naming the commit and path, `ok`, `history_missing`,
   `record_incomplete` naming the field) equals the old expectation, and the live check on the repository is `ok` or
   `pre_freeze`.
2. **Given** the planted pipeline root with E81, E82 and the not-run E86, **When** the release tests run, **Then** the
   release manifest rows, the family and round-level adjusted p values, the README links and the defect codes equal
   the old expectations.
3. **Given** a release verdict that fails where ok is expected, **When** the test sees it, **Then** it prints `FAIL`
   lines, never the OK line, and exits non-zero.

---

### User Story 3 - The conversion is provably equivalent and leaves no gap (Priority: P1)

Per converted file, the `evidence/` folder holds the assertion map, the mutation case file and log and the T2 property
snapshots. Assertions of the old files that read attributes or call functions of evidence.py or run_experiment.py in
process (the registry regeneration, the reuse key list, the release rows function, the record and configuration field
lists, the import scan of evidence.py) are re-expressed without importing Python: as hand-written constants, as values
observed in `mg_evidence` output, or as an equivalent source scan, each map row stating what differs.

**Why this priority**: verdict equivalence and oracle independence are the group acceptance.

**Independent Test**: the allow-list check, the map lint and the property comparison pass for all seventeen names.

**Acceptance Scenarios**:

1. **Given** the seventeen registrations, **When** the allow-list check runs, **Then** none includes or links
   `mg_evidence` code.
2. **Given** the assertion maps, **When** linted, **Then** each covers at least the inventory count and every
   re-expressed in-process assertion is a row of kind `equivalent` with its difference stated.
3. **Given** the main snapshot after the last `git merge main`, **When** compared, **Then** the seventeen names keep
   labels, RUN_SERIAL (none), PROCESSORS (kill-point shards: 2), timeout, working directory, skip and pass conditions.

### Edge Cases

- The kill-point draws: the old test draws 56 points with Python's seeded generator (seeds 1..56) from the reference
  label count. The converted test draws them with a test-only reimplementation of that generator (the Mersenne Twister
  with Python's integer seeding and bounded draw rule), checked against hand-written known draws, so the chosen points
  equal the old ones for any label count; it never links the product's stats port.
- Killing a process tree on a loaded machine: the tree is ended through the job object (Windows) or process group
  (POSIX) of the HA Session; the wait for the pause point stays 300 s.
- The evidence-build tests take `--scratch` under the build tree; the converted tests keep that folder and clean it.
- test_release.py imports test_reproduce.py's helpers (MG-970): after this feature converts both, test_reproduce.py's
  last importer is gone and it is deleted here unless MG-970 already did.
- `pipeline_plant.py`, `resume_common.py` and `tmpclean.py` stay while any unconverted Python test imports them.
- The live checks (registry check, evidence-build live check) read the repository read-only; they never write to it.
- Python absent at configure time: the registrations stay inside the same `Python3_FOUND` guard as on main, so the
  tests are not registered, exactly as today.
- A mutation case whose old side cannot be reached without editing tracked files reaches both sides through their
  inputs or a mirrored subtree in the test's work folder (MG-970 research R7); a case that cannot reach the old side at
  all is recorded in the mutation log with its reason and does not count as passed.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The seventeen CTests `governance.r6_pipeline_{plan,order,not_run,reuse}`,
  `governance.r6_journal_{atomic,resume,torn_record,kill_points}`, `governance.r6_release_{complete,verify,reuse}` and
  `governance.r6_evidence_build_{record,after_products,configurations}` MUST be backed by C++ test programs (or cmake -P
  scripts where no compiled code is needed) with the same name, labels, RUN_SERIAL, timeout, working directory, skip
  condition and pass condition as on main at implement time (today: TIMEOUT 900; the four kill-point shards PROCESSORS 2
  and TIMEOUT 3600 with `--shard K/4`; evidence build TIMEOUT 300 and pass pattern `evidence build <check>: OK`).
- **FR-002**: Each converted test MUST be registered through the HA helper with its subject (`mg_evidence run-all`,
  `release`, `build`, `registry check`) and its include and link allow-lists; none MAY include or link `mg_evidence` code.
- **FR-003**: Expected values MUST come only from hand-written constants, sha256-pinned fixtures (plan-golden.json,
  fixtures/entries.md, the fixture analyses, test-names snapshots) or an independent test-only reference: code in
  tests/ that implements a reviewable rule itself (for example the Python-compatible generator of FR-006) and never
  calls, includes or links the subject.
- **FR-004**: Each converted test MUST run the migrated subject as a subprocess on the same planted inputs; the fixture
  analyses e81-e87 MUST stay Python fixtures run by the pipeline (T4).
- **FR-005**: Assertions that read evidence.py or run_experiment.py attributes or call their functions in process MUST
  be re-expressed: function calls as the observable result of the migrated command run as a subprocess, constant lists
  as hand-written constants, and the evidence.py import scan as a source scan of the `mg_evidence` release sources for
  network headers and calls; each is a map row of kind `equivalent` stating the difference; none MAY be dropped.
- **FR-005a**: The kill-point census MUST start `mg_evidence run-all` detached with the test pause arguments, poll the
  pause file (at most 300 s), and kill the whole process tree (job object on Windows, process-group SIGKILL on POSIX,
  through the HA Session); a run that cannot be started prints a `FAIL` line and the test exits non-zero.
- **FR-006**: The kill-point census MUST kill at the 4 forced points and the 56 seeded points (60 in all, every 4th point
  per shard), drawn by the
  test-only Python-compatible generator from the reference label count exactly as the old test draws them (its own
  self-check against hand-written known draws fails the test on any mismatch), and MUST require every resumed run to
  reach `complete` with the reference content root.
- **FR-007**: For each converted file an assertion map MUST list one row per old assertion site, never below the
  inventory count; every planted case MUST exist in the new test with the same inputs and the same planted count.
- **FR-008**: A mutation run with the HA driver MUST show old and new both failing every mutation case (each planted
  case plus one inverted condition per assertion group) and both passing the baseline, logged per case.
- **FR-009**: The OK-line rule: each converted test prints its OK line only when every assertion held and the expected
  `mg_evidence` verdict was observed; otherwise `FAIL` lines and a non-zero exit; each has a planted failing case.
- **FR-010**: Pinned fixtures under the converted folders MUST stay byte-unchanged (sha256 recorded before and after).
- **FR-011**: An old Python harness MUST be deleted only in the same change that adds its replacement with its map and
  mutation log; helpers still imported by unconverted Python stay; honesty-reasons.json MUST be updated for added
  programs and removed file names so `governance.r6_test_honesty` passes.
- **FR-012**: Inputs D, S and P only; never registered mode, out/r6-holdout or its backup. The after-products static
  scan (the freeze code and these tests never name the sealed holdout folder or its backup) keeps its needles built from
  split string pieces, as the old test does, so the converted source names neither folder literally and passes
  `governance.r7_tests_no_holdout_names`; no provider calls and no network (local subprocesses and the scratch git only);
  mg_core stays Qt-free and no product source (src/, include/, tools/) changes.

### Key Entities

- **Converted test**, **assertion inventory**, **assertion map**, **mutation case file and log**, **property
  snapshots**: as in MG-970.
- **Kill-point draw**: the reference labels, the 4 forced points and the 56 points drawn with seeds 1..56.
- **Planted git repository**: a scratch repository with base, freeze and record commits for the evidence-build tests.

### Assertion inventory (old files, counted on main 2026-12-07, rule of MG-970)

| Old file | Sites | CTest |
|---|---:|---|
| tests/r6/pipeline/orchestrator/test_pipeline_plan.py | 11 | governance.r6_pipeline_plan |
| tests/r6/pipeline/orchestrator/test_pipeline_order.py | 13 | governance.r6_pipeline_order |
| tests/r6/pipeline/orchestrator/test_pipeline_not_run.py | 7 | governance.r6_pipeline_not_run |
| tests/r6/pipeline/orchestrator/test_pipeline_reuse.py | 7 | governance.r6_pipeline_reuse |
| tests/r6/pipeline/resume/test_journal_atomic.py | 10 | governance.r6_journal_atomic |
| tests/r6/pipeline/resume/test_journal_resume.py | 15 | governance.r6_journal_resume |
| tests/r6/pipeline/resume/test_journal_torn_record.py | 8 | governance.r6_journal_torn_record |
| tests/r6/pipeline/resume/test_journal_kill_points.py | 4 | governance.r6_journal_kill_points |
| tests/r6/release/test_release.py | 54 | governance.r6_release_{complete,verify,reuse} |
| tests/r6/evidence_build/test_evidence_build_record.py | 7 | governance.r6_evidence_build_record |
| tests/r6/evidence_build/test_evidence_build_after_products.py | 28 | governance.r6_evidence_build_after_products |
| tests/r6/evidence_build/test_evidence_build_configurations.py | 10 | governance.r6_evidence_build_configurations |
| tests/r6/evidence_build/planted.py | 1 | (helper; its site is mapped with the record test) |
| helpers: pipeline_plant.py, resume_common.py | 0 | (setup only) |

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: `ctest --preset windows-msvc-release -R "^(governance\.r6_journal_atomic|governance\.r6_journal_resume|governance\.r6_journal_torn_record|governance\.r6_journal_kill_points|governance\.r6_pipeline_.*|governance\.r6_release.*|governance\.r6_evidence_build.*)$"`
  passes with the seventeen tests.
- **SC-002**: 100% of the 175 old assertion sites are mapped; zero dropped or merged.
- **SC-003**: 100% of mutation cases fail on both sides; 100% of baselines pass on both sides.
- **SC-004**: Zero property differences for the seventeen names between main and the branch; no name removed.
- **SC-005**: 60 of 60 kill points resume to the reference content root in the converted census.
- **SC-006**: Zero converted tests include or link the code they check; zero name the holdout folder or its backup
  literally.

## Assumptions

- The converted tests call `mg_evidence` directly; evidence.py's thin-wrapper form is tested by MG-964.
- Planted-root setup may use non-subject product commands (for example the freeze writer); their output is never an
  expected value.
- MG-966 and MG-970's planted-root helper are on the branch before this feature's implement; plan predecessors MG-950,
  MG-955 and MG-916 gate the conversion.
- Python stays available at test time for the fixture analyses and the old side of the mutation run.
