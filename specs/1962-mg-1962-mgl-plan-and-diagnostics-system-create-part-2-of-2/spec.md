# Feature Specification: Theme bar count leaves out the upbeat (MG-1962)

**Feature Branch**: `feat/r7-g050-mgl`

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-1962 (source CAP-0409, actor system, artifact MGL plan and diagnostics). AC-1: "A theme with a pickup gives no
bar_sum or barline finding in lint. Test mgl.lint_pickup [fail: The pickup example raises bar_sum.]"

## Background

A THEME may name an upbeat (`PICKUP 1/4` inside the theme, MG-1478): its first notes up to that length come before beat 1
of the section. The lint rule `lint.theme.barline_crossing` already counts the theme from the bar that holds the upbeat.
The lint rule `lint.theme.bar_sum` does not: it adds the upbeat to the bars. Today a plan with `PICKUP 1/4` and
`THEME M { PICKUP 1/4; MOTIF G4 C5 E5 G5 C6 }` (one upbeat quarter, then one full 4/4 bar) gets the warning
"THEME M lasts 5/4 whole notes, which is not a whole number of 1-whole-note bars", although the theme is correct.

## Clarifications

### Session 2026-12-22

Autonomous run: each answer is the recommended option, recorded as a reversible lead decision.

- Q: What exact words does the bar-sum warning use for a theme with an upbeat that still does not fill whole bars? → A: The
  existing sentence with the length after the upbeat and the upbeat named: "THEME M lasts 1/2 whole notes after its 1/4
  upbeat, which is not a whole number of 1-whole-note bars"; the hint keeps its form ("add X (a rest or a longer last
  note) to fill N bar(s)", plus ", or shorten it to N bar(s)" when at least one whole bar is there), counted after the
  upbeat. No MG-750 fixer reads this message, so no fix changes.
- Q: Which test program and plans prove the rule? → A: One new check program in the MGL test folder lints in-memory plans
  (the two User Story 1 examples, the short pickup theme, a 5/4 theme without upbeat with its old message pinned word for
  word); the test `mgl.lint_pickup` runs it. The planted fault is a test-only switch-free rerun: the program also lints the
  pickup example as a theme without its PICKUP item but with the same notes, which must still be warned (showing the
  check would catch counting the upbeat in the bars).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A correct theme with an upbeat lints clean (Priority: P1)

A plan author (a person or the AI planner) writes a theme with an upbeat followed by whole bars. Lint reports no bar-sum
and no bar-line finding for it, so the planner's repair loop is not sent after a problem that does not exist.

**Why this priority**: it is the whole acceptance criterion; a false warning becomes a refusal reason when lint warnings
are enforced and wastes a repair turn.

**Independent Test**: lint the pickup example and check that neither `lint.theme.bar_sum` nor
`lint.theme.barline_crossing` is reported for THEME M.

**Acceptance Scenarios**:

1. **Given** a plan with `PICKUP 1/4`, one 4/4 section and `THEME M { PICKUP 1/4; MOTIF G4 C5 E5 G5 C6 }` played by a
   track, **When** it is linted, **Then** no `lint.theme.bar_sum` and no `lint.theme.barline_crossing` finding names M.
2. **Given** the same theme with an explicit `RHYTHM 1/4 1/4 1/4 1/4 1/4`, **When** it is linted, **Then** the result is
   the same (no bar-sum, no bar-line finding).

### User Story 2 - Real bar-sum problems are still found (Priority: P1)

A theme whose notes after the upbeat do not fill whole bars still gets the bar-sum warning, and every theme without an
upbeat gets exactly the findings and messages it got before.

**Why this priority**: the fix must not hide real problems or change any existing output.

**Independent Test**: lint a theme with an upbeat whose remaining notes fill neither whole bars nor (with the upbeat)
whole bars, and a theme without an upbeat that is not a whole number of bars; both are warned; the second warning's text
is byte-identical to the text before this change.

**Acceptance Scenarios**:

1. **Given** `THEME M { PICKUP 1/4; MOTIF G4 C5 E5 }` in 4/4 (upbeat 1/4, then 2/4), **When** linted, **Then**
   `lint.theme.bar_sum` is reported for M and its message says the length is counted after the upbeat.
2. **Given** a theme without an upbeat lasting 5/4 in 4/4, **When** linted, **Then** the bar-sum message is unchanged.

### Edge Cases

- A theme whose total length, upbeat included, is a whole number of bars (the last bar shortened by the upbeat, as in
  printed music) was accepted before and stays accepted: no new finding appears for any theme.
- A theme with its own METER: the bar is that metre, as before (a theme cannot have both PICKUP and METER; the parser
  already refuses that).
- An upbeat longer than one bar: the bars after it are counted the same way.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The bar-sum lint rule MUST NOT report a theme with an upbeat when the length after its upbeat is a whole
  number of bars.
- **FR-002**: The bar-sum lint rule MUST keep accepting a theme whose total length (upbeat included) is a whole number of
  bars; no theme that had no bar-sum finding before gets one now.
- **FR-003**: A theme with an upbeat that meets neither FR-001 nor FR-002 MUST still be reported with code
  `lint.theme.bar_sum`; its message names the length after the upbeat and the upbeat, and its fix hint gives the length to
  add or the shorter whole-bar length, counted after the upbeat.
- **FR-004**: For a theme without an upbeat, the bar-sum finding (code, severity, location, message, hint) MUST be
  byte-identical to before.
- **FR-005**: The bar-line rule MUST report no finding for the pickup example (it already counts the upbeat; the test pins
  it).
- **FR-006**: The MGL grammar, the parser, the compiler output and every diagnostic code MUST stay unchanged; old `.mgl`
  files load unchanged.
- **FR-007**: The CTest test `mgl.lint_pickup` MUST pass on the fix and fail on the planted fault "the upbeat is counted
  in the bars" (the pickup example raises bar_sum).

### Key Entities

- **Theme upbeat**: the theme's first notes up to its PICKUP length; they sound before beat 1.
- **Bar-sum finding**: the lint warning `lint.theme.bar_sum` with message, hint and location.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The two pickup examples of User Story 1 lint with 0 bar-sum and 0 bar-line findings for their theme.
- **SC-002**: The short pickup theme of User Story 2 gets exactly 1 bar-sum finding.
- **SC-003**: The existing lint and fixit golden files and tests pass with no change to any recorded output.
- **SC-004**: With the planted fault, `mgl.lint_pickup` fails.

## Assumptions

- The theme's upbeat is the one MG-1478 defines (the theme's PICKUP item); the document-level PICKUP alone does not make a
  theme's first notes an upbeat.
- No provider calls, no spend, no metric registry rows.
