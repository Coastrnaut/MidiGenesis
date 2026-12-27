# Feature Specification: the album's duplicate check shows weak signs as hints (MG-4196)

**Feature Branch**: `fix/album-job-faults` (no branch of its own)

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-4196 (research, repeated). Of 276 pairs of unrelated album songs, the album duplicate check
(`studio album duplicates`, the MG-746 guard) flags 45; 37 of them share no passage, and 36 of those are flagged only by the
up-and-down pattern of the notes (the contour representation). A declared reprise of a bible motif is still flagged in 6
of 15 cases: FOLLOW HARMONY moves some theme notes onto chord tones, the motif detector then finds only pieces of the theme
("fragmented"), and the guard masks every declared use except fragmented ones.

## Clarifications

### Session 2026-12-22

- Q: Does the stored verdict change? → A: no (lead ruling 2026-12-22: E31 is a registered study and the fault locator and
  old records read `verdict`). `verdict` stays exactly as stored today (`flagged` with any flag, else `clear`). The finer
  level is a new field `level`, written only when it is `worth_a_look`, and the album view and messages show it. A
  report without a worth-a-look pair and without a bent use keeps today's bytes.
- Q: Which flags make a pair worth a look rather than flagged? → A: an interval flag (whole song or track span) or an
  onset flag (whole song; onset spans never flag, as today). Contour flags alone, whole or span, make it worth a look.
  No new threshold and no combined rule.
- Q: Which forms of a bible motif can be masked as bent? → A: the prime form only (FOLLOW HARMONY bends a theme as it is
  played); an inverted or retrograde use that was bent stays unmasked, as today.
- Q: Do the guard controls (`--controls`) see the new mask? → A: yes, they run the same guard; their numbers change only
  where a probe holds a bent use, and the controls' own mask-specificity measure keeps its whole-use mask.
- Q: Does the motif map change? → A: no; the bent rule is applied by the guard to the motif map's fragmented
  occurrences, and the map's own output and coverage stay as they are.

### Session 2026-12-25

Checklist repair (requirements review of 2026-12-25, gate 6), wording only; a reversible lead decision, no one asked.

- Q: What does User Story 4 say to a person, and why is it P2? → A: Its narrative and "Why this priority" are written: old
  and unchanged reports read as before and new hint reports name their rule version; it protects the record rather than
  showing anything new. The folders of the E31 and E32 results move from its scenario 2 to plan.md. No requirement changes.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A contour-only match is a hint (Priority: P1)

A person checks an album. Two unrelated songs resemble each other only in the up-and-down pattern of their notes. The
pair is shown with the level worth a look beside its verdict, with its contour evidence; the album gets the level too.

**Why this priority**: today such pairs are 36 of 45 flags on unrelated songs, so a flag says little.

**Independent Test**: two synthetic songs with the same contour and different intervals and rhythms give the pair
`level` `worth_a_look` beside the stored verdict `flagged`, the album `level` `worth_a_look`, and the same flag values as
today.

**Acceptance Scenarios**:

1. **Given** a pair whose only flags are contour flags (whole song or track span), **When** the album is checked, **Then**
   the pair has `level` `worth_a_look`, its `verdict` is `flagged` as today, and each contour flag is still listed with
   its value and threshold.
2. **Given** a pair with an interval or onset flag (alone or beside contour flags), **Then** it has no `level` and its
   verdict is `flagged` as today.
3. **Given** an answer that shows a contour-only pair without the level, as flagged only (planted fault: the present
   output), **Then** the test rejects it.
4. **Given** the album findings, **Then** a worth-a-look pair's finding says "worth a look" and names the contour, not
   "near-duplicate"; the finding count stays as today.
5. **Given** the pairs with verdict `flagged` (what E31 and the fault locator count), **Then** their number is the same
   with and without the level.

### User Story 2 - A copy in another mode is still shown (Priority: P1)

A song copies another one's melody in another mode (same contour and rhythm, some intervals changed). The pair is still
in the output with its flags and the verdict `flagged`; its `level` is `worth_a_look` when only contour flags are raised.

**Independent Test**: a synthetic song and its copy moved from major to minor are never `clear`.

**Acceptance Scenarios**:

1. **Given** that pair, **When** the album is checked, **Then** its verdict is `flagged`, never `clear`, and its contour
   flag is listed.

### User Story 3 - A reprise bent by FOLLOW HARMONY counts as declared (Priority: P1)

A song reprises a bible motif on a track with FOLLOW HARMONY, which moved some of its notes onto chord tones. The guard
masks that reprise like any other declared use, and the output lists it among the masked uses as `bent`.

**Independent Test**: a synthetic album where song B reprises the bible motif of song A with its rhythm kept and two notes
moved by one or two semitones: the reprise is masked (kind `bent`) and the pair is `clear`; without the bible motif the
same pair is not `clear`.

**Acceptance Scenarios**:

1. **Given** that album, **When** it is checked, **Then** `masked` lists the reprise with kind `bent` and the pair is
   `clear`.
2. **Given** an answer that leaves the bent reprise unmasked (planted fault: the present mask), **Then** the test rejects
   it.
3. **Given** a fragment that keeps fewer than all of the motif's notes in rhythm, or moves a note by 3 semitones or more,
   **Then** it is not masked as bent (it is no whole use).

### User Story 4 - Values unchanged, output versioned (Priority: P2)

