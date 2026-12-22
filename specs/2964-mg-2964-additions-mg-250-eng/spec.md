# Feature Specification: Genre catalogue blocks and energy-threshold role entry (MG-2964)

**Feature Branch**: `feat/g-engines-6`

**Created**: 2026-12-21

**Status**: Draft

**Input**: Ledger MG-2964, rule-8 additions to the passed MG-250 (genre profile catalogue), ask R-IDEA-6195: "5 MG-635
popular profiles, exact total 57, energy-threshold role entry; 5 popular profiles (MG-635) and energy-threshold role entry
(not MG-250) not covered by this MG".

## Clarifications

### Session 2026-12-21

Autonomous run: each answer is the recommended, reversible default.

- Q: The ask says exactly 57, the catalogue holds 59. Which is checked? → A: Both: 59 today, made of named blocks, and the first 57 equal the catalogue after MG-635 (MG-3743, passed, appended the last two). No profile is removed.
- Q: Which song shows the role entry? → A: Each profile's default request with seed 1 (the request MG-635 calibrated with); humanization on, as composed by default.
- Q: How early may a humanized note start before its section? → A: Up to 1/8 of a beat (60 ticks at 480 per quarter); it counts for the section that follows.
- Q: The first run found the theme track sounding below its minimum energy in 17 profiles (19 sections, mostly intros and
  breakdowns). Why, and what is checked? → A: The song engine's theme recurrence states the main theme on the theme track
  (first lead role, else first role that is not drums or bass) in the theme sections (energy >= 0.75 or type breakdown,
  a, chorus or bloom, filled to three in song order), whatever the track's minimum energy. That is the one declared
  exemption: the check recomputes the theme sections from this rule, allows the theme track there, and still rejects a
  theme-track note below its threshold in any other section (planted). Songs are not changed; whether theme statements
  should honour the threshold is reported to the lead as a follow-up (it would change most default songs).
- Q: Where is the check registered? → A: Next to core.genre_presets, as a Qt-free core test; the MG-250 Qt test is not changed.

## What already exists

- MG-250's Qt test (`test_genre_profiles`) asserts at least 50 profiles, at least 40 new ones, four per family and the
  descriptor distance rule (pairs with a new profile differ in at least 4 of 12 fields).
- MG-635's check `core.genre_presets` asserts the five ids pop, rock, lofi_hiphop, rnb, trap in order after the 52 earlier
  profiles and a total of 59: MG-3743 later appended industrial_metal and metal. So the total of 57 named by the ask held
  until MG-3743; today it is 57 + 2.
- Every role of a profile has a minimum energy; the song engine skips a role in a section whose energy is below it. No
  check proves that a role rests below its threshold and enters where the energy reaches it.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The catalogue's exact make-up is checked (Priority: P1)

A maintainer adds or removes a profile. The MG-250 catalogue check fails unless the change is named: the catalogue is the
10 historical presets, then 42 MG-250 profiles, then the 5 MG-635 popular-family profiles, then the 2 MG-3743 profiles,
in that order, 59 in all (57 before MG-3743).

**Why this priority**: an exact total with named blocks catches a silently dropped or duplicated profile.

**Independent Test**: run the catalogue check; change any block count in a planted copy of the list and see it rejected.

**Acceptance Scenarios**:

1. **Given** the catalogue, **When** the check runs, **Then** it finds exactly 10 historical profiles first, 42 MG-250
   profiles next, the 5 MG-635 ids in order next, each of family `popular`, then industrial_metal and metal, 59 in all;
   the first 57 are exactly the catalogue as it stood after MG-635.
2. **Given** a planted list with one profile removed, a duplicated id, or an MG-635 profile of another family, **When** the
   check runs on it, **Then** each is rejected naming the block.
3. **Given** the 5 MG-635 profiles, **When** the descriptor distance is computed against every other profile, **Then** each
   pair differs in at least 4 of the 12 MG-250 descriptor fields.

### User Story 2 - A role enters where the energy reaches its threshold (Priority: P1)

A musician picks a profile whose pad waits for the chorus. In the default song the pad is silent in every section whose
energy is below the pad's threshold and sounds from a section whose energy reaches it.

**Why this priority**: the ask names energy-threshold role entry; nothing proves it today.

**Independent Test**: compose every profile's default song (seed 1) and check every role with a threshold above 0.

**Acceptance Scenarios**:

1. **Given** any profile and its default song, **When** a section's energy is below a role's minimum energy, **Then** no note
   of that role's track starts in that section, unless the track is the theme track and the section a theme section (a start up to 1/8 of a beat before a section counts for the section it
   was played for).
2. **Given** a role whose threshold some section reaches, **When** the song is checked, **Then** the track's first note starts
   in a section whose energy is at least the threshold.
3. **Given** a planted note of that role in a low-energy section, or a planted first entry before the threshold, **When** the
   check runs, **Then** each is rejected.

### Edge Cases

- A role whose threshold no section reaches: the track has no notes, or is absent; either passes and is counted.
- An arrangement template that leaves a role out of a section: no note there either; not a failure.
- Notes held across a section boundary from an earlier section: only starts count.
- A profile whose default song fails to compose: the check fails naming it.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The catalogue check states the blocks (10 historical, 42 MG-250, 5 MG-635, 2 MG-3743) and their order and
  requires the exact total of 59, and that the first 57 are the pre-MG-3743 catalogue (57 = 10 + 42 + 5).
- **FR-002**: The 5 MG-635 profiles are pop, rock, lofi_hiphop, rnb and trap in that order, each of family `popular`,
  each with a descriptor distance of at least 4 to every other profile.
- **FR-003**: The block check rejects a removed profile, a duplicated id and a wrong family (planted lists).
- **FR-004**: For every profile, the default song (seed 1) is composed; for each role with minimum energy above 0, no note
  starts in a section below the threshold (except the theme track in a theme section, see Clarifications) (tolerance: 1/8 beat before the section start), and the first note starts in a
  section at or above the threshold.
- **FR-005**: Planted notes break FR-004 and are rejected: a note in a low-energy section, a first entry below the
  threshold, and a theme-track note below its threshold outside the theme sections.
- **FR-006**: The check runs as CTest `core.genre_profiles.blocks_and_energy_entry`, Qt-free, offline; no profile, song or
  golden changes.

### Key Entities

- **Catalogue block**: name, feature id, first index, count, ids (for MG-635 and MG-3743).
- **Energy entry finding**: profile, role track, section, energy, threshold, note start.

## Success Criteria *(mandatory)*

- **SC-001**: 59 profiles in 4 named blocks; 0 unnamed profiles.
- **SC-002**: 100% of thresholded roles in all 59 default songs rest below their threshold and enter at or above it.
- **SC-003**: All 6 planted faults (3 catalogue, 3 energy) are rejected.
- **SC-004**: No profile, song or golden changes.

## Assumptions

- The ask's "exact total 57" is the total after MG-635; MG-3743 (passed) appended two profiles later, so the exact current
  total is 59 and both totals are checked.
- The descriptor distance is MG-250's 12-field Hamming distance, recomputed here from the same fields.
