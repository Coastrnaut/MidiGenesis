# Feature Specification: Test census from the CTest json-v1 listing (`mg_repo_check test-census`)

**Feature Branch**: `round8/mg-1005-1010-census` (group G2; spec folder `specs/1005-mg-1005-mg-repo-check-test-census`)

**Created**: 2026-12-09

**Status**: Draft

**Input**: MG-1005 (Round 8, handle F05-a, group G2, wave 1). Round 8 plan entry in
`docs/lab/engineering/rounds/round8/round8-plan.md`; master plan `round8-master-plan.md` §4.2 (what to count), §4.3
(OD-R8-10/15 every-test audit record), §6 R8F05 and acceptance R8F05-AC02 and R8F05-AC05, §12.1(5) (census tool).
Planning note `F05-whole-repo-census.md` on `round8/plan-g1-census` (folded in here; not copied to permanent docs).

## Clarifications

### Session 2026-12-09

Autonomous run: each answer is a documented reversible default (no blocking questions).

- Q: Which columns make up a row's fingerprint, so that a re-run with new timings does not drop a valid sign-off?
  → A: The fact columns that describe what the test is and how it runs: name, config, platform, registration,
  command, runner, labels and every property column, environment and named files, Python use. Revision, timing
  columns, family size, needs_review and the review columns are excluded. A timing change alone never drops sign-off.
- Q: How does the census learn each listing's configuration, platform and the input revision? → A: From arguments:
  `--list <config>=<platform>=<file>` (repeatable; platform `windows`, `linux` or `macos`) and one `--revision
  <sha>` per run; the CMake driver passes `git rev-parse HEAD`. A missing revision is an input error (exit 2).
- Q: Which directory names does the inventory exclude before descent? → A: A fixed list: `.git`, `.claude`, `build`,
  `node_modules`, any directory whose name starts with `r6-holdout` (covers `out/r6-holdout` and copies), and the
  whole `out` directory at the checkout root (it holds paid-run outputs). The list is in the scope log header; roots
  must be relative and inside the checkout.
- Q: Where does the census write, and does it ever write into the repository? → A: Only into `--out <dir>` (required
  for a census run): `census.tsv`, `summary.txt`, `scope.log`. The CTest registration writes under the build tree.
  Committing a reviewed census copy is a later lead step, not this tool.
- Q: What makes a row "critical" for the second-reviewer rule? → A: A non-empty `safety_group` review column carried
  over from the previous census (set by a reviewer). The tool never infers criticality from names.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - One census row per registered test and configuration (Priority: P1)

The lead, F24 (test taxonomy) and F27 (tiers and selection) need one reproducible inventory of every registered CTest
test, per configuration, taken only from what CTest itself reports with `ctest --show-only=json-v1` (no test is run).
Each row carries the facts a reviewer needs for the OD-R8-10/15 every-test audit: name, configuration, platform,
input revision, registration file:line chain, command (or `unresolved` when CTest did not resolve it), labels, serial,
processors, timeout, resource locks, fixtures, dependencies, pass/fail/skip rules, disabled and will-fail flags, the
runner program, files the command or environment names, Python use, and a timing value with its kind and source (or
`unknown`). The review columns (cases, assertions, subject, consumers, safety/mutation group, disposition,
replacement, trigger, last proof, reviewer 1, reviewer 2, reason) are present and empty: the tool never fills them.

**Why this priority**: R8F05 is the entry of every later test move, tier and retirement (§4.3: no relabel, no
membership change without the every-test audit). Without one pinned denominator the later counts cannot be compared.

**Independent Test**: run `mg_repo_check test-census` on hand-written json-v1 listings with a known number of tests
and compare row count, row keys and the summary digest with hand-computed values.

**Acceptance Scenarios**:

1. **Given** a listing of N tests for configuration `windows-msvc-release`, **When** the census runs, **Then** the
   output table has exactly N data rows for that configuration, one per test, and the summary prints
   `registrations=N` for it.
2. **Given** two listings (Release and Debug) where one test exists only in Debug, **When** the census runs, **Then**
   the Debug-only test has one row (Debug) and the summary lists it under `only-in` for Debug.
3. **Given** a listing entry without a `command` (unbuilt tree), **When** the census runs, **Then** its row keeps all
   other facts and shows `unresolved` in the command column, and the summary counts it under `command-unresolved`;
   the row is never dropped.
4. **Given** the same inputs twice, **When** the census runs twice, **Then** both outputs are byte-identical.

---

### User Story 2 - Registrations, cases and assertions are counted apart (Priority: P1)

