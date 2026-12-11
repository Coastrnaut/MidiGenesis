# Feature Specification: Research rows of the test-to-requirement mapping file (RP-229)

> **PARKED until rc.2.** Owner 2026-12-10 18:11 and 18:19 EST: the documentation system starts only after the next
> release candidate (rc.2). This feature is allocated and specified now, is not implemented before then, and is never
> deleted or archived during any documentation restructure.

**Feature Directory**: `specs/rp-229-research-rows-test-requirement`
**Created**: 2026-12-10
**Status**: Draft (PARKED)
**Input**: Research ledger RP-229 (P3; bound 2026-12-10 from alloc-research.md; steer.md 844e3741f). Acceptance
(verbatim): "Every research-derived requirement has ≥ 1 mapped test or an explicit "no test" with reason; missing and
stale results shown, not hidden; independent check of 10% of rows". Predecessors: engineering MG-1174 (backlog B20, the
versioned mapping file and its read-only adapter); owner Wave 0; unpark after rc.2. Cites done RP-173 (traceability).
Governing record: steer.md 11.10 Q4 ("A Mapping file (Rec.)": existing result files plus a versioned, explicit
test-to-requirement mapping; the ledger alone owns feature status; missing or stale results shown).

## Owner basis (verbatim, PM relay, 2026-12-10 EST)

- **O-18:11**: "i want to add sphinx and new requiresments and spec kit retirement after the next release candidate. so
  the code is stabler and more amtrure, then we can add documentation. so its parked in the backlog. not to be delted
  during the documentation restructure"

## Context

Engineering's MG-1174 creates one versioned file that says which existing test checks which requirement. Research
supplies the rows for requirements that come from research: the paper's claims C01 to C20, the registered study
endpoints, and the metric guards. Each row names an existing test by its registered name, or says "no test" with a
reason. The mapping says nothing about pass or fail status; the ledger alone owns status.

**Terms used in this spec**

- **Research-derived requirement**: a claim (C01..C20), a registered endpoint, or a metric guard from research records.
- **Mapping row**: requirement id, source record, test name or "no test", reason when "no test".
- **Missing result**: a mapped test with no result file in the run being shown.
- **Stale result**: a result older than the commit the manual is built from.
- **Independent check**: a second reader who did not write the rows confirms 10% of them, chosen in a fixed order.

## Clarifications

### Session 2026-12-10

Autonomous run: each question resolved with the recommended default (reversible research decision).

- Q: May rows be drafted now? → A: No. The file format belongs to MG-1174, which is parked too. Every implementation
  task stays unticked as "blocked: parked until rc.2".
- Q: Which requirements are in scope? → A: Claims C01..C20 as listed in the paper's claim register at the unpark
  commit, endpoints in the registration in force then, and metric guards named in the paper's methods.
- Q: How are the 10% chosen? → A: Every tenth row in file order, starting with the first, rounded up; the checker
  records agreement or disagreement per row.
- Q: May research add test labels? → A: No. Steer 11.10 Q4 says no mandatory test label change; rows name tests as
  they are registered.
- Q: Does a "no test" row fail acceptance? → A: No, if it has a reason (for example "judged by human review, not a
  test").
- Q: What unparks this feature? → A: rc.2 exists and the owner gives Wave 0 activation in words; the unpark is
  recorded in the research ledger notes before any implementation task starts.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every research requirement mapped (Priority: P1)

**Independent Test**: Count research-derived requirements; count rows; they match, and each row has a test or a reason.

**Acceptance Scenarios**:

1. **Given** the requirement list, **Then** each requirement has at least one row.
2. **Given** a "no test" row, **Then** its reason is non-empty.

### User Story 2 - Missing and stale results visible (Priority: P2)

**Independent Test**: Planted rows naming a test with no result and a test with an old result appear as "missing" and
"stale" in the manual's view.

**Acceptance Scenarios**:

1. **Given** a planted missing result, **Then** the view shows "missing", not an empty cell or a pass.

### User Story 3 - Independent 10% check (Priority: P3)

**Acceptance Scenarios**:

1. **Given** the rows, **When** a second reader checks every tenth row, **Then** each checked row has agree or
   disagree recorded, and every disagreement is fixed or explained.

### Edge Cases

- A claim retired or merged in the paper: row kept with "retired" reason pointing to its record.
- A test renamed by engineering: the row is stale until updated; the view shows it.
- One test checks several requirements: allowed, one row per requirement.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every research-derived requirement MUST have at least one mapping row.
- **FR-002**: Each row MUST cite its source record and name an existing registered test or say "no test" with a reason.
- **FR-003**: Rows MUST hold no pass or fail status; the ledger alone owns status.
- **FR-004**: Missing and stale results MUST be shown as such, tested with planted rows.
- **FR-005**: A second reader MUST check 10% of rows (every tenth, rounded up) and record agreement per row.
- **FR-006**: Research MUST NOT change test names, labels or test code.
- **FR-007**: Nothing in this feature MUST start before rc.2, MG-1174 and Wave 0; the feature is never deleted or
  archived in a documentation restructure.
- **FR-008**: Research MUST NOT build the product, run CTest, install or run docs tools, call any provider or spend
  money, and MUST NOT read or cite private run outputs, sealed material or private paths in any output.

### Key Entities

- **Mapping row**: requirement id, source record, test name or "no test", reason.
- **Check record**: row checked, checker, agree or disagree, note.

## Success Criteria *(mandatory)*

- **SC-001**: 100% of research-derived requirements have a row.
- **SC-002**: 100% of planted missing and stale cases are shown as missing or stale.
- **SC-003**: At least 10% of rows independently checked; 0 unexplained disagreements.
- **SC-004**: While parked: 0 implementation tasks ticked.

## Assumptions

- MG-1174 defines the mapping file format and the read-only adapter.
- RP-173's traceability work gives the starting claim-to-evidence links.
