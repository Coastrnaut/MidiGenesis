# Feature Specification: Disposition table for every governance check (MG-1004)

**Feature Branch**: `round8/mg-1000-1004-governance` (group G1; spec folder bound by `mg_ledger bind MG-1004`)

**Created**: 2026-12-09

**Status**: Draft

**Input**: User description: "MG-1004 F03-a Disposition table for every governance check (R8F03, round8-master-plan.md;
acceptance R8F03-AC05 and R8F03-AC06): typed disposition rows for every governance CTest test (invariant, consumers,
mutation group, disposition), a `dispositions` check against the registered test list, oracle isolation proven by a
negative configure, and test honesty proven by planted runners. No check is retired here (MG-1087)."

## Context

Round 8 retires obsolete governance checks only after each one has a recorded disposition (round8-master-plan.md
R8F03: "Classify every check by protected invariant, keep meaningful safety/oracle/coverage/test honesty"). Today 318
CTest tests named `governance.*` are registered and nothing records what each protects, who relies on it, or whether a
planted case proves it can fail. This feature writes that record as typed data, checks it against the registered
tests, and proves two of the kept invariants (oracle isolation and test honesty) with planted negatives.

Ordering: the plan lists MG-1005 (the `test-census` CTest json-v1 reader) as a later-id ordering predecessor. This
feature is implemented against MG-1005's planned contract (a CTest `--show-only=json-v1` test list) and produces that
list in its own CTest driver until MG-1005 lands; the record waits for MG-1005's pass (enforced by MG-1001's ordering
rule).

## Clarifications

### Session 2026-12-09

- Q: Which tests are in scope: every test labelled governance, or every test whose name starts with `governance.`? → A: Name prefix `governance.` only (the gate and CI select by that prefix); labels are recorded as consumers, not scope.
- Q: Which log lines count as assertions for `run-honesty`? → A: Case lines of the repository's driver convention: a line that starts (after an optional `-- `) with `ok ` or `FAIL `.
- Q: How is a pass on retry recognised in a captured log? → A: An attempt marker `attempt <n>` with n >= 2 (printed by the runner harness), or a CTest result line for one test that reads Failed before one that reads Passed.
- Q: How is a row's mutation group chosen when the table is first written? → A: The companion `<test>_selftest` when one is registered; else the driver's planted-case name when its driver has planted cases; else `none`.
- Q: Where is the retained failure record kept? → A: `<build tree>/governance/r8_run_honesty/<case>/failure.txt`, holding the refused log and the validator output; it is left in place after the run.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every governance test has one disposition row (Priority: P1)

The governance engineer opens one data file and finds, for every registered `governance.*` test, what invariant it
protects, who consumes its result, which planted case proves it can fail, and its disposition with a reason.

**Why this priority**: R8F03 forbids retiring any check before its disposition exists; the later retirement (MG-1087)
and the typed-data migration (MG-1021) both start from this table.

**Independent Test**: run the `dispositions` check against the current registered test list; it reports every test
covered exactly once and the counts per disposition.

**Acceptance Scenarios**:

1. **Given** the committed table and the registered test list, **When** the check runs, **Then** it prints
   `dispositions: OK (<N> tests, keep <a>, migrate-to-typed-data <b>, retire-candidate <c>, undecided <d>; <m> without
   a mutation group)` and exits 0.
2. **Given** a registered governance test with no row, **When** the check runs, **Then** it reports `MISSING <test>`
   and exits 1.
3. **Given** a row whose test is no longer registered, **When** the check runs, **Then** it reports `STALE <test>` and
   exits 1.
4. **Given** two rows for one test, an unknown disposition, an empty invariant or reason, an empty consumers list, or
   a mutation group that is neither `none` nor a name, **When** the check runs, **Then** it reports `BAD <test>:
   <field>` and exits 1.
5. **Given** a row with mutation group `none`, **When** the check runs, **Then** the test is listed as
   `NO-MUTATION <test>` (informational, a gap for MG-1021/MG-1087) and the run still passes.

---

### User Story 2 - Oracle isolation is proven by a negative configure (Priority: P1)

R8F03-AC05 (shared execution with R8F33-AC01; distinct assertion kept): an independent oracle target contaminated by
product code is refused.