R8F05-AC02: a parameterized registration that runs many cases, or one case with several assertions, must not be
reported as "one test per assertion". The census counts registrations (listing entries) only. It groups registrations
that run the same program into a runner family so parameterized families are visible. Cases and assertions are
unknown until a reviewer supplies them in the review columns; the summary reports them as `unknown` (with the count of
rows that carry a reviewed number), never as equal to the registration count.

**Why this priority**: the plan's denominator (2,007 Release registrations at the candidate) is a registration count;
claiming it as an assertion or case count would mislead every later reduction claim.

**Independent Test**: a planted listing with one program registered four times with different arguments, plus a
previous census in which a reviewer recorded cases and assertions for some rows.

**Acceptance Scenarios**:

1. **Given** four registrations that run the same program with different arguments, **When** the census runs,
   **Then** the summary reports `registrations=4`, one runner family of size 4, and `cases=unknown assertions=unknown`.
2. **Given** a previous census where a reviewer recorded `cases=3 assertions=7` for one row whose facts did not
   change, **When** the census runs with it, **Then** the reviewed values carry over to that row and the summary
   reports `cases-reviewed=1` rows, not a total pretending to cover all rows.
3. **Given** a listing with the same test name twice in one configuration, **When** the census runs, **Then** it
   refuses with exit 1 and `duplicate test name '<name>' in <config>`.
4. **Given** a test whose LABELS list one label twice, **When** the census runs, **Then** it reports
   `duplicate label '<label>' on '<name>'` as a defect (exit 1).

---

### User Story 3 - Re-review keeps sign-off honest (Priority: P2)

When the census is re-taken after merges (OD-R8-15: added, removed and renamed registrations are reported against the
pinned inventory), a row whose facts changed must lose its sign-off and be marked for review, so a stale reviewer
name never covers a changed test. Q-R8-2: rows that are changed, critical or uncertain need a research second
reviewer; the tool marks them `needs-review` and never self-certifies.

**Why this priority**: the census is reviewed by people; the tool must make it impossible for an old sign-off to
cover new facts.

**Independent Test**: previous census with signed rows, new listings where one row's fingerprint changed, one test
was added and one removed.

**Acceptance Scenarios**:

1. **Given** a previous signed row whose fingerprint changed, **When** the census runs with `--previous`, **Then** the
   new row has empty reviewer columns, `needs-review=changed`, and the summary lists the name under `changed`.
2. **Given** a previous row whose fingerprint did not change, **When** the census runs, **Then** its review columns
   carry over unchanged and it is not marked changed.
3. **Given** a test absent from the previous census, **When** the census runs, **Then** it is listed under `added`
   with `needs-review=added`; a previous name absent now is listed under `removed`.
4. **Given** a previous row with a disposition but no reviewer 1, or a changed/critical/uncertain row with reviewer 1
   but no reviewer 2, **When** the census runs, **Then** it reports a defect (`disposition without reviewer`,
   `second reviewer required`) and exits 1.
5. **Given** a row whose timing or command is unknown, **When** the census runs, **Then** it is marked
   `needs-review=uncertain`.

---

### User Story 4 - Restricted paths: bounded inventory of registration files (Priority: P2)

R8F05-AC05: the census may inventory registration files (CMakeLists.txt and *.cmake) under named roots inside the
checkout to find registration files that no listing row points at. The walk is bounded: roots must lie inside the
checkout (no `..`, no absolute root outside it), the walk never follows a symbolic link, junction or other reparse
point, never descends into `out/r6-holdout` (excluded by name before descent, as is every name on the fixed
exclusion list), and a directory it cannot open is recorded as `inaccessible` without any further attempt to read
it. Every decision is written to a scope log.

**Why this priority**: the census runs on a machine that holds a sealed holdout and paid-run outputs; one careless
recursive walk would break the custody rules.

**Independent Test**: a fixture tree with a registration file, an excluded `out/r6-holdout` folder, a symlink to a
sibling directory outside the root and a root argument with `..`.

**Acceptance Scenarios**:

1. **Given** a root `tests` holding a registration file not named by any backtrace, **When** the inventory runs,
   **Then** the summary lists it under `unreferenced-registration-files`.
2. **Given** a root containing `out/r6-holdout/`, **When** the inventory runs, **Then** the scope log records
   `excluded out/r6-holdout (name)` and no path below it appears anywhere in the output.
3. **Given** a directory symlink (or junction) inside a root that points to a sibling outside the checkout, **When**
   the inventory runs, **Then** the scope log records `not-followed <path> (link)` and nothing below it is listed.
4. **Given** a root argument `../other` or an absolute path outside the checkout, **When** the census runs, **Then**
   it exits 2 with `root outside the checkout`.
