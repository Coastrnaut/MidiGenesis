# Feature Specification: MG-150 Semantic validation

**Feature Branch**: `worktree-agent-a4e5c2c396632e70f` (spec directory `150-mg-150-semantic-validation`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-150 Semantic validation: Resolve names, ranges, meter, keys, chords, references and engine parameter contracts. Acceptance: Unknown reference, contradictory constraints and cyclic dependency diagnostics. Resolve real registered strategy IDs via the generator registry; theory library for keys/scales/chords; duplicate detection."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals.

- Q: How is the "nearest name" suggestion computed? → A: Case-insensitive Levenshtein distance over the candidate names of the same kind (or registry IDs); suggest the best match when its distance is ≤ max(2, length/3); ties resolve to the lexicographically first name; no suggestion otherwise.
- Q: Which registry is used? → A: `GeneratorRegistry::builtin()` by default (the documented catalogue, 118+ strategies); callers may pass another registry (tests inject one with a disabled engine). The registry is read-only; validation never runs a generator.
- Q: Is a tempo or meter without position treated as "at the start"? → A: Yes: an unpositioned TEMPO means bar 1 beat 1 and an unpositioned METER means bar 1; two statements resolving to the same position (with different or equal values) are a contradiction (`mgl.sem.contradiction`), because the time map would be ambiguous.
- Q: How are errors on documents without source locations located? → A: Every diagnostic carries the JSON path of the offending value (e.g. `/tracks/1/params/density`); the source location is set from the owning node's location when the document came from text.
- Q: Are warnings allowed to block? → A: No. Only errors make validation fail; `mgl.sem.role_mismatch` is a warning. `SemanticResult::ok()` means no error diagnostics.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Unknown references are caught with suggestions (Priority: P1)

A composer (or a language-model planner) writes a syntactically valid plan that names a theme,
harmony, section, track or engine that does not exist. Validation reports each unknown reference
with its location and the closest valid name.

**Why this priority**: Acceptance names unknown-reference diagnostics; plans must only use real registered engines.

**Independent Test**: Validate fixtures with misspelled references and engine IDs; each yields `mgl.sem.unknown_reference` or `mgl.sem.unknown_engine` with the expected suggestion.

**Acceptance Scenarios**:

1. **Given** `TRACK LEAD { THEME MIAN }` with theme `MAIN` declared, **When** validated, **Then** `mgl.sem.unknown_reference` at the THEME item with hint "did you mean MAIN?".
2. **Given** `ENGINE bass_octav`, **Then** `mgl.sem.unknown_engine` with hint `bass_octave`.
3. **Given** the reference plan (engines `bass_octave`, `contour_arch`), **Then** no error diagnostics: they are registered strategies.

---

### User Story 2 - Contradictory and out-of-range constraints (Priority: P1)

The plan contains values that cannot all be true: a register whose low pitch is above its high
pitch, a motif and rhythm of different lengths, two tempos at the same position, two meters at the
same bar, engine parameters outside their registered bounds, unknown parameters, out-of-range tempo,
meter, channel, program, energy or variation, unknown scale or chord.

**Why this priority**: Acceptance names contradictory-constraint diagnostics; engine parameter contracts come from the registry.

**Independent Test**: A manifest of invalid plans maps to expected codes and paths.

**Acceptance Scenarios**:

1. **Given** `REGISTER D4..D2`, **Then** `mgl.sem.contradiction`.
2. **Given** `PARAM unknown_param = 1` on a registered engine, **Then** `mgl.sem.unknown_param` listing allowed parameters; **Given** a value outside the registered min/max, **Then** `mgl.sem.param_range`.
3. **Given** `KEY D_LYDIAN_SHARP9` (unknown scale) or chord `Dmaj13#11b5x`, **Then** `mgl.sem.unknown_scale` / `mgl.sem.unknown_chord`.

---

### User Story 3 - Cyclic dependencies are refused (Priority: P1)

Tracks may follow other tracks and themes may derive from other themes. A cycle (including a
self-reference) is reported once with the full cycle path; acyclic plans get a deterministic
dependency order for later compilation.

**Why this priority**: Acceptance names cyclic-dependency diagnostics.

**Independent Test**: Plans with 1-, 2- and 3-node cycles in tracks and themes report `mgl.sem.cycle` with the path; an acyclic chain yields an order where each dependency precedes its dependents.

**Acceptance Scenarios**:

1. **Given** tracks A follows B, B follows C, C follows A, **Then** one `mgl.sem.cycle` with message containing `A -> B -> C -> A`.
2. **Given** theme X FROM X, **Then** one `mgl.sem.cycle`.
3. **Given** tracks LEAD follows BASS follows harmony, **Then** dependency order lists BASS before LEAD.

### Edge Cases

- Duplicate names within a kind (two sections `A`) → `mgl.sem.duplicate_name` at the second, hint naming the first location; the same name in different kinds is allowed.
- `FOLLOW HARMONY` (default `main`) with no harmony declared → unknown reference with hint to declare one.
- Parameters given without an engine → `mgl.sem.params_without_engine`.
- Track role not offered by the engine → warning `mgl.sem.role_mismatch` (not an error).
- Disabled engine in the registry → `mgl.sem.engine_disabled`.
- Documents loaded from JSON have no source locations: diagnostics carry JSON paths instead.
- Long reference chains (1000 tracks) are validated without recursion and in bounded time.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Validation MUST accept a parsed or JSON-loaded MGL document and return diagnostics plus a resolved symbol table; it MUST NOT modify the document.
- **FR-002**: Names MUST be unique per kind (sections, harmonies, themes, tracks); duplicates are errors.
- **FR-003**: All references (section→harmony, theme→theme FROM, track→theme, track→harmony/track FOLLOW, track→sections) MUST resolve; unknown references are errors with the nearest-name suggestion.
- **FR-004**: Engine IDs MUST resolve against the generator registry (default: the built-in catalogue; injectable for tests); unknown or disabled engines are errors; parameter names and values MUST satisfy the registered parameter contract.
- **FR-005**: Keys MUST resolve to a pitch class and a scale from the theory library; chord symbols MUST parse with the theory library.
- **FR-006**: Numeric ranges MUST be enforced: tempo 20..400 BPM, PPQ 24..9600, meter numerator 1..64 and denominator a power of two 1..64, meter bars ≥ 1, section bars 1..1024, energy/tension/variation 0..1, channel 1..16, program 0..127, repeat 1..64, pitches within MIDI 0..127, roles from the score role list, developments from the MG-147 list.
- **FR-007**: Contradictions MUST be reported: register low above high, motif/rhythm length mismatch, two tempos at the same position, two meters at the same bar.
- **FR-008**: Cycles in track FOLLOW TRACK and theme FROM graphs MUST be reported once per cycle with the cycle path; acyclic graphs yield deterministic dependency orders.
- **FR-009**: Every diagnostic MUST carry a stable `mgl.sem.*` code, an actionable message, the JSON path of the offending value and, when known, its source location.
- **FR-010**: Validation MUST be Qt-free, bounded (no recursion over references) and covered by the core-only check.

### Key Entities

- **Semantic result**: diagnostics + symbol table (name → index per kind; track and theme dependency orders).
- **Validation options**: registry to resolve engines against.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The two valid fixtures (reference plan, time study) validate with zero errors against the built-in registry.
- **SC-002**: 100% of semantic manifest cases report the expected code at the expected path (at least 20 cases covering every code).
- **SC-003**: Cycles of length 1, 2, 3 and a 1000-node cycle are each reported exactly once; a 1000-track chain validates in under 1 second.
- **SC-004**: Historical tests remain green in Debug, Release and core-only builds.

## Assumptions

- Time-position validity (beats beyond bar length, positions inside the pickup, tick exactness, PPQ divisibility) is MG-151.
- Motif/arrangement/harmony-language semantics beyond symbol validity are MG-152..MG-154.
- Pitch names follow scientific pitch notation with C4 = MIDI 60.
