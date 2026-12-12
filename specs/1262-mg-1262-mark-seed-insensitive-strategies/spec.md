# Feature Specification: Mark seed-insensitive strategies

**Feature Branch**: `feat/mg-1232-1272-lab` (spec folder `specs/1262-mg-1262-mark-seed-insensitive-strategies`)

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-1262 (Round 8 backlog, source group PG-38, key G-24; owner-started with Round 8, OD-R8-16). Scope:
"generator describe and the lab report mark strategies whose output ignores the seed (seed_sensitive=false)." AC-1:
catalan_contour shows seed_sensitive=false; a seeded strategy shows true [pass: two strategies, seeds 1 and 2 / fail:
field always true]. Nearest passed: MG-253 (declared seed policy).

## Clarifications

### Session 2026-12-12

Autonomous run (lead brief): each answer is a documented reversible default; no blocking questions.

- Q: Is the lab's sensitivity measured once per strategy or per candidate? → A: Once per strategy per cycle, with the
  strategy's default parameters on the cycle's candidate input (role, bars), seeds 1 and 2; parameter samples are not
  re-measured (bounded cost: two extra runs per strategy).
- Q: Where does the describe line go and in what format? → A: `seed_sensitive=<value>` on its own line right after the
  `seed_policy` (and `seed_policy_reason`) lines of `midigenesis catalog <id>`, so existing line-oriented readers keep
  working.
- Q: Which planted strategy proves the always-true defect is caught? → A: A test-only strategy `planted_seed_blind`
  registered in a copy of the builtin registry by the check; it returns the same two notes for every seed. The check runs
  the real routine (must answer false) and a deliberately broken always-true stand-in (must be reported as a defect).

## User Scenarios & Testing *(mandatory)*

Users are composers and researchers who pick strategies and seeds: re-rolling the seed of a strategy that ignores it
wastes time, and a lab cycle that lists several seeds of such a strategy is not exploring anything. MG-253 records a
declared seed policy; this feature adds a measured fact beside it.

### User Story 1 - Describe shows whether the seed changes the output (Priority: P1)

`midigenesis catalog <id>` (the generator describe command) prints `seed_sensitive=false` when seeds 1 and 2 give the
same notes on the catalog fixture, and `seed_sensitive=true` otherwise.

**Why this priority**: AC-1, the primary place a person looks up a strategy.

**Independent Test**: CTest `cli.catalog_seed_sensitive` runs `midigenesis catalog catalan_contour` (expects
`seed_sensitive=false`) and `midigenesis catalog contour_arch` (expects `seed_sensitive=true`).

**Acceptance Scenarios**:

1. **Given** `catalan_contour`, **When** it is described, **Then** the output has `seed_sensitive=false`.
2. **Given** `contour_arch` (a seeded melody strategy), **When** it is described, **Then** the output has
   `seed_sensitive=true`.

---

### User Story 2 - The lab report marks seed-insensitive strategies (Priority: P1)

A lab cycle report lists each strategy of the cycle with its measured seed sensitivity in the cycle's own context
(role, bars, default parameters), and names the seed-insensitive ones in the Markdown report.

**Why this priority**: the second half of the scope; it explains cycles whose seeds produce identical rows.

**Independent Test**: CTest `catalog.lab_seed_sensitive` checks the measurement routine on `catalan_contour` (false)
and `contour_arch` (true) and on a planted test strategy that ignores its seed (must be false); the planted defect (a
measurement that always answers true) must be detected by the same check.

**Acceptance Scenarios**:

1. **Given** the c04 brief (sequence strategies), **When** the cycle runs, **Then** the report's seed-sensitivity table
   marks `catalan_contour` (one of the cycle's 24 sequence strategies) false, and every strategy of the cycle has an entry.
2. **Given** a planted registry strategy that ignores its seed, **When** its sensitivity is measured, **Then** the
   result is false; a check that is given an always-true measurement reports the planted strategy as a defect.

### Edge Cases

- A strategy that refuses the fixture input with either seed: sensitivity is `unknown` (printed as
  `seed_sensitive=unknown`), never true or false.
- Two seeds only are compared (1 and 2), as AC-1 states; a strategy whose seeds 1 and 2 coincide by chance while others
  differ is reported false. This is a measured fact on two seeds and is stated as such.
- The declared MG-253 seed policy is printed unchanged; the measured field may disagree with it (for example a
  `limited` strategy that happens to give the same output for seeds 1 and 2) and is not reconciled automatically.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The generator catalog MUST provide one routine that runs a strategy twice on a given input with seeds 1
  and 2 and answers true (fingerprints differ), false (fingerprints equal) or unknown (either run refused).
- **FR-002**: `midigenesis catalog <id>` MUST print `seed_sensitive=true|false|unknown` measured on the catalog
  fixture input, after the `seed_policy` lines.
- **FR-003**: The lab report JSON MUST carry `seedSensitivity`: one entry per strategy of the cycle
  (`true|false|"unknown"`), measured on the cycle's candidate input with default parameters.
- **FR-004**: The lab report Markdown MUST have a line "Seed-insensitive strategies (seeds 1 and 2 give the same notes
  with default parameters): ..." listing them, or "none".
- **FR-005**: Candidate ranking, shortlist, success and promotion MUST be unchanged; committed cycle reports are
  regenerated in the same change and still reproduce byte for byte.
- **FR-006**: A check with a planted seed-ignoring strategy MUST detect a measurement that always answers true; it exits 0 when every expectation holds and 1 otherwise, naming the strategy.

### Key Entities

- **Seed sensitivity**: strategy id, value (true, false, unknown), context of measurement (catalog fixture or lab
  cycle input), seeds compared (1, 2).

## Success Criteria *(mandatory)*

- **SC-001**: `catalan_contour` describes as `seed_sensitive=false` and `contour_arch` as `seed_sensitive=true`.
- **SC-002**: The planted always-true defect is detected in 100% of runs.
- **SC-003**: Every lab cycle report lists a sensitivity for 100% of its strategies.
- **SC-004**: All eight committed cycles reproduce and every promoted preset still reproduces.

## Assumptions

- "Generator describe" is the CLI `midigenesis catalog <id>` describe output (MG-252). The MCP `generator.describe`
  tool output schema is not changed by this feature (a later id may add it); this keeps MCP schema hashes stable.
- `contour_arch` is the named seeded strategy (open seed policy, melody category).
