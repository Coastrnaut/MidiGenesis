# Feature Specification: Harness conversion base (test helpers, oracle allow-list, assertion map and mutation tooling)

**Feature Branch**: `feat/mg-966-969-harness-base` (group HA; spec directory `specs/966-mg-966-harness-conversion-base`)

**Created**: 2026-12-07

**Status**: Draft

**Input**: User description: "MG-966 (Round 7 group HA): Harness conversion base: C++ test helpers, the oracle allow-list check and the assertion-map and mutation tooling. Adds tests/harness/ (helpers for running a program or script as a subprocess, planted run folders and canonical JSON comparison, no product headers), the CMake helper that declares a converted test's include and link allow-list, governance.r7_test_oracle_allowlist (T1, one planted violation), governance.r7_tests_no_holdout_names (planted holdout path fails), the assertion-map format and the cmake -P mutation-run driver (governance.r7_harness_mutation_driver) used by every harness group HA-HE. OK-line rule. An old Python harness is removed only in the same change that adds its C++ replacement with the proof. Predecessors MG-907, MG-905, MG-930..934. No provider calls, mg_core Qt-free, inputs D/S/P only, never the holdout. Keep T2 properties equal to main at implement time (chore C31)."

Plan of record: `docs/lab/engineering/rounds/round7/round7-plan.md`, acceptance item (h) and the MG-966 entry;
research acceptance: `docs/lab/paper/v2/equivalence-checklist.md` section 6 (T1, T2, T4, 6.5).

## Clarifications

### Session 2026-12-07

Autonomous run: each answer is a reversible lead default.

