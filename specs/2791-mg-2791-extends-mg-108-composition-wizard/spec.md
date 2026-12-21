# Feature Specification: The wizard's Complexity and Creativity sliders change the song

**Feature Branch**: `feat/g-musician-tools`
**Created**: 2026-12-21
**Status**: Draft
**Input**: MG-2791 (R8-518, extends MG-108): "Wizard Complexity and Creativity sliders have no effect."

## Clarifications

### Session 2026-12-21 (documented defaults, no question to the owner)

- Q: What happens today? → A: The wizard shows both sliders and the prompt sets them ("complex", "simple", "adventurous",
  "conservative"), but the song request ignores them: every position gives the same song.
- Q: What does Complexity change? → A: How busy each section is. Higher values raise every section's energy (more parts
  enter, denser figures, stronger velocities); lower values lower it.
- Q: What does Creativity change? → A: How much the song repeats and how freely the lead moves. Low values (30 or less) let
  later sections of the same kind restate earlier material; high values (70 or more) let the lead leave the chord tones.
- Q: Do the sliders change a song planned by a model? → A: No. The model path sends the prompt as today; the sliders apply
  to the song made offline by the wizard.
- Q: What about the middle position? → A: 50 on both sliders gives exactly the song of today, byte for byte.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A busier or sparser song (Priority: P1)

A musician moves Complexity up and makes the song; it has more notes than at the middle. Moving it down gives fewer.

**Why this priority**: a slider that does nothing breaks trust in the whole wizard.

**Independent Test**: the same wizard settings at Complexity 10, 50 and 90.

**Acceptance Scenarios**:

1. **Given** the wizard at its defaults, **When** the song is made, **Then** it is byte-identical to the song made before
   this change.
2. **Given** Complexity 90, **When** the song is made, **Then** it has more notes than at 50; at 10 it has fewer.
3. **Given** any Complexity, **When** the song is made, **Then** the section energies stay between 0 and 1.

### User Story 2 - A more repetitive or more adventurous song (Priority: P1)

A musician moves Creativity down for a song that restates its material, or up for a lead that is freer.

**Independent Test**: the same settings at Creativity 10, 50 and 90.

**Acceptance Scenarios**:

1. **Given** Creativity 10, **When** the song is made, **Then** later sections of the same kind restate earlier material and
   the song differs from the one at 50.
2. **Given** Creativity 90, **When** the song is made, **Then** the lead is not held to chord tones and the song differs.
3. **Given** Creativity between 31 and 69, **When** the song is made, **Then** it is the song at 50.

### Edge Cases

- A song with only one section of each kind: low Creativity restates nothing, which is still correct.
- A song without a lead: high Creativity changes nothing in it.
- The prompt sets the sliders, and the musician moves them afterwards: the slider positions count.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The offline song request of the wizard MUST use both slider positions.
- **FR-002**: At 50 on both sliders the request and the song MUST be exactly as before.
- **FR-003**: Complexity MUST shift every section's energy by (Complexity - 50) / 100 x 0.6, kept within 0..1.
- **FR-004**: Creativity at 30 or less MUST turn on the restating of earlier material in later sections of the same kind and
  of the theme; at 70 or more it MUST turn the lead's chord snap off.
- **FR-005**: The model-planned path MUST stay as it is.
- **FR-006**: Each slider MUST say what it changes in its tool tip and accessible description.

### Key Entities

- **Wizard dials**: Complexity and Creativity, 0..100 each, 50 at first.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: At the defaults, the song is byte-identical to the song of the same settings before the change.
- **SC-002**: Complexity 90 gives more notes than 50, and 50 more than 10, on the default genre.
- **SC-003**: Creativity 10 and 90 each give a different song than 50.
- **SC-004**: With the sliders ignored again (MG-108's behaviour), the test fails.

## Assumptions

- No new control and no new key: the two sliders exist and are named.
- Offline; nothing is sent.
