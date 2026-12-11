# Feature Specification: Sanitizer runs, exact-candidate platform matrix, dependency review and walkthrough record

**Feature Branch**: `specs/r8-next` (spec folder `specs/1094-mg-1094-sanitizers-platform-matrix-review`)

**Created**: 2026-12-11

**Status**: Draft

**Input**: MG-1094 (Round 8, handle F40-C, acceptance R8F40-AC05 and AC06; start X06). Allocation row: "sanitizers
(option and CI jobs by F27 request), platform matrix, dependency/license rerun, beginner walkthrough". Predecessors
MG-1093 (path rules), MG-1011 (CI signal), MG-1084 (no-Python closure), MG-1078 (no-send boundary), MG-1091 (DAW
host matrix). Owned: sanitizer suppressions file and the F40 report; the sanitizer CMake option and CI jobs are F27
files written on F40's request (shared-file order S3: MG-1011 -> MG-1012 -> MG-1014 -> MG-1094). Planning note
`docs/lab/engineering/rounds/round8/planning/F40-reliability-recovery-security.md` §3 items 3-5.

Measured on `2aff5be49` (read-only): no `-fsanitize` or `/fsanitize` anywhere in `CMakeLists.txt`, `cmake/` or the
workflows; `linux-ci` runs GCC with Qt 6.8 on ubuntu-latest, `macos-ci` AppleClang, `windows-ci` MSVC; 19 tests carry
the `windows_only` label with a skip reason; dependency checks exist (`governance.sbom`, `governance.qt_attribution`,
`governance.distribution`); walkthrough checks exist (`governance.owner_walkthrough` and its negative,
`docs.r6_operator_desktop_walkthrough`).

## Clarifications

### Session 2026-12-11

Autonomous run (lead brief): each answer is a documented reversible default; no blocking questions.

- Q: What is the build option and its values? → A: `MIDIGENESIS_SANITIZE` with values empty (default), `address`
  (AddressSanitizer plus UndefinedBehaviorSanitizer; on MSVC AddressSanitizer only) and `thread`; configure refuses a
  non-empty value with a Release configuration or a gate preset.
- Q: Which tests are "representative"? → A: The tests carrying the CTest label `sanitize`: MG-1092's reliability tests,
  MG-1093's path tests, the MGL and SMF parser fuzz and malformed-input tests, the core generator determinism tests and
  the workspace concurrency test; the list is committed as `tests/reliability/sanitize_set.txt` and a check fails when
  a listed test is missing or unlabeled.
- Q: Where do the sanitizer report, the matrix and the review record live? → A: Engineering-owned release records
  under `docs/lab/engineering/release/r8-candidate/` (`sanitizers.tsv`, `platform-matrix.tsv`, `review.md`), checked by
  `mg_repo_check candidate-matrix` registered as `governance.r8_candidate_matrix` with a planted self-test
  `governance.r8_candidate_matrix_selftest`.
- Q: When do the sanitizer CI jobs run? → A: On manual dispatch and on the candidate commit only (not every push), so
  normal CI time is unchanged; the Windows MSVC job is manual only.
- Q: Which Linux Clang configuration is used? → A: The existing `linux-clang-debug` preset with `MIDIGENESIS_SANITIZE`
  set by the job; GCC uses the `linux-gcc` Debug configuration the same way.

## User Scenarios & Testing *(mandatory)*

The users are the owner deciding whether a candidate is ready, engineers who need memory and threading errors found
early, and reviewers who need the platform and licence claims to match what was actually run.

### User Story 1 - Sanitizer runs with an honest scope (Priority: P1)

A reviewer sees, for each sanitizer and platform, whether representative parser, generator and workspace stress
tests ran under it, were not supported, or were not run, with logs; any finding is a defect, and any suppression has a
written reason.

**Why this priority**: R8F40-AC05; memory and race errors are the defects normal tests miss.

**Independent Test**: the sanitizer report lists every sanitizer x platform cell with a state and a log reference;
a planted use-after-free in a test-only target makes the AddressSanitizer job fail.

**Acceptance Scenarios**:

1. **Given** the opt-in sanitizer build on Linux (GCC and Clang, Debug), **When** the representative tests run under
   AddressSanitizer with UndefinedBehaviorSanitizer, **Then** they pass with 0 findings and the log is kept.
2. **Given** the workspace concurrency test, **When** it runs under ThreadSanitizer, **Then** it passes with 0 data
   races, or the cell says "not supported" with the reason.
3. **Given** MSVC AddressSanitizer with Qt, **When** the manual Windows job is tried, **Then** the cell is "run" with
   its log or "not supported" with the observed error; it never says passed without a log.
4. **Given** a planted defect in a test-only target, **When** the sanitizer job runs, **Then** the sanitizer reports and
   names the defect, and the job fails only if the defect goes unreported.
5. **Given** a suppression entry with no reason, **When** the suppression check runs, **Then** it fails.

---

### User Story 2 - Exact candidate on every declared toolchain (Priority: P1)

For one candidate commit, the matrix records build and required-test results on Windows MSVC, Linux GCC, Linux Clang
and macOS AppleClang, with runtime information, declared platform differences, and no claim of identical output
across hosts beyond what the contract states.

**Why this priority**: R8F40-AC06; a candidate is ready only if each declared platform was built from the same commit.

**Independent Test**: the matrix file names one commit for every row, and the check rejects a row from another commit
or a byte-identity claim the contract does not make.

**Acceptance Scenarios**:

1. **Given** a candidate commit, **When** the matrix is filled, **Then** every row (toolchain) names that commit, the
   build result, the required-test result with counts, and runtime info (compiler version, Qt version, C runtime,
   OS).