- Q: Where is a converted test's allow-list recorded so the governance check can read it without a build? → A: In the text of its CMake registration call; the check parses every registration call in tests/**/*.cmake and tests/**/CMakeLists.txt. No generated file is needed, so the check runs build-independently in the Release suite.
- Q: How does a mutation case invert a condition of the subject without editing product code? → A: Only through a planted input file or a test-only stand-in subject program named in the case file (for example a stand-in that prints one wrong value); the driver never edits tracked files, product or test sources.
- Q: Which includes are allowed without being listed? → A: Angle-bracket C++ standard library headers and OS headers (windows.h, unistd.h, sys/*, spawn.h and similar) by a fixed rule; every quoted include, every header under include/, src/ or third_party/, and every tests/ header outside the test's own folder, tests/harness/ and the two product-free support headers tests/support/mg_test_main.h and tests/support/mg_temp_dir.h must be on the list.
- Q: Does the canonical JSON comparison reuse the product JSON code? → A: No. tests/harness/ carries its own small test-only JSON reader and canonical writer, so tests of product JSON writers are not round trips through the product JSON code (T1).
- Q: Where do the per-group evidence files live? → A: In the converting feature's specs folder under `evidence/` (assertion map, mutation case file and log, property snapshots of main and of the branch), committed before the gate and never edited after it.

## User Scenarios & Testing *(mandatory)*

The "users" of this feature are the engineers and agents who convert Python test harnesses to C++/CTest in groups
HA-HE (MG-967..MG-982), and the research reviewer who checks each converted group at merge against section 6 of the
equivalence checklist.

### User Story 1 - A converted test cannot quietly check the product against itself (Priority: P1)

A converted test is an oracle for some product function (T1). The converting engineer registers it through one
project helper that names its subject (the product headers and libraries it checks), the headers it may include and
the libraries it may link. A governance check reads every registration and fails when a converted test includes or
links anything outside its list, and in particular when it includes the header of the function it checks.

**Why this priority**: oracle independence is the first acceptance condition of every harness group; without the
check, a conversion could pass by computing its expected values with the code under test.

**Independent Test**: run `governance.r7_test_oracle_allowlist` on the tree; it passes on the real registrations and
reports the planted test that includes its own subject header.

**Acceptance Scenarios**:

1. **Given** the converted-test registrations on the tree, **When** `governance.r7_test_oracle_allowlist` runs,
   **Then** every registered test's includes and link libraries are inside its declared lists and it prints
   `r7_test_oracle_allowlist: OK` with the number of tests checked.
2. **Given** the planted registration whose source includes the header of the function it checks, **When** the check
   runs its self-test, **Then** the planted case is reported as a violation naming the test, the file, the line and the
   header, and the check passes only because the planted violation was detected.
3. **Given** a planted registration that links a product library not on its link list, **When** the self-test runs,
   **Then** the violation is reported.
4. **Given** a registration without an allow-list (a converted test registered without the helper's list arguments),
   **When** the check runs, **Then** it fails naming the test.

---

### User Story 2 - A conversion proves it gives the same verdicts and still catches planted failures (Priority: P1)

For each converted file (T2), the engineer writes a one-to-one assertion map and a list of mutation cases (every
planted case plus one inverted condition per assertion group of the subject). A driver runs the old Python harness and
the new C++ test on each case, applies each one's own pass condition, logs both verdicts per case and fails unless
both fail on every mutation case and both pass on the unmutated inputs. A property comparison shows that the CTest
name, labels, RUN_SERIAL, timeout, working directory, skip condition and pass condition are unchanged against a
snapshot taken from main.

**Why this priority**: verdict equivalence is the second acceptance condition of every group, and the mutation log is
the evidence research checks mechanically at merge.

**Independent Test**: `governance.r7_harness_mutation_driver` runs the driver on planted stand-in old and new
commands and checks its log and verdicts.

**Acceptance Scenarios**:

1. **Given** a case file where old and new both fail every mutation case and both pass the baseline, **When** the
   driver runs, **Then** it writes one log line per case naming the case id and both verdicts, and ends with
   `mutation run: OK cases=<n>`.
2. **Given** a planted case where the new test passes while the old one fails, **When** the driver runs, **Then** it
   reports the mismatch naming the case and exits non-zero without printing OK.
3. **Given** a planted assertion map with one old assertion missing (fewer rows than the old assertion count) or a
   row naming a new assertion id that does not exist in the new source, **When** the map lint runs, **Then** it fails
   naming the row.
4. **Given** two property snapshots that differ in one property of one test (for example RUN_SERIAL or TIMEOUT), or
   in which a test name is missing, **When** the property comparison runs, **Then** it fails naming the test and the
   property; equal snapshots pass.

---

### User Story 3 - No converted test or fixture names the sealed holdout (Priority: P1)

Converted tests use dev, synthetic and planted inputs only (6.5). A governance check scans every converted test's
sources, CMake entries and fixture folders and the harness helpers for any reference to the sealed holdout folder or
its backup, and fails on a match.

**Why this priority**: custody of the holdout is a hard rule of Round 6 and Round 7; a converted test that names it
could read it on some machine.

**Independent Test**: `governance.r7_tests_no_holdout_names` passes on the tree and reports a planted fixture that
names the holdout path.

**Acceptance Scenarios**:

1. **Given** the converted tests on the tree, **When** the check runs, **Then** it prints
   `r7_tests_no_holdout_names: OK` with the number of files scanned.
2. **Given** a planted fixture text that names the holdout folder, and another that names the backup folder, **When**
   the self-test runs, **Then** both are reported; the check never opens, lists or hashes the holdout folder itself.

---

### User Story 4 - Converted tests share small, product-free helpers and never pass silently (Priority: P2)

Converted C++ tests need to start a program or a retained Python script as a subprocess (T4) with arguments,
environment and a timeout, capture its exit code, standard output and standard error, build a planted run folder from
files, and compare JSON documents canonically. The helpers live in tests/harness/, include no product header and link
no product library, so using them never breaks T1. A shared report function prints the `<name>: OK` line only when no
assertion failed (the OK-line rule).

**Why this priority**: every later group uses the helpers; without them each group would write its own subprocess and
JSON code.

**Independent Test**: the helpers' own self-test (`core.r7_harness_helpers`) runs a stand-in child program and
compares planted JSON, including a planted failing assertion that must suppress the OK line.

**Acceptance Scenarios**:

1. **Given** a stand-in child program, **When** the subprocess helper runs it with arguments, an environment entry
   and a timeout, **Then** the exit code, standard output and standard error are returned exactly; a child that runs
   past the timeout is stopped and reported as timed out; a program that cannot start is reported as a start failure.
2. **Given** two JSON documents that differ only in key order and whitespace, **When** compared canonically, **Then**
   they are equal; a changed value, a changed number spelling or a missing key is reported with its JSON path.
3. **Given** a test run with one failed assertion, **When** the report function ends the run, **Then** it prints the
   failure lines, never prints `<name>: OK`, and returns a non-zero exit code.

### Edge Cases

- A converted test with no product subject at all (for example a pure source scan): it still declares its lists; an
  empty subject list is allowed but the include and link lists are still enforced.
- A converted cmake -P script test: it has no compiler includes; its allow-list names the CMake modules it may
  `include()` and the programs it runs come from its CMake entry; the check reads its `include()` calls.
- A header reached through a test-local helper header: the check follows quoted includes inside the test's own folder
  and tests/harness/, so a subject header included indirectly through a local helper is still a violation.
- A retained Python script run as a subprocess (T4): the script path is an argument from the CMake entry, not an
  include; the allow-list does not apply to it, and the T4 rule is recorded per converted file in its group's spec.
- A test that is skipped (honesty reason, for example a missing executable): the property comparison includes the skip
  condition (SKIP_RETURN_CODE or SKIP_REGULAR_EXPRESSION); the CMake guard around the old and the new registration (for example
  `if(Python3_EXECUTABLE)`) is recorded in the assertion-map header and checked by the map lint, so a skip cannot become
  a pass.
- The mutation driver started on a case whose command cannot run (missing old harness after removal): it reports
  `not_run` for that side and fails; removal happens only in the same change after the run is logged.
- A chore (C31) changes RUN_SERIAL or a timeout on main while a group is open: the snapshot is retaken from main after
  the group's last `git merge main`, so T2 compares against current main.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The project MUST provide one CMake registration helper for converted tests that takes the test name, its
  sources or script, its subject headers and libraries, its allowed include list and its allowed link list, and
  records them in the text of the registration call, so a source-level check reads them from tests/**/*.cmake and
  tests/**/CMakeLists.txt without a build.
- **FR-002**: `governance.r7_test_oracle_allowlist` MUST check every converted-test registration: each quoted or angle
  include in the test's sources and its local helper headers is on the allowed include list (angle-bracket C++
  standard library and OS headers allowed by a fixed rule; every quoted include and every header under include/, src/,
  third_party/ or another tests/ folder must be listed, except tests/harness/ and the product-free support headers
  tests/support/mg_test_main.h and mg_temp_dir.h, which the check verifies are product-free), no subject header is included directly or through a local helper, no product symbol (a name qualified with the
  product namespace, or a block opening that namespace) is used unless a header of that area is on the include list (a
  hand-written prototype cannot reach product code through the shared test runner), and every linked library is on the
  allowed link list. A registration without lists MUST fail.
