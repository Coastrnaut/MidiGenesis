# Feature Specification: the album's duplicate check shows weak signs as hints (MG-4196)

**Feature Branch**: `fix/album-job-faults` (no branch of its own)

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-4196 (research, repeated). Of 276 pairs of unrelated album songs, the album duplicate check
(`studio album duplicates`, the MG-746 guard) flags 45; 37 of them share no passage, and 36 of those are flagged only by the
up-and-down pattern of the notes (the contour representation). A declared reprise of a bible motif is still flagged in 6
of 15 cases: FOLLOW HARMONY moves some theme notes onto chord tones, the motif detector then finds only pieces of the theme
("fragmented"), and the guard masks every declared use except fragmented ones (src/analysis/album/album_duplicates.cpp:146).

## Clarifications

### Session 2026-12-22

- Q: Which flags make a pair flagged rather than worth a look? → A: an interval flag (whole song or track span) or an
  onset flag (whole song; onset spans never flag, as today). Contour flags alone, whole or span, make it worth a look.
  No new threshold and no combined rule.
- Q: Which forms of a bible motif can be masked as bent? → A: the prime form only (FOLLOW HARMONY bends a theme as it is
  played); an inverted or retrograde use that was bent stays unmasked, as today.
- Q: Do the guard controls (`--controls`) see the new mask? → A: yes, they run the same guard; their numbers change only
  where a probe holds a bent use, and the controls' own mask-specificity measure keeps its whole-use mask.
- Q: Does the motif map change? → A: no; the bent rule is applied by the guard to the motif map's fragmented
  occurrences, and the map's own output and coverage stay as they are.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A contour-only match is a hint (Priority: P1)

A person checks an album. Two unrelated songs resemble each other only in the up-and-down pattern of their notes. The
pair is shown as "worth a look" with its contour evidence, not as flagged, and the album is not called flagged because of
it.

**Why this priority**: today such pairs are 36 of 45 flags on unrelated songs, so a flag says little.

**Independent Test**: two synthetic songs with the same contour and different intervals and rhythms give the pair verdict
`worth_a_look`, the album verdict `worth_a_look`, and the same flag values as today.

**Acceptance Scenarios**:

1. **Given** a pair whose only flags are contour flags (whole song or track span), **When** the album is checked, **Then**
   the pair's verdict is `worth_a_look` and each contour flag is still listed with its value and threshold.
2. **Given** a pair with an interval or onset flag (alone or beside contour flags), **Then** its verdict is `flagged` as
   today.
3. **Given** an answer that still calls a contour-only pair flagged (planted fault: the present verdict), **Then** the
   test rejects it.
4. **Given** the album findings (`near_duplicate`), **Then** only flagged pairs give a finding; a worth-a-look pair gives
   none.

### User Story 2 - A copy in another mode is still shown (Priority: P1)

A song copies another one's melody in another mode (same contour and rhythm, some intervals changed). The pair is still
in the output with its flags, as `flagged` when an interval or onset flag is raised and as `worth_a_look` when only
contour flags are.

**Independent Test**: a synthetic song and its copy moved from major to minor are never `clear`.

**Acceptance Scenarios**:

1. **Given** that pair, **When** the album is checked, **Then** its verdict is `flagged` or `worth_a_look`, never `clear`,
   and its contour flag is listed.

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

**Independent Test**: on an album with no bent reprise, every value of every pair and every flag is the same as today;
the output names schema `mg.album.duplicates/2`.

**Acceptance Scenarios**:

1. **Given** the guard's frozen test songs (tests/r6/autonomy/album_duplicates), **Then** every resemblance, containment,
   span maximum and flag is unchanged; only the schema, the verdict words and the masked kinds are new.
2. **Given** the recorded results of earlier runs (tests/evidence/entries/e31 and e32), **Then** they are not changed.
3. **Given** the recorded report of the guard's own test album (tests/fixtures/album_duplicates/album-dup-report.txt and
   its checksum), **Then** it is recorded again on purpose, and the new one differs from the old one only in the schema,
   the guard version, the verdict words, the masked kinds and the rule text.

### Edge Cases

