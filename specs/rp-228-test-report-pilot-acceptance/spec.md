# Feature Specification: Test-report pilot acceptance (RP-228)

> **PARKED until rc.2.** Owner 2026-12-10 18:11 and 18:19 EST: the documentation system starts only after the next
> release candidate (rc.2). This feature is allocated and specified now, is not implemented before then, and is never
> deleted or archived during any documentation restructure.

**Feature Directory**: `specs/rp-228-test-report-pilot-acceptance`
**Created**: 2026-12-10
**Status**: Draft (PARKED)
**Input**: Research ledger RP-228 (P3; bound 2026-12-10 from alloc-research.md, owner 18:05 EST "Draft and bind
tonight"; steer.md 844e3741f). Acceptance (verbatim): "Criteria list with planted compatible and incompatible JUnit
fixtures; review verdict recorded; no product build, CTest run or provider call". Predecessors: owner Wave 0; unpark
after rc.2. The criteria feed engineering MG-1174 (backlog B19, the fixture pilot inside it); there is no reverse edge.
Governing record: steer.md 11.10 Q1 ("A Sphinx+Needs, pilot (Rec.)": pilot the test-report extension only if it is
compatible with the project's existing test result files).

## Owner basis (verbatim, PM relay, 2026-12-10 EST)

- **O-18:11**: "i want to add sphinx and new requiresments and spec kit retirement after the next release candidate. so
  the code is stabler and more amtrure, then we can add documentation. so its parked in the backlog. not to be delted
  during the documentation restructure"

## Context

Engineering will try one optional extension that shows test results inside the manual. Steer 11.10 Q1 allows it only
if it reads the project's existing test result files without changing them. Research writes the pass and fail
criteria for that pilot before engineering runs it, plus small made-up result files that should pass and fail, and
afterwards reviews the pilot's outcome independently.

**Terms used in this spec**

- **Test result file**: the existing JUnit-style XML file the test runner already writes; no new format.
- **Planted fixture**: a small made-up result file built to be compatible (should be accepted) or incompatible (should
  be refused or flagged), never a real run output.
- **Criterion**: one written pass or fail condition in plain English with the fixture that tests it.
- **Review verdict**: research's recorded PASS, FAIL or NOT ADOPTED for the pilot, with reasons per criterion.

## Clarifications

### Session 2026-12-10

Autonomous run: each question resolved with the recommended default (reversible research decision).

- Q: May any of this work start before rc.2? → A: No. The spec and tasks are written now; every implementation task
  stays unticked as "blocked: parked until rc.2".
- Q: Who runs the pilot? → A: Engineering, inside MG-1174, on fixtures only. Research writes criteria and fixtures and
  reviews; it never installs or runs the docs tools.
- Q: What counts as "compatible"? → A: The extension reads every planted compatible fixture with the same test count,
  pass, fail and skip numbers as the file itself, and needs no change to the file or to how tests are registered.
- Q: What happens if the pilot fails? → A: The verdict is NOT ADOPTED; the manual shows results through the read-only
  adapter of the mapping file (MG-1174 base scope) instead. No retry without a new owner decision.
- Q: Where are fixtures kept? → A: In this feature's research folder under `docs/lab/research-review-audit/rp-228/`,
  created only after unparking.
- Q: What unparks this feature? → A: rc.2 exists and the owner gives Wave 0 activation in words; the unpark is
  recorded in the research ledger notes before any implementation task starts.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Written criteria before the pilot (Priority: P1)

**Why this priority**: criteria written after a result can be bent to fit it.

**Independent Test**: The criteria list exists and is committed before engineering's pilot run commit.

**Acceptance Scenarios**:

1. **Given** the criteria list, **When** a reader checks each criterion, **Then** it names one planted fixture and the
   expected outcome in plain English.
2. **Given** the pilot commit, **Then** the criteria commit is older.

### User Story 2 - Planted compatible and incompatible fixtures (Priority: P2)

**Independent Test**: At least three compatible and three incompatible fixtures exist, each with its expected outcome.

**Acceptance Scenarios**:

1. **Given** a compatible fixture, **Then** its expected counts are written beside it.
2. **Given** an incompatible fixture (missing required field, wrong nesting, unknown status), **Then** the expected
   outcome is "refused or flagged", never "silently dropped".

### User Story 3 - Independent review verdict (Priority: P3)

**Independent Test**: A verdict file records PASS, FAIL or NOT ADOPTED with one line per criterion.

**Acceptance Scenarios**:

1. **Given** the pilot's outputs, **When** research compares them with the criteria, **Then** every criterion has a
   result and a reason.

### Edge Cases

- A fixture the extension accepts but counts wrongly: FAIL for that criterion.
- An extension that needs a network download or a new test label: NOT ADOPTED (steer 11.10 Q2 and Q4).
- Pilot never run because B18 (locked docs environment) is not ready: the verdict stays open; the feature stays parked.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The criteria list MUST give each criterion in plain English with one planted fixture and its expected
  outcome.
- **FR-002**: The fixture set MUST hold at least three compatible and three incompatible made-up result files.
- **FR-003**: The criteria and fixtures MUST be committed before engineering's pilot run.
- **FR-004**: The review MUST record PASS, FAIL or NOT ADOPTED with a reason per criterion.
- **FR-005**: Research MUST NOT build the product, run CTest, install or run docs tools, or call any provider.
- **FR-006**: No real run output or private path MUST appear in a fixture.
- **FR-007**: Nothing in this feature MUST start before rc.2 and the owner's Wave 0 activation; the feature is never
  deleted or archived in a documentation restructure.

### Key Entities

- **Criterion row**: id, condition in words, fixture name, expected outcome.
- **Fixture**: file name, kind (compatible or incompatible), expected counts or expected refusal.
- **Verdict**: overall result, per-criterion result and reason, pilot commit reviewed.

## Success Criteria *(mandatory)*

- **SC-001**: 100% of criteria have a fixture and an expected outcome.
- **SC-002**: At least 6 fixtures (3 compatible, 3 incompatible).
- **SC-003**: The verdict covers 100% of criteria; 0 product builds, CTest runs or provider calls by research.
- **SC-004**: While parked: 0 implementation tasks ticked.

## Assumptions

- rc.2 and Wave 0 activation come before any unparking; the owner names the date.
- MG-1174 keeps the pilot on fixtures only, as backlog B19 says.
- The test result format stays the one the test runner writes today.