2. **Given** a row from a different commit, **When** the matrix check runs, **Then** it fails and names the row.
3. **Given** a test skipped on a platform, **When** the matrix is read, **Then** the skip is in the declared
   difference list with its reason, or the check fails.

---

### User Story 3 - Dependency, licence and walkthrough record on the candidate (Priority: P2)

The existing dependency and licence checks are rerun on the candidate and their results recorded; the beginner
walkthrough is recorded as "observed" (with who and when, someone other than the author) or "not evaluated".

**Why this priority**: the F40 exit names both; an unrun review must not read as passed.

**Independent Test**: the review record names the candidate commit and the result of each check; the walkthrough line
is one of the two allowed states.

**Acceptance Scenarios**:

1. **Given** the candidate, **When** `governance.sbom`, `governance.qt_attribution` and `governance.distribution` run,
   **Then** the record holds their results and log references.
2. **Given** no outside person did the walkthrough, **When** the record is written, **Then** it says "not evaluated"
   and nothing claims a usability result.

### Edge Cases

- A sanitizer not available for a toolchain (for example ThreadSanitizer on MSVC): "not supported" with the reason,
  never omitted.
- A sanitizer run longer than the CI job limit: split into shards; a cancelled shard is "not run", never passed.
- Third-party code (Qt) reported by a sanitizer: a suppression with a reason naming the library and report id; product
  code is never suppressed.
- A candidate that changes after the matrix started: the matrix restarts for the new commit.
- macOS CI unavailable: the row says "not run" with the reason; the candidate readiness reflects it.
- No human participant study is run (owner rule): the walkthrough is observed only if the owner or another person
  chooses to do it, otherwise "not evaluated".

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: An opt-in build option `MIDIGENESIS_SANITIZE` (empty, `address`, `thread`) MUST enable sanitizers per
  build (AddressSanitizer plus UndefinedBehaviorSanitizer, or ThreadSanitizer), off by default; configure MUST refuse it
  with a Release configuration or a gate preset.
- **FR-002**: CI (on manual dispatch and on the candidate commit) MUST run the tests labelled `sanitize` (listed in
  `tests/reliability/sanitize_set.txt`: parser, generator and workspace stress tests) under AddressSanitizer plus
  UndefinedBehaviorSanitizer on Linux GCC and Linux Clang Debug, and the workspace concurrency test under
  ThreadSanitizer on Linux Clang; a sanitizer finding fails the job.
- **FR-003**: A manual Windows MSVC AddressSanitizer job MUST be defined; its result is "run" with a log or "not
  supported" with the observed error.
- **FR-004**: A sanitizer report (`docs/lab/engineering/release/r8-candidate/sanitizers.tsv`, checked by
  `governance.r8_candidate_matrix`) MUST list every sanitizer x toolchain cell with state `run`, `not supported` or `not
  run`, a log reference for `run`, and a reason otherwise.
- **FR-005**: The suppressions file MUST be empty by default; every entry MUST name the third-party library, the
  report id and a reason; a check MUST fail on an entry without them or one that names product code.
- **FR-006**: A planted defect in a test-only target MUST be caught by AddressSanitizer: its test is registered as an
  expected failure, so the job passes only when the sanitizer reports the defect and fails if the defect goes unreported
  (recorded once; the planted target is never linked into the product).
- **FR-007**: A platform matrix (`docs/lab/engineering/release/r8-candidate/platform-matrix.tsv`) MUST record, for one candidate commit, each declared toolchain (Windows MSVC, Linux GCC,
  Linux Clang, macOS AppleClang): build result, required-test result and counts, runtime info, and the declared
  platform differences; a check MUST fail on a row from another commit, an undeclared skip, or a cross-host
  byte-identity claim not backed by a registered test that asserts that identity across hosts (the contract here means
  such tests; any other identity claim in the matrix is a finding).
- **FR-008**: The dependency and licence checks MUST be rerun on the candidate and their results recorded with the
  commit.
- **FR-009**: The walkthrough record MUST be `observed` (person other than the author, date, notes) or `not evaluated`;
  no agent fabricates an observation.
- **FR-010**: Sanitizer jobs and the matrix MUST NOT touch the frozen bin-root, the freeze worktree, reserve-build
  binaries or run folders, and MUST NOT run during quiet windows on the measurement host.

### Key Entities

- **Sanitizer cell**: sanitizer, toolchain, state, log reference, reason.
- **Suppression**: library, report id, reason.
- **Matrix row**: toolchain, commit, build result, test result and counts, runtime info.
- **Declared difference**: test name, platform, reason.
- **Review record**: commit, check, result, log; walkthrough state.

## Success Criteria *(mandatory)*

- **SC-001**: 100% of sanitizer x toolchain cells have a state; 0 sanitizer findings in product code on `run` cells.
- **SC-002**: The planted defect is reported by AddressSanitizer in 1 of 1 recorded runs; a run where it goes unreported
  fails the job.
- **SC-003**: 4 of 4 declared toolchains have a matrix row for the same commit, or a `not run` reason.
- **SC-004**: 0 undeclared platform skips; 0 cross-host identity claims beyond the contract.
- **SC-005**: 3 of 3 dependency and licence checks recorded on the candidate; the walkthrough line is one of two
  allowed states.

## Assumptions

- X06 has closed; the candidate is a post-experiment Round 8 candidate.
- F27 writes the build option and CI jobs on this feature's request (shared files S3, CMakeLists and presets).
- MG-1092 and MG-1093 provide the representative workspace, concurrency and parser stress tests.
