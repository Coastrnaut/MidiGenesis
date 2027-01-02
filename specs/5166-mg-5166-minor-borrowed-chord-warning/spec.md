# Feature Specification: Warning for bIII, bVI and bVII in minor keys

**Feature Branch**: `feat/small-s1-music-language`

**Created**: 2027-01-01

**Status**: Draft

**Input**: MG-5166. "Chords bIII, bVI and bVII in minor keys give wrong chords (seen in a run)."

## The problem

In a minor key the third, sixth and seventh chords already stand on the lowered notes: in D minor `VI` is B flat. Many people and AI
models write `bVI` for the same chord. The program lowers the note once more and plays A, without a word. All four chords of
`i | bVI | bIII | bVII` except the first are then a semitone too low.

## Clarifications

### Session 2027-01-01 (defaults, reversible)

- Q: Should `bVI` in a minor key itself become B flat? → A: Not here: songs that exist would change when compiled again. The warning names the right numeral.
- Q: Only minor, or also modes whose degree is already lowered? → A: Those too; it is the same fault and the same rule.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The wrong chord is named before it is heard (Priority: P1)

A person or an AI writes `bVI` in a minor key, checks or compiles the plan, and reads which chord it gives and what to write instead.

**Why this priority**: it is the whole feature.

**Independent Test**: check `KEY D_MINOR` with `i | bVI | bIII | bVII`, follow the three hints, and read the chords.

**Acceptance Scenarios**:

1. **Given** D minor, **When** a plan with `bVI` is checked or compiled, **Then** a warning says that `bVI` is A there, and that `VI` is Bb.
2. **Given** the plan rewritten as the hints say, **When** it is compiled, **Then** the chords are Dm, Bb, F and C and no warning is left.
3. **Given** D major, **When** the same numerals are used, **Then** there is no warning; they give Bb, F and C.
4. **Given** `--key D:minor --chords i,bVI` with `preview` or `generate`, **When** it runs, **Then** the same words come as a note.

### Edge Cases

- After a `MODULATE` the key in force at the chord counts.
- Modes with a lowered third, sixth or seventh (dorian, mixolydian and others) have the same fault and get the same warning for the chords concerned.
- `bVII/V` counts from another chord, where the flat is right: no warning. `bII` in minor: no warning.
- A repeated chord is named once for each place where it is written.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Checking or compiling a plan MUST warn for each written flat numeral on a degree that the key in force has already lowered, naming numeral, key, the chord it gives, the plain numeral and the chord that one gives.
- **FR-002**: The hint MUST be the plain numeral to write; following it MUST give the chord on the key's own lowered note.
- **FR-003**: `preview` and `generate` with `--chords` MUST print the same words as a note on stderr.
- **FR-004**: The chords and notes of every plan MUST stay as they are, and a plan with the warning MUST still compile.

### New sentence

"bVI in D minor is A: the key's own sixth chord VI is already Bb, and the b lowers it once more", with the hint "write VI for Bb, or the chord name A if you mean that".

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In all 12 minor keys each of the three numerals is warned about, and the advised numeral gives the chord 3, 8 or 10 semitones above the tonic.
- **SC-002**: In all 12 major keys none of them is warned about.
- **SC-003**: The stored example songs compile to the same bytes.

## Assumptions

- "The chords are right" in the ledger: the advised chords are right, and the wrong ones are named. Reading `bVI` itself as B flat would change songs that already exist when they are compiled again; that needs a new version of the language, which is not this group's to make. The lead decides (handover).
- The musical tools for AI over MCP that take numerals outside a plan give the chord's name in their answer and are not changed.
- No risk area, so no planted fault (decision 494).
