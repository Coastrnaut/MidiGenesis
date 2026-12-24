# Feature Specification: Parallel fifths and unresolved leading tones are reported only where they are

**Feature Branch**: `spec/mg-4190-4191`
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-4190 (research RP-321, 2026-12-22, repeated on build 37b6567bed). "Parts moving in opposite directions are
reported as parallel fifths because notes are compared by pitch rank, so crossed parts swap places
(src/analysis/metric_voice_findings.cpp:81-86); a leading tone repeated before it resolves is called unresolved
(191-203)." Acceptance: AC-1 when parts cross the finding is dropped or marked as crossed [planted: C4 to A4 against G4
to D4]; AC-2 a repeated leading tone that then resolves is no finding; AC-3 true parallels and true unresolved tones are
still found; AC-4 no metric value changes, since recorded results use it.

## Clarifications

### Session 2026-12-22

Autonomous run: each answer is the recommended option, recorded as a reversible lead decision.

- Q: Are crossed parts and repeated leading tones dropped from the reading, or kept as counted places outside the findings? -> A: Kept as counted places outside the findings (FR-001, FR-006): the version-1 values stay traceable (findings plus counted places over observations equal each raw value) and no reader reports them as findings.
- Q: Does the check's output always carry the list of counted places, or only when there are some? -> A: Only when there are some (FR-007), so the output of songs without these cases is byte-for-byte as before.
- Q: Do repeated sevenths (the seventh rule of voice.unresolved_tendency) get the same treatment here? -> A: No; out of scope, as the ledger names leading tones only (Assumptions).
- Q: Do the branch merge's voice findings and the voice details' leading-tone use change with the findings? -> A: Yes, through FR-006 without their own change; the plan lists them and what changes for each (FR-008).
- Q: What does the check's text output say about counted places? -> A: The text output of studio commands prints the result document after the `ok` line, so the counted places appear there as in the JSON output (FR-010); no separate line is added, so the text of songs without counted places stays the same.
### Session 2026-12-23

- Q: Which counts do SC-001 and SC-005 give? → A: SC-001 gives today's count for every planted case ("today 1 each" for the two held-note cases); SC-005: each planted build turns at least one of SC-001/SC-002 back to today's count (reader acac, 2026-12-23, findings.md CHK015).

## Background

The voice-leading metric reading lists the places that the version-1 voice metrics count, so that a person can see where
a rate comes from. Two of its rules name places that are not what they say:

- **Parallel fifths and octaves**: the version-1 metric pairs voices by their rank from the lowest pitch. When two parts
  cross, the ranks swap parts, so a part going up from C4 to A4 against a part going down from G4 to D4 is read as two
  voices both moving up a whole step a fifth apart. The reading then names "parallel fifths" in two parts that move in
  opposite directions.
- **Unresolved leading tone**: a leading tone is judged by the very next note of its line. When the leading tone is
  repeated (B4, B4, then C5), the first B4 is followed by B4 and is named unresolved, although the line resolves.

The version-1 metric values are recorded in results and stay as they are. Every place the version-1 formulas count stays
counted; what changes is which of those places are reported to a person as a finding.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Crossed parts are not called parallel fifths (Priority: P1)

A person checks a song's voice leading (the studio theory check, or the voice findings a branch merge compares) and sees
"parallel fifths" between two parts. Today some of those parts move in opposite directions and only cross; the person
looks for a fault that is not there and may "fix" good writing.

**Why this priority**: a wrong finding is worse than none: it misleads a person and an AI role that edits from the
findings.

**Independent Test**: a song with two tracks, C4 to A4 in one and G4 to D4 in the other, checked with the parallel-fifths
rule: no parallel-fifths finding is reported; the crossing is shown as a counted place marked as crossed parts.

**Acceptance Scenarios**:

1. **Given** a song in which one part goes C4 to A4 while another goes G4 to D4, **When** the theory check runs with the
   parallel-fifths rule, **Then** no parallel-fifths finding is reported for that move and the rule's outcome is clean;
   the place is listed among the counted places with the mark "crossed parts".
