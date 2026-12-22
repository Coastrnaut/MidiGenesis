# Feature Specification: Percussion fill intent marked apart from playability; candidate ranking asserted (MG-2373)

**Feature Branch**: `feat/r7-g136-roles`
**Created**: 2026-12-22
**Status**: Draft
**Extends**: MG-209 Percussion specialist (passed). Ledger AC-1: "mark fill intent apart playability filter @
cli-diagnose-output" (test `backlog.r8_100.ac01`); AC-2: "Ranking beyond genre-match first (density fit, fill) is not
asserted" (test `backlog.r8_100.ac02`).

## Input terms

- **Fill**: the last bar of a section on a drum track that either has a tom hit or has at least 1.5 times the mean hits
  per bar of the section's other bars (the passed MG-209 rule).
- **Fill intent**: a fill reported as something the drummer meant to play: track, bar, section, the reason (`toms` or
  `density`), the hits in the bar and the mean of the other bars.
- **Playability finding**: an MG-209 finding (`perc.channel`, `perc.unmapped_key`, `perc.timing`, `perc.duplicate`,
  `perc.limbs`, `perc.hihat`) that says a drummer could not play or a GM device would not sound the part.
- **In the fill**: a playability finding whose bar is a fill bar of its track.
- **Density fit**: `1 - |mean hits per bar - target| / max(target, 1)`, clamped to 0..1, where the target is the middle of
  the requested range (or its one bound, or the current part's mean when no range is given); 1 when the target is 0.
- **Candidate score**: `0.4 x genre match + 0.3 x density fit + 0.3 x fill`, rounded to 4 decimals.

## Clarifications

### Session 2026-12-22

Autonomous run: documented reversible defaults under the owner's standing instruction, not owner approvals.

- Q: How is the command-line option proven, given the fill content needs hand-placed notes? → A: The exact fill intents and in-fill marks are proven on the core review with hand-placed notes; the command-line test runs `analyze --drums` on an MGL song with a generated drum track and checks that `drumReview` holds the marked review document of that song (drum tracks, `fill_intents`, `in_fill` on every finding), and that the output without `--drums` has no `drumReview` and is otherwise identical.
- Q: Is the genre weight asserted by a fixed claim that genre match beats everything else? → A: No. A genre match adds 0.4 and density fit plus fill can add up to 0.6, so no fixed dominance holds; the check asserts the exact score of every candidate against the oracle and the order, which covers the genre weight.
- Q: With the mark off, are the in-fill marks present as false? → A: No. With the mark off the document has neither `fill_intents` nor `in_fill`; with the mark on every finding carries `in_fill` (true or false) and the document carries `fill_intents` (possibly empty).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See the intended fills apart from the problems (Priority: P1)

A musician diagnoses a song from the command line. Next to the drum playability problems, the report lists the fills
at section ends as intended fills, each with its reason. A fill never shows up as a problem, and a problem that happens
to be inside a fill bar says so, so the musician knows it is part of the fill they meant.

**Why this priority**: AC-1.

**Independent Test**: a drum song with a tom fill at the end of section A, a density fill at the end of section B, and an
unplayable chord (five hands) inside the B fill bar.

**Acceptance Scenarios**:

1. **Given** the song, **When** the review runs with fill intents marked, **Then** it lists two fill intents (A last bar,
   reason `toms`; B last bar, reason `density`, with the hit counts) and the playability findings exactly as without the
   mark.
2. **Given** the five-hand chord in the B fill bar, **When** marked, **Then** its finding is marked in the fill; a finding
   outside any fill bar is not.
3. **Given** the same song, **When** the review runs without the mark, **Then** the review and its document are
   byte-identical to the MG-209 output (no fill-intent list, no in-fill marks).
4. **Given** a song whose only notable bars are fills, **When** marked, **Then** the review is still playable.
5. **Given** the command-line diagnosis with the drums option, **When** run on the song, **Then** its output contains the
   drum review with the fill intents and in-fill marks; without the option the output is byte-identical to before.

---

### User Story 2 - The candidate ranking is what the specialist claims (Priority: P1)

When the specialist proposes drum parts, they are ordered by the score the rationale implies: genre match counts most,
then density fit and the requested fill. A test now proves the order and the score of every candidate with an
independent calculation.

**Why this priority**: AC-2.

**Independent Test**: proposals for a section with and without a genre and with a density range; each candidate's score
recomputed from its own hits by an independent oracle.

**Acceptance Scenarios**:

1. **Given** a proposal, **When** candidates are returned, **Then** each score equals the oracle's score from the
   candidate's genre match, mean hits per bar and fill, and candidates are in descending score order, equal scores in
   attempt order.
2. **Given** a genre with its own drum strategy, **When** proposing, **Then** exactly the candidates of that strategy are
   marked as genre matches and carry the 0.4 weight in their oracle score.
3. **Given** planted rankings (reversed order, fill weight dropped, density fit ignored), **When** the oracle judges
   them, **Then** each is refused with its reason.

---

### Edge Cases

- A section of one bar: never a density fill (needs other bars); a tom hit still makes it a fill.
- A section whose other bars are empty: no density fill.
- A drum track with no hits: no fill intent, no finding.
- No drum track: the review error `orch.perc.no_drums` is unchanged; the command-line drum review carries that error.
- Several drum tracks: fill intents are listed per track, ordered by bar then track.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The percussion review MUST offer an opt-in mark of fill intents; off by default.
- **FR-002**: With the mark, the review MUST list every fill as a fill intent with track, bar, section label, reason
  (`toms` when the last bar has a tom hit, else `density`), hits in the bar and the mean hits of the section's other bars
  (2 decimals), ordered by bar then track.
- **FR-003**: Fill intents MUST NOT be playability findings and MUST NOT change `playable`, the findings or the summary.
- **FR-004**: With the mark, every playability finding whose bar is a fill bar of its track MUST be marked in the fill;
  others are marked not in the fill.
- **FR-005**: Without the mark, the review, its document and every role report that uses it MUST be byte-identical to
  MG-209.
- **FR-006**: The command-line `analyze` command MUST accept `--drums`, which adds a `drumReview` object holding the marked
  review document; without `--drums` the output is unchanged.
- **FR-007**: A check MUST prove each candidate's score equals the oracle's score and the order is descending with ties
  in attempt order, and MUST refuse three planted rankings (reversed order, fill weight dropped, density fit ignored).
- **FR-008**: The ranking, its weights and every existing candidate output MUST stay unchanged.
- **FR-009**: No provider call, no metric, no shell, network or file tool; stored projects replay unchanged.

### Key Entities

- **Fill intent**: track, bar, section, reason, hits, mean of other bars.
- **Marked finding**: an MG-209 finding plus the in-fill mark.

## Success Criteria *(mandatory)*

- **SC-001**: On the fixture, 2 of 2 fills are listed with the right reasons, and 1 of 1 finding in a fill bar is marked.
- **SC-002**: Unmarked review documents are byte-identical to the MG-209 output on the fixture (100%).
- **SC-003**: Every returned candidate (at least 3 across the requests) matches the oracle score and order; 3 of 3 planted
  rankings are refused.
- **SC-004**: The MG-209 tests pass unchanged.

## Assumptions

- The fill rule is the passed MG-209 rule; this feature only reports it.
- The command-line option is the diagnosis surface named by the ledger ("cli-diagnose-output"); the studio window is out
  of scope (slot 8).
