# Feature Specification: MG-3615 · F08 Parameter contracts

**Feature Branch**: `speckit/f-catalogue-b` (implemented on `feat/f04-f09-catalogue`, gated in batch gate 20261217T051341Z
at source 4e3baefae)
**Created**: 2026-12-17
**Status**: Implemented (spec written after the gate, describing the feature as built and as accepted in the ledger)
**Input**: Ledger MG-3615 "F08 Parameter contracts": per-parameter units, bounds and effects for generation and editor
parameters, never inferred from a shared label. Acceptance: each parameter has a contract row with units, bounds and a
fixture showing its effect. Programme row F08 (takeover plan, owner decision 115): min, max, outside range, missing,
wrong-type and illegal pair cases agree across the exposed interfaces, and a refused request leaves no partial revision.
Predecessors: MG-3612 (F05 source review), MG-3613 (F06 profile revalidation).

## Clarifications

### Session 2026-12-17

Resolved autonomously with documented defaults (CLAUDE.md autonomy rule; reversible lead decisions).

- Q: Where does the per-parameter contract row with its effect fixture live: only in an on-demand output, or in a committed file that the test keeps fresh? → A: A committed file, tests/catalog/parameter-contracts.tsv, one row per parameter, checked fresh by catalog.f08_params (the same pattern as the F09 matrix); the full per-case table stays an on-demand output.
- Q: What counts as a parameter's effect on the fixture? → A: The output fingerprints at minimum, default and maximum on the catalogue fixture; "changes output" when the minimum or maximum fingerprint differs from the default one, otherwise "no observable effect on the fixture" (reported, not a failure); "refused" when a bound itself is refused.
- Q: What is the wrong-type case for numeric strategy parameters? → A: NaN (the only non-number a numeric parameter can carry); policy keys use strings, fractions and non-arrays.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Read one audited contract per parameter (Priority: P1)

A reviewer, agent or script wants to know what a catalogue parameter means before setting it. For every parameter of
every registered strategy it reads one contract row: the unit, the minimum, maximum and default, whether it is an
integer, and what the parameter does to the fixture output. The unit comes from an audited table, so a generation
parameter and an editor parameter that share a name are never assumed to share a unit.

**Why this priority**: every later catalogue step (the F09 matrix, the F10 versioned metadata) publishes these units and
bounds; an unaudited or inferred unit would be published as fact.

**Independent Test**: run the parameter contract check and read its contract table; every one of the 177 parameters of
the 292 registered strategies has a row with an audited unit (never "unspecified"), bounds, default and an effect
observation on the catalogue fixture.

**Acceptance Scenarios**:

1. **Given** the registered catalogue, **When** the contract table is produced, **Then** every parameter has exactly one
   row naming its unit, minimum, maximum, default and integer flag.
2. **Given** a parameter name used by two strategies with different meanings, **When** its unit is looked up, **Then**
   the per-strategy override applies to that strategy only and the shared name keeps its own unit elsewhere.
3. **Given** a parameter missing from the audited unit table, **When** the metadata check runs, **Then** it reports the
   unit as "unspecified" and fails.
4. **Given** the catalogue fixture, **When** a parameter is set to its minimum and to its maximum, **Then** its row
   records whether the output differs from the default output, so a parameter without observable effect on the fixture
   is visible rather than hidden.

---

### User Story 2 - Every exposed interface agrees on the same request (Priority: P1)

A caller sets a parameter through any exposed path: the generator run, the user-facing parameter check, the
existing-part performance editor, or (for morph policies) the MCP policy schema and the native policy apply. The same
value gets the same verdict on every path.

**Why this priority**: an interface that accepts what another refuses lets a request slip past a check.

**Independent Test**: run the parameter contract check; it reports 0 disagreements across interfaces and names every
disagreement it finds.

**Acceptance Scenarios**:

1. **Given** a parameter at its minimum, maximum or default, **When** it is sent through each interface, **Then** every
   interface accepts it.
2. **Given** a value below the minimum, above the maximum or NaN, **When** it is sent through each interface, **Then**
   every interface refuses it with the range error.
3. **Given** a parameter left out of the request, **When** the strategy runs, **Then** the output equals a run with the
   default written out explicitly.
4. **Given** an unknown parameter name, **When** the strategy runs, **Then** it is refused with the unknown-parameter
   error.
5. **Given** a morph policy key from the MCP schema, **When** it is probed at its minimum, maximum, one past each bound,
   as a fraction, as the wrong type, with the wrong number of items, as an unknown key or as an empty policy, **Then**
   no value the schema refuses is accepted by the native policy apply.
6. **Given** an illegal pair (two catalogue actions in one policy, or the join-touching switch without its selector),
   **When** it is probed, **Then** the outcome is recorded, and a schema-valid request the native apply refuses is
   reported as a semantic refusal, not hidden.

---

### User Story 3 - A refusal changes nothing (Priority: P2)

A request that is refused must not leave a half-applied revision behind.

**Independent Test**: the policy probes count every refused request that touched its working copy before the refusal;
the chart morph surface discards that working copy with the refusal, so no revision is written.

**Acceptance Scenarios**:

1. **Given** a refused policy request, **When** the native apply returns its refusal, **Then** the caller's
   working copy is the only thing touched, and the count of such touched working copies is reported.
