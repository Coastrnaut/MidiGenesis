# Feature Specification: MG-271 Prompt and structure adherence

**Feature Branch**: `worktree-agent-ae7e36af59a69472a` (spec directory `271-mg-271-prompt-and-structure-adherence`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-271 Prompt and structure adherence: Extend typed constraint evaluation to section energy, duration, role, motif return, key shifts and explicit exclusions. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Mismatch report identifies exact region and hard/soft category. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No genuine blocker (offline, Qt-free, structured inputs only; no prompt corpus, in particular no evaluation hold-out set, is read).

- Q: Which constraints exist and which are hard or soft? → A: Per section: `section.exists` (hard), `section.label` (soft), `section.bars` (hard), `section.energy` (soft), `section.required_role` (hard, one per role), `section.excluded_role` (hard, one per offending track or one satisfied item), `section.motif_return` (soft), `section.key` (declared, hard), `section.key_estimate` (estimated, soft). Song: `song.duration` (hard), `song.required_role` (hard), `song.excluded_role` (hard), `song.excluded_pitch_class` (hard). Score = satisfied weight / total weight with hard 2 and soft 1 (MG-084 rule); 1 when there are no items.
- Q: How is section energy measured and compared? → A: Density = notes with duration > 0 (all tracks) starting inside the section's tick range / section bars; relative energy = density / the largest density over the composition's sections; satisfied when |relative - requested| <= tolerance (default 0.25). With no notes anywhere the item is unsatisfied with actual "no notes".
- Q: What exactly is the region of an item? → A: Section items: section index and label, start bar, end bar (exclusive), tick range [barToTick(start), barToTick(end)), track -1, no notes. Role/pitch-class violations: one item per offending track with that track index, the offending notes' identities, bars from the first offending onset's bar to the last one's bar + 1 and ticks from the first start to the last end. A missing section is placed at the requested cumulative bar position. Song items without offending notes span the whole piece.
- Q: How are keys compared? → A: Declared key at a section = last key change at or before its start bar, else the composition key; estimated key = Krumhansl-Schmuckler estimate (existing `estimateKey`) of a copy holding only the notes starting in the section. Match = same tonic and same scale family (minor, aeolian, harmonic and melodic minor = minor; major, ionian = major; other modes by name). A section without pitched notes gives an unsatisfied soft estimate item ("no pitched notes").
- Q: How are durations, plan conversion and invalid requests handled? → A: `song.duration` uses the MG-084 rule (|seconds - requested| <= one bar at the start). From a song plan: sections (label, bars, energy), plan key on the first section, planned track roles as song required roles. From a compose request: its explicit sections (if any), its key (if set) on the first section, its roles as song required roles. Invalid values (energy outside 0..1, bars < 1, pitch class outside 0..11, tolerance < 0, duration <= 0) refuse evaluation with `adherence.bad_request`.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Section-level adherence with exact regions (Priority: P1)

A user who asked for a specific structure (sections with lengths and energy levels, instruments that must
or must not play in a section, a theme that should come back, a key change) wants to know which requests the
result honours and, for every mismatch, exactly where it is (section, bars, ticks, track, offending notes)
and whether the request was a hard requirement or a soft preference.

**Why this priority**: The existing adherence check (MG-084) only covers global tempo, key, meter, duration,
genre and instrument presence. Structural requests are where generated music most often drifts, and a
mismatch without a location cannot be fixed or explained.

**Independent Test**: a composition with known sections is checked against a request that it violates in
planted, known places: a section two bars short, a section whose density does not follow the requested
energy, a required role missing in one section, an excluded role playing in another, a motif that does not
return, a declared key change that is missing.

**Acceptance Scenarios**:

1. **Given** the planted request, **When** evaluated, **Then** each planted violation produces exactly one unsatisfied item (a requested key is checked twice by design: declared key hard, estimated key soft) whose region names the right section, start and end bar, tick range and, where applicable, the track and the offending note identities.
2. **Given** the same request, **Then** section length, required/excluded roles, declared key and global exclusions are hard, while energy, motif return, label and estimated key are soft, and the report counts hard and soft violations separately.
3. **Given** a composition that satisfies every request, **Then** every item is satisfied and the score is 1.

---

### User Story 2 - Requests from plans and compose requests (Priority: P1)

A user wants the same evaluation to run directly from the structured plan (song plan or compose request) that
produced the piece, so adherence is measured against what was actually requested.

**Acceptance Scenarios**:

1. **Given** a song plan with sections (label, bars, energy), key and tracks, **When** converted to a structure request, **Then** the sections, the first section's key and the planned roles appear in the request.
2. **Given** a compose request, **When** composed and evaluated against its own structure request, **Then** no hard violation is reported for section lengths, roles and key.

---

### User Story 3 - Explicit exclusions and error paths (Priority: P2)

**Acceptance Scenarios**:

1. **Given** a request excluding a role or pitch classes for the whole piece, **Then** each offending track yields a hard mismatch listing its offending notes and bar range; a clean piece yields satisfied items.
2. **Given** a request with more sections than the composition has, **Then** each missing section is a hard mismatch at the expected bar position.
3. **Given** a request with an invalid value (energy outside 0..1, non-positive bars, pitch class outside 0..11, negative tolerance), **Then** evaluation is refused with an explicit error.

### Edge Cases

- Sections are matched by order; a label difference is reported as a soft item, never silently re-matched.
- Energy is relative: a section's note density divided by the densest section's density.
- A motif returns in a section when a note tagged with that motif starts inside the section (untagged reuse is measured by the form and development families).
- The declared key at a section is the last key change at or before its first bar, else the global key; the estimated key comes from the section's own notes.
- Drums never count for pitch-class exclusions.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Evaluate a structure request against a composition, covering per-section length, relative energy, required and excluded roles, motif return, declared and estimated key, plus global duration, required roles, excluded roles and excluded pitch classes.
- **FR-002**: Every item states constraint, hard or soft category, requested value, actual value, satisfied flag and an exact region (section index and label, start/end bar, start/end tick, track when applicable, offending note identities when applicable).
- **FR-003**: The report counts hard and soft violations and gives a weighted score (hard 2, soft 1) as in MG-084.
- **FR-004**: Structure requests can be built from a song plan and from a compose request.
- **FR-005**: Invalid requests are refused with explicit errors; evaluation never modifies the composition.
- **FR-006**: An independent oracle recomputes the items of a fixed request on reference fixtures with 0 mismatches.
- **FR-008**: Constraint list, categories, energy rule, region rules, key comparison, plan conversion and error code per Clarifications.
- **FR-007**: The MG-084 prompt adherence, the 39 baseline values, the registry and the composite are unchanged.

### Key Entities

- **Structure request**: ordered section requests plus global constraints and tolerances.
- **Adherence item**: one constraint check with category, values and region.
- **Region**: section, bars, ticks, optional track and note identities.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of planted violations are reported with the exact planted region and the documented category; no satisfied constraint is reported as violated.
- **SC-002**: A piece composed from a compose request has 0 hard violations against its own structure request.
- **SC-003**: Oracle 0 mismatches; baseline 0 differences; registry count unchanged.

## Assumptions

- Requests are structured data (plan, compose request or hand-built), not free text; no prompt text is parsed by this feature and no evaluation prompt set is read.
- Non-goals: no quality judgement, no automatic repair, no network or model calls, no change to MG-084 or to the generators.
- Read-only analysis; locks unaffected; Qt-free; no new dependency.