5. **Given** a directory that cannot be opened, **When** the inventory runs, **Then** the scope log records
   `inaccessible <path>` and the run continues without reading inside it.

---

### User Story 5 - One shared CTest listing reader (Priority: P3)

Two existing checks (`windows-only-labels`, `test-honesty`) each carry their own copy of the json-v1 reader and
argument helper. The census adds a third consumer, so the reader moves to one shared helper and both checks switch
to it with their self-tests and verdicts unchanged.

**Why this priority**: removes duplication before it grows; lower priority because it changes no verdict.

**Independent Test**: the two existing checks' self-tests and current-tree runs give the same results before and
after the switch.

**Acceptance Scenarios**:

1. **Given** the switch to the shared reader, **When** `windows-only-labels --self-test` and `test-honesty
   --self-test` run, **Then** every planted case gives the same verdict as before.
2. **Given** the configured build, **When** `governance.r7_windows_only_labels` and `governance.r6_test_honesty` run,
   **Then** they pass as before.

### Edge Cases

- A listing file that is not json-v1 (no `tests` array, wrong `kind`) is an input error (exit 2), not an empty census.
- A run without `--revision`, a `--list` value without both `=` separators, or an unknown platform is refused
  (exit 2): one census, one input revision.
- A timing file of unknown format: the timing kind is `unknown`; a test absent from a timing file gets `unknown`, never
  zero.
- A backtrace index out of range in the listing: the registration column shows `unresolved-backtrace` and the row is
  marked uncertain.
- Property values that are lists (LABELS, FIXTURES_REQUIRED, DEPENDS, RESOURCE_LOCK) are joined with `;` after
  escaping; tabs and newlines in any value are escaped so one row stays one line.
- Paths in the output are made root-relative (`<src>`, `<build>` placeholders) so home and checkout paths do not leak.
- A previous census with an unknown header is refused (exit 2) rather than silently mis-aligned.
- Empty listing (zero tests) for a configuration is allowed and reported as `registrations=0`.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The census MUST read one or more CTest json-v1 listings given as `--list <config>=<platform>=<file>`
  with one `--revision <sha>` per run, and MUST start no process (listings are produced by a separate CMake driver).
  It writes only into `--out <dir>` (`census.tsv`, `summary.txt`, `scope.log`).
- **FR-002**: The census MUST write one tab-separated row per test and configuration with the fixed column set of the
  Key Entities section, in a stable order (configuration, then test name), with a header line naming the schema
  `mg.test_census/1`.
- **FR-003**: Each row MUST carry the registration chain (file:line, innermost first) resolved from the listing's
  backtrace graph, with file paths root-relative. "Files named" are the command arguments and ENVIRONMENT values (a
  `-DNAME=value` or `NAME=value` token is split at the first `=`) that begin with the source root or the build root;
  they are listed root-relative, in listing order, without checking that they exist.
- **FR-004**: A test without a resolved command MUST appear with `unresolved` in the command column and be counted in
  the summary; no listing entry may be dropped.
- **FR-005**: The census MUST derive a runner program key (script after `-P` for CMake, first non-option argument for
  Python, else the executable file name without `.exe`; for the runner hosts `mg_core_tests`, `mg_qt_tests` and
  `mg_studio_tests` the key is the host plus its first argument, the hosted program) and group registrations of one
  configuration with the same key into a runner family.
- **FR-006**: The census MUST mark Python use when the command or environment names a Python interpreter or a `.py`
  file.
- **FR-007**: Given timing files, the census MUST read per-test times from a CTest `LastTest.log` (kind
  `single-run`) or `CTestCostData.txt` (kind `running-average`) and record value, kind and source file per row;
  otherwise the timing is `unknown`.
- **FR-008**: The summary MUST report per configuration: registrations, runner families (count and largest), cases and
  assertions as `unknown` plus the number of rows with reviewed numbers, command-unresolved, only-in names, and a
  sha256 digest of the sorted `config<TAB>name` keys of that configuration (one key per line, LF).
- **FR-009**: The census MUST report a duplicate test name within one configuration and a duplicate label on one test
  as defects (exit 1); the table, summary and scope log are still written so reviewers see the rows.
- **FR-010**: With `--previous`, review columns MUST carry over only to rows whose fingerprint (sha256 of the fact
  columns named in Clarifications; timing, revision and review columns excluded) is unchanged; changed rows lose reviewer columns and are marked `needs-review=changed`; added and
  removed names MUST be listed, computed only for configurations present in the current run (a previous
  configuration not listed now is reported as `not-compared <config>`, never as all removed). A removed and an added
  name of one configuration with the same resolved command (name-independent arguments equal) are listed as
  `renamed-candidate <old> -> <new>`; both rows stay `added`/`removed` until a reviewer maps them.
