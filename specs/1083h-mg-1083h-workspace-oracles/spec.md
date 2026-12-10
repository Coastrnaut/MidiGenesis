# Feature Specification: Family D slice h: workspace SQLite oracle in native form beside the Python oracles

**Feature Branch**: `round8/mg-1083efh-famd` (slice h of MG-1083; spec folder `specs/1083h-mg-1083h-workspace-oracles`)

**Created**: 2026-12-10

**Status**: Draft

**Input**: MG-1083h (Round 8, slice h of MG-1083, allotted by the lead under cycle-time rule 7 on 2026-12-10). Scope: row
MG-1083h of `tests/governance/r8/family_d_slices.tsv` and its map rows tests/scripts/test_workspace_sqlite_oracle.py
(governance.workspace_sqlite_oracle) and tests/scripts/test_workspace_fault_oracle.py (governance.workspace_fault_oracle).
Research's D2 ruling (specs/967-mg-967-convert-workspace-oracles/evidence/retained.md) admits a move of these oracles to
the Qt runner only when (a) the allow-list is Qt Sql/Core plus test support, (b) expected schema and migration facts are
hand-written constants or sha256 pins, never product DDL read at run time, (c) faults are injected at byte level, never
through product calls, and (d) one planted schema mismatch and one planted corruption make the oracle fail; otherwise the
oracle stays Python and a redesign takes a new id. The slice row requires the independent reference to be reviewed before
the Python goes.

## Clarifications

### Session 2026-12-10

Autonomous run: each answer is a documented reversible default (no blocking questions).

- Q: What is the native oracle's CTest name, runner and pass line? → A: `governance.workspace_sqlite_oracle_native`, program
  `workspace_sqlite_oracle_native` in mg_qt_tests, pass `workspace_sqlite_oracle_native: OK`; planted runs
  `governance.workspace_sqlite_oracle_native_planted_schema` and `..._planted_corrupt` pass on
  `workspace_sqlite_oracle_native: FAILED` (WILL_FAIL is not used, so a crash does not count as a pass).
- Q: How does the oracle start the fixture and read its JSON? → A: QProcess and QJsonDocument (Qt Core), argv
  `<fixture> --program workspace_sqlite_fixture <work dir>` as the Python oracle does.
- Q: How are planted copies made? → A: The oracle copies workspace.sqlite (after a WAL checkpoint by opening and closing
  a separate read-write test connection on the copy only) and edits the copy: schema plant updates the sha256 of the
  highest schema_migrations row; corruption plant overwrites 64 bytes at offset 4096 (inside page 2) with 0xFF.
- Q: Where is the assertion map? → A: `evidence/test_workspace_sqlite_oracle.assertion-map.md`, one row per Python
  `check(` call, new id WSO-<old line>.

### Session 2026-12-10 (research positions a6)

Source: `docs/lab/research-review-audit/agents-1210/a6-r8-1102-1103-1083h-draft.md` section 4 at research/paper
c2b002b01 (rulings-2026-12-10.md section 23).

- Q: Does research's review let the Python SQLite oracle go? → A: Yes, after three conditions: (1) the Python oracle
  run on both planted copies fails on the same checks, logged; (2) the reviewer's independent sha256 recomputation of
  the ten migration texts is recorded with the "pinned contract constants, a drift alarm" disclosure; (3) the
  corruption plant is tied to the page size or asserts its effect. Until all three hold, the Python oracle stays
  registered unchanged (status in `evidence/open-items.md`: none holds on 2026-12-10).
- Q: Does the fault oracle stay Python as an exception? → A: No. It is redesigned as a native judge under a new id
  (lead allots; no reopen of MG-967 or MG-1083h), with planted partial-commit cases; until then the Python is a
  time-limited holdover, not an exception.

## User Scenarios & Testing *(mandatory)*

The users are the engineering lead, who retires family D, and the research reviewer, who owns the D2 ruling and must
review any native successor of these oracles before their Python is removed.

### User Story 1 - Native SQLite oracle that meets the D2 conditions (Priority: P1)

The reviewer finds a native SQLite workspace oracle that checks a workspace file written by the product fixture with
only Qt's SQL driver and test support, against hand-written constants and pinned migration hashes, and that maps every
check of the Python oracle one to one.

**Why this priority**: it is the only part of the slice that can move under the D2 ruling; without it the slice converts
nothing.

