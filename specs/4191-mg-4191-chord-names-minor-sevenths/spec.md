# Feature Specification: The chord checker names the sevenths it leaves out

**Feature Branch**: `spec/mg-4190-4191`
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-4191 (research RP-321, 2026-12-22, run on build 37b6567bed; rp321-theory-checks.md section 8 item 5 and
section 9). "No name for vi7 in major (CL05); the table also lacks i7, I7 and IV7." Acceptance: AC-1 each of the four is
named in every key [planted: the present table]; AC-2 names given today stay the same; AC-3 metrics and recorded results
that read the names are listed first; if a value would change, only as a new version.

## Background

The cadence checker reads the chord at each phrase end, either from the song's chord map or, for the played notes, from
a chord labeller that finds the chord the notes fit best. Each chord found is given a Roman-numeral name relative to the
key (I, ii, V7 and so on). Four common seventh chords get no name today and are reported as "unknown":

| Chord | Key | Example | Name given in this feature |
|---|---|---|---|
| minor seventh on the sixth degree | major | A C E G in C major | vi7 |
| minor seventh on the tonic | minor | A C E G in A minor | i7 |
| major seventh on the tonic | major | C E G B in C major | I7 |
| major seventh on the fourth degree | major | F A C E in C major | IV7 |

The names follow the convention the product already uses for ii7: a plain "7" after the numeral is the seventh chord
built from the scale's own notes.

The frozen theory definitions fix a smaller list of chords that a cadence may be made of (the cadence vocabulary:
major I, ii, iii, IV, V, vi, viio, V7, ii7, viio7, viih7; minor i, iio, III, iv, V, VI, viio, V7, iih7, viio7). A phrase end that
touches a chord outside that list is not judged and is reported as "not applicable, unknown chord". Several recorded
results read the cadence checker: the seam metrics, the section cadence reading and the theory check's own output.
Adding the four chords to the cadence vocabulary would change cadence results (for example V to vi7 would be judged
instead of skipped), so this feature names the chords without changing what is judged.

## Clarifications

### Session 2026-12-22

Autonomous run: each answer is the recommended option, recorded as a reversible lead decision.

- Q: Do the four chords join the cadence vocabulary, so that cadences on them are judged? -> A: No. They are named, but
  the cadence vocabulary stays as frozen, so every cadence outcome stays the same (FR-004); judging them is a later
  version of the definitions (Out of scope).
- Q: Where does the person see the name? -> A: In the chord labeller's result for a span of played notes (and so in the
  played-notes reading's list of chord spans), and in the "not applicable, unknown chord" entry of the cadence check,
  whose detail (empty today) now names the chord (FR-003).
- Q: When the labeller has two equally good candidates and only one has a name, may a newly named chord win the tie?
  -> A: No. Ties are broken by the present names only, so the chord chosen (root and quality) stays the same for every
  input (FR-005).
- Q: Which names are used for the major sevenths, "I7" and "IV7" or "Imaj7" and "IVmaj7"? -> A: "I7" and "IV7", the
  names in the ledger and in research's report, following the diatonic-seventh convention of "ii7" (Background).
- Q: Which cadence readings carry the name in the not-applicable detail, the chord map, the played notes, or both? ->
  A: Both: the chord-map reading and the played-notes reading (FR-003).
- Q: What exactly is written in the detail? -> A: The name alone ("vi7", "I7", "IV7" or "i7"), also when a chord-map
  span carries that name as a written Roman numeral; any other unknown chord keeps an empty detail (FR-003).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The four sevenths are named (Priority: P1)

A person checks a song whose phrase ends on, or comes from, one of the four sevenths. Today the chord is "unknown" and
the person cannot tell whether the checker failed to read the notes or does not judge that chord. After this feature
the chord is named, and the report says plainly that a cadence on it is not judged.

**Why this priority**: it is the fault research found (CL05) and the whole of AC-1.

**Independent Test**: build each of the four chords as played notes in every key it belongs to (vi7, I7 and IV7 in all
12 major keys, i7 in all 12 minor keys) and read the labeller's result; then run the theory check's cadence rule on a
song whose phrase ends on vi7.

**Acceptance Scenarios**:

1. **Given** A, C, E and G sounding together in C major, **When** the chord labeller reads them, **Then** the chord is
   labelled "vi7" with root A and quality minor seventh.
2. **Given** each of the four chords in every key it belongs to (48 cases), **When** the labeller reads it, **Then** it
   is labelled with its name transposed to that key (the name does not change with the key).
3. **Given** a chord-map span written with only a chord symbol (Am7 in C major), **When** the cadence check reads the
   chord map, **Then** the span is named "vi7".
4. **Given** a song in C major whose phrase ends on G7 to Am7, **When** the person runs `midigenesis_ws studio theory
   check --input SONG --rules cad.type --json`, **Then** the phrase end is "not applicable" with reason "unknown_chord",
   as today, and its detail names "vi7".

### User Story 2 - Names and results given today stay the same (Priority: P1)

A person who relies on recorded results (the seam metrics, section cadences, the theory check goldens) gets the same
values as before for every song.

**Why this priority**: AC-2 and AC-3; recorded results read the checker.

