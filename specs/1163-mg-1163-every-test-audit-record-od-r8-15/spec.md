# Feature Specification: Every-test audit record (OD-R8-15)

**Feature Branch**: `round8/specs-batch3` (spec folder `specs/1163-mg-1163-every-test-audit-record-od-r8-15`)

**Created**: 2026-12-10

**Status**: Draft

**Input**: MG-1163 (allocated in 155f0642d from the engineering allocation draft, refactoring section F; priority P1;
kind new; batch S3; from the Round 8 plan's owner decision OD-R8-15, not in steer). Scope as drafted: "One row per
registered test and configuration (name, registration, properties, wall/CPU, assertions, consumers, mutation group,
disposition, sign-off), generated from the MG-1005 census; MG-1014 already refuses tier entries without an audit row id,
but no id produces the rows." Acceptance as drafted: `governance.test_audit_complete`: every census test x config has
exactly one signed row with all required columns; planted missing/duplicate row fails. Predecessors: MG-1005
(`mg_repo_check test-census`, one row per test and configuration from the CTest json-v1 listing) and MG-1004 (disposition
table for every governance check: invariant, consumers, mutation group). OD-R8-15 (backlog.md): "Every registered test
individually reviewed and signed off per applicable configuration. Generate rows from actual registrations; work slowest
first; grouping is scheduling only. Unknown/mixed retains current membership." MG-1014 FR-003 names the audit row id as
the disposition reference for any test moved out of the gate tier (example `R8-AUDIT-0123`; this feature uses `AUDIT-NNNNN`, see Clarifications) and leaves its existence
check to the audit tooling. The MG-1087 amendment (owner 18:22) writes audit rows for the r6_e*/r7_equiv_* tests it moves
in the same change.

## Clarifications

### Session 2026-12-10

Autonomous run (lead brief): each answer is a documented reversible default; no blocking questions.

- Q: What command and file hold the audit table? → A: `mg_repo_check test-audit` with `--write` (generate or update),
  `--check` (completeness) and `--slowest` (listing), over one tab-separated file `tests/test-audit.tsv` (UTF-8, one
  header line, one row per test x configuration); the census file is passed with `--census FILE`.
- Q: What do audit row ids look like? → A: `AUDIT-NNNNN` (five digits), given in order of first appearance and never
  reused, so ids carry no round name; MG-1014's `R8-AUDIT-0123` was an example only, and its tier entries use these ids.
- Q: When does a missing sign-off fail the check? → A: The table header line `signoff_required: no|yes` decides. With
  `no` (the delivery state) the check fails only on structural defects and prints the unsigned count; the lead switches
  it to `yes` in a reviewed commit when the review is done, and from then on an unsigned row fails. A sign-off is
  `<reviewer> <YYYY-MM-DD>`.

## User Scenarios & Testing *(mandatory)*

The users are the engineering lead and the reviewers who sign off tests, and the gate, which must know that every test
it runs (or no longer runs) has a reviewed record.

### User Story 1 - Generate one audit row per test and configuration (Priority: P1)

The lead generates the audit table from the current census. Every test x configuration in the census gets exactly one
row with a stable audit row id, the test name, configuration, registration (file:line), properties (labels, timeout,
serial/resource locks), wall and CPU time, and empty review columns (assertions, consumers, mutation group,
disposition, sign-off). Rows that already exist keep their id and review columns; new tests get new ids; tests that
disappeared are reported, not silently dropped.

**Why this priority**: MG-1014 needs audit row ids to exist before any test can leave the gate tier.

**Independent Test**: on a planted census of N test x configuration pairs, generation gives exactly N rows with unique
ids; regenerating after adding one test keeps every old id and review column and adds one row.

**Acceptance Scenarios**:

1. **Given** a planted census with N pairs and no audit table, **When** generation runs, **Then** the table has N rows,
   each with a unique audit row id and the facts columns filled from the census.
2. **Given** an existing table with signed rows and a census with one more test, **Then** old rows are unchanged
   (id and review columns byte-equal) and one new unsigned row is added.
3. **Given** a census where one test disappeared, **Then** its row is kept and marked "not in census" and the change is
   reported.

---

### User Story 2 - Completeness check (Priority: P1)

`governance.test_audit_complete` checks that every census pair has exactly one row, every row has all required columns
filled and a sign-off, and no row is duplicated.

**Why this priority**: OD-R8-15 requires every test individually reviewed and signed off.

**Independent Test**: planted tables with a missing row, a duplicate row, an empty required column and an unsigned row
each fail with the pair or row named; a complete signed table passes.

**Acceptance Scenarios**:

1. **Given** a complete signed planted table, **Then** the check exits 0.
2. **Given** a planted table missing one pair, **Then** the check fails naming the test and configuration.
3. **Given** a duplicate row for one pair, **Then** the check fails naming it.
4. **Given** a table whose header says `signoff_required: yes` and a row with an empty disposition or no sign-off,
   **Then** the check fails naming the row and column (with `no`, the row is counted as unsigned and the check passes).

---

### User Story 3 - Work slowest first and tier entries resolve (Priority: P2)

The generated table can be listed slowest first (by wall time) for scheduling the review. Every audit row id named by a
MG-1014 tier entry must exist in the table.

**Why this priority**: OD-R8-15 "work slowest first"; closes MG-1014's open existence check.

**Independent Test**: the slowest-first listing orders the planted rows by wall time; a planted tier entry naming an
unknown audit row id fails the check.

**Acceptance Scenarios**:

1. **Given** planted rows with known times, **Then** the listing is in descending wall-time order.
2. **Given** a tier entry naming `R8-AUDIT-9999` (any id that is not an `AUDIT-NNNNN` id in the table), **Then** the
   check fails naming the entry.

### Edge Cases

- A test registered only on some configurations: rows only for the configurations where it is registered.
- Tests without timing data: wall/CPU columns say "unknown"; the row can still be signed.
- Unknown or mixed disposition: the test keeps its current tier membership (OD-R8-15); "unknown" is an allowed
  disposition value, never a reason to move a test.
- The review columns are written by people; generation never fills or changes them.
- Generation and the check read the census and the table only; they build nothing and run no test.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The tool MUST generate one audit row per test x configuration pair of the MG-1005 census, with a unique,
  stable audit row id and the facts columns filled from the census: `test` (`name`), `config`, `platform`,
  `registration`, `properties` (`labels`, `run_serial`, `timeout`, `resource_lock`, `processors`, `disabled`, written as
  `key=value;...` in that order), `wall_s` (`timing_s`), `cpu_s` (`unknown` unless the census timing kind is CPU),
  `fingerprint`, `needs_review` and `status` (`in census` or `not in census`).
- **FR-002**: Regeneration MUST keep every existing row's id and review columns unchanged, add rows for new pairs and
  mark rows of disappeared pairs "not in census" without deleting them.
- **FR-003**: The review columns MUST be assertions, consumers, mutation group, disposition and sign-off, all required
  for a signed row; generation MUST never write them.
- **FR-004**: `governance.test_audit_complete` MUST fail, naming the pair or row, on a missing pair, a duplicate row, an
  empty required column or (under FR-010) a missing sign-off, and pass on a complete signed table.
- **FR-005**: The check MUST fail when a MG-1014 `extended` or `release` tier entry names an audit row id not in the
  table. The tier entries are read from `<build>/tiers/entries.tsv` (`test`, `tier`, `disposition`), which MG-1014's
  deferred tier pass in tests/tiers.cmake writes as part of this feature (`--tiers FILE`).
- **FR-006**: The tool MUST list rows slowest first by wall time for scheduling.
- **FR-007**: The disposition MUST be one of `keep`, `fast`, `extended`, `release`, `retire-candidate` or `unknown`;
  `unknown` keeps the test's current tier membership.
- **FR-008**: Governance-check rows MUST take their invariant, consumers and mutation group from MG-1004's disposition
  table rather than a second copy: the reviewer writes `dispositions.json` in those review cells, and the check fails
  when such a test has no row in tests/governance/dispositions.json.
- **FR-009**: The tool MUST be `mg_repo_check test-audit` (`--write`, `--check`, `--slowest`, `--census FILE`) over the
  single file `tests/test-audit.tsv`; audit row ids MUST be `AUDIT-NNNNN`, assigned in order of first appearance and never
  reused.
- **FR-010**: A missing sign-off MUST fail the check only when the table header says `signoff_required: yes`; with `no`
  the check MUST print the unsigned count and fail only on structural defects. A sign-off MUST be `<reviewer>
  <YYYY-MM-DD>`.

- **FR-011**: The audit table MUST be the one signed record: the tool reads only the census facts columns and never its
  review columns (`cases`, `assertions`, `consumers`, `safety_group`, `disposition`, reviewers), and the census output is
  not changed.
- **FR-012**: A check or write run MUST compare only the configurations present in its census input; rows of other
  configurations are neither failed nor marked.
- **FR-013**: `governance.test_audit_complete` MUST run the planted cases and also the real `tests/test-audit.tsv`
  against a census taken from the build it belongs to (the same `ctest --show-only=json-v1` listing as
  `governance.r8_test_census`) and that build's `tiers/entries.tsv`.

### Key Entities

- **Audit row**: id, test, configuration, registration, properties, wall/CPU, assertions, consumers, mutation group,
  disposition, sign-off.
- **Census pair**: test x configuration from MG-1005.
- **Tier entry**: MG-1014 entry naming an audit row id.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Generation on a planted census of N pairs gives exactly N rows with N unique ids.
- **SC-002**: Regeneration changes 0 bytes of existing rows' ids and review columns.
- **SC-003**: 100% of planted defects (missing, duplicate, empty column, unsigned, unknown tier reference) fail the check
  with the item named.
- **SC-004**: At delivery the table has a row for 100% of the real census pairs of the gate's configurations (Release
  and core Release); signing them all is review work tracked
  by the check, not by this feature's delivery.

## Assumptions

- The census format and its test x configuration key come from MG-1005; this feature reads its output and does not
  change it.
- Sign-off is a reviewer name and date in the row; who may sign is the lead's rule, recorded in the table header.
- Until every row is signed, the table header says `signoff_required: no`; the lead switches it to `yes` when the review
  is complete (see Clarifications).
