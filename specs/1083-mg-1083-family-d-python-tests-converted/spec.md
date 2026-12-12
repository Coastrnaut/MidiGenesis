# Feature Specification: Family D Python tests converted to C++ or CMake (slice A: disposition map and conversion plan)

**Feature Branch**: `round8/mg-1081-1085-realrun` (group G19; spec folder `specs/1083-mg-1083-family-d-python-tests-converted`)

**Created**: 2026-12-10

**Status**: Draft

**Input**: MG-1083 (Round 8, handle F35-B, group G19, wave 4, start X06; branch only). Plan scope: "family D (138 files)
converted: active checks to C++ tests or cmake -P with hand expected values; historical parity to the extended tier and
retired with the old side; workspace oracles". Acceptance R8F35-AC02 (residual test: an old test still imported by a
harness is ported with its assertions compared; the native caller and the expected values are independently retained;
no deletion while imported). Dependencies MG-1014 (test tiers), MG-1082 (Python census). Sized by cycle-time rule 7:
the whole conversion is far over 3 hours, so this feature is slice A and names the follow-up slices.

## Clarifications

### Session 2026-12-10

Autonomous run: each answer is a documented reversible default (no blocking questions).

- Q: Where do the map and the slice plan live and which check reads them? → A: `tests/governance/r8/family_d.tsv`
  (map) and `tests/governance/r8/family_d_slices.tsv` (slices), read by the MG-1082 `python-census` check (the same
  run, new defect kinds), so no new test name is needed beyond its existing two.
- Q: How are the starting tests found without a build listing in the check? → A: Recorded once in the map from the
  build's test listing (`ctest --show-only=json-v1`, the tests whose command names the file); the check verifies only
  the committed files (FR-006); a later registration change is caught by the follow-up slice that touches it.
- Q: How is a helper imported by both an active check and a historical parity test classed? → A: kind helper with the
  active-check slice of its first active importer (Edge Cases).
- Q: How large is a slice? → A: About 3 hours: one area folder (runner, r7, pipeline, stats, paper, evidence oracles,
  workspace oracles, eNN active checks), split further where an area exceeds it.
- Q: What is the route string of a historical parity row? → A: `extended-after-audit` (move to tier_extended once the
  OD-R8-15 audit row exists, then retire with the old side under MG-1084).

## User Scenarios & Testing *(mandatory)*

The users are the engineering lead, who schedules the conversion slices, and QA and research reviewers, who must see
for each family D Python file what it is, which tests depend on it, and what replaces or retires it, so that no test
loses an assertion and no Python file is deleted while something still imports it.

### User Story 1 - Family D disposition map (Priority: P1)

A reviewer opens one map and finds every family D file (the 138 tracked Python files the census classes pending
MG-1083) with its kind, the tests that start it, and its successor.

**Why this priority**: R8F35-AC02 needs the caller map before any port; the plan's "historical parity" and "active
check" routes differ.

**Independent Test**: the map check passes on the real tree; a family D file missing from the map, a map row for a file
the census does not class MG-1083, an unknown kind or a row without a successor fails.

**Acceptance Scenarios**:

1. **Given** the real tree, **When** the census check runs, **Then** every family D file has exactly one map row and the
   check reports the counts per kind.
2. **Given** a planted family D file without a map row, **When** the check runs, **Then** it fails naming the file.
3. **Given** a map row whose file the census classes otherwise, **When** the check runs, **Then** it fails naming the
   row.
4. **Given** a map row of kind historical-parity whose successor is not "extended tier pending the OD-R8-15 audit" or a
   retirement, **When** the check runs, **Then** it fails.

---

### User Story 2 - Conversion plan of the active checks (Priority: P1)

The lead reads one plan that groups the active checks and their helpers into follow-up slices of about 3 hours each,
each slice naming its files, its tests, the assertions to keep and how expected values stay independent.

**Why this priority**: the lead allocates the slices; without it the conversion cannot be scheduled.

**Independent Test**: every map row of kind active-check, helper or oracle names a slice that exists in the plan, and
every slice in the plan names at least one file.

**Acceptance Scenarios**:

1. **Given** the map and the slice plan, **When** the census check runs, **Then** each non-historical row names a slice
   id listed in the plan and each listed slice has at least one row.

---

### User Story 3 - Historical parity route (Priority: P2)

The Round 7 equivalence tests (old Python against the native side) are marked for the extended tier and for retirement
with their old side, without changing any registration before the per-test audit row exists.

**Why this priority**: the plan moves them to the extended tier, but the tier rules accept such a move only with an
OD-R8-15 audit disposition per test.

