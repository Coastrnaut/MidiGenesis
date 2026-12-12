# Feature Specification: Test-to-requirement mapping file and JUnit adapter

**Feature Branch**: `specs/r8-1171-1182` (spec folder `specs/1174-mg-1174-test-to-requirement-mapping-file-and-junit`)

**Created**: 2026-12-11

**Status**: Draft (PARKED: starts after rc.2; never deleted or archived; specified now, not implemented before then)

**Input**: MG-1174 (allocated in 155f0642d from the engineering allocation draft alloc-eng.md; phase "Parked
documentation (starts after rc.2; never deleted or archived)"; wave 0-1; research table DV-04; predecessors MG-1171 and
MG-1173; research RP-228 fixes the Sphinx-Test-Reports pilot criteria first). Scope as drafted: "Versioned explicit
mapping file plus read-only JUnit/manifest adapter; no test registration or label changes; Sphinx-Test-Reports only if
its fixture pilot passes (Q1)". Acceptance as drafted: "adapter shows stale/missing results as such; planted unmapped
test and unknown requirement id reported". Sources: `docs/lab/engineering/backlog.md` DV-04 note 4 (stable test key is
configuration + CTest name + assertion id where one applies; the adapter works on a derived copy and keeps the original
XML bytes; unknown, duplicate or mismatched entries are rejected; a missing result shows as unavailable or stale, never
as a pass); steer.md 11.8.3 "Artifact-only test and build contract" and 11.10 Q1 and Q4 (read at 3294afcef); the
build-input reader row for `.github/workflows/windows-ci.yml` per-shard JUnit output (backlog Part A).

**Core rule**: the adapter only reads test results that product CI already produced. It never runs, builds, registers or
relabels a test, never changes CTest labels or properties, and never changes the original result files.

## Clarifications

### Session 2026-12-11

Autonomous run (lead brief): each answer is a documented reversible default; no blocking questions.

- Q: Where is the mapping file and what does one line look like? → A: `manual/trace/test-map.tsv`, first line
  `# version N`, then one line per test key: `configuration<TAB>CTest test name<TAB>assertion id or -<TAB>requirement
  ids separated by commas<TAB>note`. Requirement ids use the MG-1171 id form. The version number goes up by one in the
  same commit as any change to the column layout; ordinary line edits keep it.
- Q: How does the docs job get the result files of one exact run? → A: The run id is written by hand in
  `manual/trace/run.txt`. A separate, named `fetch-results` step of the docs CI job downloads only that run's JUnit and
  manifest artifacts from this repository's own CI into `build/docs-inputs/run-<id>/` (on the MG-1173 input
  allowlist). The build step itself never downloads. Locally an author passes a results folder with `--results DIR`.
- Q: When is a result "stale"? → A: When the run's revision is not the commit being built. The view shows both
  revisions and how many commits the run is behind; it never hides the age.
- Q: Which program reads the results, and with what limits? → A: A read-only `trace` step of the MG-1172 docs command
  (`python -I manual/_env/docs.py trace`). It refuses any result file over 50 MiB or with a document type or entity
  declaration, and copies what it keeps into `build/docs-inputs/derived/` before reading; originals are never opened
  for writing.
- Q: What does the pilot of Sphinx-Test-Reports use, and who judges it? → A: The planted fixtures of FR-009 plus one
  real result set; research's RP-228 criteria decide pass or fail, and the result is recorded in this feature's
  evidence and in RP-228.

## User Scenarios & Testing *(mandatory)*

The users are documentation authors who link requirements to the tests that verify them, reviewers who read the
manual's coverage view, and the engineering lead who must not see test registration change for documentation.

### User Story 1 - One plain file says which tests verify which requirements (Priority: P1)

An author adds one line to a versioned mapping file to say that a test (by its stable key) verifies one or more
requirement ids from the manual. The mapping file is the only place this link is written.

**Why this priority**: Owner answer Q4 ("A Mapping file"): an explicit file is safer than changing test registration
or trusting labels.

**Independent Test**: add one mapping line for an existing test and an existing requirement; the manual's coverage view
shows the link; no CMake or test file changes.

**Acceptance Scenarios**:

1. **Given** a mapping line from a stable test key to a requirement id, **When** the docs build runs, **Then** the
   requirement shows that test as a verifier.
2. **Given** a mapping line whose test key is absent from a configuration whose results in the chosen run are complete
   (every shard the manifest lists is present), **When** the adapter runs, **Then** it reports "unknown test key"
   naming the line.
3. **Given** a test in the chosen run's results that no mapping line names, **When** the adapter runs, **Then** it
   lists it as an "unmapped test" notice in the coverage summary (a notice, not a failure, since most tests are not
   mapped in the first waves).
4. **Given** a mapping line naming a requirement id that is not in the manual, **When** the adapter runs, **Then** it
   reports "unknown requirement id" naming the line and the id.
5. **Given** two lines that map the same test key to the same requirement, **When** the adapter runs, **Then** it
   reports the duplicate.

---

### User Story 2 - Test results show honestly, including missing and stale ones (Priority: P1)

The adapter reads the JUnit result files and manifest summaries of one exact, named product CI run, and shows for each
mapped test its result (passed, failed, skipped, disabled, retried, unknown) with the run's revision and configuration.
A mapped test with no result in that run shows as "unavailable"; a result from a revision older than the manual's
revision shows as "stale". Neither is ever shown as a pass.

**Why this priority**: The drafted acceptance; showing a missing result as green would be a false claim.

**Independent Test**: run the adapter on planted result files where one mapped test is missing and one comes from an
older revision; the view shows "unavailable" and "stale" for them.

**Acceptance Scenarios**:

1. **Given** a mapped test whose result is absent from the chosen run, **When** the adapter runs, **Then** the view
   shows "unavailable" for it.
