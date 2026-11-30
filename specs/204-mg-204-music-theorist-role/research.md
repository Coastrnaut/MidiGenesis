# Research: MG-204 Music theorist role

## Decision 1: key-relative functional analysis

- **Decision**: analyse each chord against the key in force: the scale degree of its root, a roman numeral cased by triad quality, and function (I, iii, vi tonic; ii, IV predominant; V, vii° dominant).
- **Rationale**: key and harmony inference as complementary analyses follows the preference-rule account in S016. The function classes are standard textbook practice, restated in our own words.
- **Alternatives**: probabilistic key-finding per chord window (unnecessary here because the plan states its keys and modulations); statistical grammars (out of scope; they would need a corpus).

## Decision 2: exceptions are explained, not forbidden

- **Decision**: resolving secondary dominants and modal mixture are reported as explained exceptions; retrogressions are warnings whose explanation notes they are idiomatic in rock styles.
- **Rationale**: expectation is learned and style-relative (S006, S018), so a deviation is information for the user rather than an error.
- **Limitations**: style detection is not attempted; the user and genre roles decide.

## Decision 3: section-end cadences against MGL cadence goals

- **Decision**: classify the last two chords of each section and compare them with the section harmony's goal at the last bar of its progression.
- **Rationale**: the MGL validator (MG-152) checks goals inside one progression pass. Sections whose length is not a multiple of the progression length end mid-progression, which only a realization-aware review can see.

## Decision 4: suggestions as harmony-bar revisions

- **Decision**: map each suggested chord through the MGL harmony realization to its (harmony, harmony bar) and propose MG-159 revise_chord. Skip bars with any locked occurrence, because revising a bar changes every repetition.
- **Alternatives**: patching score chords directly (would bypass the plan and the transaction path).

## Decision 5: resolution vocabulary

- **Decision**: dissonant chromatic chords (secondary dominants) are judged by whether they resolve to their target, in the spirit of species pedagogy's treatment of dissonance (S001). Only the idea is used; the rules are our own.
