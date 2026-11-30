# Feature Specification: MG-209 Percussion specialist

**Feature Branch**: `worktree-agent-a21d7b05ceeb0dad6` (spec directory `209-mg-209-percussion-specialist`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-209 Percussion specialist: Create genre-sensitive grooves and fills with density control. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Playable GM mapping and timing. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No genuine blocker (symbolic, offline, deterministic; provider optional and exercised only with the scripted mock).

- Q: Which tracks are drum tracks? → A: Tracks with role drums or percussion, or on MIDI channel 10 (index 9). A request names one of them (default: the first).
- Q: What exactly is the timing tolerance? → A: A hit is on time when its offset from the nearest sixteenth (PPQ/4) or sixteenth-triplet (PPQ/6) grid line is at most PPQ/24 ticks (4 ticks at PPQ 96); otherwise `perc.timing` reports the offset in ticks.
- Q: How are hands, feet and hi-hats counted? → A: Hits are grouped by exact start tick. Feet = keys 35, 36 and 44; hands = every other key; more than 2 distinct hand keys or 2 distinct foot keys at one tick → `perc.limbs`. Keys 42 or 44 together with 46 at one tick → `perc.hihat`. The same key twice at one tick → `perc.duplicate`. Velocities are 1..127 by construction of the score and are not re-checked.
- Q: How are density and fills measured? → A: Hits per bar = notes starting in the bar (all keys). A section's last bar is a fill when its hits are at least 1.5 x the mean of the section's other bars (and above 0), or when it contains a tom (41, 43, 45, 47, 48, 50). A candidate's density is the mean hits per bar over the section; the range bounds are inclusive and 0 means unbounded.
- Q: How are candidates ordered, scored and kept distinct? → A: Strategy order: the genre profile's drum strategy first (when it is a catalog drum strategy for the role), then the other catalog strategies of category drums supporting the track role, in catalog order; with no genre, catalog order rotated by the seed. Attempts pair strategies round-robin with seeds ctx.seed, ctx.seed+1, ... (at most 4 x candidates). score = 0.4 x genre match + 0.3 x density fit + 0.3 x fill, where density fit = 1 - |mean - target| / max(target, 1) clamped to 0..1, target = the range midpoint (or the current density when unbounded), and fill = 1 when the last bar is a fill. Ties keep attempt order. Distance: Jaccard over (tick, key) hits >= 0.1 from the current part and every kept candidate.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Playability review: GM mapping, timing and limbs (Priority: P1)

The producer asks the percussion specialist to check the drum parts. For every drum or percussion track the
specialist reports:

- **channel**: whether the track is on the General MIDI percussion channel (10);
- **mapping**: every hit whose key lies outside the General MIDI percussion keys 35..81, named by bar;
- **timing**: hits that are neither on the sixteenth grid nor on the sixteenth-triplet grid, beyond a small
  humanization tolerance;
- **duplicates**: the same key struck twice at the same instant;
- **playability**: instants that need more than two hands, more than two feet, or a closed or pedal hi-hat
  together with an open hi-hat (one instrument cannot be open and closed at once);
- **fills**: hits per bar for every bar, and whether the last bar of each section is a fill (at least 1.5 times
  the section's mean density, or containing toms).

Each finding names its bar and track.

**Why this priority**: This is the acceptance: "playable GM mapping and timing".

**Independent Test**: on a hand-built score the following are each reported in their bar, with their key or
tick: a track on channel 1, key 30, a hit 7 ticks off the grid, a double-struck snare, three hand instruments at
once, and closed and open hi-hat together. A clean hand-built groove produces no findings.

**Acceptance Scenarios**:

1. **Given** a snapshot, **Then** every finding names a drum track and a bar, and every bar profile names its hit count.
2. **Given** a score without drum tracks, **Then** the review says so (`orch.perc.no_drums`).

---

### User Story 2 - Genre-sensitive grooves and fills with density control (Priority: P1)

The producer asks for drum parts for a section in a genre, optionally:

- within a hits-per-bar range (density control),
- with a fill in the section's last bar.

The genre's own drum strategy from the genre profile catalog is tried first, then the other catalog drum
strategies. Each candidate is tried on a private copy of the project (engine change, General MIDI channel 10 if
the track is not on it, and section regeneration). A candidate is dropped when any of the following holds:

- it fails the playability review (any unmapped key, off-grid timing, duplicate, limb or hi-hat conflict);
- its mean hits per bar falls outside the range;
- it lacks a requested fill.

Different genres put different strategies first.

**Why this priority**: This is the generation side of the feature: "genre-sensitive grooves and fills with
density control".

**Independent Test**:

- For a synthwave request, the first-ranked candidate uses the synthwave profile's drum strategy. For a
  drum-and-bass request, it uses that profile's strategy, which is different. For a techno request, the profile's
  strategy is tried first; its part sounds a closed and an open hi-hat together, so it is dropped as unplayable with
  that reason (a genre strategy is never kept if it is not playable).
- Every returned candidate passes the playability review exactly, and its mean hits per bar lies inside a
  requested range.
- An impossible range is refused with `orch.perc.infeasible`.

**Acceptance Scenarios**:

1. **Given** the same seed, **Then** the candidates are identical.
2. **Given** a genre without drums, **Then** the specialist says so in the rationale and uses the catalog drum strategies.
3. **Given** an unknown genre, **Then** the request is refused (`orch.perc.bad_request`).

---

### User Story 3 - Locks and proposals (Priority: P2)

A locked drum track or section is refused with `orch.perc.locked`. User-locked hits survive every dry run and
approval. A chosen candidate becomes an MG-202 transaction proposal authored by `percussion_specialist`. Nothing
changes before user approval, and the approved part equals the dry run.

### User Story 4 - Optional provider commentary (Priority: P3)

As in MG-204 and MG-206: an optional, bounded and minimized commentary over the symbolic findings. Invalid answers
fall back to the offline result, and mock providers are labelled honestly.

### Edge Cases

- A drum track with no hits: its bars are profiled with zero hits and no fill.
- An unknown track or section, a non-drum track, candidates outside 1..8, a minimum greater than the maximum, or a non-drum strategy → `orch.perc.bad_request`.
- If no candidate passes within the attempt bound → `orch.perc.infeasible`, with the reasons.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The review MUST report channel, GM key range (35..81), timing against the sixteenth and sixteenth-triplet grids with tolerance, duplicates, limb counts (hands at most 2, feet at most 2), hi-hat open/closed conflicts, per-bar hit counts and section-end fills, each linked to bar and track.
- **FR-002**: The genre MUST be resolved through the genre profile catalog. Its drum strategy is tried first. Genres without drums fall back to the catalog drum strategies and say so.
- **FR-003**: Candidates MUST be dry-run on private copies, set GM channel 10 when needed, and pass the playability review with zero findings of the kinds in FR-001 (except the informational fill and density profile). They MUST respect the hits-per-bar range and the fill request, be deterministic per seed, and be distinct (at least 0.1 Jaccard distance over (tick, key) hits). At most 8 are returned and at most 4 x candidates attempts are made.
- **FR-004**: Locked tracks and sections MUST be refused, and locked hits MUST survive (MG-202 lock invariant on every dry run).
- **FR-005**: Candidates MUST become MG-202 transaction proposals authored by `percussion_specialist`.
- **FR-006**: Provider use MUST follow the MG-203 policy.

### Key Entities

- **Percussion review**: drum tracks, bar profiles (hits, density, fill), findings, summary, provenance.
- **Percussion request**: track, section, genre, candidates, hits-per-bar range, fill request, optional strategies.
- **Percussion candidate**: id, strategy, seed, genre match, hits in the section, mean hits per bar, fill flag, distance, score, rationale, transaction.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of returned candidates in the tests use only GM percussion keys 35..81 on channel 10 and pass the timing and limb checks.
- **SC-002**: 100% of returned candidates respect a requested hits-per-bar range, and the impossible range is refused.
- **SC-003**: For the two test genres whose drum strategies are playable (synthwave, drum and bass) the first candidate's strategy equals the profile's drum strategy and differs between them; a genre strategy that is not playable (techno) is tried first and dropped with the reason.
- **SC-004**: 0 locked hits change in any dry run or approval; existing Debug, Release and core-only suites keep passing.

## Assumptions

- The GM percussion keys are the widely published GM1 assignments (35..81) already used in the project. They are listed in the register entry S086, which has a known limitation: they have not been verified against the official document. No such verification is claimed.
- Limb rules are a simplified playability model: the kick (35, 36) and pedal hi-hat (44) are feet; everything else is hands. This is an original rule of thumb, not a performance study.
- Genre grooves come from the project's own genre profiles and catalog strategies. No recording, named pattern or artist style is used.
