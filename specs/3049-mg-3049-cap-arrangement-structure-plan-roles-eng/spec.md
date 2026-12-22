# Feature Specification: Plan roles kept through the plan-to-MGL migration (harmonic map and choir chords)

**Feature Branch**: `feat/r7-g134-roles` (group R7-G134, slot 3)
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-3049 (capability arrangement-structure, plan.roles; full review bundle CX015-0096). AC-1: "harmonic map and
choir chord role kept after migration; oracle: pass when 'harmonic map and choir chord role kept after migration'
holds; planted run where it does not (test must reject)".

Terms used here:
- **Migration**: the conversion of a stored song plan (the plan format the planner writes) into the music language
  document (MGL version 1) that the MGL path loads and composes.
- **Harmonic map**: the chords a plan gives each section, one chord (a roman numeral or a chord symbol) per bar, in order.
- **Choir chord role**: a plan track with the chords role whose instrument is choir, as a new brief "slow hymn with
  choir chords" plans it (MG-3321).

## Clarifications

### Session 2026-12-22

Autonomous run (owner's standing rule: routine reversible choices take the recommended default; recorded here).

- Q: How is "the same chords in the same bars" compared? → A: As text, item by item: the n-th chord of the section's
  plan harmony equals the single chord of the n-th bar of the migrated harmony; counts must match.
- Q: How is "plays the choir program" judged? → A: The compiled chords track's program equals the program the
  instrument table gives "choir" (the program MG-3321's direct path uses), read from the table, not hard-coded.
- Q: Which track is "the chords track" when names change in migration? → A: The migrated track with role chords at the
  same position in track order as the plan's chords track (migration names tracks by role).
- Q: Does the instruments_applied flag of a new plan need to survive? → A: No: the MGL document always plays a track's
  instrument, so the flag has no MGL equivalent; its existing "dropped field" note stays.
- Q: Where does the planted harmonic map come from? → A: A fixed planted map using roman numerals with a secondary
  dominant, a borrowed chord and a seventh, plus chord symbols, added to the planner's plan for the brief.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The harmonic map survives the migration (Priority: P1)

A musician's plan says the verse plays I, V/V, bVII and ii7, one per bar. When the plan is moved into the music language
and composed, the verse still has those chords, in that order, one per bar.

**Why this priority**: The chords are the plan's harmonic structure; losing or reordering them silently changes the song.

**Independent Test**: A planted plan with a harmonic map per section is migrated; the document's harmony of each section
lists the same chords in the same bars.

**Acceptance Scenarios**:

1. **Given** a plan whose sections have harmonic maps (roman numerals with a secondary dominant, a borrowed chord and a
   seventh, and chord symbols), **When** it is migrated, **Then** each section names a harmony whose bars hold the same
   chords in the same order.
2. **Given** a section without a harmonic map, **When** it is migrated, **Then** it names no harmony (nothing invented).
3. **Given** a harmonic map item that is neither a chord nor a roman numeral, **When** it is migrated, **Then** the
   migration is refused with its existing error and names the item (never a silent drop).

---

### User Story 2 - The choir chord role survives the migration (Priority: P1)

A musician asks for "a slow hymn with choir chords". After migration and composition, the chords part is still the
chords role and is still sung by the choir sound.

**Independent Test**: The planner's plan for that brief is migrated and composed; the chords track keeps the chords role,
the choir instrument, and plays the choir program.

**Acceptance Scenarios**:

1. **Given** the plan for "slow hymn with choir chords", **When** it is migrated, **Then** its chords track has role
   chords and instrument choir.
2. **Given** that migrated document, **When** it is composed, **Then** the chords track plays the choir program (the same
   program the direct path plays, MG-3321).
3. **Given** a plan with two chords tracks, **When** it is migrated, **Then** each keeps its own role and instrument.

---

### User Story 3 - A migration that loses either is rejected (Priority: P1)

The check that guards this feature must reject a run in which the harmonic map or the choir chord role was lost.

**Independent Test**: Planted migrated documents with a dropped harmony, a reordered harmony, a dropped instrument and a
changed role are each rejected.

**Acceptance Scenarios**:

1. **Given** a planted run whose migrated document drops or reorders a section's chords, **When** the check runs,
   **Then** it rejects the run and names the section.
2. **Given** a planted run whose chords track lost the choir instrument or the chords role, **When** the check runs,
   **Then** it rejects the run and names the track.

### Edge Cases

- A plan whose tracks carry free notes text: the migration's existing "dropped field" note is kept and the role and
  instrument are still kept.
- A harmonic map with extra spaces between chords: the same chords are kept (spaces are separators).
- Only new plans are affected: stored MGL documents and stored plans load as before; no stored file is rewritten.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The migration MUST keep every section's harmonic map: the same chords, in the same order, one per bar.
- **FR-002**: The migration MUST keep each track's role and instrument; a chords track with the choir instrument stays a
  chords track with the choir instrument.
- **FR-003**: Composing the migrated document MUST play the choir program on that chords track.
- **FR-004**: A harmonic map item that cannot be read MUST refuse the migration with the existing error naming the item.
- **FR-005**: Stored plans and stored MGL documents MUST load and compose as before (changes apply to new plans only).
- **FR-006**: The test `mgl.plan_roles_migration` MUST check FR-001..FR-003 on a planted plan and on the planner's plan for
  "slow hymn with choir chords", and MUST reject the planted runs of User Story 3; each rejection is printed as caught.

### Key Entities

- **Plan section**: label, bars, harmonic map (chords per bar).
- **Plan track**: role, instrument, engine.
- **Migrated document**: sections naming harmonies; harmonies with per-bar chords; tracks with role and instrument.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of planted sections keep their chords in order and bar after migration.
- **SC-002**: The choir chords track keeps role, instrument and the choir program (3 of 3 properties).
- **SC-003**: Each of the 4 planted losing runs is rejected (4 of 4).
- **SC-004**: No change to stored documents: the existing migration and MGL test suites pass unchanged.

## Assumptions

- "Migration" is the plan-to-MGL version 0 to 1 migration (the only plan migration in the product); "plan.roles" is the
  plan's per-track roles.
- If the current migration already keeps both, this feature adds the guard and its planted rejections without a product
  change; any product change is limited to the migration step, not the MGL grammar files (slot 6).
- No CLI command, MCP tool or schema literal is added.
