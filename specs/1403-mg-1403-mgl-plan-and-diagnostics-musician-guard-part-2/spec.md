# Feature Specification: MGL plan and diagnostics, musician guard (part 2: MGL lint)

**Feature Branch**: `feat/r7-g047-mgl`

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-1403 (source CAP-0107). Ledger acceptance AC-3 (form and recurrence lint), AC-4 (infeasible phrase refused,
strong-beat thinning warned) and AC-5 (density, drum and energy directives that cannot change a note are warned as
having no effect). This feature delivers AC-5 in full; AC-3 and AC-4 are delivered only where they leave the existing
corpus diagnostics and the diagnostic census unchanged (see Scope).

## Clarifications

### Session 2026-12-22

- Q: Are AC-3 (form and recurrence lint) and AC-4 (infeasible phrase, strong-beat thinning warning) built here? → A: No (recommended default, autonomous run): both need a new lint code or turn an existing note into a warning, which changes the diagnostic census and corpus diagnostics; they are recorded for a follow-up id and the feature delivers AC-5 in full.
- Q: Does a PATCH note inside a section count as something that sounds there for the ENERGY rule? → A: Yes; a section that any PATCH range overlaps is not silent, so its ENERGY is not warned (conservative: no false warning).
- Q: Can an IN DENSITY sit on a section the track does not play? → A: No; the arrangement already refuses it with the error `mgl.arr.inactive_section` (found in implement), so FR-002 covers muted and theme sections only.
- Q: When every ENGINE section of a track overrides DENSITY with an IN block, is the track-level DENSITY warned? → A: Yes; the track value then reaches no note, and the warning says every ENGINE section of the track sets its own DENSITY.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A density setting that thins nothing is flagged (Priority: P1)

A musician writes `DENSITY 0.5` on a track, or `IN CHORUS { DENSITY 0.5 }`, expecting fewer notes. The track plays
only a written theme (or does not play the chorus at all, or the chorus is muted), so the setting cannot remove a single
note. Today `mgl validate` accepts it silently and the musician believes the part was thinned.

**Why this priority**: the plan silently says one thing and the song does another; it is the core of AC-5.

**Independent Test**: validate a planted plan with such a DENSITY and read one no-effect warning that names the track,
the section (for an IN override) and DENSITY; the compiled notes are identical to the same plan without the setting.

**Acceptance Scenarios**:

1. **Given** a track whose every section plays a theme (no ENGINE material) and which sets `DENSITY 0.5`, **When** the
   musician runs `mgl validate`, **Then** one warning says the track's DENSITY has no effect because no section of the
   track plays ENGINE material.
2. **Given** a track with `IN CHORUS { DENSITY 0.5 }` that mutes CHORUS or plays a theme there (an override on a section
   the track does not play stays the existing error `mgl.arr.inactive_section`),
   **When** the musician validates, **Then** one warning names the track, CHORUS and DENSITY and says why it cannot act.
3. **Given** the same plans, **When** they are compiled, **Then** the compile report carries the same warnings and the
   notes equal those of the plan without the DENSITY setting.

---

### User Story 2 - An energy setting on a silent section is flagged (Priority: P1)

A musician gives `SECTION BREAK 2 BARS { ENERGY 0.9 }`, but no track plays BREAK and no PATCH note falls in it, so the
energy (which scales note velocities and, with ARRANGE ENERGY, the arrangement) changes nothing. This is also the
"drum energy on a section with no drum track" case of AC-5 when even the drums rest there.

**Why this priority**: same silent mismatch as story 1, for the energy directive.

**Independent Test**: validate a planted plan with such a section and read one warning that names the section and
ENERGY.

**Acceptance Scenarios**:

1. **Given** a section with a non-neutral ENERGY (or an ENERGY ramp) that no track plays and no PATCH note reaches,
   **When** the musician validates, **Then** one warning says the section's ENERGY has no effect because nothing sounds
   in it.
2. **Given** a section with ENERGY 0.5 alone (neutral) and nothing playing, **When** validated, **Then** no new warning
   (the neutral value already changes nothing by definition and is not a mistake).

---

### User Story 3 - Plans whose directives all act are untouched (Priority: P1)

Every existing plan in the repository whose DENSITY and ENERGY directives act gets exactly the diagnostics it got
before, and every compiled song is byte-identical.

**Why this priority**: the guard must not add noise or change music.