- **FR-003**: The allow-list check MUST carry planted self-test cases: a test that includes the header of the function
  it checks (required by the plan), a test that links an unlisted product library, a subject header reached
  through a local helper, and a registration without lists; each MUST be reported, and the check MUST fail if any planted case is not reported.
- **FR-004**: tests/harness/ MUST provide C++ helpers for: running a program or script as a subprocess (arguments,
  added environment entries, working directory, timeout; returns exit code, standard output and standard error;
  distinguishes timed out and start failure; retries a Windows start failure that printed nothing, at most 3 starts,
  as the existing journeys runner does), an interactive session with a child kept running (write a line to its open
  stdin, read one stdout line with a timeout, close stdin, wait for exit with a timeout, stop it on scope exit; needed
  by the MCP stdio checks of MG-968 and the lock holder of MG-967), building a planted run folder from listed files, sha256 of a file, canonical
  JSON comparison reporting the first differing JSON path (with its own test-only JSON reader, never the product JSON
  code), and a report function that prints the OK line only on zero
  failures.
- **FR-005**: The tests/harness/ helpers MUST include no product header (nothing under include/midigenesis/ or src/)
  and link no product library; the allow-list check MUST treat tests/harness/ as always allowed and MUST itself verify
  that tests/harness/ includes no product header. The planted inputs under tests/harness/planted/ include subject
  headers on purpose; they are left out of this scan and of the real registration scan and are read only by the
  self-tests.
- **FR-006**: The project MUST define the assertion-map format (one row per old assertion: old file, old line, old
  assertion message or condition, new file, new assertion id, kind exact/equivalent) and a map lint that fails when the
  row count is below the declared old assertion count, when the header lacks the `guard:` line naming the old and new
  CMake guard, when an old line or message is listed twice, or when a new
  assertion id is not found in the new source. Each row also names its assertion group: the old assertions that check
  one behaviour of the subject (one section of the map, named by the converting group); the mutation case file has at
  least one inverted-condition case per group.
