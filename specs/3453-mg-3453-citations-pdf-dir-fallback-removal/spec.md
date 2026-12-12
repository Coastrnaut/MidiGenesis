# Feature Specification: Citation check drops the old docs/pdf fallback

**Feature Branch**: `chore/lane-d-cleanup`

**Created**: 2026-12-12

**Status**: Draft

**Input**: User description: "MG-3453: the citation integrity check searches only docs/lab/pdf by default; the report is byte-identical except the searched-folder list (research cleanup lane D, LD-01)."

## Clarifications

### Session 2026-12-12

Answered by the agent with documented, reversible defaults.

- Q: Does the change need its own test? → A: Yes, one case in the existing cache group that the default is exactly one folder, `docs/lab/pdf`; it fails on the old code.
- Q: Is the recorded release report re-generated? → A: No, it is a dated record of its run (FR-004).
- Q: Which inputs are compared? → A: The test suite's planted paper and planted cache files in a temporary copy; no real cache is read.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - One default place for cached papers (Priority: P1)

A maintainer runs the citation check without naming a cache folder. It looks in the one folder the project uses,
`docs/lab/pdf`, and reports that folder only.

**Why this priority**: `docs/pdf` no longer exists; a second, dead default makes the report name a folder nobody has.

**Independent Test**: run the check before and after the change on the same planted inputs and compare the reports.

**Acceptance Scenarios**:

1. **Given** planted inputs with a `docs/lab/pdf` folder, **When** the check runs with its defaults before and after the
   change, **Then** the JSON reports differ only in that the searched-folder list loses `docs/pdf`, and the text reports
   are byte-identical.
2. **Given** the same inputs, **When** a cache folder is named explicitly, **Then** both reports are byte-identical.
3. **Given** no cache folder at all, **When** the check runs with its defaults, **Then** it still reports "cache absent"
   and does not fail.


### Edge Cases

- Only an old `docs/pdf` folder exists: it is no longer found and the check reports "cache absent"; naming the folder explicitly still works.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: With no cache folder named, the check MUST search `docs/lab/pdf` only.
- **FR-002**: With `docs/lab/pdf` present, every byte of the reports MUST stay the same except the removed `docs/pdf` entry of the searched-folder list.
- **FR-003**: With a cache folder named, every byte of the reports and the printed verdict MUST stay the same.
- **FR-005**: A test MUST fail if a second default cache folder is added.
- **FR-004**: The recorded release report under `docs/lab/engineering/` MUST NOT change (it is a dated record).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 4 of 4 citation test groups (recount, cache, keys, pins) pass before and after.
- **SC-002**: In the default comparison exactly 1 list entry is removed and 0 other bytes differ; in the explicit comparison 0 bytes differ.

## Assumptions

- The comparison uses planted inputs in a temporary copy of the needed files, never registered inputs.
- The check stays a Python script (named exception).