2. **Given** a song in which two parts move C4 to D4 and G4 to A4 (true parallel fifths), **When** the check runs,
   **Then** the parallel-fifths finding is reported as today.
3. **Given** a song in which two parts cross while moving the same way and keep a perfect interval by part (still
   parallel when paired by part), **When** the check runs, **Then** it is still reported as a finding.
4. **Given** a build where crossed parts are not told apart (the present reading), **When** the check of scenario 1 runs,
   **Then** it fails.
5. **Given** a song in which one part holds G4 while another jumps over it from D5 to C4, or one part holds C5 while
   another jumps over it from C4 to C6, **When** the check runs with the parallel-fifths or the parallel-octaves rule,
   **Then** no parallel is reported and the place is listed among the counted places with the mark "crossed parts".
   A held note never makes a parallel.

---

### User Story 2 - A repeated leading tone that resolves is not called unresolved (Priority: P1)

A person sees "unresolved leading tone" on a melody that repeats its leading tone and then steps up to the tonic.

**Why this priority**: repeated notes are common in melodies; each one is reported as a fault today.

**Independent Test**: a C major line B4, B4, C5 checked with the leading-tone rule: no unresolved-leading-tone finding;
B4, B4, A4 still gives one finding, for the last B4.

**Acceptance Scenarios**:

1. **Given** a line B4, B4, C5 in C major, **When** the check runs with the leading-tone rule, **Then** no
   unresolved-leading-tone finding is reported; the first B4 is a counted place marked "repeated, then resolved".
2. **Given** a line B4, B4, A4, **When** the check runs, **Then** one unresolved-leading-tone finding is reported, at the
   second B4 (where the line leaves the leading tone); the first B4 is a counted place marked "repeated".
3. **Given** a line B4, C5, **When** the check runs, **Then** nothing is reported, as today; a line B4, A4 is reported, as
   today.
4. **Given** a build where repeated leading tones are judged by the next note only (the present reading), **When** the
   check of scenario 1 runs, **Then** it fails.

---

### User Story 3 - Recorded values stay the same (Priority: P1)

Results recorded with the version-1 voice metrics are compared with new runs. Their values and the counts behind them
must not move.

**Why this priority**: AC-4; recorded results and the frozen metric definitions depend on them.

**Independent Test**: for the committed voice test songs, every voice metric value is unchanged, and the found and the
counted places together still give each version-1 value.

**Acceptance Scenarios**:

1. **Given** the committed voice test songs and their recorded voice metric values, **When** the metrics are computed,
   **Then** every value is byte-for-byte as before.
2. **Given** any song, **When** the reading is produced, **Then** (findings plus counted places) divided by the
   observations equals each version-1 raw value, as the existing consistency check requires today for findings alone.
3. **Given** a song with no crossing and no repeated leading tone, **When** the reading is written as JSON, **Then** it
   is byte-for-byte as before.

### Edge Cases

- A part holds both pitches of the pair (one track plays both), or more than one track sounds a pitch: the parts cannot
  be told apart, and the place is reported as today.
- A held note, struck again or not, while the other part jumps over it: by rank both voices seem to move, by part only one
  does, so it is a counted place marked "crossed parts" (US1 scenario 5).
- Three or more parts change places in a ring (the lower pitch goes to a third part): FR-002 speaks of two parts that swap,
  so the place is reported as today.
- Parts cross and still move in parallel by part (an octave through a crossing): reported as a finding, as US1
  scenario 3.
- A leading tone repeated at another octave is not a repetition (a different pitch); it is judged as today.
- A leading tone repeated several times, then resolving: every repeat is a counted place marked "repeated, then
  resolved"; no finding.
- A leading tone repeated as the last notes of a line: the last one is followed by no note and is not counted (as
  today); the earlier ones are counted places marked "repeated".
- Unresolved sevenths with repeated notes are judged as today (outside this feature; see Assumptions).
- Drum tracks and unpitched tracks are skipped as today.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every place the version-1 voice formulas count MUST stay counted: the observation counts and the metric
  values do not change.
