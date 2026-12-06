# Feature Specification: E65 X2c adherence over the non-default genre presets

**Feature Branch**: `feat/mg-696-819-headless-flows`

**Created**: 2026-12-05

**Status**: Draft (pre-built before MG-769)

**Input**: MG-819 (R6-229), theme T31 (Recorded LLM plans); kind experiment; cost offline. Runs the preregistered entry
E65 (docs/lab/round6/experiments-r6.md#e65, entry sha256
`8ff4caa5e4fb9b31d2ed21990d5d4f897aa9bfdc9c256c40cf9e8b131d5d6351`) unchanged. Informs paper reasons C02-R4, C01-R1;
moves no claim reason (evidence weight check).

## Divergence note

Pre-built before MG-769; pass needs the frozen-build run after MG-769, in bulk through MG-786. Specify..implement ran
and the named test passes on development fixtures (a simulated studio CLI and a planted root holding the real E65 entry,
run with the slot's Release binaries; dry runs, never of record). The offline realisation from a brief (`studio song
create`, MG-696 in this group) is not on main yet, so the development dry run ends `not_estimable` with its reason. The
registered run on the R6-230 evidence build and its result docs/lab/engineering/rounds/round6/results/E-65/result.md
and per-preset.json remain the only open task.

## Why

The paper (C01, C02) says a brief's genre selects a preset. The X2 study checked only the fallback preset. E65 realises
the 24 R6-004 briefs re-targeted to each of the other 23 presets and checks that the named preset is used, never
silently replaced, with the stated-attribute adherence per preset as a description.

**Who**: the engineering agent running the experiment and the research lead reading its result.

## Clarifications

### Session 2026-12-05

- Q: Why a check? → A: Realisation is deterministic on a frozen set; the invariant is that a named preset is used,
  never silently replaced; per-preset pass rates are descriptive.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound
  connections, 0 USD; LLM evidence only from recorded data labelled with model and date; the mock arm is a pipeline
  check.
- Q: Where do the preset ids and the default come from? → A: (lead decision, reversible) from the build itself: the
  realisation result's genre block lists the default and every available preset; the 23 non-default presets are the
  available ones minus the default. A count other than 23 is recorded as a deviation and the census runs over what the
  build has.
- Q: What is a silent fallback? → A: a realisation whose used preset differs from the requested one without an
  announced fallback in the result.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Each preset realises its re-targeted briefs (Priority: P1)

The agent runs E65 through the preregistered runner. For each non-default preset and each of the 24 briefs (genre
replaced, all other targets kept) the studio CLI realises the song offline with one seed of the 20261203 family; the
preset used is read from the realisation result; `studio adherence` (R6-007) scores the stated attributes.

**Why this priority**: this is the experiment's question.

**Independent Test**: `research.r6_e65`.

**Acceptance Scenarios**:

1. **Given** realisations that all use the requested preset, **When** the analysis runs, **Then** the silent-fallback
   count is 0 and the outcome is `support`, with per-preset pass rates, announced fallbacks per preset and the presets
   whose pass rate is below the default preset's named.
2. **Given** one realisation that used another preset without announcing it, **When** the analysis runs, **Then** the
   preset and brief are named and the outcome is `contrary` (any single violation fails the check).
3. **Given** an announced fallback, **When** the analysis runs, **Then** it is counted per preset and is not a silent
   fallback.
4. **Given** a build without an offline realisation command, or a result without the genre block, **When** E65 runs,
   **Then** the outcome is `not_estimable` with the reason and a coverage table; nothing is contacted.

### Edge Cases

- A crash (exit code recorded) or a timeout is a pre-declared technical failure: excluded, counted and listed; its cell
  is not observed and the outcome is `not_estimable`.
- A realisation that refuses the brief (validation exit) is observed: it counts against the preset's pass rate, not as
  a fallback.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: E65 MUST run through the R6-002 runner with the frozen entry hash, reaching the product only through
  studio CLI commands with JSON output.
- **FR-002**: Cells: every non-default preset x 24 briefs (23 x 24 = 552 expected), one seed each from the 20261203 family.
- **FR-003**: Primary: the count of silent fallbacks (invariant 0). Secondaries: per-preset stated-attribute adherence
  pass rate, announced fallbacks per preset, presets below the default preset's pass rate (named).
- **FR-004**: Outcome: `support` when every cell is observed and silent fallbacks are 0 (support predicate
  `silent_fallbacks == 0`); `contrary` on any silent fallback; `not_estimable` when a cell is not observed. `null` is
  not used (check). No test, no interval, no p.
- **FR-005**: Only pre-declared technical failures are excluded; each is counted and listed.
- **FR-006**: The per-preset table is written as per-preset.json beside the result.
- **FR-007**: No provider, no network, 0 USD; no prompt or reply text in results.

### Key Entities

- **Cell**: preset, brief, seed, used preset, announced flag, adherence pass, status.
- **E65 result**: outcome, primary (silent fallbacks), per-preset table, coverage.

## Success Criteria *(mandatory)*

- **SC-001**: Every preset x brief cell is observed or listed in the coverage table.
- **SC-002**: 100% of planted silent fallbacks are named and end `contrary`.
- **SC-003**: 0 provider or network contacts in every run.
- **SC-004**: `research.r6_e65` passes.

## Assumptions

- `studio song create --brief FILE --until generate` (MG-696) realises offline and reports `genre {requested, used,
  fallback_announced, default, available[]}`; the analysis discovers the command from the catalog and verifies the
  adapter on the frozen build.
- Adherence: `studio adherence --plan --brief` (R6-007) on the realised song's plan.
