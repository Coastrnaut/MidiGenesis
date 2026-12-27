# Feature Specification: MG-1453 Candidate chooser, musician: create (part 3: section reorder)

**Feature Branch**: `feat/spec-ahead-7` (spec folder `specs/1453-mg-1453-candidate-chooser-musician-create-cap-0133-part-3`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "AC-4: Reordering sections creates a candidate with the new order, and applying the inverse reorder restores the plan and the SMF byte for byte. Test core.candidate.section_reorder_inverse [fail: The reorder writes the song directly, or the inverse does not restore the bytes.]"

**Dependency**: none unpassed. Part 3 of CAP-0133 (parts 2 and 4, MG-1452 and MG-1454, passed; part 1 is MG-1451). Uses the existing section move edit (MG-437) with material following its section, and draft-branch candidates.

## Clarifications

### Session 2026-12-22

Autonomous run: each answer is a reversible lead default, not an owner approval.

- Q: How does the plan follow the new order? → A: The plan's sections are permuted by the same permutation, matched one to one with the song's sections in order. When the plan's section list does not match the song's sections one to one, the reorder is refused (nothing created) rather than detaching the plan.
- Q: May the first section move? → A: Yes; any permutation of all sections is allowed (the metamorphic test rule that keeps the first section fixed does not apply to a musician's request).
- Q: Is the inverse a separate candidate? → A: Yes; requesting the inverse on a reorder candidate creates a new candidate on its own draft branch from that candidate's version, so both stay listed and main is never touched.
- Q: What is "the SMF" compared byte for byte? → A: The deterministic standard MIDI file export of the version, with the same export options for both sides.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Try a new section order as a candidate (Priority: P1)

The musician gives a new order of the song's sections (for example intro, chorus, verse, chorus, outro instead of intro, verse, chorus, chorus, outro). The result arrives as a candidate on its own draft branch: the sections, their notes, chords, controller events and key changes move with them, and the plan's sections follow the same order. The song's main version is unchanged until the musician promotes the candidate with the existing flow.

**Why this priority**: AC-4; reordering is a large change the musician must be able to try safely.

**Independent Test**: On a fixture song with a plan and five sections, reorder to a permutation. The candidate lists the new order; main's bytes (the stored version and its exported SMF) are unchanged. Applying the inverse permutation to the candidate yields a version whose plan text and exported SMF are byte-identical to the original.

**Acceptance Scenarios**:

1. **Given** a song with five sections, **When** a permutation is requested, **Then** one candidate is created on a draft branch with sections in the new order and main is byte-identical.
2. **Given** that candidate, **When** the inverse permutation is applied to it, **Then** the resulting plan and exported SMF are byte-identical to the original song's.
3. **Given** the identity permutation, **When** requested, **Then** it is refused (nothing to change) and nothing is created.
4. **Given** a permutation that is not a reordering of all sections (missing, repeated or unknown index), **When** requested, **Then** it is refused and nothing is created.

### Edge Cases

- A locked section or a locked note inside a moved section: refused with the existing lock refusal; nothing is created.
- Bars of different lengths across the moved range: refused with the existing metre refusal; nothing is created.
- Tempo changes keep their absolute positions (the existing section move rule); the candidate lists this notice, and the inverse still restores the bytes because the tempo map never moved.
- A song without a stored plan: the reorder works on the score alone, and the inverse restores the SMF; "plan restored" is reported as "no plan".
- A stored song from before this feature replays unchanged; nothing is stored until the musician asks.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A reorder request MUST name a permutation of all the song's sections (every index exactly once); anything else, or the identity, MUST be refused with nothing created.
- **FR-002**: A valid reorder MUST create exactly one candidate on its own draft branch from the main version; the main version MUST be byte-identical afterwards.
- **FR-003**: Each section's notes, chords, controller events and key changes MUST travel with it; the plan's sections MUST follow the same order.
- **FR-004**: Applying the inverse permutation to the candidate MUST produce a plan and an exported SMF byte-identical to the original's.
- **FR-005**: Locks and metre rules of the existing section move MUST apply; any refusal creates nothing.
- **FR-006**: The candidate MUST record the permutation and its inverse, so the inverse can be requested from it.
- **FR-006a**: When the stored plan's sections do not match the song's sections one to one, the request MUST be refused with nothing created.
- **FR-007**: No provider is called; stored songs replay unchanged.

### Key Entities

- **Reorder request**: permutation (list of section positions in the new order).
- **Reorder candidate**: draft branch, version, permutation, inverse permutation, summary (sections before and after, notices).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For every fixture permutation (at least 3, including a reversal), the inverse restores the plan and SMF with 0 differing bytes.
- **SC-002**: Main is byte-identical after every reorder request, valid or refused.
- **SC-003**: The test fails on its planted fault: a route that commits the reorder on main, or a reorder that drops one chord, so the inverse differs.

## Assumptions

- The SMF compared is the existing deterministic export of a version.
- "The plan" is the stored plan of the version; when it cannot follow the order the request is refused rather than the plan silently detached (see Clarifications).
- The reorder screen in the studio is a split for the studio window slot; this id covers the Qt-free candidate service.

## Notes

- Estimated about 2-3 hours; no split proposed beyond the studio screen.