2. **Given** a refused parameter value, **When** any interface refuses it, **Then** no output notes are returned.

### Edge Cases

- Fractions for integer parameters: the user-facing check and the performance editor refuse them; the generator run
  keeps its documented truncation (MG-621). The row is reported as a documented divergence, never as agreement.
- Parameters with a width below one: the out-of-range probes step by at least one unit so they are outside the range.
- Integer policy bounds at the limits of the integer range: the one-past probes are skipped where they would overflow.
- Disabled strategies have audited units but are not run.
- Percussion-only and pitched-only editors run only on the lanes their surface accepts (F06 role gating).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: One audited unit table gives the unit of every parameter name, plus per-strategy overrides where one
  strategy uses a name with another unit. The unit is looked up by strategy and parameter: the override wins when one
  exists, otherwise the per-name unit applies; it is never inferred from the label alone.
- **FR-002**: A parameter with no entry in the table reads "unspecified", and the catalogue metadata check
  (catalog.f10_metadata) fails on it.
- **FR-003**: The parameter contract check runs every enabled strategy and, for every parameter, the cases minimum,
  maximum, default, below minimum, above maximum, NaN and (for integer parameters with a range of at least one) a
  fraction, plus per strategy a missing-equals-default case and an unknown-name case.
- **FR-004**: For each case it compares the verdicts of the generator run, the user-facing parameter check and, for
  strategies with a performance editor, the existing-part editor. Values inside the bounds are accepted everywhere;
  values outside are refused everywhere with the range error; unknown names are refused with the unknown-parameter error.
- **FR-005**: The fraction case is agreement when every interface refuses it, and a documented divergence (MG-621) when
  the user-facing interfaces refuse it and the generator run truncates it; anything else is a disagreement.
- **FR-006**: The check probes every key of the MCP morph policy schema against the native policy apply, with the
  cases listed in User Story 2 scenario 5, plus the unknown key, empty policy and the two illegal pairs. A
  schema-refused value that the native apply accepts is a disagreement.
- **FR-007**: The check writes, on request, a contract table with one row per case: strategy, parameter, unit, case,
  value, the verdict of each interface and the agreement.
- **FR-007a**: The committed file tests/catalog/parameter-contracts.tsv has one row per parameter of every registered
  strategy (disabled ones marked and not run): strategy, parameter, unit, minimum, maximum, default, integer flag and
  the effect on the catalogue fixture (output fingerprints at minimum, default and maximum and the verdict "changes
  output", "no observable effect on the fixture" or "refused"). catalog.f08_params fails when the file is stale; it is
  regenerated only by the check's explicit write mode.
- **FR-008**: The check prints the counts of cases, disagreements, documented divergences, policy cases, semantic
  refusals and working copies touched before a refusal, and passes only with 0 disagreements. The two illegal pairs
  are schema-valid requests: the native apply may accept them or refuse them as a semantic refusal (both recorded);
  only a schema-refused request that the native apply accepts is a disagreement.
- **FR-010**: Every refused case (strategy run, parameter check, editor or policy apply) returns no output notes, and
  the check reports how many refused policy requests touched their working copy before refusing.
- **FR-011**: The contract check is deterministic: on the same source it writes byte-identical contract and effect
  files in every run.
- **FR-009**: Official generator output, fixture hashes and all existing catalogue tests stay unchanged; the check only
  reads the registry and runs strategies on synthetic fixtures (no chart, private song or MIDI file).

### Key Entities

- **Parameter contract row**: strategy id, parameter name, audited unit, case, value, verdicts per interface,
  agreement, effect on the fixture.
- **Audited unit table**: unit per parameter name, plus strategy-specific overrides.
- **Policy probe**: one morph policy request, whether the schema accepts it, whether the native apply accepts it.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: catalog.f08_params passes with "params: contracts agree across interfaces": 0 strategy disagreements and
  0 policy disagreements.
- **SC-002**: 177 of 177 parameters have an audited unit; catalog.f10_metadata reports 0 unspecified units.
- **SC-003**: 177 of 177 parameters have a row in tests/catalog/parameter-contracts.tsv with bounds, default and an
  effect observation at minimum and maximum, and the file is fresh.
- **SC-004**: Fraction divergences are counted and labelled MG-621; none is counted as agreement.
- **SC-005**: tests/catalog/fixtures.json and the existing catalogue tests are unchanged.
- **SC-006**: 0 refused cases return output notes; the count of working copies touched before a refusal is printed,
  and the chart morph surface writes no revision for any refused request.
- **SC-007**: catalog.f08_params completes within its 10-minute limit on the Windows machine of record.

## Assumptions

- The audited unit table started from the F05 source review draft and was completed against the F04 census.
- "Wrong type" for strategy parameters is the NaN value (strategy parameters are numeric); for policy keys it is a
  string, a fraction or a non-array value.
- The chart morph surface discards the scratch copy on refusal (chart_writer morphChart); this check counts the touched
  scratch copies instead of writing charts.
- Effect is measured on the single catalogue fixture input of each strategy (the catalogue fixture: D minor,
  128 BPM, 4/4, progression i-VI-III-VII, 8 bars, seed 2026, the strategy's own role and register, other parameters
  at their defaults); "no observable effect" on that
  fixture is reported, not treated as a failure, because some parameters only act in other contexts.
