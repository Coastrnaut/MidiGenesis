# Feature Specification: Cantus harmonisation shows the candidates it rejected

**Feature Branch**: `platform/macos-arm64` (macOS music lane; spec folder `specs/1541-mg-1541-generation-engines-musician-create-part-1-of-2-part-7`)

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-1541 (generation engines, musician: create, part 7: counterpoint engine, cantus harmonisation; source
CAP-0180; nearest MG-634, MG-033, MG-283). AC-7: harmonising a fixed cantus with backtracking reports the chosen result
next to the candidates it rejected and the rule each broke. Test `backlog.cap_0180.ac07_cantus_backtracking_shows_rejects`
[fail: only the chosen result is shown, with no rejected candidates]. Lane rules (lead, 2026-12-12 15:15 EST): code
only in src/generators, src/arrange, src/composer, src/theory and their tests; tests written and compiled, not run.

## Clarifications

### Session 2026-12-12

Autonomous run: each answer is the recommended reversible default (no blocking questions, owner rule 2026-12-04).

- Q: Which harmoniser is "harmonising a fixed cantus with backtracking"? → A: The MG-029 first-species counterpoint search (`generateFirstSpecies`), a depth-first search that backtracks over the cantus. The traced form returns exactly the line the untraced form returns for the same cantus, key, options and seed.
- Q: Which rules can a rejection name? → A: The search's own rules, with the MG-029 checker's names where they exist: `out-of-scale`, `dissonance`, `perfect-start`, `perfect-end`, `leap`, `voice-crossing`, `range`, `parallel-perfect`, and `dead-end` for a candidate that was tried but left no complete line after it (backtracking).
- Q: How large may the report get? → A: Each distinct (position, pitch, previous pitch, rule) is listed once, at most 256 entries in search order; the total count of rejections is always given, so a cut list says so.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See why the counterpoint went this way (Priority: P1)

A musician harmonises their cantus and wants to see, beside the result, which notes the engine tried or ruled out and
which rule each one broke, so they can judge the result and change the cantus or the rules.

**Why this priority**: the whole acceptance criterion.

**Independent Test**: a C major cantus with a fixed seed.

**Acceptance Scenarios**:

1. **Given** a cantus and seed, **When** it is harmonised with the trace, **Then** the chosen line equals the line the
   plain harmoniser returns for the same inputs.
2. **Given** the trace, **Then** it lists at least one rejected candidate, each with a position, a pitch and one of the
   named rules.
3. **Given** each rejection other than `dead-end`, **When** its rule is checked independently, **Then** the candidate
   really breaks it.
4. **Given** the trace's text lines, **Then** they show the chosen line first and the rejected candidates after it.
5. **Given** an empty cantus, **Then** `counterpoint.empty` is returned as before.

### Edge Cases

- An infeasible cantus: `counterpoint.infeasible` as before; the traced form returns the same error.
- More than 256 distinct rejections: the list is cut at 256 and the total states the full count.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A traced harmoniser MUST return the chosen line and the rejected candidates (position, pitch, previous
  counterpoint pitch or none, rule).
- **FR-002**: The traced and plain harmonisers MUST give the same line for the same inputs; the plain harmoniser's
  output stays byte-identical to today's.
- **FR-003**: Rule names MUST be those of the Clarifications; each rejection MUST name the first rule the candidate
  broke in the search's order (scale, consonance, perfect edge, leap, pair rules, dead end).
- **FR-004**: Distinct rejections are listed once, at most 256, with a total count.
- **FR-005**: A text form MUST show the chosen line first, then each rejection (position, pitch, rule).
- **FR-006**: Deterministic; Qt-free core.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Traced line equals plain line in 100% of the test seeds.
- **SC-002**: At least one rejection is shown for the test cantus; 100% of non-dead-end rejections verified.

## Assumptions

- Showing the trace in the studio commands, MCP (`melody_tools`) or GUI is outside this lane and is requested.
- Tests are written and compiled, not run (owner direction 2026-12-12).

## Dependencies

- MG-029 counterpoint (`src/theory/voice_counterpoint_instruments.cpp`).
- CLI/MCP lanes for display; lead for audit rows.
