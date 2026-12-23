# Feature Specification: Low-energy order profile for the album sequence

**Feature Branch**: `feat/r7-g147-album` (spec folder `specs/1423-mg-1423-album-musician-present-part-2-of-2-part-2`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-1423 (album, musician: present, part 2 of 2, part 2: album sequence order profile; source CAP-0118). AC-3:
A low-energy order profile is offered; under it the proposed order is checked against each song's measured energy and
keeps the lowest-energy songs away from the opener. Test `cli.studio.album_low_energy_profile` [fail: The low-energy
profile is offered but the order ignores the measured energies.]

## Clarifications

### Session 2026-12-22

Autonomous run: each answer is the recommended reversible default (owner rule 2026-12-04), recorded as a lead-reviewable
decision.

- Q: Can the proposal ever be forced to open with a low-set song? → A: No: for two or more measured songs an order with
  no break always exists, so the proposed order always keeps the low set out of the opener zone.
- Q: May the low-energy profile be combined with a user order profile file? → A: No; as with the catalogue profiles,
  giving both is refused with the existing "either --order-profile or --profile-file" error.
- Q: What does the sequence report name as its profile? → A: `low-energy-v1`, in the existing profile field, beside
  the new low-energy member.

## User Scenarios & Testing *(mandatory)*

The user is a musician ordering the songs of an album.

### User Story 1 - Keep the quiet songs away from the opening (Priority: P1)

The musician asks the album sequence for an order under the low-energy profile. The proposal keeps the album's
lowest-energy songs (by their measured energy) out of the opening positions, and the result shows which songs those are,
their measured energies, where they land and whether the proposal keeps them away.

**Why this priority**: Opening an album with its quietest song is a common sequencing mistake; the profile makes the
check explicit and measured.

**Independent Test**: `cli.studio.album_low_energy_profile` builds a three-song album whose current order opens with
its lowest-energy song, asks for the low-energy profile and checks the proposal against the songs' measured energies.

**Acceptance Scenarios**:

1. **Given** an album of three songs whose current order opens with the lowest-energy song, **When** the sequence is
   asked for under the low-energy profile, **Then** the proposed order does not open with that song, and the result
   names it with its measured energy, the opener zone (position 1) and its proposed position.
2. **Given** the same songs with their energies swapped so another song is the lowest, **When** the sequence is asked
   again, **Then** the low set and the proposed order follow the new energies.
3. **Given** a planted result that ignores the energies (the lowest-energy song still opens while an order keeping it
   away exists), **When** it is checked, **Then** the test rejects it.
4. **Given** the album, **When** the sequence runs without the profile or with an existing catalogue profile, **Then**
   the result is exactly as before.

### Edge Cases

- Fewer than two measured songs: nothing to order, as today; no low-energy member.
- An order with no break always exists for two or more measured songs (the low set and the opener zone each hold
  ceil(n/3) of the n songs, leaving enough later positions), so the proposal always keeps the low set away; the
  result still states it.
- Equal energies: ties are broken by album position (the earlier song counts as lower).
- The album is never reordered; the proposal is advisory.
- Unknown profile names are refused with a message listing the catalogue profiles and low-energy-v1.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The album sequence MUST offer the profile `low-energy-v1`, named in the option's description and in the
  unknown-profile message, outside the frozen order-profile catalogue (which stays unchanged).
- **FR-002**: The low set MUST be the ceil(n/3) measured songs with the lowest measured combined energy (n measured
  songs; ties by album position); the opener zone is the first ceil(n/3) positions. Not combined with a user order profile file.
- **FR-003**: An order MUST count one break per low-set song inside the opener zone; the sequence ranks breaks above
  every relation and seam violation, so whenever some order has no break the proposed order has none.
- **FR-004**: The result MUST add a low-energy member: the profile, the low set (song id and measured energy each), the
  opener zone positions, the proposed order's position of each low-set song, the break count and whether the proposal
  keeps the low set away.
- **FR-005**: Without the profile, or with a catalogue profile, the result MUST be byte-identical to the result before
  this feature; the album is never reordered; offline and deterministic; no metric registry row.

### Key Entities

- **Low set**: songs with the lowest measured energies, with their energies.
- **Opener zone**: the first positions of the order.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the test, the proposed order keeps the lowest-energy song out of position 1, checked independently
  from the songs' measured energies in the result.
- **SC-002**: Swapping the energies changes the low set and the proposal accordingly.
- **SC-003**: The planted result that ignores the energies is rejected.
- **SC-004**: Results without the profile are byte-identical to before.

## Assumptions

- Measured combined energy is the album readings' energy of each song version (the same reading the order profiles use).
- The profile is a sequencing advisory; the frozen catalogue profiles keep their definitions and freeze record.
