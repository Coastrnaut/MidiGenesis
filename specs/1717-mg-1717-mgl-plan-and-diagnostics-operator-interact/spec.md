# Feature Specification: MGL operator interaction: lex exit code, genre notice, section-local parameter (MG-1717)

**Feature Branch**: `feat/r7-g047-mgl` (group branch; no feature branch)
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-1717, "MGL plan and diagnostics, operator: interact" (source CAP-0261; P-E-0057, R-IDEA-42329:res1,
RR14-0002, RR21-0002, NA-0616). AC-1 lex failure exits 4 on every MGL command; AC-2 (AC-4 merged) requested genre used
or a named fallback; AC-3 one section's parameter changes only that section.

## Probe (slot build at the branch start)

On a plan whose TEMPO line holds a non-ASCII character (a lex failure, `mgl.lex.non_ascii`): `validate`, `format`,
`diff`, `compile`, `inspect`, `revision`, `patch`, `registers`, `contrast`, `effects` and `fill` exit 4.
`fix-preview` exits 5 ("no problem offers a fix"), `spec SPEC --plan PLAN` exits 5, and `fuzz PLAN` exits 0.
AC-2: `generate --prompt "a techno song"` uses preset techno; a listed genre word with no preset ("punk") gives the
notice `... using the default preset progressive_trance ...; "punk" names no preset (did you mean rock?)` (MG-3743).

## Clarifications

### Session 2026-12-22

- Q: Which diagnostics count as a lex failure? → A: An error whose code starts with `mgl.lex.` in the text parse of
  the plan; parse errors of other kinds keep each command's present behaviour.
- Q: For fuzz with several seed plans, is one bad seed enough to refuse? → A: Yes, the first PLAN that fails to lex
  stops the run with exit 4 and its file name, before any case runs (no partial fuzz report).
- Q: Which parameter does the AC-3 test change? → A: `PARAM rest` on a melodic engine track in the middle section of a
  three-section plan, compiled with one fixed seed; notes are compared per section by start tick.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A plan that cannot be read always says so the same way (Priority: P1)

An operator scripts several MGL commands. A plan with a character the language cannot read makes every command exit 4
with the lex diagnostic, so one exit-code check covers all commands.

**Independent Test**: `backlog.cap_0261.ac01_lex_failure_exits_4` runs every MGL command that reads a PLAN on a
lex-failing plan and requires exit 4 and the `mgl.lex.` code on standard error.

**Acceptance Scenarios**:

1. **Given** a plan with `mgl.lex.non_ascii`, **When** `fix-preview`, `spec SPEC --plan PLAN` or `fuzz PLAN` runs,
   **Then** it exits 4 and prints the lex diagnostic.
2. **Given** the same plan, **When** any other PLAN-reading MGL command runs, **Then** it still exits 4.

### User Story 2 - The genre asked for is used or named (Priority: P2)

**Independent Test**: `backlog.cap_0261.ac02_genre_used_or_named_fallback`.

**Acceptance Scenarios**:

1. **Given** `--prompt "a techno song"`, **When** generate runs offline, **Then** the preset used is techno.
2. **Given** `--prompt "a punk song"` (a genre word without a preset), **When** generate runs, **Then** the notice names
   "punk" and the preset used instead.

### User Story 3 - One section's parameter stays in that section (Priority: P2)

**Independent Test**: `backlog.cap_0261.ac03_section_parameter_local`.

**Acceptance Scenarios**:

1. **Given** a three-section plan, **When** one track gets `IN B { PARAM ... }` for the middle section only, **Then**
   every note of sections A and C is identical to the plan without it, and section B changes.

### Edge Cases

- `fuzz` treats a seed plan that cannot be lexed like the other commands (exit 4) instead of fuzzing it.
- A SPEC file (JSON) that is bad keeps its own spec findings and exit code; only the `--plan` PLAN is lex-checked.
- A parse error that is not a lex error keeps each command's current behaviour (out of scope).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `mgl fix-preview`, `mgl spec SPEC --plan PLAN` and `mgl fuzz PLAN...` MUST exit 4 with the lex diagnostics
  when a PLAN fails to lex.
- **FR-002**: The other MGL commands keep exit 4 on a lex failure (guarded by the test).
- **FR-003**: The offline prompt parser MUST use a preset its genre words name, or print a notice naming the requested
  genre word and the preset used (existing behaviour, guarded).
- **FR-004**: A PARAM set for one section of one track MUST leave every note outside that section unchanged.
- **FR-005**: No diagnostic code is added or renamed; plans that lex keep their current output byte for byte.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 14 of 14 PLAN-reading MGL commands exit 4 on the lex-failing plan.
- **SC-002**: 2 of 2 genre cases (preset used, named fallback) hold.
- **SC-003**: 0 notes differ outside the changed section; at least 1 differs inside it.

## Assumptions

- "Every MGL command" means every `midigenesis mgl` subcommand that reads a PLAN file; commands without a PLAN
  (`schema`, `examples`, `coverage`, `grammar`, `scaffold`, `spec --prompt spec`) are out of scope.
- "The offline brief parser" is the offline prompt reader of `midigenesis generate --prompt`; the composer brief
  (JSON) refuses an unknown genre field with a message naming it, which is a refusal, not a fallback.
