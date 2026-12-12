# Feature Specification: Family D slice f: paper citation tests and helpers disposed

**Feature Branch**: `round8/mg-1083efh-famd` (slice f of MG-1083; spec folder `specs/1083f-mg-1083f-paper-citation-tests`)

**Created**: 2026-12-10

**Status**: Draft

**Input**: MG-1083f (Round 8, slice f of MG-1083, allotted by the lead under cycle-time rule 7 on 2026-12-10). Scope: row
MG-1083f of `tests/governance/r8/family_d_slices.tsv` and its 3 map rows: tests/r6/paper/citations/test_citations.py
(governance.r6_citations_recount, _cache_hashes, _keys, _source_pins), tests/r6/paper/claims/residual_family_holm_once.py
(the residual run by governance.r6_family_holm_once's C++ harness) and tests/r6/runner/tmpclean.py (a temporary-folder
helper). Goal: convert every assertion group whose subject is not retained Python, keep the rest with the rule and
reason, record the disposition per assertion and the slice outcome, and keep the Python census green.

## Clarifications

### Session 2026-12-10

Autonomous run: each answer is a documented reversible default (no blocking questions).

- Q: Where does the disposition record live? → A: `evidence/disposition.md` in this spec folder (a review record; no new
  check, since the subjects are fixed by the census classes and no native successor is created).
- Q: How is an importer of tmpclean.py found? → A: Tracked files outside specs/ and docs/lab/ whose text has
  `from tmpclean import` or `import tmpclean` (git grep), the same whole-word rule as the census consumer rule.
- Q: Does the residual's route follow oracle_evidence.py? → A: Yes: it observes stats.holm calls inside the pre-MG-964
  evidence copy, so it retires with that copy (slice MG-1083c, historical evidence oracles) and with evidence.py (MG-1084);
  it is never converted because a native process cannot count calls inside Python.

## User Scenarios & Testing *(mandatory)*

The users are the engineering lead, who plans the retirement of family D and of the experiment pipeline (MG-1084), and
the QA and research reviewers, who must see why each of these three files stays or goes and what it would take to retire
it, without any citation, claim-table or Holm-once assertion being lost.

### User Story 1 - Per-assertion disposition of the slice-f files (Priority: P1)

A reviewer opens one disposition record and finds, for each assertion site of test_citations.py and
residual_family_holm_once.py, its subject (citations.py, evidence.py, the pre-MG-964 evidence copy oracle_evidence.py, a
committed fixture or golden, other) and its route (kept under rule T4, retires with its subject under MG-1084, or
converted), and for tmpclean.py the list of importers that keep it.

**Why this priority**: the plan names citations.py an exception and the residual exists only because a subprocess
cannot observe an in-process call count; the lead needs the reasons written down before scheduling MG-1084.

**Independent Test**: the record lists every assertion site once (per-file totals equal a recount of the sources) and
every tmpclean.py importer found by a search of tracked files.

**Acceptance Scenarios**:

1. **Given** the two test files, **When** the reviewer reads the record, **Then** every assertion site has one row with
   subject and route, and the totals match a recount.
2. **Given** a site whose subject is citations.py, evidence.py or an in-process observation of retained Python,
   **When** the record is written, **Then** it is never routed converted.
3. **Given** tmpclean.py, **When** the reviewer reads the record, **Then** it lists each tracked importer and states that
   the helper stays while any importer stays.

---

### User Story 2 - Slice outcome recorded and census green (Priority: P2)

The slice row records the outcome; files that stay keep their census and map rows; the Python census check passes.

**Why this priority**: a removed row for a file that stays would break governance.r8_python_census.

**Independent Test**: governance.r8_python_census and its self-test pass; no slice-f Python file is deleted without a
full map.

**Acceptance Scenarios**:

1. **Given** the change, **When** the census check runs, **Then** it passes with the 3 slice-f rows still pending
   MG-1083 and mapped to MG-1083f.

### Edge Cases

- The `pins` group of test_citations.py runs evidence.py (pending MG-1084) as a subprocess inside a file that imports
  citations.py in-process: the file stays whole (rule T4) and the group is recorded as retiring with evidence.py.
- residual_family_holm_once.py has no assert statement of its own beyond its count check and usage refusals; each exit
  path that prints FAIL counts as a site.
- tmpclean.py defines helpers and has no assertion; its record is its importer list.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A disposition record MUST list each assertion site of test_citations.py (`self.assert*` or `self.fail(` call or
  `check(`-style call or assert statement, per line) and of residual_family_holm_once.py (each FAIL exit) with line,
  subject and route (kept-T4, retires-with-MG-1084, converted).
- **FR-002**: A site whose subject is citations.py (exception citations), evidence.py or oracle_evidence.py (pending
  MG-1084 / historical parity), or an in-process observation of retained Python MUST NOT be converted; a site whose
  subject is none of these MUST be converted with a one-to-one map and proven equal on dev, synthetic and planted inputs
  before its Python goes.
- **FR-003**: The record MUST list every tracked importer of tmpclean.py and state its route.
- **FR-004**: The MG-1083f slice row MUST record the outcome in its assertions column; census rows (pending MG-1083) and
  map rows (MG-1083f) of kept files stay; governance.r8_python_census MUST stay green.
- **FR-005**: No registration, deviation, frozen record, evidence_registry/frozen.json, gated spec or pinned paper file
  changes; scripts/experiments/citations.py is not touched.

### Key Entities

- **Disposition row**: file, line, assertion, subject, route.
- **Importer row**: importer path, its own family D slice or class.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the assertion sites of the two test files have one disposition row; totals equal a recount.
- **SC-002**: 100% of tracked tmpclean.py importers are listed.
- **SC-003**: 0 sites with a retained-Python subject converted; every other site converted or none exists (stated).
- **SC-004**: The Python census check and its self-test pass.

## Assumptions

- "Retained Python" is what the census classes exception (citations, stats-oracle, theory-reference) or pending a later
  MG id (evidence.py pending MG-1084); oracle_evidence.py is mapped to slice MG-1083c as a helper of the historical
  evidence oracles.
- Lead rule T4 (2026-12-07) names citations.py's test among the tests that stay Python.