**Independent Test**: the native oracle passes on a fixture-written workspace (dev input), fails on a copy with one
flipped migration hash row (planted schema mismatch) and on a copy with corrupted bytes (planted corruption), and its
assertion map lists every Python check with its native id.

**Acceptance Scenarios**:

1. **Given** a workspace written by the product fixture, **When** the native oracle runs, **Then** it prints its OK line
   and the Python oracle on the same kind of input also passes.
2. **Given** a copy whose recorded migration hash differs from the pin, **When** the native oracle runs, **Then** it
   fails naming the migration check.
3. **Given** a copy with corrupted page bytes, **When** the native oracle runs, **Then** it fails (integrity or open).
4. **Given** the oracle's build entry, **When** governance.r7_test_oracle_allowlist runs, **Then** the entry declares
   only Qt Sql/Core and test support and no workspace header or library.

---

### User Story 2 - The Python oracles stay until research reviews (Priority: P1)

Both Python oracles keep their CTest names and pass lines; the SQLite one is retired only after research reviews the
native oracle and three conditions (research a6, Clarifications 2026-12-10); the fault oracle stays Python for now as a
time-limited holdover (its faults are the product's own statement-hook faults), until a native judge lands under a new
id (research a6: no permanent Python exception).

**Why this priority**: the slice row and the D2 ruling require review before the Python goes; deleting early would break
the ruling.

**Independent Test**: governance.workspace_sqlite_oracle and governance.workspace_fault_oracle still run and pass; the
census and map rows of both files are unchanged; the open items are recorded.

**Acceptance Scenarios**:

1. **Given** the change, **When** the census check runs, **Then** both files are still pending MG-1083 and mapped to
   MG-1083h, and the census passes.

### Edge Cases

- A new migration file added to src/workspace/schema without a pin: the native oracle fails (the recorded list in the
  database no longer equals the pinned list), which is the intended drift alarm.
- The fixture fails or prints no JSON: the oracle fails with the fixture's exit code, as the Python one does.
- The durability record may carry synchronous 2 or 3; both are accepted as in the Python oracle.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The native oracle MUST run the product fixture as a separate process, open the produced file read-only
  through Qt's SQL driver only, and perform every check of test_workspace_sqlite_oracle.py with the same verdict on the
  same input, mapped one to one (assertion map in evidence).
- **FR-002**: Migration versions and their sha256 values, the table set, the application id and the durability payload
  keys MUST be hand-written constants in the oracle; the oracle MUST NOT read src/workspace at run time.
- **FR-008**: The Python check of old line 72 (product migration files equal its own DDL list) MUST map to a check that
  the pinned list is versions 1..10 without gaps; drift between src/workspace/schema and the pins is caught by WSO-080
  (the rows the product recorded differ from the pins) and WSO-074 (user_version differs from the highest pin).
- **FR-003**: The oracle's build entry MUST declare its include and link allow-list (Qt Core, Qt Sql, test support) and no
  workspace header or library (governance.r7_test_oracle_allowlist).
- **FR-004**: A planted mode MUST copy the written workspace and (i) change one recorded migration hash, (ii) overwrite
  bytes inside the file; each MUST make the oracle fail; the planted runs are registered tests whose pass condition is
  the expected failure.
- **FR-005**: The native oracle MUST be registered under a new CTest name beside the Python oracle; the Python oracles'
  names, registrations, pass lines, census and map rows stay unchanged in this slice.
- **FR-006**: The open items (research review of the native SQLite oracle before the Python goes; the fault oracle kept
  Python under D2 condition (c)) MUST be recorded in the spec evidence and the slice row.
- **FR-007**: No registration of other tests, deviation, frozen record, gated spec or pinned paper file changes; mg_core
  stays Qt-free; nothing reads out/r6-holdout.

### Key Entities

- **Pinned migration**: version, sha256 of the LF-normalised DDL text.
- **Assertion map row**: Python line, Python check, native id, kind.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the Python SQLite oracle's checks appear in the assertion map with a native id; the native oracle
  performs at least as many checks.
- **SC-002**: The native oracle passes on the dev input and fails on both planted inputs (2 of 2).
- **SC-003**: The Python oracles and the census still pass; 0 Python files deleted.

## Assumptions

- Qt's SQLite build is shared by writer and reader; research named this residual risk and accepted the move under (a)-(d).
- The fixture (tests/tools/workspace_sqlite_fixture.cpp) is the subject's writer and stays as is.