- A pair with contour flags and a reference-screen hit (the near-literal top-line screen, which never votes) stays
  `worth_a_look`; the hit stays shown beside it.
- An album with only worth-a-look pairs has the album verdict `worth_a_look`; one flagged pair makes it `flagged`.
- The guard controls (`--controls`) count a probe as caught when its pair has any flag, as today; the baseline over
  unrelated pairs keeps counting only pairs without any flag (`clear`), so its numbers stay as today.
- A bent use is found only from a bible motif's own occurrences in a song (no new search over songs without a declared
  motif).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001** (AC-1): A pair whose flags are all contour flags (whole or span) MUST get the verdict `worth_a_look`; a pair
  with at least one interval flag (whole or span) or onset flag (whole) MUST get `flagged`; a pair without flags `clear`.
- **FR-002** (AC-1): The album verdict MUST be `flagged` when a pair is flagged, else `worth_a_look` when a pair is worth a
  look, else `clear` (or `too_few_songs` as today).
- **FR-003** (AC-1): Album findings MUST give `near_duplicate` findings only for flagged pairs.
- **FR-004** (AC-2): A worth-a-look pair MUST list every flag with its values, as a flagged pair does.
- **FR-005** (AC-3): A prime-form use of a declared bible motif MUST be masked as `bent` when, in one voice of one track, every motif
  note is present with the motif's rhythm (onsets and lengths relative to the first note), at least half of the notes are
  at the motif's transposition, and every other note is within 2 semitones of it. The mask takes those notes, from the first
  motif note's onset to the end of the last one, as for a whole use.
- **FR-006** (AC-4): Every resemblance, containment, span maximum and flag value MUST stay as today for an album without a
  bent use; the thresholds do not change.
- **FR-007** (AC-4): The output MUST name schema `mg.album.duplicates/2`; each masked entry names its kind (`whole` or
  `bent`); the guard version is `mg-4196/1`.
- **FR-008**: The readers of the verdict MUST keep working: album findings (FR-003), the guard controls and their
  baseline (counted as today), the autonomous album (embeds the output), the E32 analysis script (reads the output through
  `album duplicates`), the autonomous album's fault locator (src/orchestration/autonomy/autonomy_faults.cpp:528: a fault
  `auto.album.duplicate` only for a flagged pair, so a worth-a-look pair is not repaired), the E31 entry
  (tools/evidence/entries/e31.cpp:301: `duplicate_flags` counts flagged pairs only; new runs count fewer, recorded results
  stay), and the documentation of the command.
- **FR-009**: Each acceptance test MUST reject its planted fault: AC-1 the present verdict of a contour-only pair; AC-3 the
  present mask that leaves a bent reprise.
- **FR-010**: The tests run the `studio album duplicates` command (in-process studio) and the library on synthetic songs,
  offline.

### Key Entities

- **Pair verdict**: `flagged`, `worth_a_look` or `clear`.
- **Masked use**: song, motif, track, voice, bars, notes, kind `whole` or `bent`.

## Success Criteria *(mandatory)*

- **SC-001**: A contour-only pair is `worth_a_look` in 1 of 1 synthetic cases and gives 0 findings.
- **SC-002**: A copy in another mode is never `clear` (1 of 1).
- **SC-003**: A bent reprise is masked and its pair is `clear` (1 of 1); 2 near-misses (a note missing, a note moved by 3)
  are not masked.
- **SC-004**: On the frozen guard songs 0 values change.
- **SC-005**: 2 of 2 planted faults are rejected.
- **SC-006** (research, after the build): on research's 276 unrelated pairs the flagged count drops by the contour-only
  pairs (36 expected), and on its 15 declared reprises the flagged count drops below 6. Research measures it; it is not a
  test of this branch.

## Assumptions

- Song kinds covered: every album checked with `studio album duplicates`, album findings and the autonomous album, all
  genres. The rule depends only on the representation of each flag.
- FOLLOW HARMONY moves a theme note onto the nearest chord tone, at most 2 semitones away for triads and seventh chords
  (src/mgl/theme_follow.cpp, snap); its rhythm is unchanged.
- The near-literal screen stays a reference and never votes.
- No MGL schema or grammar change; no provider; no change to the motif detector or its scores.