- **FR-002**: A rank pair that the version-1 parallel rule counts MUST be checked by part: when one part sounds the lower
  pitch before and the upper pitch after, and another part the upper pitch before and the lower pitch after, the parts
  crossed. The pair is parallel by part (the rule of voice.parallel_perfect_rate_v2) when both parts move, in the same
  direction, and the interval between them is a perfect one before and after; a part that holds its pitch does not move, so
  a held note is never part of a parallel. A crossed pair that is not parallel when paired by part MUST NOT
  be reported as a finding; it is a counted place marked "crossed parts", naming both parts.
- **FR-003**: When the parts of a pair cannot be told apart (one part sounds both pitches, or a pitch is sounded by more
  than one part), the pair MUST be reported as today.
- **FR-004**: A leading tone followed by the same pitch MUST NOT be reported as unresolved; it is a counted place marked
  "repeated, then resolved" when the note after the last repeat is one semitone higher (the version-1 resolution), or
  "repeated" otherwise. The last note of the repeated run is judged by the note after it, as today.
- **FR-005**: True parallel fifths and octaves and leading tones that leave without resolving MUST still be reported
  exactly as today (rule ids, places, parts and witness).
- **FR-006**: The reading MUST keep its counted places separate from its findings (in the check's output, a list of
  counted places beside the findings, each with its rule id, place, parts and mark), so that every reader that reports
  findings (the studio theory check, the merge's voice findings, the voice details' leading-tone use) reports only
  real ones without its own change, and the counted places remain visible for tracing the version-1 values.
- **FR-010**: The check's text output MUST show the counted places (it prints the result document, which holds them).
- **FR-007**: A reading without counted places MUST be written exactly as before (no new empty field), so stored
  readings and their hashes of songs without these cases do not change.
- **FR-008**: Before the change, every reader of the reading and every recorded result or fixture that stores it MUST
  be listed in the plan with what changes for it; a reader whose output would change only through fewer findings is
  named, and no metric value may change.
- **FR-009**: Each acceptance scenario of US1 and US2 MUST have a test on the person's way (the studio theory check of a
  song file), and each of US3 (values and written form, which a person doesn't see) a check of the reading itself; the test
  fails when its fault is planted back. US1 scenario 4 and US2 scenario 4 are those planted runs.

### Key Entities

- **Finding**: a place the version-1 formula counts that is what its rule says (unchanged form).
- **Counted place**: a place the version-1 formula counts that is not reported as a finding, with its rule id, the
  place, the parts and a mark ("crossed parts", "repeated, then resolved", "repeated"; written `crossed_parts`,
  `repeated_then_resolved`, `repeated` in the check's machine-readable output).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The planted crossing (C4 to A4 against G4 to D4) gives 0 parallel-fifths findings (today 1); so do a held G4
  against D5 to C4 and, for parallel octaves, a held C5 against C4 to C6 (today 1 each).
- **SC-002**: B4, B4, C5 gives 0 unresolved-leading-tone findings (today 1); B4, B4, A4 gives 1 (today 2).
- **SC-003**: 0 voice metric values change on the committed voice test songs; findings plus counted places over
  observations equal each raw value on 100% of them.
- **SC-004**: True parallels and true unresolved leading tones: the same findings as today on 100% of the cases.
- **SC-005**: The three planted builds (crossing not told apart; a held note taken for a parallel; repeat judged by the next
  note) are caught: each planted build turns at least one of SC-001/SC-002 back to today's count.

## Assumptions

- The version-1 formulas and their recorded values are frozen; voice.parallel_perfect_rate_v2 already pairs voices by
  part, and its rule is the test for "still parallel when paired by part".
- "No finding" (AC-2) and "dropped or marked as crossed" (AC-1) are met by keeping the place counted but outside the
  findings, with its mark: the value stays traceable and no reader reports it.
- Repeated sevenths (voice.unresolved_tendency's seventh rule) are out of scope; the same treatment may follow as its
  own id.
- No metric registry row, metric formula or definitions hash changes; the MGL schema is unchanged.