**Why this priority**: oracles are the independent check of product results; a contaminated oracle silently agrees
with the product.

**Independent Test**: configure a disposable project that uses the repository's oracle registration helper with
planted oracle targets, then run the repository's oracle independence check on the generated list.

**Acceptance Scenarios**:

1. **Given** a planted oracle that links a product library, **When** the disposable project is configured and the
   independence check runs, **Then** the check refuses it naming the target and the link.
2. **Given** a planted oracle whose include directories expose the product header folder, **Then** it is refused
   naming the target.
3. **Given** a planted oracle source that includes a shared product utility header carrying a critical algorithm or
   constant (a `src/` header), **Then** it is refused naming the source (negative: a shared utility is not allowed
   when it carries a critical algorithm or constant).
4. **Given** a clean planted oracle using only the standard library, **Then** the check accepts it (the guard is not
   a blanket refusal).
5. **Given** the repository's real oracle list, **Then** it stays clean.

---

### User Story 3 - Test honesty is proven by planted runners (Priority: P1)

R8F03-AC06: a runner that returns success before any assertion runs, or prints a misleading OK, is detected; a retry
is never counted as a pass.

**Why this priority**: a green test that asserted nothing is worse than a red one; the gate's rerun-once rule must not
turn a flaky failure into a pass silently.

**Independent Test**: run planted fixture runners, capture their output, and run the `run-honesty` validator over each
captured log. Case lines and the retry rule follow the Clarifications.

**Acceptance Scenarios**:

1. **Given** a runner that exits 0 before any case line, **When** the validator reads its log, **Then** it reports
   `NO-ASSERTIONS` and exits 1.
2. **Given** a runner that prints a misleading `OK` but not the expected final check line as its last line, **Then**
   the validator reports `MISSING-LAST-CHECK` and exits 1.
3. **Given** a run that failed and then passed on a retry, **Then** the validator reports `RETRY-PASS` and exits 1
   (negative: retries are not a pass).
4. **Given** a runner with at least one case line, no failed case, and the expected final line last, **Then** the
   validator accepts it (exit 0).
5. **Given** any detection, **Then** the per-case result is printed in the CTest log and the failure record is kept in
   the test's work folder in the build tree (retained failure record).

### Edge Cases

- A test list with zero governance tests is an input error (exit 2), never an empty success.
- A test list that is missing or not CTest json-v1 is an input error (exit 2) naming the file.
- Tests registered in more than one build configuration appear once in the list; duplicates in the list are counted
  once.
- `docs.*` tests and tests only labelled governance are out of scope (name prefix `governance.` only); the table may
  not hold rows for them.
- A validator log with a failed case line and the final line present is still refused (`FAILED-CASE`).
- An empty runner log yields `NO-ASSERTIONS` and `MISSING-LAST-CHECK` (exit 1), never an acceptance.
- The oracle negative configure runs in a disposable build folder under the build tree; it never configures or touches
  the slot or gate build trees.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `tests/governance/dispositions.json` (schema `mg.r8.dispositions/1`) MUST hold one row per registered
  `governance.*` CTest test with: `test`, `invariant` (non-empty), `consumers` (non-empty list from: `gate`, `ci`,
  `ledger-record`, `preset:<name>`, `label:<name>`, `test:<name>`), `mutation_group` (a non-empty name of the planted
  case or self-test that proves the check can fail, or `none`), `disposition` (`keep`, `migrate-to-typed-data`, `retire-candidate`, `undecided`) and `reason` (non-empty). Rows MUST
  be sorted by `test` (byte order); a row out of order is reported `BAD <test>: order`.
- **FR-002**: `mg_repo_check dispositions --tests <ctest json-v1 file>` MUST report `MISSING`, `STALE` and `BAD <test>:
  <field>` defects (exit 1), list `NO-MUTATION <test>` rows (informational), and end with the summary line of US1
  scenario 1 (exit 0). Input errors (missing or unreadable list or table, not json-v1, zero governance tests) exit 2 naming the file.
- **FR-003**: The check MUST have a `--self-test` with planted cases for every defect and input error of FR-002 and the
  accepting case.
