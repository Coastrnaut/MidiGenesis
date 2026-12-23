# Feature Specification: Refuse a header-only plan on import

**Feature Branch**: `feat/spec-ahead-4` | **Created**: 2026-12-22 | **Status**: Draft
**Input**: MG-1830 song import, operator: guard (CAP-0326, P-E-0060). AC-1: refuse header only plan: `mgl.compile.no_sections` printed.
Test `backlog.cap_0326.ac01_refuse_header_only_plan` [fail: planted: cli-ws-import-output where the refuse header only plan step is skipped].
**Source**: ledger MG-1830. Related: MG-1829, MG-1831 and MG-1607 change the same import command; merge note, different lines.

## Clarifications

### Session 2026-12-22

Answered with documented, reversible defaults (no owner question needed).

- Q: Which commands refuse a header-only plan? → A: `midigenesis_ws import` only; studio commands that take a plan as `--input` (they work in memory and may use a plan without sections for analysis) keep today's behaviour
- Q: When is the refusal made, before or after the song folder is created? → A: Before: the plan is read and checked before the target folder is touched, as every other read refusal
- Q: What does the message say besides the code? → A: "the plan has no sections and was not imported (mgl.compile.no_sections): add at least one SECTION line"

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A plan with no sections is refused (Priority: P1)

An operator imports an MGL plan that has only its header lines (version, title, key, tempo) and no section. Today the plan compiles with a
note `mgl.compile.no_sections` and the import makes an empty song without saying so. The import must refuse it and print the code.

**Why this priority**: an empty song made silently looks like a working import; the operator finds out only later.

**Independent Test**: import a header-only plan; the command fails with `mgl.compile.no_sections` printed and makes no song folder.

**Acceptance Scenarios**:

1. **Given** a plan with only `MGL 1`, `COMPOSITION`, `KEY` and `TEMPO` lines, **When** it is imported, **Then** the import is refused with the
   plan refusal (exit 5), the message contains `mgl.compile.no_sections`, and the target folder does not exist afterwards.
2. **Given** a plan with one section, **When** it is imported, **Then** it imports as today.

### Edge Cases

- A plan whose only problem is the missing sections and that also has other notes: the refusal names `mgl.compile.no_sections`.
- A plan with a real compile error and no sections: the compile error refusal comes first, as today (MG-1831 adds line and column).
- A header-only plan given together with `--journal`: refused the same way; the journal is not imported alone.
- A plan with sections but no tracks or notes: out of scope here (it imports as today).
- Studio commands that compile plans for other purposes (analysis, reports, `--input` runs in memory) are not changed; only
  `midigenesis_ws import` is guarded.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Importing an MGL plan whose compile reports `mgl.compile.no_sections` MUST be refused with the plan refusal code `ws.import.plan`
  and exit 5.
- **FR-002**: The refusal message MUST read "the plan has no sections and was not imported (mgl.compile.no_sections): add at least one
  SECTION line".
- **FR-003**: A refused import MUST leave the target as it was: not created when it was absent, unchanged when it already existed; no song
  is made.
- **FR-004**: A plan with at least one section MUST import unchanged.
- **FR-005**: Stored projects and existing songs MUST be unaffected; no stored field is added.

### Key Entities

- **Header-only plan**: an MGL plan with header lines and no `SECTION`.

## Success Criteria *(mandatory)*

- **SC-001**: 1 of 1 header-only plan is refused with exit 5 and the code printed; 0 folders are created.
- **SC-002**: 1 of 1 plan with a section still imports.
- **SC-003**: The planted fault (the guard skipped) makes the acceptance test fail.

## Assumptions

- The refusal reuses the existing plan-refusal code and exit 5 (an invalid plan), not a new code.
- Offline; no provider calls or spend in tests; no metric registry rows.