**Independent Test**: the chords that have a name today (every entry of the present table, in every key) keep their
name; the theory check, seam metric and section cadence tests give the same results as before, apart from the listed
new details.

**Acceptance Scenarios**:

1. **Given** any chord named today (for example ii7, V7, viih7 in major; iih7, VI in minor), **When** it is labelled,
   **Then** its name is unchanged.
2. **Given** played notes that two or more chords fit equally well, one of them one of the four (for example D F A C E
   held equally in C major with F in the bass, which ii7 and IV7 fit equally: today ii7 wins, with the new names IV7
   would), **When** the labeller breaks the tie, **Then** it chooses the same chord as before (ii7).
3. **Given** a phrase end that touches one of the four, **When** the cadence check runs, **Then** it is not judged
   (not applicable, unknown chord), as before.
4. **Given** every recorded result that reads the chord names, **When** this feature is planned, **Then** each one is
   listed with what changes for it, before any code changes.

### Edge Cases

- The key is a mode the cadence checker does not read (for example dorian): no Roman name is given, as today.
- A chord with the same notes as one of the four but another root (C E G A read as C with an added sixth): the labeller
  has no such quality, so it is read as A C E G, which in C major is vi7.
- I7 in minor (a major seventh on the tonic of a minor key) and the other sevenths (iii7, iv7, VI7 and the rest) stay
  without a name (Out of scope).
- A chord-map span that already carries a written Roman numeral keeps it; the new names apply only to spans written
  with a chord symbol only.
- A phrase end whose chord is unknown for another reason (bVII, V/V, a gap in the chord map) keeps an empty detail (a key in another mode keeps its detail
  `unsupported_mode`).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The chord labeller MUST name a minor seventh on the sixth degree of a major key "vi7", a major seventh on
  the tonic and on the fourth degree of a major key "I7" and "IV7", and a minor seventh on the tonic of a minor key
  "i7", in all 12 keys of each mode, with the status "labelled".
- **FR-002**: A chord-map span written with a chord symbol only MUST be named by the same table as FR-001.
- **FR-003**: When a phrase end is not judged because it touches one of the four chords, its "not applicable, unknown
  chord" entry MUST carry the chord's name alone as its detail, in the chord-map reading and in the played-notes reading
  alike (when both the penultimate and the final chord are among the four, the first one met, the penultimate); for any
  other unknown chord the detail MUST stay empty (a key in another mode keeps its detail `unsupported_mode`).
- **FR-004**: The cadence vocabulary MUST stay as frozen: a phrase end that touches one of the four is not judged, and
  every judged cadence keeps its type and evidence.
- **FR-005**: The labeller's tie-break MUST use only the names given today, so the chord chosen (root, quality and
  pitch classes) is the same as before for every input.
- **FR-006**: Every name given today MUST stay the same in every key.
- **FR-007**: Before any code changes, the plan MUST list every reader of the chord names and of the cadence results
  (metrics, recorded results and goldens), each with what changes for it; a reader whose value would change MUST get
  the change only as a new version.
- **FR-008**: Tests MUST include a planted fault, kept as a patch outside the product code, for each acceptance criterion: the present table (fails
  FR-001 and FR-002), a tie-break that uses the new names (fails FR-005), and a cadence vocabulary that includes the
  four (fails FR-004).
  Decision 494 (owner, 2026-12-31): outside money, keys, consent, privacy and lost work, a test or a reader's judgement is enough.

### Key Entities

- **Chord label**: the labeller's reading of a span of played notes: status (labelled, unknown, unlabelled), Roman name,
  root, quality, pitch classes.
- **Not-applicable entry**: a phrase end the cadence check does not judge: its place, a reason and a detail.
- **Cadence vocabulary**: the frozen list of chords a judged cadence may be made of.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: All 48 cases of the four chords (each in every key it belongs to) are named; today 0 of 48 are.
- **SC-002**: Every chord named today keeps its name in every key (all entries of the present table, 12 keys each).
- **SC-003**: The seam metric, section cadence and theory check tests give the same values as before; the only changed
  outputs are the detail of not-applicable entries on the four chords and the played-notes reading's list of chord
  spans, where such a span reads its name instead of "unknown" (span starts and ends unchanged), each listed with song
  and place.
- **SC-004**: Each of the three planted faults of FR-008 makes at least one test fail.
  Decision 494 (owner, 2026-12-31): outside money, keys, consent, privacy and lost work, a test or a reader's judgement is enough.

## Assumptions

- The names follow the product's existing convention (ii7 is the minor seventh on the second degree), as research's
  report writes them.
- The detail of a not-applicable entry is a description, not a value any metric reads; the plan confirms this for every
  reader (FR-007).
- I7 and IV7 name the major sevenths here, while MGL reads I7 and IV7 as dominant sevenths; MG-4995 gives them the names
  Imaj7 and IVmaj7.
- Synthetic songs built in the tests are enough; no recorded songs or fixtures from outside the repository are used.

## Out of scope

- Adding the four chords to the cadence vocabulary, so that a cadence on them is judged (a later version of the theory
  definitions).
- Other sevenths (iii7, iv7, VI7, III7 and the rest) and I7 in minor.
- The voice checker's own naming table and the mutation catalog's naming.