**Independent Test**: the existing validate and compile tests and the shipped example corpus give the same diagnostics.

**Acceptance Scenarios**:

1. **Given** a plan whose DENSITY acts on at least one ENGINE section of its track, **When** validated, **Then** no
   new warning.
2. **Given** any plan, **When** compiled before and after this feature, **Then** the notes are identical.

### Edge Cases

- A track DENSITY acts when at least one unmuted ENGINE section of the track has no IN DENSITY of its own; when every
  such section sets its own DENSITY, the track value reaches no note and is warned (FR-001).
- A section that only a muted track plays counts as silent for ENERGY unless a PATCH range overlaps its bars.
- A drum track's `IN` DENSITY on a section the drums do not play is story 1, scenario 2.
- `DENSITY 1` (keep every note) is not warned by this feature: it is a common way to restore the full part in an `IN`
  block and is left as is.
- A plan that does not compile far enough to build its arrangement gets no no-effect warning (the existing rule:
  the analysis is skipped and listed as skipped).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Validate, compile and preview MUST warn that a track's `DENSITY` has no effect when no section of the
  track plays unmuted ENGINE material that uses the track value (every section of the track is a theme, muted, or has its own `IN` DENSITY). The message MUST name the track and DENSITY and say why.
- **FR-002**: They MUST warn that an `IN <section> { DENSITY x }` override has no effect when the track mutes that
  section or plays a theme there. The message MUST name the track, the section and DENSITY and say which applies. An
  IN override on a section the track does not play is already refused by the error `mgl.arr.inactive_section` and
  stays so.
- **FR-003**: They MUST warn that a section's `ENERGY` has no effect when the section's energy is not neutral (a value
  other than 0.5, or an `ENERGY a TO b` ramp) and no unmuted track plays the section and no PATCH range overlaps its bars.
  The message MUST name the section and ENERGY.
- **FR-004**: The warnings MUST use the existing codes: `lint.directive.no_effect` in `mgl validate` and
  `mgl.compile.no_effect` in compile and preview, with the plan location (path and source line) of the directive. No
  new diagnostic code, CLI option or exit code.
- **FR-005**: The compiled notes MUST be unchanged by this feature for every plan; only diagnostics are added.
- **FR-006**: A plan none of whose DENSITY or ENERGY directives meets FR-001..FR-003 MUST get exactly the diagnostics
  it got before.
- **FR-007**: The ctest `mgl.validate.density_drum_energy_no_effect` MUST validate planted plans for FR-001, FR-002
  (all three reasons, one on a drum track) and FR-003, check one warning each naming directive and section, check that
  a plan with acting directives gets none, and MUST fail when the new checks are removed (planted fault: the analysis
  without these rules).
- **FR-008**: Offline, deterministic, no provider; the analysis stays in the Qt-free core.

### Scope

- In scope: AC-5 (FR-001..FR-008).
- Out of scope for this id, recorded for a follow-up: AC-3 (form and recurrence lint, which needs a new lint code and
  brief recurrence reading) and AC-4 (refusing infeasible phrases and promoting the strong-beat thinning note to a
  warning naming the bars). Both would add codes or change existing corpus diagnostics and the diagnostic census.

### Key Entities

- **Directive zone**: the bars a directive can act on: a track's ENGINE sections for DENSITY, one section of one track
  for an IN DENSITY, a whole section for ENERGY.
- **No-effect warning**: a diagnostic naming the directive, its zone and the reason it cannot change a note.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For each of the 5 planted cases (track DENSITY on a theme-only track, track DENSITY with every ENGINE section overridden, IN DENSITY muted, theme on a drum track or
  other track, silent-section ENERGY), validate gives exactly 1 matching warning naming directive and section.
- **SC-002**: The plan with acting directives gives 0 new warnings, and the compiled notes of every planted plan equal
  those of the same plan without the directive.
- **SC-003**: Every existing validate, lint and compile test passes unchanged; no golden file changes.
- **SC-004**: With the new rules removed, the feature test fails.

## Assumptions

- MGL has no separate drum-energy directive; the AC-5 drum case is a drum track's IN DENSITY or a section ENERGY where
  no drum (or any) track plays, covered by FR-002 and FR-003.
- DENSITY thins ENGINE material only (as VARIATION does), matching the compiler.
- The analysis reuses the shared no-effect pass of MG-637/MG-1401, so validate, compile and preview agree.
