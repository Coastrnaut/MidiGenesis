# Feature Specification: Set a stress-marked lyric onto an existing melody

**Feature Branch**: `feat/g015-evaluation`

**Created**: 2026-12-19

**Status**: Draft

**Input**: MG-1476 (ledger AC-1): "Given lyrics with stress marks, the melody setter places one syllable per note group so
that stressed syllables fall on strong beats in at least 80% of cases." Test `core.melody.lyrics_stress_alignment`
[fail: syllables are mapped one per note ignoring stress]. Source CAP-0151; actor: musician (interact).

## Clarifications

### Session 2026-12-19

Autonomous run: each answer is a documented, reversible lead default.

- Q: Which notes form "the melody" that the lyric is set onto? → A: The notes passed in (one lead line); onsets in time order, one per distinct onset (the highest pitch at that onset).
- Q: What counts as a stressed syllable "falling on a strong beat"? → A: The first onset of its group is on a strong slot (FR-004); later notes of a melisma are not counted.
- Q: What does "in at least 80% of cases" count over? → A: The stressed syllables that are set (left-out syllables are not counted), as the share stressed-on-strong / stressed-set.
- Q: Must the groups cover the melody's trailing notes after the last syllable? → A: Yes; the last syllable takes every remaining onset (a closing melisma), so no melody note is left without a syllable.
- Q: How large a lyric and melody must the setter handle? → A: Up to the MG-1613 limits (512 syllables) and 4,096 melody onsets; larger melodies are refused with `composer.brief.lyrics` naming the onset limit.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Fit my words to the melody I already have (Priority: P1)

A musician has a lead melody they like and a lyric with its stressed syllables marked (`'ev-ery 'night I 'dream of 'you`).
They ask the melody setter to fit the words. The setter keeps every note of the melody and gives each syllable a group of
one or more consecutive notes (one note, or a melisma of several), choosing the groups so that stressed syllables begin on
strong beats.

**Why this priority**: today the only lyric path (MG-1613) replaces the melody with one note per syllable; a musician who
wants to keep a composed melody has no way to fit words to it with the stresses in the right places.

**Independent Test**: set a planted lyric onto a planted melody and count the stressed syllables whose group starts on a
strong beat; compare with mapping one syllable per note in order.

**Acceptance Scenarios**:

1. **Given** a melody with at least as many notes as syllables and at least as many strong-beat onsets as stressed
   syllables, **When** the lyric is set, **Then** every syllable has a group of one or more consecutive notes, the groups are
   in syllable order, they cover the melody's notes from its first note without gaps or overlaps, and at least 80% of the
   stressed syllables start on a strong beat.
2. **Given** the same planted case, **When** syllables are mapped one per note in order instead, **Then** fewer than 80%
   of the stressed syllables start on a strong beat (the test's fail case).
3. **Given** the same melody and lyric, **When** set twice, **Then** the groups are identical.
4. **Given** any setting, **When** it is done, **Then** no note of the melody is added, removed, moved or repitched.

---

### User Story 2 - Know how well the words fit (Priority: P2)

The setter reports the number of syllables set, syllables left out, stressed syllables, stressed syllables on strong beats
and that share, so the musician sees when the melody cannot carry the words.

**Acceptance Scenarios**:

1. **Given** a lyric with more syllables than the melody has notes, **When** set, **Then** the setter sets as many
   syllables as there are notes (one note each) and reports the rest as left out (never a silent cut).
2. **Given** a lyric without stress marks, **When** set, **Then** the share is reported as not applicable and the report
   says no stress marks were given (no stress is guessed).

### Edge Cases

- An empty melody: nothing is set; every syllable is left out.
- A melody with fewer strong-beat onsets than stressed syllables: the setter still maximises the stressed-on-strong count;
  the share can then be below 80%, and the report shows it.
- Notes with equal onsets (chords in the lead): the setter reads the melody as its onsets in time order, one per onset (the
  highest pitch), so a chord is never split between syllables.
- Lyric line breaks are kept in the report (each syllable's line) but do not constrain the grouping.
- Invalid lyric text: refused with the MG-1613 error `composer.brief.lyrics`.
- A melody of more than 4,096 onsets: refused with `composer.brief.lyrics`.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The setter MUST read the lyric with the MG-1613 rules (`-` syllables, spaces words, `/` or new line lines,
  leading `'` stress); stress comes only from those marks.
- **FR-002**: The setter MUST keep the melody unchanged and give each set syllable one group of one or more consecutive
  melody onsets; groups are in order, start at the first onset, and together cover every onset from the first to the last.
- **FR-003**: Among all such groupings, the setter MUST choose one that (1) maximises the number of stressed syllables whose
  group starts on a strong beat, then (2) maximises the number of unstressed syllables whose group starts off a strong beat,
  then (3) starts each syllable as early as possible (the smallest sequence of
  group start onsets, compared syllable by syllable), so melismas fall toward the end.
- **FR-004**: Strong beats are the MG-1613 strong eighth slots (4/4 beats 1 and 3; 6/8 eighths 1 and 4; 12/8 eighths 1 and
  7; other metres beat 1), read from the song's time map at each onset; an onset off the eighth grid is not strong.
- **FR-005**: When syllables outnumber onsets, the first syllables up to the number of onsets are set (one onset each) and
  the rest are reported as left out.
- **FR-006**: The setter MUST report syllables set, left out, stressed, stressed on strong beats, and the share = stressed on
  strong / stressed, both over set syllables (absent when no set syllable is stressed), and for each set syllable its text, line, first onset tick and note count.
- **FR-007**: The setter MUST be deterministic, offline and part of the Qt-free core; it changes no CHART rule or metric.

### Key Entities

- **Syllable group**: a syllable, its line, and the consecutive melody onsets it is sung on.
- **Setting report**: counts and the stressed-on-strong share.

## Success Criteria *(mandatory)*

- **SC-001**: On the test's planted melody and lyric, at least 80% of stressed syllables start on a strong beat, and the
  one-per-note mapping scores below 80% on the same case.
- **SC-002**: On every case in the test, the melody notes before and after setting are identical.
- **SC-003**: Over-long lyrics report the exact number of syllables left out.

## Assumptions

- The setter is a core capability (other surfaces, the studio and MCP, may call it later); it does not write lyric events
  into MIDI files here.
- The 80% bar applies when the melody offers enough strong-beat onsets; the setter's optimum is exact (it cannot do better),
  so a lower share means the melody, not the setter, is short of strong beats.
