# Feature Specification: One error per duplicate definition in `mgl validate --lint` (MG-3001)

**Feature Branch**: `feat/spec-ahead-8`
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-3001, capability cli-mcp / cli-mgl-validate-output (scheduling group R7-G054). AC-1: "duplicate definition
gives one root error with cascades grouped"; a planted run where it does not must be rejected.

## Context

A plan that declares a name twice (two `SECTION A`, two `THEME T`, two `TRACK LEAD`, two `HARMONY H`, two `PHRASE P`)
gets two errors for the same mistake in `midigenesis mgl validate --lint` text output: the validation error
`mgl.sem.duplicate_name` (at the name) and the lint error `lint.names.duplicate` (at the start of the same line). The
summary line counts both. When the plan has any validation error, the lint also prints one "skipped <rule>: the plan
has validation errors (fix them first)" line per skipped rule, five lines with the same reason in a typical plan.
Observed on a read-only build drop of main, a plan with three duplicates and two unknown instruments printed 8 errors
and 5 skipped lines for 5 mistakes. The harmony case also reads "duplicate harmonie name", a misspelt kind word.

MG-1723 already prints "each problem once": a validation diagnostic that a paired lint rule repeats on the same line is
left to the lint line, because the lint line carries the fix. Duplicate names are not in its pairs.

**Smallest testable reading of AC-1**: in `mgl validate --lint` text output, each duplicate definition gives exactly
one error line (the root error; its repeat on the same line is not printed), the summary counts it once, and rules
skipped for the same reason are grouped into one line. Plain `mgl validate` already prints one error per duplicate and
keeps doing so.

## Clarifications

### Session 2026-12-22

Autonomous run: each answer is the documented default, recorded as a reversible lead decision.

- Q: Which output streams carry the lines after the change? → A: The same as today: validation errors on standard
  error, lint findings, skipped lines and the summary on standard output.
- Q: Does a validation error that is no longer printed still affect the exit code? → A: Yes; the exit code is computed
  from all validation diagnostics as today.
- Q: Do the studio commands that report lint results (`studio plan` and similar JSON reports) change? → A: No; only the
  `mgl validate --lint` text output and the harmony kind word change.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - One error per duplicate (Priority: P1)

A person or an AI planner validates a plan with a name declared twice and sees one error for it, with the fix, and a
summary that counts it once.

**Why this priority**: it is the ledger acceptance; double errors make a plan look twice as broken and cost repair
turns.

**Independent Test**: validate with `--lint` a planted plan holding one duplicate of each of the five kinds; the output
has exactly five duplicate error lines and the summary's error count equals the error lines printed.

**Acceptance Scenarios**:

1. **Given** a plan with `SECTION A` declared on lines 5 and 6, **When** `mgl validate --lint` runs, **Then** line 6
   gets one error line, which names line 5 and carries the rename fix, and no second error line for line 6.
2. **Given** a plan with one duplicate of each kind (section, harmony, theme, phrase, track), **When** it runs,
   **Then** five duplicate error lines are printed and `errors=` counts five for them.
3. **Given** a planted output that still prints both errors for one duplicate, **When** the test reads it, **Then** the
   test rejects it.

---

### User Story 2 - Skipped rules grouped (Priority: P2)

When validation errors stop several lint rules, the person sees one line naming all of them and the reason.

**Why this priority**: the ask names "cascades grouped"; the skipped lines are the cascade of any validation error.

**Independent Test**: the plan of US1 prints one skipped line that lists the skipped rules in their order, instead of
one line per rule.

**Acceptance Scenarios**:

1. **Given** five rules skipped with the reason "the plan has validation errors (fix them first)", **When** the output
   is printed, **Then** one line `<file>: skipped 5 rules: <rule>, <rule>, ...: <reason>` lists them in the lint's
   order.
2. **Given** exactly one rule skipped for a reason, **When** the output is printed, **Then** the line keeps today's form
   `<file>: skipped <rule>: <reason>`.
3. **Given** rules skipped for two different reasons, **When** printed, **Then** one line per reason, in the order each
   reason first appears.