- **FR-004**: The CTest registration MUST produce the json-v1 list from the build's own CTest registry for each run
  (no cached list) until MG-1005's `test-census` reader replaces that step; the swap changes only the producer.
- **FR-005**: The oracle isolation test (R8F03-AC05) MUST configure a disposable project with the repository's oracle
  registration helper and planted targets for: product link, product include folder, shared product utility header
  include, and one clean target; the repository's independence check MUST refuse the three contaminated targets with
  the target named and accept the clean one; the real oracle list MUST stay clean.
- **FR-006**: `mg_repo_check run-honesty --log <file> --last <regex>` MUST read a captured runner log and report
  `NO-ASSERTIONS` (no case line: after an optional `-- `, a line starting `ok ` or `FAIL `), `FAILED-CASE <name>`, `MISSING-LAST-CHECK` (the last non-empty line
  does not match `--last`) and `RETRY-PASS` (an `attempt <n>` marker with n >= 2, or a CTest Failed result line followed by a Passed one for the same test), exit 1 on any, exit 0
  otherwise; a missing or unreadable log or an invalid `--last` pattern is an input error (exit 2). It MUST have a
  planted `--self-test`.
- **FR-007**: The test honesty driver (R8F03-AC06) MUST run planted fixture runners (exit before assertions, misleading
  OK, pass on retry, honest), capture each log, run `run-honesty` on it, print each per-case result, and keep each
  refused log with the validator output as `<build tree>/governance/r8_run_honesty/<case>/failure.txt`.
- **FR-008**: The tests MUST be registered in tests/governance/CMakeLists.txt as `governance.r8_dispositions`,
  `governance.r8_dispositions_selftest`, `governance.r8_oracle_isolation`, `governance.r8_run_honesty`,
  `governance.r8_run_honesty_selftest`, with parity records and honesty reasons as the repository requires.
- **FR-009**: No governance check is retired, relabelled or weakened by this feature; dispositions are records only.
- **FR-010**: All checks are read-only on the repository, start no network connection, read no `out/`, holdout or
  credential file, and engage no provider, consent, resend or privacy path.
- **FR-011**: Evidence is the CTest log of the five tests; each passes only on its final OK line
  (`dispositions: OK (...)`, `dispositions self-test: OK`, `oracle isolation: OK (...)`, `run-honesty self-test: OK`,
  `run_honesty.cmake: all N cases ok`).

### Key Entities

- **Disposition row**: test, invariant, consumers, mutation group, disposition, reason.
- **Registered test list**: the CTest json-v1 test list of the build (MG-1005 contract).
- **Planted oracle target**: a never-installed target in a disposable project, contaminated in one stated way.
- **Runner log**: captured output of one runner, with case lines and a final check line.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the registered governance tests (318 at specification time) have exactly one row; 0 stale rows.
- **SC-002**: 100% of the planted table defects and input errors are refused with the test or file named.
- **SC-003**: 3 of 3 contaminated oracle targets are refused and 1 of 1 clean target is accepted; the real oracle list
  reports 0 defects.
- **SC-004**: 3 of 3 dishonest runners are refused (no assertions, missing last check, retry-as-pass) and the honest
  runner is accepted; each refusal leaves a failure record.
- **SC-005**: The table reports how many tests lack a mutation group, so the gap is a number, not a guess.

## Assumptions

- The CTest registry of the configured build is the authority for which governance tests exist (R8F05 census
  contract); `docs.*` tests are covered by later features.
- Initial dispositions default to `keep` for safety, oracle, coverage and test-honesty checks and to `undecided` where
  the invariant is a document hash or path; changing a disposition is a data edit reviewed under MG-1021/MG-1087.
- The mutation group of a check with a companion `<test>_selftest` test is that self-test; otherwise the driver's
  planted-case name when the driver has planted cases; otherwise `none`.
- Every later Round 8 change that adds, renames or removes a `governance.*` test adds, moves or removes its row in the
  same change; until it does, `governance.r8_dispositions` reports `MISSING`/`STALE` after the merge (intended: no
  undisposed check). The G1 report tells the lead so the other groups' briefs carry it.
- The oracle negative configure reuses the repository's existing independence check rather than a new guard
  (R8F03: "Use existing native checks and CTest").
