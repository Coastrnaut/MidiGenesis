# Feature Specification: Album sequencing with relation objectives and exact permutation baseline

**Feature Branch**: `feat/mg-702-765-album-arc` (group branch; feature MG-765, research id R6-101)

**Created**: 2026-12-06

**Status**: Draft (pipelined: implement waits until MG-759 is on main)

**Input**: User description: "MG-765 (R6-101) Album sequencing with relation objectives and exact permutation
baseline. Why: theme T19 (Long-form and album coherence instruments); informs paper reason C18-R3 (moves no claim
reason). Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners. Behaviour: an album
order is chosen by declared relations and shown against every alternative order, so a 'good order' claim has a chance
baseline (C18-R3). Basis: Neto et al. 2023 (doi:10.1080/09298215.2024.2423610, statistical regularities in album
sequencing); Neto et al. 2025 (doi:10.1371/journal.pone.0316963, feature arcs in track sequences); Bittner et al. 2017
(doi:10.5281/zenodo.1417027). Acceptance: on constructed albums with a known best order the sequencer finds it; the
exact null for 6 tracks enumerates 720 orders and the percentile is reproducible; with profile `none` only seam and
relation objectives act. Failure that must be detectable: the sequencer misses a known best order, or the percentile is
not reproducible."

## Context

An album relation plan (MG-759) declares, for each position-to-position step of the album (first to second track,
second to third, ...), a key relation, a tempo band and bands for the seam metrics, and measures whether the realised
notes meet them. The album arc check (MG-702) scores a given order against an order profile and against shuffled
orders. Neither proposes an order. Album sequencing research (Neto et al. 2023, 2025) shows that track orders carry
regularities, so a claim that an order is good needs a baseline: how the order compares with every other order of the
same tracks. This feature chooses the order that best meets the declared relations, seam bands and (optionally) an
order profile, reports where that order and the album's current order fall among all orders, and shows the feature
curves (energy, tempo, density, register) along the chosen order.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Choose the best order by declared relations (Priority: P1)

An experiment runner or the album loop asks for the order of the album's tracks that best meets the relation plan.

**Why this priority**: a missed known best order means the feature is not done (failure line 1).

**Independent Test**: `core.r6_album_sequence`.

**Acceptance Scenarios**:

1. **Given** a constructed album of 5 songs whose keys allow exactly one order in which every step is a dominant
   relation (as declared at every position), **When** the sequencer runs, **Then** it returns that order with 0
   relation violations.
2. **Given** a constructed album whose only order meeting every tempo band is known, **When** the sequencer runs,
   **Then** it returns that order.
3. **Given** a constructed album where two orders meet every relation and differ in the seam objective, **When** the
   sequencer runs, **Then** it returns the order with the better seam objective.
4. **Given** orders that tie on violations and seam objective, **When** the sequencer runs, **Then** it returns the one
   earliest in input order (lexicographic on track positions), deterministically.
5. **Given** an order profile (`classic-v1`, `rise-v1`, `arch-v1`) and an album whose profile-best order is known,
   **When** the sequencer runs with that profile and an all-`free` relation plan, **Then** it returns that order; with
   profile `none` the profile has no effect and only relation and seam objectives act.

---

### User Story 2 - Every order has a permutation baseline (Priority: P1)

A reader of "this order is good" sees where the chosen order and the album's current order fall among all orders.

**Why this priority**: an irreproducible percentile means the feature is not done (failure line 2).

**Independent Test**: `core.r6_album_sequence_exact_null`.

**Acceptance Scenarios**:

1. **Given** an album of 6 tracks, **When** the baseline runs, **Then** it enumerates 720 orders exactly (method
   `exhaustive`), reports the objective distribution, and the percentile of the chosen and of the current order.
2. **Given** the same album, **When** the baseline runs twice, **Then** the percentiles and the distribution are
   identical.
3. **Given** an album of 9 tracks, **When** the baseline runs, **Then** it samples 100,000 orders with seed 20261203
   (method `sampled`, seed reported) and the result is identical on rerun.
4. **Given** an album of 0 or 1 tracks, **When** the baseline runs, **Then** it reports 1 or 0 orders with the percentile
   null and the statement that there is nothing to order.

---

### User Story 3 - Sequencing from the studio CLI (Priority: P1)

A person or agent runs `midigenesis_ws studio album sequence --project P [--order-profile ID|none] --json`.

**Why this priority**: every experiment action runs through the studio CLI.

**Independent Test**: `cli.r6_album_sequence`.

**Acceptance Scenarios**:

1. **Given** a project whose album has song versions and a relation plan, **When** the command runs, **Then** it exits
   0 with outcome `sequenced`, the chosen order, its objective, the current order's objective, both percentiles, the
   method and the feature curves; the album itself is not changed.
2. **Given** an album with fewer than two tracks with a song version, **When** the command runs, **Then** it exits 0
   with outcome `nothing_to_order`.
3. **Given** a project without an album, **When** the command runs, **Then** it fails with `ws.album.none` (exit 7); an
   unknown profile fails with `ws.album.order_profile` (exit 5); an unknown `--album` token fails with `ws.album.token`
   (exit 2).
