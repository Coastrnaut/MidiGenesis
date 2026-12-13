# Feature Specification: Every lead engine follows the chords

**Feature Branch**: `platform/macos-arm64` (macOS music lane; spec folder `specs/1539-mg-1539-generation-engines-musician-create-part-1-of-2-part-5`)

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-1539 (generation engines, musician: create, part 5: lead engines, chord following; source CAP-0180;
nearest MG-634, MG-033, MG-283). AC-5: every lead engine places chord tones on the strong beats under each chord, and
the test fails for any engine that ignores chords. Test `backlog.cap_0180.ac05_every_lead_engine_follows_chords`
[fail: one lead engine ignores the chords and still passes]. Lane rules (lead, 2026-12-12 15:15 EST): code only in
src/generators, src/arrange, src/composer, src/theory and their tests; tests written and compiled, not run.

## Scope note (amendment 2026-12-12, lead 19:43 EST)

- The chord-following mode is opt-in and off by default, so every default output stays byte-identical. It is reached
  through `midigenesis mgl compile --follow-chords` (compile option `followChords`) and the MCP tool `generator.run`
  with `follow_chords: true` (lead engines only; any other engine is refused with `mcp.generator.not_lead_engine`).
- "Every lead engine places chord tones on the strong beats" holds with one stated exception: a strong-beat note may
  stay off the chord when no chord tone lies within a fourth (5 semitones) of it inside the register, for example in a
  narrow register. The shared snap never leaves the register, and the check accepts exactly those notes (FR-004).

## Clarifications

### Session 2026-12-12

Autonomous run: each answer is the recommended reversible default (no blocking questions, owner rule 2026-12-04).

- Q: Does chord following change what each lead engine produces by default? → A: No. Chord following is a run mode every lead engine supports through one entry point; each engine's default output (and every catalogue fingerprint and fixture) stays byte-identical. Making it the default for all lead engines would change those fixtures and is a lead/owner decision, posted as a follow-up (lead decision to review).
- Q: Which engines are lead engines? → A: Every strategy in the built-in registry whose roles include Lead.
- Q: What is a strong beat and a chord tone? → A: The MG-621 definitions: beat 1, beat 3 in 4/4, beat 4 in 6/x, onset exactly on the beat; a chord tone has a pitch class of the chord sounding at the onset.
- Q: What if no chord tone is reachable? → A: As MG-621: a strong-beat note with no chord tone within a fourth inside the register is kept; the check accepts exactly those notes and no others (FR-004).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Any lead engine over my chords (Priority: P1)

A musician picks a lead engine over a chord progression and wants its strong beats to land on the chords, whichever
engine they picked.

**Why this priority**: the whole acceptance criterion.

**Independent Test**: every built-in lead engine runs in chord-following mode on the catalogue fixture (D minor,
i-VI-III-VII); its strong-beat notes are checked against the chords.

**Acceptance Scenarios**:

1. **Given** each built-in lead engine, **When** it runs in chord-following mode on the fixture, **Then** every
   strong-beat note is a chord tone, or has no chord tone within a fourth inside the register.
2. **Given** a planted line with a non-chord tone on beat 1, **When** the check reads it, **Then** the check fails it
   (the check can catch an engine that ignores chords).
3. **Given** each lead engine, **When** it runs in the plain mode, **Then** its notes are exactly those of the registry
   run (defaults unchanged); the test reports how many lead engines ignore chords in the plain mode.
4. **Given** an engine that refuses the fixture input, **When** it runs in chord-following mode, **Then** it refuses
   with the same code (the mode adds no refusal).
5. **Given** the same input and seed stream, **When** chord-following runs twice, **Then** the notes are identical.

### Edge Cases

- An engine that declares `chord_snap` gets it switched on first (its own statement-aware snap), then the shared snap
  for any strong-beat note still off the chord.
- An unknown strategy id gives the registry's own error.
- A context without chords: notes are unchanged (nothing to follow).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: An entry point MUST run a registered strategy in chord-following mode: with `chord_snap` = 1 when the
  strategy declares that parameter, then the MG-621 strong-beat snap over the result.
- **FR-002**: A predicate MUST tell lead engines (roles include Lead) apart.
- **FR-003**: Timing, velocity, note count and every off-beat note MUST be unchanged by the shared snap.
- **FR-004**: In chord-following mode every strong-beat note MUST be a chord tone of the chord sounding at its onset,
  unless no chord tone lies within 5 semitones of it inside the register.
- **FR-005**: Default runs of every strategy MUST stay byte-identical (catalogue fingerprints unchanged).
- **FR-006**: Deterministic; Qt-free core.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of built-in lead engines that accept the fixture pass FR-004 in chord-following mode.
- **SC-002**: The planted off-chord line fails the check.
- **SC-003**: 0 catalogue fingerprint changes.

## Assumptions

- A user-facing switch (MGL engine option, studio command, MCP tool parameter) is outside this lane and is requested.
- Tests are written and compiled, not run (owner direction 2026-12-12).

## Dependencies

- MG-621 chord snap (`src/generators/melody.cpp`), MG-059 registry and catalogue fixture.
- Lead: decision on making chord following the default for lead engines; audit rows.
