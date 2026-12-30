# Feature Specification: Criterion T05 of the release quality report names only tests that exist

**Feature Branch**: `feat/g17-audit-faults-2`

**Created**: 2026-12-29

**Status**: Draft

**Input**: MG-5343: "Quality-gate T05 names tests that still exist." Acceptance: AC-1 T05 lists only registered tests and is met on a
green gate, and a missing test still fails T05; AC-2 the other criteria are unchanged.

## Background

The *release quality report* (MG-291) says for each criterion T01 to T11 whether a recorded test run meets it. A criterion names the
tests it needs. A *registered* test is one that the current build can run.

**The fault**: T05 names seven tests. Four of them (research register, protocol, owner review, active scope) are no longer registered
since the owner's decision 96 of 2026-12-14. A new report can therefore never show T05 as met, however good the product is.

## Clarifications

### Session 2026-12-29

- Q: Are the four old checks brought back as tests? → A: No. Taking them out was the owner's decision 96. The protocol check can still be
  run by hand.
- Q: Does T05 then promise less? → A: Yes, and its title says so: it names only what the three remaining tests check, the threat model,
  the ledger and the architecture.
- Q: What about the report that is in the repository? → A: Its recorded test run stays as it is. Only the entry T05 is brought in line,
  because the check compares every entry with a new calculation from that run. All seven tests passed in that run, so T05 stays met.
- Q: Is the new check for registered tests made for the other criteria too? → A: No. Their tests are registered today, and they are not
  to change here.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A good test run meets T05 (Priority: P1)

A maintainer makes a new quality report after a test run in which everything passed.

**Why this priority**: this is the fault. The report shows a failure that is none.

**Independent Test**: a made-up test run in which every test named by a criterion passed.

**Acceptance Scenarios**:

1. **Given** a run in which every registered test passed, **When** the report is made, **Then** T05 is met with "3 of 3 mapped tests
   passed".
2. **Given** the list of tests that the build can run, **When** it is compared with T05, **Then** every test of T05 is in it.

---

### User Story 2 - A missing or failed test still fails T05 (Priority: P1)

**Why this priority**: the criterion must keep its worth.

**Independent Test**: a made-up test run without the threat model test.

**Acceptance Scenarios**:

1. **Given** a run without the threat model test, **When** the report is made, **Then** T05 is not met and names that test.
2. **Given** the report in the repository with that test taken out of its recorded run, **When** it is checked, **Then** the check fails
   at T05.

### Edge Cases

- One of the three tests is taken out of the build later: the check of User Story 1, scenario 2 fails and names it.
- The list of registered tests is not given (check run by hand): that one case is skipped, and the output says so.
- The list of registered tests cannot be read: that case fails.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: T05 MUST name exactly the tests for the threat model, the ledger and the architecture.
- **FR-002**: The title of T05 MUST name what these tests check, and nothing else.
- **FR-003**: T05 MUST not be met when one of its tests is missing from the recorded run, failed or was not run, and the report MUST name
  the test.
- **FR-004**: An automatic check MUST fail when T05 names a test that is not registered.
- **FR-005**: The names, tests and results of all other criteria MUST stay the same.
- **FR-006**: In the report in the repository only the entry T05 MUST change. Its recorded test run MUST stay as it is.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In a run where all registered tests pass, 3 of 3 tests of T05 pass.
- **SC-002**: With 1 of the 3 tests missing, T05 is not met in 100 % of the tested cases.
- **SC-003**: 10 of the 11 automatic criteria are the same as before.
- **SC-004**: The new checks are red on the commit that adds them and green at the tip of the branch.

## Assumptions

- The report is for maintainers. Nothing in the program for users changes.
- No network, no provider, no spend and no personal data are involved. The tests use made-up runs.
- A new full report is made by a maintainer at the next release candidate, not here.