2. **Given** a result recorded at a revision older than the manual's revision, **When** the adapter runs, **Then** the
   view shows "stale" with both revisions.
3. **Given** a result file whose revision, configuration or source does not match the run's manifest, **When** the
   adapter runs, **Then** it rejects that file and names the mismatch.
4. **Given** the original result files, **When** the adapter runs, **Then** their bytes are unchanged (it works on a
   derived copy only).

---

### User Story 3 - The test-report pilot decides whether to use the extra tool (Priority: P3)

Sphinx-Test-Reports is used only if its fixture pilot passes the criteria research fixes in RP-228; otherwise the
adapter's own plain output feeds the manual.

**Why this priority**: Owner answer Q1 ("pilot only if fixture-compatible"); the feature works without the tool.

**Independent Test**: run the pilot on the fixture set; record pass or fail against RP-228's criteria; the lock of
MG-1172 gains the tool only on pass.

**Acceptance Scenarios**:

1. **Given** RP-228's criteria and the fixture set, **When** the pilot runs, **Then** its result (pass or fail per
   criterion) is recorded in the feature's evidence.
2. **Given** a failed pilot, **When** the docs build runs, **Then** it uses only the adapter's own output and the lock
   does not contain the tool.

### Edge Cases

- A test that runs in several configurations or shards: the stable key includes the configuration, so each is its own
  key; two results for the same key in one run (duplicate shard case) are rejected.
- A test renamed in CTest: its old key becomes "unknown test key" and the mapping line must be updated by hand; nothing
  is renamed automatically.
- A result file with external entities or an oversized document: the adapter refuses it (bounded, safe reading).
- Result text that holds absolute paths, captured output or other machine detail: stripped from anything shown in the
  manual.
- No run named, or a run with no artifacts: the adapter shows every mapped test as "unavailable", adds a notice naming
  the reason, and the build still succeeds.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The repository MUST hold one versioned mapping file (`manual/trace/test-map.tsv`, `# version N` first
  line) whose lines each map one stable test key
  (configuration + CTest test name + assertion id where one applies) to one or more requirement ids.
- **FR-002**: The feature MUST NOT change any CTest registration, label or property, any CMake file or any test source.
- **FR-003**: The adapter (`docs.py trace`) MUST read only the JUnit result files and manifest summaries of one exact
  product CI run named by its run id in `manual/trace/run.txt`, fetched by the separate `fetch-results` step into
  `build/docs-inputs/run-<id>/` (or given locally with `--results DIR`); it MUST NOT run, build or schedule any test.
  `build/docs-inputs/` is on the MG-1173 input allowlist. `fetch-results` and MG-1172's wheel `fetch` are the only steps
  that download, both started on purpose; the `build` and `trace` steps never download.
- **FR-004**: The adapter MUST work on a derived copy and MUST leave the original result files byte-identical.
- **FR-005**: The adapter MUST report as findings: a mapping line with an unknown test key (absent from a
  configuration whose results in the run are complete), a mapping line with an unknown
  requirement id, a duplicate mapping line, two results for one key in one run, and a result file whose revision,
  configuration or source does not match its manifest. It MUST list every test in the run's results that no mapping
  line names as an "unmapped test" notice in the coverage summary, without failing.
- **FR-006**: For each mapped test the view MUST show one of passed, failed, skipped, disabled, retried, unknown,
  unavailable (no result because no run is named, the run has no artifacts, or the key's configuration or shard is
  missing from the run) or stale (the run's revision is not the commit being built; the view shows both
  revisions and how many commits behind), with the run's revision and
  configuration; unavailable and stale MUST never be shown as passed.
- **FR-007**: The adapter MUST refuse any result file over 50 MiB or with a document type or entity declaration, and MUST strip absolute paths and captured output from anything shown.
- **FR-008**: Sphinx-Test-Reports MUST be added to the MG-1172 lock only after its fixture pilot passes RP-228's
  criteria; the pilot result MUST be recorded either way. The pilot MUST itself use a pinned, hashed pilot lock
  (`manual/_env/pilot-lock.txt`, same rules as the MG-1172 lock) whose wheels only the explicit `fetch` step downloads.
- **FR-009**: The feature MUST ship 7 planted fixtures: an unknown test key, an unmapped test, an unknown requirement
  id, a duplicate mapping line, a missing result (missing shard), a stale result and a mismatched result file.
- **FR-010**: The adapter MUST run only in the docs environment and the docs CI job and MUST NOT write the ledgers or
  any product file.

### Key Entities

- **Stable test key**: configuration, CTest test name, assertion id (optional).
- **Mapping line**: test key, requirement ids, author note (optional).
- **Run record**: run id, revision, configuration, tool version, shard, attempt, exit status, artifact digest.
- **Test result**: test key, outcome, run record.
- **Adapter finding**: mapping file line or result file, kind, plain message.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Each of the 7 planted fixtures of FR-009 produces its own finding, notice or status (unknown key,
  unmapped-test notice, unknown id, duplicate, unavailable, stale, mismatch).
- **SC-002**: 0 mapped tests with no result or an older result are shown as passed.
- **SC-003**: 0 changes to CTest registration, labels, properties, CMake files or test sources in the feature's diff.
- **SC-004**: The original result files' digests are equal before and after the adapter runs.
- **SC-005**: The pilot result for Sphinx-Test-Reports is recorded against every RP-228 criterion.

## Assumptions

- The feature is parked: it starts only after rc.2 and the owner's unpark.
- MG-1171 (record types and ids) and MG-1173 (docs job and input allowlist) are in place first; RP-228's criteria are
  fixed before the pilot runs.
- Product CI already writes JUnit per shard (the Windows workflow does today); the adapter reuses those artifacts.
