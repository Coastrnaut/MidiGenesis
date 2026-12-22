# Feature Specification: Album motif analysis across transposition and album order

**Feature Branch**: `feat/r7-g146-album` (spec folder `specs/1415-mg-1415-album-musician-create-cap-0113-part-3`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-1415 (album, musician: create, CAP-0113 part 3: album motif analysis). AC-4: A bible motif that is
transposed and re-harmonised in another song is still found when its interval pattern is kept, and the report gives
the link result both for the album order and for a shuffled order of the EP. Test `cli.studio.album_motif_transposed`
[fail: A transposed and re-harmonised motif is missed because matching uses absolute pitches.] Builds on the album motif
map of MG-703 and MG-2674.

## Clarifications

### Session 2026-12-22

Autonomous run: each answer is the recommended reversible default (owner rule 2026-12-04), recorded as a lead-reviewable
decision.

- Q: Where does the link result go in the output? → A: In a new member `order_links` of the result (schema
  `mg.album.motif_order_links/1`) beside `map`; `map` itself is byte-identical with and without the option.
- Q: How is the shuffled order drawn when most draws equal the album order? → A: Seeded Fisher-Yates shuffles of the
  track positions, at most 1,000 draws, the first that differs is used; with one track none can differ, so the
  shuffled part is null with the note "no other order (one track)".
- Q: Which motifs get links? → A: Every bible motif in bible order; a not-searchable motif is listed with its status
  and no pairs.
- Q: What happens with --order-links when the bible declares no motif? → A: The existing `no_motifs` outcome, unchanged,
  with no `order_links` member.
- Q: Which seed names the shuffled order? → A: The command's `--seed` when given, else 20261203; the seed is written in
  the output.

## User Scenarios & Testing *(mandatory)*

The user is a musician who declares a motif in the album bible and brings it back in other songs, in another key and
over other chords, and wants to see where it is found and whether the album order places the songs that carry it next to
each other.

### User Story 1 - A transposed, re-harmonised motif is found (Priority: P1)

The musician restates the bible motif in a later song a fourth higher, over different chords. The motif map still finds
it there, because it matches the motif's interval pattern, not its absolute pitches, and names the transposition.

**Why this priority**: it is the first half of AC-4 and the named fail condition.

**Independent Test**: an EP of three synthetic songs: song 1 states the motif, song 2 does not, song 3 restates it five
semitones higher over other chords; the map reports whole uses in songs 1 and 3, with +5 semitones in song 3.

**Acceptance Scenarios**:

1. **Given** the motif in song 1 and the same interval pattern five semitones higher over other chords in song 3,
   **When** the musician maps the album motifs, **Then** song 3 has whole uses of the motif with transposition +5.
2. **Given** a song 3 variant whose line changes one interval of the motif, **When** the motifs are mapped, **Then**
   that song has no whole use of the motif (the match is on the pattern, not on any notes).
3. **Given** the same songs, **When** the motifs are mapped, **Then** an exact-pitch search of song 3 for the motif's
   pitches finds nothing, so the found uses come from the interval pattern.

---

### User Story 2 - Link result for the album order and a shuffled order (Priority: P2)

With the order-links option, the musician sees, for each bible motif, every adjacent pair of songs in the album order
and whether both carry a whole use of the motif (a link), with the number of links; and the same for one shuffled order
of the same songs, so the album order's links can be compared with an order chosen by chance.

**Why this priority**: it is the second half of AC-4.

**Independent Test**: on the same EP, the report lists the album order with 2 pairs and 0 links (songs 1 and 3 are not
adjacent) and a shuffled order that differs from the album order, with its pairs and links counted from the same per-song
results.

**Acceptance Scenarios**:

1. **Given** the EP in the order 1, 2, 3, **When** order links are asked for, **Then** the album order part lists the
   pairs (1, 2) and (2, 3), none linked, and 0 links.
2. **Given** the same EP, **When** order links are asked for, **Then** the shuffled part lists an order of the same three
   songs that is not the album order, its pairs, which are linked, and the link count, all consistent with the per-song
   results.
3. **Given** the same seed, **When** asked twice, **Then** the shuffled order and the whole output are identical; a
   different seed may give a different shuffled order.
4. **Given** the option is not given, **When** the motifs are mapped, **Then** the output is exactly as before.

### Edge Cases

- One song: no pair and no shuffled order other than the album order; the report says so.
- Two songs: the only other order is the reversed one; it is the shuffled order.
- A song without a song version: not measured, never linked.
- A motif too short to search: not searchable, no links.
- A bible without motifs: the existing "no motifs" outcome, unchanged.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The album motif map MUST find a bible motif's whole uses by its interval pattern in any transposition and
  over any chords, reporting the transposition in semitones (the existing MG-703 detector; this feature proves it).
- **FR-002**: `studio album motif-map` MUST accept the option `--order-links`; with it the result gains `order_links`:
  per searchable bible motif, the album order (track ids), each adjacent pair with linked true or false, and the linked
  count; and the same for one shuffled order.
- **FR-003**: A pair is linked when both of its songs are measured and carry at least one whole use (type not
  fragmented) of the motif.
- **FR-004**: The shuffled order MUST be the first of at most 1,000 seeded Fisher-Yates permutations of the album's
  tracks that differs from the album order (seed from `--seed`, default 20261203), the same for every motif, and named
  with its seed; with one track it is null with the note "no other order (one track)".
- **FR-004a**: The links go in a result member `order_links` (schema `mg.album.motif_order_links/1`), one entry per
  bible motif in bible order; a not-searchable motif has its status and no pairs; with no bible motif the existing
  `no_motifs` outcome is unchanged.
- **FR-005**: Without `--order-links` the output MUST be byte-identical to the output before this feature.
- **FR-006**: The option MUST be advisory and read-only: no album, order or song changes; the shuffled order is never
  applied.
- **FR-007**: Output MUST be deterministic for a given workspace and seed; offline; no provider; no spending; no metric
  registry row (owner decision 325).
- **FR-008**: The test MUST reject the planted faults: an exact-pitch matcher misses the transposed motif; a song whose
  line breaks the interval pattern is not counted as a use.

### Key Entities

- **Order links**: per motif, for one order: the order (track ids), its adjacent pairs with a linked flag, and the
  linked count.
- **Shuffled order**: a seeded random permutation of the same tracks, different from the album order.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the planted EP, the transposed, re-harmonised restatement is found in 100% of its planted places, each
  with +5 semitones.
- **SC-002**: The album order part reports 2 pairs and 0 links; the shuffled part reports an order different from the
  album order whose link count equals the count recomputed from the per-song results.
- **SC-003**: Two runs with the same seed give byte-identical output; output without the option is byte-identical to
  the output of the same command before the feature.
- **SC-004**: Both planted faults are rejected.

## Assumptions

- "EP" means an album of a few songs (three in the test).
- "Link result" means the adjacent-pair links of one order; the cross-track figure links of MG-1234 are a different
  report and stay unchanged.
- "Re-harmonised" means the chords under the restated motif differ from those in the first song; the melody line keeps
  the interval pattern.
