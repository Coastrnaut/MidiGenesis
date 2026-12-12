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

## Clarifications

### Session 2026-12-12

Autonomous run: each answer is the recommended reversible default (no blocking questions, owner rule 2026-12-04),
recorded as a lead-reviewable decision.

- Q: Should common stepwise runs (a plain scale fragment shared by two songs) count as undeclared links? → A: Yes; every shared six-note figure counts and is listed with its intervals, so the reader judges it; only runs of six repeated notes are skipped (FR-002). A filter of "common" figures would need a corpus baseline this check does not have.
- Q: Does a figure that only partly overlaps a declared motif (shares some intervals but neither contains the other) count as declared? → A: No; only the two containment rules of FR-003 make a figure declared, so a near-copy of a motif stays visible as undeclared.
- Q: How is a linked pair named, and is it listed once? → A: Once per unordered pair, the earlier song in album order first (FR-004).
- Q: How large may the measured album be? → A: Any album the album store accepts; the measurement is one pass over the notes plus a sorted figure table, with no per-pair search, and its counts are exact (no sampling) (SC-005).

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
- Drum parts (drum role or the percussion channel) are never searched.
- Rests do not break a figure: the search line is the sequence of onsets, so a figure may span a rest, as in the
  declared motif search.
- A run of six repeated notes (every interval 0) is not a figure: it would link any two songs with a held pedal.
- A figure that appears several times in one song but in no other song is not a link.
- The same figure found at different transpositions counts once; it is compared by its intervals.
- A declared motif shorter than three notes cannot be searched; it is reported as too short and cannot hide a figure.
- An album with many shared figures lists at most 8 example figures; the counts always cover all of them.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The album link measurement MUST search every produced song of the album, on one melodic line per
  non-drum part (the highest note at each onset, in time order), the same lines the MG-695 motif search reads.
- **FR-002**: A figure MUST be six consecutive notes of one such line, compared by its five pitch intervals only
  (transposition and rhythm ignored); a figure whose five intervals are all 0 MUST be skipped. Every other shared
  figure counts, stepwise runs included (no "common figure" filter).
- **FR-003**: A figure MUST count as declared when it is part of a declared bible motif in any of its four forms
  (prime, inversion, retrograde, retrograde inversion): the form's interval sequence contains the figure's five
  intervals as a contiguous run, or the figure contains the whole interval sequence of the form (motifs of three to
  six notes). A figure that only partly overlaps a declared form is undeclared.
- **FR-004**: A link MUST be a figure found in at least two different songs. The measurement MUST report the number
  of declared links (declared searchable motifs found in at least two songs, as the MG-695 recurrence reads them),
  the number of undeclared links (distinct undeclared figures found in at least two songs), and the linked song pairs
  (pairs sharing at least one undeclared figure; each unordered pair once, the earlier song in album order first,
  pairs in album order).
- **FR-005**: Each listed undeclared figure MUST give its five intervals and the songs it occurs in; at most 8 are
  listed (most songs first, then by intervals), and the counts MUST cover every figure.
- **FR-006**: When fewer than two songs have a song version, the measurement MUST report "not_applicable" with the
  reason; otherwise "measured". Songs without a version MUST be listed as not measured.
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

- **Figure**: five consecutive pitch intervals taken from one melodic line of one song.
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
- **SC-005**: The counts are exact for any album the album store accepts (no sampling or per-pair cap); only the
  example list is capped at 8.

## Assumptions

- The figure length of six notes (five intervals) follows the MG-743 interval representation the MG-695 duplication
  screen uses (n 6), so "figure" means the same span across the album checks.
- "Signature results" are the MG-695 harmonic-signature results; `studio album check` today shows the order and
  palette results, so the links go beside those, and the signature is reported where MG-695 reports it.
- The tests in this lane are written and compiled but not run, by the owner's 2026-12-12 direction; they are reported
  as "written, not run" until the final test run.
- The CLI wiring (the `links` section of `studio album check`, its catalog schema, and the CLI test
  `cli.studio.album_check_undeclared_links`) is outside this lane and is requested from the CLI lane; this lane
  delivers the measurement and its core test.

## Dependencies

- MG-695 album checks (motif search lines, declared motif forms) in `src/composer/album_metrics.cpp`.
- CLI lane: add the `links` section to `cmdAlbumCheck` and its catalog output schema, and the CLI test.
- Test-audit and dispositions rows for the new core test are regenerated by the lead.
