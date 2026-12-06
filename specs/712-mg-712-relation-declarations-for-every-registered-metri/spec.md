# Feature Specification: Relation declarations for every registered metric

**Feature Branch**: `feat/mg-705-730-metric-verification`

**Created**: 2026-12-06

**Status**: Draft

**Input**: User description: "MG-712 (R6-138) Relation declarations for every registered metric. Why: theme T24 (Metamorphic and property-based robustness); informs paper reasons C13-R1 (moves no claim reason). Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners. What must be true when done: every metric states what should happen to it under each transform before any test runs (C13-R1). Basis: Chen et al. 2018, doi:10.1145/3143561; Segura et al. 2016, doi:10.1109/TSE.2016.2532875. Acceptance scenarios: Every registry id has a declaration row for every relation (count equals registry size x relation count); a declaration referencing an unknown id fails; at least the 5 MG-287 metrics carry the tempo and velocity expectations MG-287 already tested. Failure that must be detectable: A metric lacks a declaration, or a declaration is changed after an E41 run without a deviation entry."

## Clarifications

### Session 2026-12-06

- Q: Who writes declarations? → A: The feature agent from formula, units and scope; doubtful cases are `undeclared` with the doubt written down.
- Q: Freeze? → A: The generated table's sha256 is part of the E41 entry; later edits need a deviation entry.
- Q: Overlap with R6-006? → A: R6-006 holds construct and evidence status; this adds relation expectations, keyed by the same id, as a field of the same per-metric card record, shown by the one card command `studio metrics card`.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every metric declares its behaviour under every relation before any test runs (Priority: P1)

An experiment runner preparing the Round 6 metamorphic census (E41) needs, for every registered metric, a statement
made in advance of what should happen to the metric's value under each metamorphic relation of the Round 6 relation
catalogue (MG-707): the value stays the same (`invariant`), it moves by a stated map (`equivariant`), it changes in a
stated direction (`known-change`), or no claim is made (`undeclared`, with the doubt written down). Each declaration
carries a one-line reason taken from the metric's own formula, units and scope, so a later violation can be judged
against a claim that existed before the data.

**Why this priority**: a metamorphic test without a prior expectation cannot tell a bug from an expected change; the
declarations are the oracle of every later metamorphic check (C13-R1).

**Independent Test**: `core.r6_metric_relation_declarations` reads the registry and the declaration table and checks
completeness, uniqueness, known ids, known relations, the allowed kinds and the presence of a reason for every row.

**Acceptance Scenarios**:

1. **Given** the metric registry and the declared relation set, **When** the declarations are counted, **Then** there is
   exactly one declaration per (registry id, declared relation) pair, so the count equals registry size x relation
   count, with no duplicate and no missing pair.
2. **Given** a declaration table with a row naming an id that is not in the registry, **When** the table is validated,
   **Then** validation fails with a message naming the unknown id.
3. **Given** a declaration table with a row naming an unknown relation, an unknown kind, an `equivariant` row without
   a map, a `known-change` row without a direction or any row without a reason, **When** the table is validated,
   **Then** validation fails with a message naming the row and the defect.
4. **Given** the metrics MG-287 tested for invariance under tempo and velocity changes, **When** their declarations
   are read, **Then** each carries the expectation MG-287 already tested (tempo: `invariant`; velocity: `invariant`,
   with the MG-287 near-invariance tolerance 0.05 for `rhythm.accent_alignment`), and the reason cites MG-287.
5. **Given** a metric whose formula reads nothing a relation changes (for example an interval metric under
   transposition), **When** its declaration is read, **Then** it is `invariant` with a reason naming what the formula
   reads; **Given** a metric where the effect is doubtful, **Then** it is `undeclared` with the doubt written, never a
   guessed kind.

---

### User Story 2 - The declarations are frozen by hash and visible (Priority: P2)

The lead and the E41 entry need to know which declaration table was in force: the table has one sha256 over its
canonical text, a generated, committed table document (docs/lab/engineering/rounds/round6/metric-relations.md) shows
every declaration with that hash and per-kind counts, and the document is checked to match the built table, so a
changed declaration cannot go unnoticed.

**Why this priority**: the declarations are a preregistration; a silent edit after an E41 run would turn a violation
into an expected change.

**Independent Test**: the same test regenerates the table document in memory and compares it with the committed file;
a changed declaration changes the hash and makes the committed document stale.

