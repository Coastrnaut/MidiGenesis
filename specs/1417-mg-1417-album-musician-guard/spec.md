# Feature Specification: Undeclared cross-track links in the album check

**Feature Branch**: `platform/macos-arm64` (macOS music lane; spec folder `specs/1417-mg-1417-album-musician-guard`)

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-1417 (album, musician: guard; source CAP-0114, source unit R-IDEA-31033; nearest MG-695, MG-768, MG-049,
MG-703, MG-792). AC-1: `studio album check` measures cross-track figures that are not declared in the album bible and
reports their count beside the palette and signature results, so an album whose songs share an undeclared figure does
not read zero links. Test `cli.studio.album_check_undeclared_links` [fail: the check reports palette ok but the link
count is always 0 because only declared motifs are measured]. Lane rules (lead, 2026-12-12 15:15 EST): code only in
src/generators, src/arrange, src/composer, src/theory and their tests; work in src/cli, tests/cli, shared CMake lists
or catalogs is written as a request under "Needs from other lanes" in docs/lab/macos.md. Tests are written and
compiled, never run, and are reported as "written, not run".

**Amendment 2026-12-12 18:10 EST (lead decision of 17:58, reversible)**: MG-1234 (`studio album links`,
`mg::analysis::albumLinks`) already measures six-note figures shared between songs with declared motifs held out. Two
link counts for one album would confuse people, so MG-1234's calculation is the one measure: MG-1417 takes its
figures and their places from MG-1234 and adds what MG-1234 does not report, the undeclared figures listed with their
songs and the linked song pairs, beside the declared-motif recurrence. The first version (own interval-only figures,
code commit def96c9cb) is replaced. FR-001..FR-006, the edge cases, the clarifications and the key entities below are
rewritten for it.

## Clarifications

### Session 2026-12-12

Autonomous run: each answer is the recommended reversible default (no blocking questions, owner rule 2026-12-04),
recorded as a lead-reviewable decision.

