# Feature Specification: MG-207 Rhythm specialist

**Feature Branch**: `worktree-agent-a21d7b05ceeb0dad6` (spec directory `207-mg-207-rhythm-specialist`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-207 Rhythm specialist: Plan groove, accents, meter and cross-track rhythmic relationships. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Meter-aware fixtures and distinct candidate rhythms. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No genuine blocker (symbolic, offline, deterministic; provider optional and exercised only with the scripted mock).

- Q: What are the exact metrical weights? → A: Grid unit = a sixteenth (PPQ/4 ticks). Weight 4 = downbeat. Weight 3 = start of the middle beat group when the bar has an even number (>= 4) of beat groups. Weight 2 = other beat-group starts. Weight 1 = remaining denominator-pulse starts, or the half-group in meters whose groups are a single pulse (x/4, x/2). Weight 0 = every other sixteenth. Beat groups: denominator 2 or 4 = one group per pulse; denominator 8 or 16 = threes when the numerator is a multiple of 3 above 3, one group when the numerator is 3 or less, otherwise twos with a final three when the numerator is odd.
- Q: What is an onset and how is syncopation scored? → A: An onset is a distinct note start tick in a track (chords and drum hits at the same tick count once). An onset on grid position p with weight w is syncopated when the next position q > p in the same bar with weight > w has no onset (the next bar's downbeat stands in at the bar end); it adds weight(q) - w. The bar's syncopation is that sum divided by the number of onsets (0 for an empty bar).
- Q: What thresholds trigger findings? → A: Missing downbeat: a drums or bass track with onsets in the bar but none at position 0 (info). Accents against the meter: mean velocity on weak positions (weight <= 1) exceeds that on strong positions (weight >= 2) by more than 10, both non-empty (info). Density jump: neighbouring bars in the same section with non-zero densities differing by more than a factor 2 (info). Off-grid: any onset not on the sixteenth grid (info, count). Unison: two tracks with identical, non-empty onset sets in every bar of a section of at least two bars (info).
- Q: How are candidates generated and ranked? → A: Compatible strategies (catalog order, rotated by the seed) are paired with seeds ctx.seed, ctx.seed+1, ... in round-robin; at most 4 x candidates attempts. Candidate score = 0.4 x on-grid share + 0.3 x clamp(accent alignment / 40 + 0.5, 0, 1) + 0.3 x (1 - partner coincidence, or distance to the current rhythm when no partner is named), rounded to 4 decimals; ties keep attempt order.
- Q: How does an onset map to a grid position? → A: To the nearest sixteenth position of its bar (clamped into the bar); an onset counts as on-grid when its tick is exactly on a sixteenth. Positions, distances and coincidence use the snapped positions.
- Q: Which strategies are compatible? → A: Registered strategies of category rhythm or groove whose roles include the track's role; an explicit request list may narrow them but every id must qualify.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Meter-aware metrical grid (Priority: P1)

Every rhythm judgement depends on knowing which positions in a bar are strong. For any meter in force, the specialist
builds a sixteenth-note grid of the bar and gives each position a metrical weight. The bar's downbeat is strongest.
In duple and quadruple meters, the middle of the bar comes next. Beat-group starts follow, then the remaining
denominator pulses (or the half-beat in quarter-note meters), and all other sixteenths are weakest. Compound meters
(6/8, 9/8, 12/8) group eighths in threes. Odd eighth meters (5/8, 7/8, ...) group them as twos followed by a final
three.

**Why this priority**: This is half of the acceptance ("meter-aware fixtures"); all analysis and candidate checks
use the grid.

**Independent Test**: exact weight tables for 4/4, 3/4, 6/8 and 7/8 written by hand from the definition above.

**Acceptance Scenarios**:

1. **Given** 6/8, **Then** the strong positions are eighths 1 and 4 and every other eighth is medium.
2. **Given** 7/8, **Then** the beat groups are 2+2+3 eighths.
3. **Given** a meter change inside a piece, **Then** each bar is analysed with its own meter.

---

### User Story 2 - Rhythm review linked to bars and tracks (Priority: P1)

The producer asks the rhythm specialist to look at the current composition. For every track and bar it reports:

- onsets and density (onsets per beat),
- a syncopation score (onsets on weaker positions with no onset on the following stronger position),
- accent alignment (mean velocity on strong positions minus mean velocity on weak positions),
- onsets off the sixteenth grid.

Across tracks it reports how often each pair of tracks strikes together (coincidence) for the whole piece. Findings
name bar and track and explain themselves:

- a downbeat missing on a drums or bass track,
- accents that oppose the meter,
- a density jump (more than double or less than half) between neighbouring bars in a section,
- off-grid onsets,
- two tracks in rhythmic unison for a whole section.

**Independent Test**: a hand-built score with a drum track on every beat and a lead on every off-beat eighth gives the
lead a higher syncopation score and zero coincidence with the drums; a hand-built 3/4 bar with the loudest note on
beat 2 is flagged for accents against the meter.

**Acceptance Scenarios**:

1. **Given** a snapshot, **Then** every bar profile names its track, its 1-based bar and the meter of that bar.
2. **Given** two tracks with identical onsets in a section of at least two bars, **Then** a unison finding names both tracks and the section.

---

### User Story 3 - Distinct, meter-aware candidate rhythms (Priority: P1)

The producer asks for new rhythms for one track in one section. The specialist offers up to eight candidates, each made
by a catalog rhythm or groove strategy the track's role supports, with a seed. Each candidate is tried on a private
copy of the project (engine change and section regeneration) and measured on the meter grid of every bar it
covers. Candidates must be distinct: each differs from the current rhythm and from every other candidate in at least
20% of its onset positions (Jaccard distance over bar and position pairs). Duplicates are discarded within a bounded
number of attempts. When another track is named as the partner, each candidate also reports its coincidence with
that track, and candidates that interlock (lower coincidence) rank higher.

**Why this priority**: This is the other half of the acceptance ("distinct candidate rhythms").

**Independent Test**: in 4/4, 3/4, 6/8 and 7/8 fixtures with rhythm-grammar strategies, every candidate's onsets lie inside the section, at least 95%
lie on the sixteenth grid for grid-aligned strategies (groove strategies shift onsets on purpose as microtiming, and hemiola and cross-rhythm strategies may divide the beat between sixteenths; they report their on-grid share), every pairwise distance is at least 0.2, and the same seed gives the same candidates.

**Acceptance Scenarios**:

1. **Given** a locked track or a locked section, **Then** the request is refused (`orch.rhythm.locked`).
2. **Given** locked notes inside the section, **Then** every candidate keeps them exactly.

---

### User Story 4 - Proposals through the composition state (Priority: P2)

A chosen candidate becomes an MG-202 transaction proposal authored by `rhythm_specialist`: an optional engine change
followed by regeneration of the section with the candidate's seed. Nothing changes until the user approves it, and
the approved rhythm equals the candidate's dry run exactly.

### User Story 5 - Optional provider commentary (Priority: P3)

As in MG-204/MG-206: an optional, bounded and minimized commentary over the symbolic findings. Invalid answers fall
back to the offline result, and mock providers are labelled honestly.

### Edge Cases

- Unknown track or section, a track that does not play in the section, candidates outside 1..8, an unknown or role-incompatible strategy, or an unknown partner track → `orch.rhythm.bad_request`.
- A role with no compatible rhythm or groove strategy → `orch.rhythm.bad_request`.
- No distinct candidate within the attempt bound → `orch.rhythm.infeasible` with the reasons.
- Empty tracks and empty bars are reported with zero density, and nothing is divided by zero.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The metrical grid MUST follow US1 for any meter with denominator 2, 4, 8 or 16 and use the meter of each bar.
- **FR-002**: The review MUST produce per-track, per-bar profiles (bar, meter, onsets, density, syncopation, accent alignment, off-grid count) and pairwise coincidence for all non-empty tracks.
- **FR-003**: Findings MUST be linked to bar, track and section, ordered by bar, track and code, and capped (500).
- **FR-004**: Candidates MUST come from registered catalog strategies of category rhythm or groove whose roles include the track's role. They MUST be deterministic per seed, evaluated by dry runs on private copies, and distinct per US3. At most 8 are returned and at most 4 x candidates attempts are made.
- **FR-005**: Locked tracks and sections MUST be refused, and locked notes MUST survive in every dry run (MG-202 lock invariant).
- **FR-006**: Candidates MUST become MG-202 transaction proposals authored by `rhythm_specialist`.
- **FR-007**: Provider use MUST follow the MG-203 policy.

### Key Entities

- **Metric grid**: meter, unit (sixteenth), positions, beat groups, weights.
- **Bar profile**: track, bar, meter, onsets, density, syncopation, accent alignment, off-grid count.
- **Track pair**: two tracks and their coincidence (0..1).
- **Rhythm candidate**: id, strategy, seed, onsets (bar, position), density, syncopation, accent alignment, on-grid share, distance to the current rhythm, partner coincidence, score, rationale, transaction.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The grid weights equal the hand-written tables for 4/4, 3/4, 6/8 and 7/8 (100%).
- **SC-002**: In all four meter fixtures every pair of returned candidates differs by at least 20% of onset positions.
- **SC-003**: 0 locked notes change in any dry run or approved proposal in the tests.
- **SC-004**: Existing Debug, Release and core-only suites keep passing.

## Assumptions

- Grid resolution is a sixteenth note. Triplet onsets count as off-grid (reported, not rejected).
- The syncopation measure follows the metrical-hierarchy idea of Longuet-Higgins and Lee (S019) as surveyed by Gómez et al. (S022). Grids and accents follow Toussaint (S021). Groove relevance is from Witek et al. (S020). Weights and thresholds are original, and no perceptual claim is made.
- No named groove template, recording or artist pattern is used.
