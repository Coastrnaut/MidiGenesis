# Feature Specification: Bounded-domain screen of the role tools (Q9 rule v2, section 9 domains)

**Feature Branch**: `feat/r7-g134-roles` (group R7-G134, slot 3)
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-1956 (CAP-0406; actor system, artifact MCP and role tools; nearest MG-191, MG-198). AC-1: "Use the
q9-rule-v2 section 9 domain table: every enum, boolean or integer value up to width 128; min, max, default plus 16 even
and 16 seeded points otherwise; 32 declared plus 32 control seeds. Full product up to 100,000 combinations, else a
pairwise covering design with its size stated. Report every collision; never suppress". The domain table is in
`docs/lab/research-review-audit/agents-1210b/q9-q11/q9-rule-v2.md` section 9 (the 9d tool screen).

## Measured today (before this feature)

- Nothing runs a role's tools over their declared parameter domain. The registered Q9 rule's 9d screen ("every
  note-producing tool offered to either arm is run over its declared parameter domain") has no implementation.
- The 9a and 9b parts of the rule exist (MG-2153 reference guard). The 9c matcher (rule sections 3 to 6: events,
  exact and near runs, triviality filter, thresholds) and the frozen reference list R are not in the repository.

## Clarifications

### Session 2026-12-22

Autonomous run (owner's standing rule: routine reversible choices take the recommended default; recorded here).

- Q: Where do the 16 evenly spaced points lie? → A: Strictly inside the range: min + (max - min) * i / 17 for i = 1..16
  (min and max are already in the domain).
- Q: Are the points of a wide integer parameter integers? → A: Yes; each point is rounded to the nearest integer (halves
  up) and duplicates are dropped, with the shortfall reported.
- Q: How are the 16 seeded points drawn? → A: Uniformly in the range from a fixed pseudo-random generator seeded by the
  screen seed, the tool name and the parameter name; duplicates of earlier values are redrawn up to 1,000 times, then
  the shortfall is reported.
- Q: How are collisions of a tool without a seed parameter counted? → A: In the declared range (the pass rule needs 0
  there); the control range applies only to seed values labelled control.
- Q: Is "absent" a value of an optional parameter in the pairwise design too? → A: Yes; it is one more value of that
  parameter in both the product and the design.

### Session 2026-12-23

Answers are the independent reader's repair sentences (reader ae11, 2026-12-23).

- Q: Is the limit for a stepped range 128 steps or 128 values? → A: 128 values: a wider integer or real with a declared step and at most 128 values on that step gives every value on the step (FR-001).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Each offered tool's declared domain is enumerated by the table (Priority: P1)

A researcher preparing the 9d screen (or an engineer checking a tool) asks for the declared domain of a tool as a role
is offered it. The answer lists, per parameter, the values the screen will use, following the section 9 table exactly,
and says which parameters could not be covered exhaustively.

**Why this priority**: The AC's first sentence; everything else uses these domains.

**Independent Test**: Planted tool schemas with one parameter of every kind give exactly the table's values.

**Acceptance Scenarios**:

1. **Given** a boolean or enum parameter, **When** its domain is built, **Then** it holds every value.
2. **Given** an integer parameter with a range of width at most 128, **When** its domain is built, **Then** it holds every
   integer of the range.
3. **Given** a wider integer, or a real, parameter with a declared step, **When** its domain is built, **Then** it holds
   every value on that step when there are at most 128 of them; otherwise it is treated as having no discretisation.
4. **Given** a wider integer or real parameter with no step, **When** its domain is built, **Then** it holds the minimum,
   the maximum, the default (when declared), 16 evenly spaced points and 16 seeded points (distinct values, in range,
   the same for the same screen seed; integers rounded for an integer parameter), and the parameter is marked not
   exhaustive.
5. **Given** a seed parameter, **When** its domain is built, **Then** it holds a declared range of 32 seeds and a disjoint
   control range of 32 seeds, each value labelled declared or control.
6. **Given** a parameter of another kind (free text, list, object), **When** its domain is built, **Then** it is reported
   as not covered (never claimed exhaustive) and the screen uses only its absence when it is optional, or refuses the
   tool when it is required.

---

### User Story 2 - Combinations are the full product when small, otherwise a stated pairwise design (Priority: P1)

The screen runs every combination when the full cross product has at most 100,000 elements. When it is larger, the
screen runs a covering design in which every pair of values of any two parameters occurs at least once, and the report
states its size and that it is pairwise, not exhaustive.

**Independent Test**: A product of 100,000 is run in full; a product of 100,001 or more is replaced by a pairwise design
whose every value pair is checked to occur, and whose size is stated.

**Acceptance Scenarios**:

1. **Given** domains whose product is at most 100,000, **When** combinations are built, **Then** every element of the
   product is built once, in a fixed order, and the report says "full product" with its size.
2. **Given** domains whose product is above 100,000, **When** combinations are built, **Then** every pair of values of
   every two parameters occurs in at least one combination, the report says "pairwise covering design" with its size
   and the full product size, and the design is the same on every run.

---

### User Story 3 - Every collision is reported (Priority: P1)

Each combination is run through the tool, offline, and its output goes to a collision check. Every collision is listed
with the tool, the combination and the seed range it came from; none is merged, capped or dropped, and the report
separates declared-range from control-range collisions.

**Independent Test**: A planted collision check that flags several outputs; the report lists each one; a planted
screen that keeps only the first collision is caught.

**Acceptance Scenarios**:

1. **Given** a check that flags N outputs, **When** the screen runs, **Then** the report lists N collisions with their
   combinations.
2. **Given** collisions from both seed ranges, **When** the report is built, **Then** declared and control counts are
   given separately and the verdict is "pass" only when both are 0.
3. **Given** a tool call that fails, **When** the screen runs, **Then** the failure is listed with its combination (never
   dropped) and the verdict cannot be "pass".

### Edge Cases

- An integer range of exactly 128 values is enumerated; 129 values is "wider".
- A default outside the range or not on the step is reported and not used.
- Fewer than 16 distinct evenly spaced or seeded points exist (narrow real range): the distinct values are used and the
  shortfall is reported.
- A tool with no parameters is run once.
- An optional parameter adds "absent" as one more value of its domain (the tool's own default applies).
- A parameter whose schema has both an enum and a range uses the enum.
- The screen never calls a provider, never writes the song workspace and never claims exhaustiveness for a continuous
  or unbounded parameter.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST derive each parameter's domain from the tool's schema as a role is offered it, by the
  section 9 table: boolean or enum -> every value; integer range of width <= 128 -> every value; wider integer or real
  with a declared step and at most 128 values on that step -> every value on the step; otherwise min, max, default, 16 evenly spaced and 16
  seeded points; seed -> 32 declared plus 32 disjoint control seeds.
- **FR-002**: Each domain MUST state whether it is exhaustive; a parameter of an uncovered kind MUST be reported as not
  covered.
- **FR-003**: Combinations MUST be the full cross product when its size is at most 100,000, otherwise a pairwise covering
  design; the report MUST state which, its size and the full product size.
- **FR-004**: The pairwise design MUST cover every value pair of every two parameters, and MUST be the same for the same
  domains on every run.
- **FR-005**: The screen MUST run each combination through the tool offline (no provider, no song workspace write) and
  pass each successful output to a caller-supplied collision check.
- **FR-006**: The report MUST list every collision and every failed call with tool, combination and seed range, with no
  cap, merge or drop, and give declared and control collision counts separately.
- **FR-007**: The verdict MUST be "pass" only when there are 0 collisions in both ranges and 0 failed calls.
- **FR-008**: Seeded points and seeds MUST come from one screen seed recorded in the report, so a rerun with the same
  seed gives the same domains, combinations and report.
- **FR-009**: The test `mcp.role_tools_domain_screen` MUST cover FR-001..FR-008 on planted schemas and one real role
  tool with a planted collision check, and MUST include a planted screen that keeps only the first collision; it MUST be
  reported as caught.

### Key Entities

- **Parameter domain**: parameter name, kind, values, exhaustive flag, notes (shortfall, unused default, not covered).
- **Combination set**: mode (full product or pairwise design), size, full product size, combinations.
- **Collision**: tool, combination, seed range (declared, control or none), the check's reason.
- **Screen report**: screen seed, per-tool domains and combination set, collisions, failed calls, counts, verdict, and a
  statement of what was not covered.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For every planted parameter kind, the domain equals the table's values (100% of planted cases).
- **SC-002**: At 100,000 combinations the full product is used; above it the design covers 100% of value pairs and its
  size is stated.
- **SC-003**: Every planted collision appears in the report (N of N), and the planted first-only screen is caught (1 of 1).
- **SC-004**: Two runs with the same seed give byte-identical reports.

## Assumptions

- The collision check is supplied by the caller. The registered 9c matcher (rule sections 3-6) and the frozen reference
  list R are research-owned inputs not in the repository; the real 9d run is blocked on them and on a later id that
  builds the matcher. This feature builds the domain screen that run needs.
- "A seed parameter" is an integer parameter named `seed`; the declared range starts at a caller-given base (default 0)
  and the control range follows it with no overlap.
- "Declared step" is the schema's `multipleOf`.
- "As a role is offered it" means the strict projection the role tool bridge offers (MG-361), so only the offered
  optional parameters are varied.
- No CLI command, MCP tool or schema literal is added in this feature; the report is a library result.