**Independent Test**: the map lists each historical-parity file with the tests that start it; the open item names the
number of tests waiting for audit rows.

**Acceptance Scenarios**:

1. **Given** the map, **When** a reviewer filters historical-parity rows, **Then** they see every research.r7_equiv_*
   test's file and the successor "extended tier after the OD-R8-15 audit row".
2. **Given** research's OD-R8-15 ruling (rulings 2026-12-10 section 21, a7 item 5), **When** the census check runs,
   **Then** each of the 34 historical-parity files has exactly one audit disposition row (24 migrate, 8
   keep-then-migrate with their condition, 2 keep: E43 and E63), no row is retire, and a missing, stale, duplicate,
   unknown-disposition or condition-less row fails the check.

### Edge Cases

- A helper imported by both an active check and a historical parity test takes the active-check slice (it must keep
  working until both callers are gone).
- The stats parity oracle (scripts/experiments/stats.py) is not family D; family D files that compare against it stay
  until governance.r6_stats_parity covers every method.
- Workspace oracles are independent reference implementations; their slice keeps an independent expected-value source.
- No family D file is deleted in slice A.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A family D map MUST hold one row per file the census classes pending MG-1083: path, kind (active-check,
  historical-parity, helper, oracle), starting tests (or `-` for a helper), slice or route, reason.
- **FR-002**: The census check MUST fail on a family D file without a row (map-unknown), a row whose file is not family
  D (map-stale), an unknown kind (map-kind), a duplicate row (map-duplicate), a row naming an unlisted slice (map-slice),
  a historical-parity row whose route is not `extended-after-audit` or an active row that uses it (map-route), and a
  slice with no row (slice-unused).
- **FR-003**: A slice plan MUST list the follow-up conversion slices (id, files, tests, assertions kept, expected-value
  source, estimate in hours: a number of at most 4, about 3 targeted); the check MUST fail when a row names an unlisted
  slice or a slice has no row.
- **FR-004**: No family D file, registration or tier label changes in slice A; no Python is deleted.
- **FR-005**: The map's starting-test column MUST come from the build's test listing (the tests whose command names the
  file), recorded once and verified against the source registrations by the reviewer; helpers name their importers in
  the reason.
- **FR-006**: The check MUST run offline, without Python and without a build listing (it reads committed files only).
- **FR-007** (added 2026-12-10, research rulings section 21, a7 item 5): an audit file
  (`tests/governance/r8/family_d_audit.tsv`: path, disposition `migrate` | `keep-then-migrate` | `keep`, condition,
  notes) MUST hold exactly one row per historical-parity map row, as research ruled them, with the MG-1084
  preconditions in its header (hand-reviewed frozen P/S expectations; no oracle export deleted while a keep row depends
  on it, the m4 oracle covering E49 and the E32 oracle also used by E39; E43/E63 parity rerun at their run-of-record
  commit). The census check MUST fail on a missing row (audit-missing), a row for a file that is not historical parity
  (audit-stale), a duplicate (audit-duplicate), a disposition outside the three (audit-disposition; no row is retire),
  a migrate row with a condition or a keep row without one (audit-condition). It prints one `AUDIT <disposition> <n>`
  line per disposition. Until a migrate split lands, membership and registrations stay unchanged (OD-R8-15).

### Key Entities

- **Map row**: path, kind, tests, slice/route, reason.
- **Slice**: id, files, tests, assertions kept, expected-value source, estimate.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 138 of 138 family D files mapped; 0 unknown, 0 stale.
- **SC-002**: Each planted map defect (7 kinds) and each planted audit defect (5 kinds) is caught.
- **SC-005**: 34 of 34 historical-parity files have one audit row: 24 migrate, 8 keep-then-migrate, 2 keep, 0 retire.
- **SC-003**: Every non-historical row names one of the planned slices; every slice is at most 4 hours (about 3 targeted).
- **SC-004**: 0 bytes change in any family D file and any CTest registration in slice A.

## Assumptions

- "Family D" is exactly the census rows with successor MG-1083 (MG-1082).
- The OD-R8-15 audit was planned as its own Round 8 feature; research's 2026-12-10 ruling gives one disposition per
  historical-parity file (covering every test that file starts), so slice A records those rows as data (FR-007); the
  splits themselves (moving cases to the native gate and comparisons to tier_extended) are later slices, and no
  registration or tier label changes here (FR-004).
- The follow-up slices get their ids from the lead (split of MG-1083 under cycle-time rule 7); slice A names them
  MG-1083-B.. as placeholders.