A person or a study that kept earlier duplicate-check reports reads them, and new ones, as before: an album without a
contour-only pair and without a bent reprise gives exactly today's report, earlier recorded results stay as they are, and a
report that holds the new hints says which version of the hint rules made it.

**Why this priority**: it protects what is already recorded and what the studies read, but it gives the person nothing new
to see; the hints and the bent mask (P1) come first.

**Independent Test**: on an album with no bent reprise and no contour-only pair, the output is byte for byte today's.

**Acceptance Scenarios**:

1. **Given** the recorded report of the guard's own test album and its recorded checksum, **Then** the new program writes the same bytes (that album has no
   worth-a-look pair; should a bent use be found there, it is reported, not re-recorded silently).
2. **Given** the recorded results of the earlier E31 and E32 runs (their folders are named in plan.md), **Then** they are not changed and
   still read.
3. **Given** a report with a worth-a-look pair or a bent use, **Then** its detector block names `hints_version`
   `mg-4196/1`; schema and guard version stay `mg.album.duplicates/1` and `mg-746/1`.

### Edge Cases

- A pair with contour flags and a reference-screen hit (the near-literal top-line screen, which never votes) keeps
  `level` `worth_a_look`; the hit stays shown beside it.
- The album `level` is `worth_a_look` when the album verdict is `flagged` and every flagged pair is worth a look; one
  pair with an interval or onset flag means no album level.
- The guard controls (`--controls`), the autonomous album's fault locator and the E31 entry read `verdict` and count as
  today; a worth-a-look pair is still repaired by the autonomous album (lead ruling; a later id may change that).
- A bent use is found only from a bible motif's own occurrences in a song (no new search over songs without a declared
  motif). A bent use does change values (its notes are masked); that is AC-3.
- A record written before this change has no `level`: it shows no level.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001** (AC-1): A pair whose flags are all contour flags (whole or span) MUST get `"level": "worth_a_look"`; any other
  pair MUST have no `level`. `verdict` MUST stay as today: `flagged` with any flag, else `clear`.
- **FR-002** (AC-1): The album MUST get `"level": "worth_a_look"` when its verdict is `flagged` and every flagged pair is
  worth a look; otherwise no album `level`. The album verdict stays as today.
- **FR-003** (AC-1): The album view and messages MUST show the level: an album finding of a worth-a-look pair keeps its kind
  and count, and its statement reads "worth a look: contour resembles OTHER (...)" instead of "near-duplicate of OTHER";
  the documentation of `studio album duplicates` names the level.
- **FR-004** (AC-2): A worth-a-look pair MUST list every flag with its values, as a flagged pair does.
- **FR-005** (AC-3): A prime-form use of a declared bible motif that the motif map reports as fragmented MUST be masked as `bent` when, in one voice of one track, every motif
  note is present with the motif's rhythm (onsets and lengths relative to the first note), at least half of the notes are
  at the motif's transposition, and every other note is within 2 semitones of it. The mask takes those notes, from the first
  motif note's onset to the end of the last one, as for a whole use.
- **FR-006** (AC-4): A report without a worth-a-look pair and without a bent use MUST be byte for byte today's; the
  thresholds do not change.
- **FR-007** (AC-4): A bent masked entry MUST carry `"kind": "bent"` (whole uses carry no kind, as today); a report with a
  level or a bent entry MUST name `"hints_version": "mg-4196/1"` in its detector block; schema `mg.album.duplicates/1` and
  guard version `mg-746/1` stay.
- **FR-008**: The readers of `verdict` MUST keep working and count as today: album findings (FR-003), the guard controls and
  their baseline, the autonomous album (embeds the output), the autonomous album's fault locator, the E31 entry (counts as today; the places are in research R-4), the E32 analysis script, and old records without `level`.
- **FR-009**: Each acceptance test MUST reject its planted fault: AC-1 the present output of a contour-only pair (no
  level); AC-3 the present mask that leaves a bent reprise; AC-4 a report whose stored verdict was changed to the level.
- **FR-010**: The tests run the `studio album duplicates` command (in-process studio) and the library on synthetic songs,
  offline.

### Key Entities

- **Pair verdict**: `flagged` or `clear`, as today; **pair level**: `worth_a_look` or absent.
- **Masked use**: song, motif, track, voice, bars, notes; `kind` `bent` only for a bent use.

## Success Criteria *(mandatory)*

- **SC-001**: A contour-only pair has level `worth_a_look` in 1 of 1 synthetic cases; its finding says "worth a look"; the
  number of pairs with verdict `flagged` is the same with and without the level.
- **SC-002**: A copy in another mode is never `clear` (1 of 1).
- **SC-003**: A bent reprise is masked and its pair is `clear` (1 of 1); 2 near-misses (a note missing, a note moved by 3)
  are not masked.
- **SC-004**: The recorded guard report keeps its bytes and checksum.
- **SC-005**: 3 of 3 planted faults are rejected.
- **SC-006** (research, after the build): on research's 276 unrelated pairs the number of pairs with verdict flagged stays,
  and 36 of them are expected to have the level, and on its 15 declared reprises the flagged count drops below 6. Research measures it; it is not a
  test of this branch.

## Assumptions

- Song kinds covered: every album checked with `studio album duplicates`, album findings and the autonomous album, all
  genres. The rule depends only on the representation of each flag.
- FOLLOW HARMONY moves a theme note onto the nearest chord tone, at most 2 semitones away for triads and seventh chords; its rhythm is unchanged.
- The near-literal screen stays a reference and never votes.
- No MGL schema or grammar change; no provider; no change to the motif detector or its scores.