- **FR-011**: The census MUST mark rows `needs-review` as `changed`, `added`, `uncertain` (unresolved command,
  unresolved backtrace, or a test absent from a timing file given for its configuration; with no timing file for a
  configuration the timing kind is `not-given` and does not by itself make a row uncertain) or `critical` (a reviewer-set safety/mutation group); it MUST report a defect when a row has
  a disposition without reviewer 1, or is changed/critical/uncertain with a disposition but no reviewer 2. It MUST
  never write a reviewer name itself.
- **FR-012**: With `--inventory-root <rel>` (repeatable), the census MUST walk only those roots inside the checkout,
  never follow links or reparse points, never descend into the excluded names (Clarifications: `.git`, `.claude`,
  `build`, `node_modules`, `r6-holdout*`, root `out`; ASCII case-insensitive), treat a root that is itself a link or
  junction as `not-followed` and walk nothing below it, record
  inaccessible directories without reading them, and write every exclusion, non-followed link and inaccessible path
  to the scope log.
- **FR-013**: A root outside the checkout (absolute elsewhere or containing `..`) MUST be refused with exit 2.
- **FR-014**: `windows-only-labels` and `test-honesty` MUST use the shared listing reader and keep their verdicts and
  self-test results.
- **FR-015**: The census MUST have planted self-test cases for every refusal and marking above, runnable with
  `--self-test`, and a CTest registration that runs the self-test plus one census of the configured build's own
  listing (listing written by the driver, no test executed).
- **FR-016**: Output MUST be deterministic: same inputs give byte-identical table, summary and scope log. Rows are
  sorted by configuration then name (byte order); list values keep the listing's order; every summary name list and
  the scope log entries are sorted (byte order).
- **FR-017**: No output may contain the source root, build root or user home path: they are replaced by `<src>`,
  `<build>` and `<home>` (backslashes normalised to `/`, ASCII case-insensitive prefix match).

### Key Entities

- **Listing**: one `ctest --show-only=json-v1` output with configuration name, platform and input revision.
- **Census row** (schema `mg.test_census/1`, columns in order): revision, config, platform, name, registration,
  command, runner, family_size, labels, run_serial, processors, timeout, resource_lock, fixtures_setup,
  fixtures_required, fixtures_cleanup, depends, pass_regex, fail_regex, skip_regex, skip_return_code, disabled,
  will_fail, working_directory, skip_reason, other_properties, environment_files, files_named, python, timing_s, timing_kind, timing_source, fingerprint, needs_review,
  cases, assertions, subject, consumers, safety_group, disposition, replacement, trigger, last_proof, reviewer_1,
  reviewer_2, reason.
- **Summary**: per-configuration counts, families, unknowns, only-in names, added/removed/changed names and digest.
- **Scope log**: one line per inventory decision (root, excluded, not-followed, inaccessible, file).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the configured build's own Release listing, the census row count equals the listing's test count
  (no row dropped), and two runs give byte-identical outputs.
- **SC-002**: 100% of the planted cases (duplicate name, duplicate label, unresolved command, config-only test,
  parameterized family, changed fingerprint drops sign-off, added/removed, missing second reviewer, outside root,
  holdout excluded, link not followed, inaccessible recorded) give the expected verdict.
- **SC-003**: No output of any run contains a path below `out/r6-holdout` or outside the checkout root.
- **SC-004**: The census never reports a case or assertion total that was not supplied by a reviewer.
- **SC-005**: The two existing listing checks keep 100% of their self-test verdicts after switching to the shared
  reader.

## Assumptions

- Core, Linux and macOS listings come later from the gate's core-configure step or CI artifacts (planning note Q2,
  Q3); this feature only needs to accept any listing given to it and tags each with its configuration.
- The committed, reviewed census copy and the gitignored raw output location (§12.1(5),
  `.autonomy/evidence/round8/census/`) are decided at census time by the lead; this feature writes wherever
  `--out` points and commits no census data.
- The CMake file-API codemodel (runner program to sources) is optional and may be added by MG-1006's dependency graph;
  this feature records the runner key only.
- Unlisted properties (any property without its own column, e.g. ENVIRONMENT_MODIFICATION) go to `other_properties`
  as `NAME=value` pairs, so no listed fact is dropped.
- Timing files are read as found; this feature takes no timing sample (paid window rule: no timing measurements until
  Sat Dec 12 23:59 EST).
- Sign-off happens later under Q-R8-2 by people; this feature only provides columns and markings.
