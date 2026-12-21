# Feature Specification: brass, guitar and winds have strategies of their own

**Feature**: MG-1546 (`1546-mg-1546-lab-tool-studio-lab-musician-create`)

**Created**: 2026-12-21

**Status**: Implemented; catalog snapshots and test runs wait for a build

**Input**: ledger AC-1 of MG-1546 (source CAP-0184, R-IDEA-30123): "Brass, guitar and wind profiles each declare their own strategies rather than reusing the generic synth ones."

## Background

What existed before: one strategy per family (`ii_brass_call_response`, `ii_guitar_voicing`, `ii_wind_breath`, MG-247),
and no list that says which strategies belong to a family. A song or a lab brief that uses brass, guitar or winds
therefore mostly borrows lead, chord and pad strategies such as `comp_block` and `contour_arch`.

## Clarifications

### Session 2026-12-21

Autonomous run: each answer is a documented, reversible default of the feature agent, not an owner approval.

- Q: Which "profile" is meant, a genre profile or a family's list? → A: The family's list. A genre keeps its engines; the family's own playing is asked for with `own`.
- Q: What counts as a strategy of the family's own? → A: One that declares the family's role and no other role.
- Q: How many strategies per family? → A: Three: the MG-247 one and two new ones of a clearly different kind (held or short, plucked or strummed, one player or two).
- Q: What does a chord note outside the key do? → A: It is left out, as in MG-247; the parts take the chord's notes that are in the key.
- Q: May a command that exists today give another result for the same seed because of the new strategies? → A: No (lead, 2026-12-21; this replaces an earlier answer that allowed a new second pick of `--engine-family contrast`). Two places choose a strategy by themselves for these families: the form role's contrast proposals and `--engine-family contrast`. Both leave the six new strategies out and keep every old pick. The new ones are played only when a person, a plan or a request names them.
- Q: And the strategy lab? → A: A lab brief that names no strategies searches the whole catalog by its own rule, so it also tries the new ones, as after every growth of the catalog. It makes a report, not a song.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Each family names its own strategies (Priority: P1)

A musician who works on a brass, guitar or wind part finds several strategies written for that family.

**Why this priority**: this is the acceptance.

**Independent Test**: read the three family profiles and compare them with the catalog.

**Acceptance Scenarios**:

1. **Given** the three family profiles, **When** they are read, **Then** each names three strategies, all three are in the catalog and enabled, and each serves its own family and no other role.
2. **Given** a profile that names only generic strategies (`comp_block`, `chord_tone_weighted`), **When** it is checked, **Then** the check names each of them as not written for the family.
3. **Given** a lab brief whose space is only the role brass, guitar or winds, **When** the cycle runs, **Then** its candidates are the family's three strategies.

### User Story 2 - The new strategies play like their family (Priority: P1)

**Why this priority**: a new name for a generic pattern would not help.

**Independent Test**: read the property of each strategy from its notes, for several seeds, metres and registers.

**Acceptance Scenarios**:

1. **Given** `ii_brass_chorale`, **Then** every chord is three close parts of chord tones held together, and the last half beat of every bar is silent (a breath).
2. **Given** `ii_brass_section_hits`, **Then** the section plays short chords of three close parts, each at most half a beat long, at least one per bar off the beat, and at least half of every bar is silent; the rhythm repeats every two bars.
3. **Given** `ii_picked_guitar`, **Then** one string is plucked at a time on every half beat, the thumb plays the two lowest notes of the shape in turn on the beats, the fingers play the other notes off the beats, and all notes under one chord form a shape a hand can hold.
4. **Given** `ii_strummed_guitar`, **Then** a down stroke on every beat sounds the whole shape from the lowest string up, an up stroke off the beat sounds at most the three highest strings from the top down, and every shape can be held by a hand.
5. **Given** `ii_wind_runs`, **Then** each bar starts on a held chord tone, then a breath of at least half a beat, then a stepwise run of up to four quick notes that leads by step into the next bar's held note.
6. **Given** `ii_wind_thirds`, **Then** two players move together, 3 to 9 semitones apart, the upper one by step inside a bar, and both breathe for half a beat at the end of every second bar.

### User Story 3 - A song can use them by family (Priority: P2)

A musician makes a song from a genre and asks for the family's own playing instead of the borrowed pattern.

**Independent Test**: make a song with and without the request and compare the part.

**Acceptance Scenarios**:

1. **Given** `generate --strategy brass=own` (also guitar and winds), **When** the song is made, **Then** the part is played by the first strategy of the family's profile and the song stores that strategy's id.
2. **Given** `--strategy bass=own`, **Then** the command is refused and says which roles have a profile.
3. **Given** no such request, **Then** the song is the same as before.

### Edge Cases

- A register of fewer than 12 semitones, a bar of fewer than two beats, or a chord no hand shape fits: refused with `idiom.infeasible`, as the MG-247 strategies do. In a whole song the known fallback plays and is announced.
- A chord of which only two notes are in the register: the brass chord has two parts instead of three; with fewer it is refused with `idiom.infeasible`.
- A scale with few notes in the register: a wind run is shorter than four notes, never empty when a neighbour exists.
- A chord that changes inside a bar: the brass and guitar strategies follow the chord at each attack.
- More than 8192 half-beat steps: refused with `idiom.budget`.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: There MUST be one profile each for brass, guitar and winds, naming the strategies written for the family, the MG-247 one included, most general first.
- **FR-002**: Every strategy of a profile MUST be registered, enabled and declare exactly the family's role. A check MUST name every strategy that breaks this, and a profile with fewer than two strategies.
- **FR-003**: The six new strategies MUST have the properties of User Story 2, stay inside the bars and the register asked for (guitar: also inside 40..76), use the notes of the key and give the same notes for the same input and seed.
- **FR-004**: Strategies that existed before MUST keep their notes, and the new ones MUST be added at the end of the catalog.
- **FR-005**: `generate --strategy ROLE=own` MUST choose the first strategy of the role's profile and MUST be refused (exit 5) for a role without one.
- **FR-007**: No existing command may give another result for the same request and seed because of the new strategies: the form role's contrast proposals and `--engine-family contrast` MUST NOT choose them by themselves. Naming one in a request, a plan or `--strategy` MUST work everywhere. A stored song MUST replay its old notes.
- **FR-006**: No artist, work or copied figure is named or used; the patterns are common instrumental practice.

### Key Entities

- **Family profile**: a family's role and the list of its own strategies.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: `backlog.cap_0184.ac01_family_specific_strategies` passes: 3 families with 3 own strategies each, and the planted generic brass profile is refused with one finding per strategy.
- **SC-002**: All six properties hold for 5 seeds in 4/4, 3/4, 6/8 and a 12-semitone register, with at least 2 different results per 5 seeds.
- **SC-003**: Every catalog fingerprint from before is unchanged; the catalog grows from 293 to 299.
- **SC-004**: For brass, guitar and winds, each with 40 seeds, no contrast proposal of the form role uses a new strategy by itself and the first one tried is the one the old catalog gives; both picks of `--engine-family contrast` are those from before for the three roles.

## Assumptions

- "Profile" is the family's list of strategies. Genre profiles keep their engines, because changing them would change every song made from them; the musician asks for the family's own playing with `own`.
- The new strategies are in the existing category `technique`, not `idiom`: the orchestration role picks by seed among all `idiom` strategies of a role, and its proposals for the same seed would change.
- Not in this feature: mutes, bends, slides, bowing and breath controllers, other tunings, and a listening judgement.