- **FR-007**: The project MUST provide a cmake -P mutation-run driver that reads a case file (case id, kind baseline or
  mutation, old command, new command, each side's pass condition: exit code plus optional pass and fail patterns),
  runs both sides per case (a mutation is a planted input or a test-only stand-in subject named in the case
  file; the driver never edits tracked files), writes one log line per case naming the case id and both verdicts (pass, fail, not_run),
  and succeeds only when both sides pass every baseline case and both fail every mutation case.
- **FR-008**: The project MUST provide a property snapshot and comparison for CTest entries: a snapshot of the listed
  tests' name, labels, RUN_SERIAL, TIMEOUT, WORKING_DIRECTORY, PASS_REGULAR_EXPRESSION, FAIL_REGULAR_EXPRESSION,
  SKIP_RETURN_CODE, SKIP_REGULAR_EXPRESSION, WILL_FAIL, DEPENDS, FIXTURES_* , PROCESSORS and ENVIRONMENT keys, taken
  from a configured tree; and a comparison that fails naming the test and property on any difference or a missing
  name, except for the command line itself and environment values that name build paths.
- **FR-009**: `governance.r7_harness_mutation_driver` MUST run the driver, the map lint and the property comparison on
  planted inputs: an all-fail mutation set and passing baseline (pass), a case where new passes and old fails (fail
  detected), a map with a missing row and one with an unknown id (fail detected), and a snapshot pair with one changed
  property and one missing name (fail detected).
- **FR-010**: `governance.r7_tests_no_holdout_names` MUST scan every converted test's registered sources and scripts,
  its CMake file, the fixture folders named in its registration and tests/harness/, and fail on any reference to the
  holdout folder name or the holdout backup folder name; its planted self-test MUST include one of each, written at run time into its work folder from
  string pieces so that no committed file of this feature names either folder; it MUST NOT open, list or hash anything
  under out/.
- **FR-011**: Every verdict-producing CTest added by this feature MUST pass only on an OK line printed after a
  successful verdict (PASS_REGULAR_EXPRESSION on the OK line) or use FAIL_REGULAR_EXPRESSION, and MUST have a planted
  failing case that proves it does not pass silently.
- **FR-012**: The feature MUST document, in the conversion guide for groups HA-HE (quickstart), the rules every
  conversion follows: register through the helper; expected values only from hand-written constants, sha256-pinned
  fixtures or an independent reference outside the product (for example `theory_reference/`, the Python stats parity
  oracle, or a test-only implementation such as the workspace SQLite reader of MG-967); no round trip through the code under test; T2 property and
  assertion-map evidence; T4 subprocess rule; remove the old Python harness only in the same change that adds the
  replacement with its mutation log; inputs D, S and P only.
- **FR-013**: The feature MUST NOT convert or remove any existing Python harness itself; conversions belong to
  MG-967..MG-982.
- **FR-014**: Nothing in this feature MAY make a provider call or network connection, link Qt into mg_core, or read
  registered evaluation inputs, out/r6-holdout or its backup.

### Key Entities

- **Converted-test registration**: name, sources or script, subject headers and libraries, allowed includes,
  allowed links, fixture folders; written by the CMake helper and read by the governance checks.
- **Assertion map**: per converted file, the declared old assertion count and one row per old assertion.
- **Mutation case file and log**: cases with kind, old and new commands and pass conditions; the log has one line per
  case with both verdicts and a final summary line.
- **Property snapshot**: per listed test, the T2 properties; one taken from main, one from the branch.
- **Group evidence folder**: `specs/<feature>/evidence/` of each converting feature with its assertion maps, mutation
  case files and logs and property snapshots; committed before the gate.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: `ctest --preset windows-msvc-release -R "^(governance\.r7_test_oracle_allowlist|governance\.r7_tests_no_holdout_names|governance\.r7_harness_mutation_driver)$"`
  passes, and `core.r7_harness_helpers` passes.
- **SC-002**: 100% of the planted cases are detected: 4 allow-list plantings, 2 holdout-name plantings, 1 driver
  mismatch, 2 map defects and 2 property defects; removing any one planting's detection makes its check fail.
- **SC-003**: The mutation driver log has exactly one line per case with both verdicts, so research can compare it
  mechanically without reading the test sources.
- **SC-004**: tests/harness/ contains zero includes of product headers and links zero product libraries.
- **SC-005**: No existing CTest name, property or verdict changes on main through this feature (the property
  comparison of the full test list before and after shows no difference except the added tests).
- **SC-006**: A converting engineer can register a converted test, write its assertion map and mutation case file and
  run the driver using only the conversion guide.

## Assumptions

- The governance checks are build-independent cmake -P scripts in the Release suite (`LABELS governance`), like
  `governance.r7_generator_independence`; the helper self-test is a Qt-free C++ program on the mg_core_tests runner.
- MG-966 converts no harness (FR-013); the plan entry's conversion boilerplate applies to the groups that use it.
- The predecessors (MG-905, MG-907, MG-930..MG-934) gate recording, not the work: nothing in this feature calls their
  code. All tasks can be specified and implemented before M1 lands; the pass record waits for them.
- T2 property snapshots are taken from main after the group's last `git merge main`, so chore C31's re-tuning of
  RUN_SERIAL, timeouts and splits is the baseline (coordination with C31).
- Python remains available at test time for the old side of the mutation run until the old harness is removed.