4. **Given** the same project, **When** the command runs twice, **Then** the outputs are byte-identical.

### Edge Cases

- Album tracks without a song version cannot be measured; they are excluded from the order and listed as
  `not_measured`.
- An album without a relation plan, or whose plan does not have one step per adjacent pair of measured tracks, uses
  the all-`free` default (measure only; `plan_source: default` and the reason in the report): no relation or seam
  objective acts, so only the profile (if any) orders the tracks and every other order ties.
- A seam metric whose value is unknown (reason given by MG-759) contributes no violation and no seam distance.
- Orders are permutations of the measured tracks; the current order is the album order restricted to them.

## Clarifications

### Session 2026-12-06

- Q: How does this feature relate to the arc check and order profiles of R6-056? → A: R6-056 owns the order profiles
  and the shuffle baseline for the arc check; this feature adds relation and seam objectives, the exact enumeration and
  multi-feature curves, and calls R6-056 profiles.
- Q: How are ties between orders broken? → A: Lexicographic on violations, then seam objective, then input order;
  deterministic.
- Q: What happens for large albums? → A: Above 8 tracks a seeded sample (seed 20261203) is used and labelled as
  sampled.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound
  connections, 0 USD.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: For an order of the measured tracks, the objective MUST be the triple (violations, seam distance, input
  rank) compared lexicographically, smaller is better: violations = the number of steps whose declared key or tempo
  relation fails on the realised notes (MG-759 measurement) plus the number of seam metrics outside their declared band
  plus, when a profile is chosen, the profile's violation count (MG-695 order-profile score); seam distance = the sum
  over seams of how far each banded seam metric lies outside its band, in band widths (0 inside); input rank = the
  order's rank in lexicographic order of input positions.
- **FR-002**: The sequencer MUST return the order with the smallest objective among all orders (exact for up to 8
  tracks) or among the sampled orders plus the current order (above 8 tracks), with its objective parts.
- **FR-003**: The baseline MUST report, for the chosen and the current order, the percentile among all orders, computed
  as 100 x (orders with a worse objective + half of the other orders with an equal violations-and-seam value) / orders,
  with the distribution of violation counts; exact enumeration for up to 8 tracks (method `exhaustive`), 100,000
  seeded orders above (method `sampled`, seed 20261203 unless the caller gives `--seed`).
- **FR-004**: With profile `none` (the default) the profile term MUST be 0 for every order; profiles come only from
  the frozen order-profile catalogue (MG-702/MG-695).
- **FR-005**: The report MUST give the feature curves along the chosen order: per position the track id, energy (planned
  album energy), tempo (realised bpm at the start), density (notes per bar) and register (mean pitch of pitched notes),
  each from existing measurements.
- **FR-006**: `midigenesis_ws studio album sequence` MUST expose the sequencer (`--order-profile ID|none`, `--album TOKEN`,
  `--seed N`) with outcomes `sequenced` and `nothing_to_order`, side effect `read` (it proposes an order and never
  changes the album), the studio envelope, a closed parameter schema and a command-catalogue entry; error codes
  `ws.album.none` (7), `ws.album.token` (2), `ws.album.order_profile` and the other `ws.album.*` (5); refused by the
  Qt-free host like every album command.
- **FR-007**: Output MUST be byte-identical on rerun with the same inputs and seed.
- **FR-008**: Offline only: no provider, no network, no process launch; the command writes nothing; no credentials,
  personal data or local paths in the report. The analysis stays in the Qt-free core.
- **FR-009**: Percentiles and objectives MUST be described as positions among the album's own orders, never as a
  quality judgement of the music.
- **FR-010**: Evidence: the named tests' logs under `.autonomy/evidence/MG-765/`; test line `ctest --preset
  windows-msvc-release -R "^(core\.r6_album_sequence|core\.r6_album_sequence_exact_null|cli\.r6_album_sequence)"`.

### Key Entities

- **Order objective**: violations (relation, seam, profile parts), seam distance, input rank.
- **Sequence result**: chosen order, current order, their objectives, method, orders, seed, distribution,
  percentiles, curves, not measured tracks.
- **Curve point**: position, track id, energy, tempo, density, register.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On every constructed album with a known best order (key, tempo, seam, profile cases) the chosen order
  equals the known order (5 of 5 cases).
- **SC-002**: For 6 tracks the baseline counts exactly 720 orders, and two runs give identical percentiles (0
  differing bytes).
- **SC-003**: For 9 tracks the sampled baseline reports 100,000 orders and seed 20261203, identical on rerun.
- **SC-004**: With profile `none`, changing the album's planned energies changes neither the chosen order nor any
  objective.
- **SC-005**: An 8-track album is sequenced (exhaustive) in under 30 s on the Release build.

## Assumptions

- The relation plan, its pair measurements and seam measurements are those of MG-759 (positional steps); the sequencer
  applies the step relation declared at each position to whichever tracks occupy that step in a candidate order.
- Pair and seam measurements depend only on the two songs, so they are measured once per ordered pair of tracks.
- Order profiles and their scores are those of MG-695 (catalogue frozen in MG-702).
- Offline only, zero outbound connections, 0 USD.