- Q: Should common stepwise runs (a plain scale fragment shared by two songs) count as undeclared links? → A: Yes; every shared figure MG-1234 finds counts and is listed with its steps, so the reader judges it (FR-002). A filter of "common" figures would need a corpus baseline this check does not have.
- Q: Does a figure that only partly overlaps a declared motif (shares some steps but neither contains the other) count as declared? → A: No; MG-1234 holds out only figures inside a declared motif or holding a whole one, so a near-copy of a motif stays visible as undeclared (FR-003).
- Q: How is a linked pair named, and is it listed once? → A: Once per unordered pair, the earlier song in album order first (FR-004).
- Q: How large may the measured album be? → A: Any album the album store accepts. The undeclared count is exact (MG-1234's link count). MG-1234 gives places for at most 100 figures, so the pairs are read from those, and the report says when they may be incomplete (SC-005).
- Q (amendment): Which figure definition is used? → A: MG-1234's: six notes of one voice line, four steps of interval and timing class, unchanged by transposition and tempo; declared motifs of four or more notes held out in their prime form (lead decision 2026-12-12 17:58).

## User Scenarios & Testing *(mandatory)*

The users are a musician (or an AI agent acting for one) checking a finished album with `studio album check`, and the
reviewer reading that report.

### User Story 1 - See links the bible does not declare (Priority: P1)

A musician has an album whose bible declares one motif. Two of its songs also share a melodic figure that nobody
declared. Today the album check measures only declared motifs, so the report reads as if the songs had no other link.
The musician wants the check to count the shared undeclared figures and show them beside the palette and signature
results, so a link the bible does not name is visible and can be declared, kept or removed on purpose.

**Why this priority**: it is the whole feature (AC-1); without it the link count is 0 for any undeclared figure.

**Independent Test**: a constructed three-song album where songs 1 and 2 share a six-note figure (at different
transpositions) that is not in the bible, and song 3 shares nothing; the link measurement is run on it.

**Acceptance Scenarios**:

1. **Given** the constructed album above, **When** the album links are measured, **Then** the undeclared link count
   is at least 1, the shared figure is listed with songs 1 and 2, and the pair (song 1, song 2) is listed as linked
   (AC-1 pass).
2. **Given** the same album with the figure declared as a bible motif, **When** the links are measured, **Then** that
   figure is counted as a declared link and not as an undeclared one (no double count).
3. **Given** an album whose songs share no six-note figure, **When** the links are measured, **Then** the undeclared
   link count is 0 and no pair is listed.
4. **Given** the planted failure of AC-1 (a measurement that only searches declared motifs), **When** it is run on
   the album of scenario 1, **Then** it reports 0 undeclared links, which the test rejects.

---

### User Story 2 - Read the count without changing the check's verdict (Priority: P2)

The reviewer wants the new count to be information next to the existing results: the album check outcome, the palette
result, the signature result and the order result stay exactly as before for every album, so earlier reports and
recorded album runs keep their meaning.

**Why this priority**: the link count is a descriptor, not a guard; a shared figure can be intended.

**Independent Test**: the existing MG-695 palette, signature and order results are recomputed for the constructed
albums with the link measurement present, and compared with the results without it.

**Acceptance Scenarios**:

1. **Given** any album, **When** the album check runs, **Then** its outcome, palette, signature and order results are
   byte-identical to the results without this feature, and the links are reported in a separate section.
2. **Given** an album with fewer than two songs that have a song version, **When** the links are measured, **Then**
   the section says it is not applicable and gives the reason.

### Edge Cases

- A song with no song version (nothing produced) is not searched and is listed as not measured.
- Drum parts (drum or percussion role) are never read, as in MG-1234.
- A run of repeated notes is a figure like any other (MG-1234 has no exception); two songs that both hold a pedal
  in the same rhythm share it, and the listed steps (interval 0) show the reader why.
- A figure that appears several times in one song but in no other song is not a link.
- The same figure found at different transpositions or tempos counts once.
- A declared motif shorter than four notes cannot be held out (MG-1234); it is reported as too short and cannot hide
  a figure. A declared motif's inversion or retrograde is not held out by MG-1234, so a song using only that form
  shows it as undeclared.
- An album with many shared figures lists at most 8 figures; the undeclared count always covers all of them. When
  more than 100 figures are shared, the pairs are read from the 100 MG-1234 lists and are marked possibly incomplete.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The undeclared figures and their places MUST come from the MG-1234 album link measurement on the album's
  produced songs, with the bible's motifs as the declared motifs (each motif's notes at the songs' ticks per quarter).
- **FR-002**: A figure is MG-1234's: six notes of one voice line of a non-drum part, described by four steps of interval
  and timing class. MG-1417 MUST NOT add or remove figures; every shared figure MG-1234 reports counts.
- **FR-003**: A figure is declared when MG-1234 holds it out (inside a declared motif of four or more notes, or holding
  a whole one); every other shared figure is undeclared.
- **FR-004**: The measurement MUST report the number of declared links (declared searchable motifs found in at least
  two songs, as the MG-630 recurrence reads them), the number of undeclared links (MG-1234's link count: different
  undeclared figures found in two or more songs), and the linked song pairs (pairs sharing at least one listed
  undeclared figure; each unordered pair once, the earlier song in album order first, pairs in album order), with
  `pairs_complete` false when MG-1234 lists fewer figures than it counts.
- **FR-005**: Each listed undeclared figure MUST give its steps (interval, timing class) and the songs it occurs in, in
  MG-1234's order (most songs first, then by steps); at most 8 are listed.
- **FR-006**: When MG-1234 measures nothing (fewer than two songs with a figure to compare), the measurement MUST
  report "not_applicable" with MG-1234's reason; otherwise "measured". Songs without a song version MUST be listed as
  not measured.
- **FR-007**: The link measurement MUST be a descriptor: it MUST NOT change the album check outcome, the palette,
  signature or order results, or the pass/fail items an autonomous album run scores.
- **FR-008**: `studio album check` MUST report the links in a `links` section beside `palette` and `order`
  (wiring in src/cli: requested from the CLI lane, see Dependencies).
- **FR-009**: The measurement MUST be deterministic (same album, same report bytes) and use only the song notes and
  the bible: no provider, network or Qt dependency.
- **FR-010**: The measurement MUST refuse, with the album error codes the album checks already use, when song versions
  are not given for every album track (`ws.album.metrics`) or a declared motif does not resolve to notes
  (`ws.album.bible`); it MUST NOT report partial counts in either case.

### Key Entities

- **Figure**: MG-1234's six-note unit of one voice line, four steps of interval and timing class.
- **Album links report**: status, declared link count, undeclared link count, linked pairs, example figures, songs
  not measured.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the constructed album with one shared undeclared figure, the undeclared link count is at least 1 and
  the pair of the two sharing songs is listed (100% of runs; the measurement is deterministic).
- **SC-002**: On an album with no shared figure, the undeclared link count is 0 and no pair is listed.
- **SC-003**: A declared figure is never counted as undeclared (0 double counts on the declared-motif fixture).
- **SC-004**: For every fixture album, the album check outcome and its palette, signature and order results are
  identical with and without the link measurement.
- **SC-005**: The undeclared count is exact for any album the album store accepts; the listed figures are capped at 8,
  and the pairs are complete whenever 100 or fewer figures are shared (otherwise flagged incomplete).

## Assumptions

- The figure definition and the hold-out rule are MG-1234's (lead decision 2026-12-12 17:58), so `studio album links`
  and `studio album check` count the same undeclared links.
- "Signature results" are the MG-695 harmonic-signature results; `studio album check` today shows the order and
  palette results, so the links go beside those, and the signature is reported where MG-695 reports it.
- The tests in this lane are written and compiled but not run, by the owner's 2026-12-12 direction; they are reported
  as "written, not run" until the final test run.
- The CLI wiring (the `links` section of `studio album check`, its catalog schema, and the CLI test
  `cli.studio.album_check_undeclared_links`) is outside this lane and is requested from the CLI lane; this lane
  delivers the measurement and its core test.

## Dependencies

- MG-1234 album link measurement (`include/midigenesis/analysis/album_links.h`), called, not changed.
- MG-630 motif recurrence (`findMotif`) in `src/composer/album_metrics.cpp` for the declared count.
- CLI lane: add the `links` section to `cmdAlbumCheck` and its catalog output schema, and the CLI test.
- Test-audit and dispositions rows for the new core test are regenerated by the lead.