4. **Given** a planted output that prints one skipped line per rule for a shared reason, **When** the test reads it,
   **Then** the test rejects it.

---

### User Story 3 - The harmony kind word reads right (Priority: P3)

A person reading a duplicate-harmony error sees the right word.

**Why this priority**: a small wording fault in the same message; it does not change which errors are shown.

**Independent Test**: a duplicate HARMONY gives "duplicate harmony name 'H'".

**Acceptance Scenarios**:

1. **Given** two `HARMONY H`, **When** validated, **Then** the message is `duplicate harmony name 'H'`; the section,
   theme, track and phrase messages are unchanged.

### Edge Cases

- A JSON plan has no line numbers; MG-1723's pairing needs a known line, so both errors stay as today. Grouping of
  skipped rules still applies.
- A name declared three times gives one error line per later declaration (two), each once.
- A duplicate whose lint line is missing (for example a lint rule that bails out) keeps the validation error, so a
  duplicate is never silent.
- Every output listed in FR-005 keeps its content; only the text output of `--lint` and the harmony kind word change.
- A phrase named like a theme gives `mgl.motif.duplicate_name` and `lint.names.duplicate` on the same line; it is
  printed once like the other duplicates.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: In `mgl validate --lint` text output, a `mgl.sem.duplicate_name` error, or a `mgl.motif.duplicate_name`
  error (a phrase with a theme's name), MUST NOT be printed when a `lint.names.duplicate` finding is printed for the
  same line; the lint line (which names the first declaration and the
  fix) stands as the one error for that duplicate.
- **FR-002**: The summary line's error count MUST equal the error lines printed (the MG-1723 rule).
- **FR-003**: When two or more lint rules are skipped with the same reason, the text output MUST print one line
  `<file>: skipped N rules: <rule>, ...: <reason>`, rules in the lint's order; a reason with one rule keeps
  `<file>: skipped <rule>: <reason>`; one line per reason, in the order each reason first appears.
- **FR-004**: The duplicate-name message for harmonies MUST read `duplicate harmony name '<name>'`; the other four kinds
  keep their text.
- **FR-005**: Plain `mgl validate` text, `--json`, `--lint --json`, the MCP `mgl_validate` tool, the studio lint JSON
  reports, the output streams, exit codes (still computed from every validation diagnostic) and the repair-turn content
  MUST keep their current content, apart from the FR-004 word wherever the message appears.
- **FR-006**: A planted run that prints both errors for one duplicate, or one skipped line per rule for a shared reason,
  MUST be rejected by the test.

### Key Entities

- **Duplicate definition**: a section, harmony, theme, phrase or track name declared again after its first
  declaration.
- **Skipped-rule group**: the lint rules skipped for one reason, in the lint's order.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For a planted plan with 5 duplicates and no other mistakes, the text output shows 5 error lines and
  `errors=5`; today it shows 10 and `errors=10`.
- **SC-002**: For the same plan, the skipped rules appear on 1 line instead of one line each.
- **SC-003**: Both planted faults of FR-006 are rejected.
- **SC-004**: The MG-1723 summary test and the JSON and MCP parity tests pass with no change to their expected values.

## Assumptions

- "Root error" is the one line kept per duplicate. Following MG-1723, the lint line is kept because it carries the fix
  and names both declarations; the validation error is still produced and still decides the exit code and the JSON.
- "Cascades" are the repeated error and the skipped-rule lines; grouping changes only how they are printed.
- No MGL grammar change, no prompt template change, no metric row, no CHART change: the CHART does not read this text
  output. The FR-004 word also reaches repair turns as diagnostic content; that is message content, not a prompt
  template change.
- Offline; no provider call in any test.

## Notes

- Dependencies: MG-1723 (passed; its pairing rule). Shared files: the `mgl validate` CLI code (also touched by MG-3002
  and MG-3010 in this group), the semantic check (MG-1966, MG-2269), tests/mgl/CMakeLists.txt.
- Rulings needed: none.
- Split: not needed (about 2 h).