**Acceptance Scenarios**:

1. **Given** the committed table document, **When** the test regenerates it from the built table, **Then** both are
   identical (line endings aside), and the document states the table sha256 and the counts per kind and per relation.
2. **Given** a declaration whose kind or reason is changed, **When** the hash is recomputed, **Then** it differs from the
   committed hash and the stale-document check fails with the regeneration command.
3. **Given** the per-metric card record, **When** a metric's card is read, **Then** it holds that metric's declarations
   in relation order (the same record that holds construct and evidence status; no second metadata table).

### Edge Cases

- A relation that changes nothing in the compiled score (enharmonic respelling) is declared `invariant` for every metric
  with the reason that the score of record is unchanged.
- Normalised values clamp; declarations are made on the raw value in the metric's units and say so.
- Audio preview metrics depend on the render: where the render effect is doubtful the row is `undeclared` with the doubt.
- A relation with two variants (time shift by whole bars and by a sub-beat number of ticks) is declared per variant.
- The MG-287 velocity perturbation is not a relation of the MG-707 catalogue; it is declared as one extra declared
  relation (`velocity_scale`) so the MG-287 expectations have a row.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every registered metric MUST have exactly one declaration for every declared relation (the data may be
  written compactly, one line per metric, but expands to exactly one declaration per pair): the eight
  relation variants of the MG-707 catalogue (transpose, tempo_scale, time_shift:bars, time_shift:ticks, track_reorder,
  channel_remap, enharmonic_respell, section_reorder) plus `velocity_scale` (the MG-287 velocity perturbation).
- **FR-002**: Each declaration MUST carry a kind (`invariant`, `equivariant`, `known-change`, `undeclared`), a map for
  `equivariant`, a direction for `known-change`, an absolute tolerance for `invariant` (default 1e-9) and a one-line
  reason derived from the metric's formula, units and scope in the registry.
- **FR-003**: `undeclared` MUST be allowed and counted; its reason states the doubt. No kind is guessed.
- **FR-004**: Validation MUST refuse a row naming an unknown metric id, an unknown relation, an unknown kind, a missing
  map or direction where required, a missing reason, a duplicate pair or a missing pair, with one message per defect.
- **FR-005**: The metrics MG-287 tested (its studied set) MUST carry the tempo and velocity expectations MG-287 tested,
  with MG-287's tolerances, and cite MG-287 in the reason.
- **FR-006**: The declarations MUST live in the one per-metric card record of the registry (MG-646), keyed by the same
  id; no second metadata table. The one card command `studio metrics card` (MG-730) shows them; this feature adds no
  command, exit code or diagnostic code of its own (validation
  messages are library strings read by the named test).
- **FR-007**: The table MUST have one sha256 over a canonical text form; the committed table document MUST show the hash,
  every row and counts per kind and relation, and the named test MUST fail when the document is stale.
- **FR-008**: The feature MUST stay offline (zero outbound connections, 0 USD) and in the Qt-free core; the generated
  document and the evidence hold no credentials, user paths or private data (repository-relative paths only).

### Key Entities

- **Relation declaration**: (metric id, relation, kind, map or direction, tolerance, reason).
- **Declared relation set**: the ordered list of relation keys the declarations cover (nine).
- **Declaration table hash**: sha256 of the canonical text of all declarations in registry and relation order.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Declarations counted = registry size x 9, with 0 missing and 0 duplicate pairs.
- **SC-002**: 100% of planted defects (unknown id, unknown relation, unknown kind, missing map, missing direction,
  missing reason, duplicate) are refused with a message naming the row.
- **SC-003**: All metrics of the MG-287 studied set carry tempo and velocity rows matching MG-287's tested expectations.
- **SC-004**: The committed table document matches the regenerated one; the counts per kind (including `undeclared`)
  are printed in it.
- **SC-005**: `core.r6_metric_relation_declarations` passes.

## Assumptions

- The relation set is the MG-707 catalogue as merged (seven relations, time shift in two variants) plus the MG-287
  velocity perturbation; a later catalogue change needs new declarations and a new hash.
- Declarations are written by the feature agent from formula, units and scope; doubtful cases are `undeclared`.
- Detection of an edit after an E41 run is by hash: E41 freezes the table sha256 in its entry; an edit changes the hash
  and needs a deviation entry there (the E41 runner compares; this feature provides the hash and the stale check).
