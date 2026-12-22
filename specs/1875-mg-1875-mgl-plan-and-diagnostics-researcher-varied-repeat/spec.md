# Feature Specification: Varied-repeat planting with a stated varied fraction (MG-1875)

**Feature Branch**: `feat/r7-g049-mgl`

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-1875 (source CAP-0349 part 4, actor researcher, artifact varied-repeat planting fixture). Acceptance AC-4:
"No band is claimed. The planter takes the varied fraction as a parameter, and the fraction measured on the output must
equal its label, as for MG-717's graded levels. The test uses fixture levels. The source idea, a musician-facing
per-section repetition control (exact, varied, new), is traced separately."

## Clarifications

### Session 2026-12-22

Autonomous run: each answer is the recommended option, recorded as a reversible lead decision.

- Q: Which copied notes count in N, the repeat's notes? → A: The copied notes of pitched tracks only; drum and percussion notes are copied unchanged and never varied or counted, because a pitch step on a drum changes the instrument, not the melody.
- Q: How does the independent recount decide that a repeat note is varied? → A: It pairs each repeat note with the source note at the same offset within the section, on the same track, with the same length and velocity; a pair whose pitches differ is varied.
- Q: What are the "fixture levels"? → A: The fixed fraction list 0, 0.25, 0.5 and 1 on one fixture song and seed, stated in the test.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A researcher plants a repeat with a known share of varied notes (Priority: P1)

A researcher calibrating repetition measures needs songs where one section repeats another with a known share of its
notes changed. The planter copies one section onto another (the existing section transplant) and then changes a
seeded set of the copied notes; the label states exactly how many of the repeat's notes were changed and the share
that gives.

**Why this priority**: a measure of "varied repetition" can only be checked against plants whose variation is known
exactly from construction.

**Independent Test**: plant at the fixture fractions 0, 0.25, 0.5 and 1 on a fixture song; an independent recount on
the output equals the label each time.

**Acceptance Scenarios**:

1. **Given** fraction 0, **When** planted, **Then** the repeat is an exact copy, the label says 0 varied notes of N and
   the recount finds 0.
2. **Given** fraction f in (0, 1], **When** planted, **Then** the label says V = round(f x N) varied notes of N (halves
   rounded up), its achieved fraction is V/N, and the recount of notes in the repeat that differ from their source
   note finds exactly V.
3. **Given** the same song, fraction and seed twice, **When** planted, **Then** the outputs and labels are identical.
4. **Given** a fraction below 0 or above 1, **When** planted, **Then** it is refused with `transform.bad_fraction`.
5. **Given** a song the section transplant cannot plant on, **When** planted, **Then** the transplant's refusal
   (`transform.no_source` or `transform.no_target`) is returned unchanged.

### Edge Cases

- A repeat with N = 0 pitched notes cannot carry a fraction: refused as `transform.no_source`.
- A varied note changes pitch by one whole step up (down when that would pass the top of the pitch range); its timing,
  length and velocity are unchanged, so it still lines up with its source note.
- The label claims no band or tolerance: only the counts and the achieved fraction.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The planter MUST take the varied fraction (0 to 1) as a parameter, with a seed and a song id.
- **FR-002**: It MUST first plant the section transplant at the same seed, then vary V = round(f x N) distinct notes of
  the N copied notes of pitched tracks (drum and percussion notes are copied unchanged and not counted), chosen by the
  seed.
- **FR-003**: The label MUST record the requested fraction, N (`repeat_notes`), V (`varied_notes`), the achieved
  fraction V/N, and every varied note before and after, besides the transplant's own label content.
- **FR-004**: The label MUST claim no band; the achieved fraction is exact from construction.
- **FR-005**: The same input, fraction and seed MUST give byte-identical output and label.
- **FR-006**: The existing transform, copy and construct lists, their seeds and every planted set MUST stay unchanged.
- **FR-007**: Test `core.r6_varied_repeat_levels` MUST recount the varied notes independently at fixture fractions 0,
  0.25, 0.5 and 1 and compare with the label, and catch a planted label defect.

### Key Entities

- **Varied-repeat label**: the planted-labels schema, class copy, transform `varied_repeat`, params
  {varied_fraction, repeat_notes, varied_notes, achieved_fraction}, changes.varied_notes [{before, after}].

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: At 4 of 4 fixture fractions the recount equals the label exactly.
- **SC-002**: A label with one count changed is reported by the check.
- **SC-003**: The existing planted sets are byte-identical before and after.

## Assumptions

- The per-section repetition control for musicians is traced as a separate idea and is out of scope.
- Rounding: halves round up (standard rounding of f x N).
