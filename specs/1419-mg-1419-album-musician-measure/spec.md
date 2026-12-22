# Feature Specification: Located album findings and order ties

**Feature Branch**: `feat/r7-g146-album` (spec folder `specs/1419-mg-1419-album-musician-measure`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-1419 (album, musician: measure; source CAP-0116; nearest MG-063, MG-106, MG-712, MG-759, MG-768).
AC-1: Draft AC1-AC3 (cross-track motif links above chance) are the same ask as CAP-0113 AC1 and are merged there; the
bible-motif part is met by MG-703. AC-2: Each album finding names the track, the seam, and the motif occurrence or
palette rule it is about, and a reprise is left to the author (reported as a reprise, not as a duplicate). Test
`cli.studio.album_finding_located` [fail: A finding gives only an album-level count, or a reprise is flagged as a
near-duplicate.] AC-3: Under each order profile all orders are ranked, and two identical tracks swapped give an exact
tie that is reported as a tie. Test `cli.studio.album_arc_identical_tie` [fail: Swapping identical tracks changes the
rank because of input order.]

## Clarifications

### Session 2026-12-22

Autonomous run: each answer is the recommended reversible default (owner rule 2026-12-04), recorded as a lead-reviewable
decision.

- Q: In what order are the findings listed? → A: By track position in album order, then kind (palette, reprise,
  near_duplicate), then bar, then part name; the order never depends on anything but the album and its songs.
- Q: Which track does a near-duplicate finding belong to? → A: The later track of the flagged pair in album order; the
  finding names both tracks and both spans, and its seam is the seam of that later track.
- Q: How is a seam written? → A: As the two adjacent track ids and the 1-based join position (join k is between
  positions k and k+1); a one-track album gives seam null with the note "no seam (one track)".
- Q: How are rank and ties counted when the orders are sampled (more than 8 tracks)? → A: Over the compared orders
  only: rank = 1 + compared orders with a strictly lower score; tie count = compared orders with the same score, minus
  one for the album order itself when the comparison is exhaustive (the album order is always one of them); the report
  names the method, so a sampled rank is never read as exhaustive.
- Q: Are the rank and tie fields always present on a scored arc report or only behind an option? → A: Only with the new
  option `--rank` (revised during implement: the MG-702 goldens and MG-2673's "without the flag equals the MG-702
  golden" check require the default output to stay byte-identical); the no-profile report and stored captures are
  unchanged.

## User Scenarios & Testing *(mandatory)*

The user is a musician who assembles an album from songs in one workspace and wants to know, track by track, what the
album checks found and where, without the tool deciding anything for them.

### User Story 1 - Located album findings (Priority: P1)

The musician asks for the album's findings and gets a list in which every entry says which track it is about, which
seam (join between two adjacent tracks) it sits at, and what it is about: a bible-motif occurrence (part, voice, bar,
form, type, transposition) or a palette rule (part, program, the palette the bible declares). A bible motif that comes
back in a later track is reported as a reprise and left to the author; it is never reported as a near-duplicate.

**Why this priority**: it is AC-2, the core of the feature.

**Independent Test**: a three-track album whose bible declares a motif that track 1 states and track 3 restates, and
whose track 2 has one part outside the palette; the findings list a reprise in track 3 and a palette finding in track 2,
each with its seam, and no near-duplicate finding.

**Acceptance Scenarios**:

1. **Given** an album whose third track restates a bible motif first heard in track 1, **When** the musician lists the
   findings, **Then** there is a reprise finding for each whole use in track 3, naming the seam from track 2 into track 3, the part,
   voice, bar, form, type and transposition of the occurrence, and the statement that it is left to the author.
2. **Given** the same album, **When** the findings are listed, **Then** no near-duplicate finding names the pair of
   track 1 and track 3 because of the restated motif.
3. **Given** a track with a pitched part whose program is not in the bible palette, **When** the findings are listed,
   **Then** one palette finding names that track, its seam, the part, the program and the palette rule.
4. **Given** two tracks that share the same material without declaring it as a bible motif, **When** the findings are
   listed, **Then** a near-duplicate finding names the later track, its seam and the matching spans of both tracks.
5. **Given** any album, **When** the findings are listed, **Then** the album, its order and every song are unchanged.

---

### User Story 2 - Ranked orders and exact ties (Priority: P2)

The musician scores the album order under an order profile and sees the album order's rank among all compared orders.
When two tracks are identical in everything the profile reads, swapping them gives the same score, the same rank, and
the report says the album order is tied with the other orders that reach the same score.

**Why this priority**: it is AC-3; it makes the existing arc report readable as a ranking.

**Independent Test**: an album with two identical tracks, scored under each of the three order profiles; the album
order and the order with the two identical tracks swapped give the same rank, percentile and tie count, and the tie is
stated.

**Acceptance Scenarios**:

1. **Given** an album and an order profile, **When** the arc is scored, **Then** the report gives the album order's
   rank (1 + the number of orders with a strictly better score) among all compared orders and the number of other
   orders with exactly the same score.
2. **Given** two identical tracks, **When** the album is re-ordered by swapping them and scored again under the same
   profile, **Then** rank, percentile, tie count and score are equal, and the report states a tie with at least that
   swapped order.
3. **Given** each of the three order profiles, **When** the arc is scored, **Then** every order of the tracks is
   compared (exhaustive up to the existing track limit) and ranked.

### Edge Cases

- A one-track album has no seam: each finding says "no seam (one track)" instead of naming one.
- The first track has no seam into it: its findings name the seam to the next track.
- A track without a song version is listed as not measured, never as clear.
- A bible without motifs gives no reprise findings and says so; a bible without a palette gives no palette findings.
- A motif occurrence of type "fragmented" is not a whole use and gives no reprise finding.
- A motif heard first in a later track (not track 1) gives reprises only in tracks after its first track.
- Without an order profile nothing is ranked (the existing "no profile chosen" outcome, unchanged).
- When no order other than the album order exists (one track), the tie count is 0 and the rank is 1.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A new read-only command `studio album findings` MUST list the located findings of the workspace album
  (head, or a revision chosen by album token) as one report (schema `mg.album.findings/1`).
- **FR-002**: Every finding MUST name its kind (`palette`, `reprise` or `near_duplicate`), its track id and position,
  and its seam: the join into the track from the previous track in album order, or for the first track the join to the
  next; a one-track album states that there is no seam.
- **FR-003**: A palette finding MUST name the part, its program and the palette rule (the bible field and its programs),
  from the existing album palette check; it adds no rule of its own.
- **FR-004**: A reprise finding MUST be raised for each whole use (type not fragmented) of a bible motif in a track after
  the first track in album order where that motif has a whole use, naming the motif, part, voice, bar, form, type and
  transposition in semitones, and the first track; it MUST state that it is left to the author.
- **FR-005**: A near-duplicate finding MUST come only from the existing album near-duplicate guard after bible-motif uses
  are masked, naming both tracks and their matching spans; a restated bible motif MUST therefore never produce a
  near-duplicate finding.
- **FR-006**: The report MUST give counts per kind beside the list, never instead of it, and list the tracks not
  measured. Findings are listed by track position, then kind (palette, reprise, near_duplicate), then bar, then part.
- **FR-006a**: A near-duplicate finding belongs to the later track of the flagged pair; a seam is written as the two
  adjacent track ids and the 1-based join position; a one-track album gives seam null with the note "no seam (one track)".
- **FR-007**: `studio album arc --rank` MUST add to a scored report the album order's rank (competition ranking: 1 + orders with
  a strictly lower score) and the tie count (compared orders with exactly the album order's score, the album order
  itself excluded when the comparison is exhaustive; over the sampled orders otherwise, with the method named), with a statement naming the tie when the tie count is above 0; rank and tie count depend only on
  scores, never on input order.
- **FR-008**: Without `--rank` the output of `studio album arc` MUST be byte-identical to before; with it, all existing
  fields and outcomes keep their values; the no-profile report is unchanged.
- **FR-009**: Both commands MUST be advisory: they change no album, order, song or workspace state.
- **FR-010**: The output MUST be deterministic: the same workspace gives the same bytes.
- **FR-011**: No provider call, no network, no spending; no metric registry row is added (owner decision 325).
- **FR-012**: AC-1 is met elsewhere: cross-track link figures belong to CAP-0113 AC1 (MG-1413/MG-1234) and the
  bible-motif part to MG-703; this feature adds no link measure.
- **FR-013**: The tests MUST reject planted faults matching the ledger fail conditions: (a) a copy of the findings
  report where one finding keeps only a count (no track or seam); (b) a copy where the reprise is relabelled
  near_duplicate; (c) a rank computed from the enumeration position (input order) instead of the score, which differs
  between the album order and its identical-track swap. The tests also show the guard is live: the same material,
  not declared as a bible motif, gives a near-duplicate finding.

### Key Entities

- **Album finding**: kind, track (id, position), seam (from, to, or none with a reason), and a subject: a motif
  occurrence, a palette rule with the offending part, or a near-duplicate pair with spans.
- **Seam**: the join between two adjacent tracks in album order, named by the two track ids and the position of the
  join.
- **Arc rank**: the album order's competition rank and tie count among all compared orders under one profile.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the planted three-track album, 100% of findings name a track, a seam and their subject; the restated
  motif gives reprise findings only in track 3 (one per whole use the motif map
  reports there) and zero near-duplicate findings.
- **SC-002**: A planted undeclared copy is reported as a near-duplicate finding with both spans; a planted off-palette
  part is reported once with its part and program.
- **SC-003**: For each of the three order profiles, swapping two identical tracks leaves rank, percentile, tie count and
  score exactly equal, and the tie is stated.
- **SC-004**: Running both commands twice gives byte-identical output, and the album revision is the same before and
  after.

## Assumptions

- "Seam" means the join between adjacent tracks in album order, as in the album relations report (MG-759).
- "Identical tracks" means two tracks whose readings (energy, tempo, key, form) are equal, for example the same song
  added twice under two ids.
- Rank uses the existing exhaustive or sampled set of compared orders; no new search is added.
- The findings read the same song versions the other album commands read.
- AC-1 needs no test here (it is met by MG-703 and belongs to CAP-0113 AC1).
