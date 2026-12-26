# Feature Specification: The originality screen doesn't say "clear" when nothing could be compared

**Feature Branch**: `feat/mg-5009-originality-nothing-compared`

**Created**: 2026-12-26

**Status**: Draft

**Input**: MG-5009: "The originality screen doesn't say 'clear' when nothing could be compared." Research's reading of the group
(file XRR, new id N1) gives the rule. The lead adds: the new result has a name of its own, and no old record is rewritten.

## The fault today

The screen compares a song with reference songs. When at least one reference is given and nothing hit, its result is "clear",
also when nothing could be compared at all: the song or the reference has only drums, or every line is too short for any rule of
the chosen mode. "Clear" is then read as "checked, and no copy found", which is false. A passed test (MG-669) asserts it: a song of six
notes, screened against itself, is "clear". The window, the command, the assistant tool and the exported file all show this result.

## Clarifications

### Session 2026-12-26

Nobody was there to answer, so each answer is the recommended default and can be changed until the feature joins.

- Q: Do the new results use `not_screened`, as research wrote, or names of their own? → A: Names of their own, `not_compared` and `not_all_compared`: `not_screened` already means that no reference was given.
- Q: Does a reference on only two pitches count as compared in the mode All tracks together? → A: No. That mode can never hit it, so "clear" would be false.
- Q: Is a pair compared when only its rhythm could be compared? → A: No, also when the person asked for the rhythm only. A hit by rhythm stays a hit.
- Q: Does an ordinary report get an empty list of left-out references? → A: No. The list is written only when it has an entry, so ordinary reports keep their bytes.
- Q: Does the command end with an error when nothing was compared? → A: No. It ends as for every other result (0): the report was made, and the result word says what happened.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Nothing could be compared (Priority: P1)

A person screens a song that has only drums, or gives a reference that has only drums or very few notes. The result says that
nothing was compared, and why.

**Why this priority**: "Clear" is what a person relies on before publishing. A false "clear" is the worst answer this check can give.

**Independent Test**: Screen a drums-only song against one good reference, and read the result.

**Acceptance Scenarios**:

1. **Given** a song with drums only and one reference with a melody, **When** the song is screened, **Then** the result is
   `not_compared`, and the reference is listed with the reason that the song has no pitched notes.
2. **Given** a song with a melody and one reference with drums only, **When** it is screened, **Then** the result is `not_compared`,
   and the reason names the reference as the side without pitched notes.
3. **Given** a song of six notes that last four beats, screened against itself in the mode Top line, **When** the screen ends,
   **Then** the result is `not_compared` with the reason that the song is too short. Today it is "clear".
4. **Given** a song of six notes over eight beats, screened against itself in the mode Top line, **When** the screen ends, **Then** the
   result is `hit`: six equal notes over eight beats are already a hit, so this pair can be compared.
5. **Given** a song and one reference of seven quarter notes each, both the same, **When** they are screened in the mode All tracks
   together, **Then** the result is `not_compared`: this mode needs eight notes. In the mode Top line the same pair is a `hit`.

---

### User Story 2 - Only some references could be compared (Priority: P1)

A person gives three references. One of them has only drums. The other two are checked and nothing is found.

**Why this priority**: The person believes that three references were checked. One was not.

**Independent Test**: Screen a song against one good reference and one with drums only, and read the result and the list.

**Acceptance Scenarios**:

1. **Given** one reference that can be compared and doesn't hit, and one with drums only, **When** the song is screened, **Then** the
   result is `not_all_compared`, and exactly the second reference is listed with its reason.
2. **Given** one reference that hits and one with drums only, **When** the song is screened, **Then** the result is `hit`, and the
   second reference is still listed with its reason.
3. **Given** two references that can both be compared and don't hit, **When** the song is screened, **Then** the result is "clear", there
   is no list, and the report has the same bytes as before this change.

---

### User Story 3 - Every place that shows or reads the result knows the new words (Priority: P2)

The window, the command, the assistant tool, the exported file, the comparison of detectors, the search for varied songs, the album
report and the evidence program each take over the new result. None of them turns it into "clear", "not screened" or a hit.

**Why this priority**: A correct word in the report is of no use when a reader turns it back into a false one.

**Independent Test**: Give each reader a report in which nothing was compared, and read what it says.

**Acceptance Scenarios**:

1. **Given** a result `not_compared` or `not_all_compared`, **When** the window shows it, **Then** it says so in a sentence and lists each
   reference that was left out with its reason.
2. **Given** the same case, **When** the command, the assistant tool or the bundle export gives its report, **Then** the report has the new
   word and the list, and the published description of the report names every possible word.
3. **Given** a pair in the comparison of detectors that could not be compared, **When** the verdicts are listed, **Then** the
   screen's verdict is "unknown" and stands on neither side of a conflict.
4. **Given** an album pair whose screen gives `not_compared`, **When** the evidence program for near-duplicates counts flagged pairs,
   **Then** the pair is not counted as found. Today it counts every word except "clear".
5. **Given** an album pair without any value for tune, shape or rhythm, **When** the same program scores the pair, **Then** the pair stays in with 0.0
   and the result counts it under `pairs_not_compared`.

### Edge Cases

- No reference at all: the result stays `not_screened`, as today.
- A bar range in which no note of the screened tracks starts: the result stays `not_screened` with its present reason. The list
  of references left out is there too.
- A reference file without any track: same as a reference without pitched notes.
- The song has two short tracks that together form a long line: in the mode All tracks together this is one line, and it counts.
- In the mode Every voice only the rhythm could be compared: this isn't enough for "compared", because a tune was not
  compared. A hit by rhythm stays a hit.
- The song is long enough for one rule only and the reference for another one only: no rule fits both, so the pair was not compared,
  and the reason says that.
- A report written by an older version: it is read as it is. Its "clear" isn't changed, and nothing recomputes it.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: For every reference the screen MUST decide whether the song could be compared with it in the chosen mode. It could be
  compared when at least one rule that decides hits in this mode fits a line of the song and a line of the reference:
  - *Top line*: both lines have at least 7 notes; or both have at least 6 notes and last at least 8 beats.
  - *Every voice*: the rule of Top line. The melody steps and the melody shape of the voices need as many notes or more, so they add no pair. A
    comparison of the rhythm alone does not count, also when the person asked for the rhythm only.
  - *All tracks together*: the song has a line, also one formed from several tracks, with at least 8 notes and 3 different pitches, and the
    reference has a line with at least 8 notes, 8 beats and 3 different pitches.
- **FR-002**: With at least one reference and no hit, the result MUST be `not_compared` when no reference could be compared,
  `not_all_compared` when some could and some could not, and "clear" only when all could.
- **FR-003**: A hit MUST stay a hit, whatever could not be compared. The thresholds and rules that decide a hit don't change.
- **FR-004**: `not_screened` MUST keep its present meaning: no reference was given, or no screened note starts in the chosen bars.
- **FR-005**: When at least one reference could not be compared, the report MUST list each of them, in the order in which they were given,
  with its name, one of the reasons below and a sentence. When all could be compared, the list MUST be absent, and the report
  MUST have the same bytes as before this change. Reasons, the first that applies:
  `song_no_pitched_notes`, `reference_no_pitched_notes`, `song_too_short`, `reference_too_short`, `no_common_rule`.
  When only chosen bars or tracks were screened, the sentences say "the chosen part of the song" instead of "the song". The reason words stay.
- **FR-006**: The window, the command and the assistant tool MUST show or give the new results and the list. The published
  list of possible results MUST name all five. The sentence that describes the assistant tool `score.screen` isn't changed here: the owner decides it, and it joins
  together with this feature and MG-4007. The exported file is the same report.
  The command ends with the same exit code (0) for all five results.
- **FR-007**: The comparison of detectors MUST give "unknown" with a reason for a screen that ended `not_compared`, and no score.
- **FR-008**: The evidence program for near-duplicates (E32) MUST count a pair as found by the screen only when one of its two results is "hit" (or
  "flagged", a word that only the planted records of an old test hold). Every other known word counts as not found, because the study's recall is
  taken over all planted copies and its registered rules allow no exclusion by a value (ruling 401). A word that the program doesn't know stops the
  analysis and is named. A pair without any measured value keeps the score 0.0 and stays in. When a record holds a pair without a measured value, or a result
  other than "hit", "clear" and "flagged", the result MUST say how many (`pairs_not_compared`: by the guard and by the screen, each split into planted copies
  and negative pairs); otherwise the field is absent and the result is the same as before.
- **FR-009**: No stored report, record or fixture may be rewritten. An old report keeps its words, and readers accept them.
- **FR-010**: When MG-3007 and MG-3379 join (they add a count of the references that were eligible), that count MUST be the number of
  references that could be compared. When it is zero, the largest overlap MUST be given as unknown, not as 0. The published descriptions of the
  command and the tool then allow null for `max_overlap`. Whichever of the branches joins second makes this change; a check in this feature turns red
  until it is made.

- **FR-011**: E32 is a registered study. Its recorded results MUST NOT be changed, and its recorded runs MUST NOT be counted again with the
  new count. Only a run that starts with a version holding this feature uses the new count. A recorded run is checked with the version that
  recorded it. The program doesn't refuse an old run by itself; this is a rule for the people and the sessions that run the study.

### Named change of older tests

Three places in passed tests expect "clear" for a pair that could not be compared. They change with this feature, and nothing else does:

| Test | Case | Before | After | Reason |
|---|---|---|---|---|
| core.r6_screen (MG-669) | a line of 6 notes, 3 beats, against itself | clear | not_compared | no rule of Top line fits 6 short notes |
| the combined mode's span test (MG-3806) | the whole reference is 7 notes, 7 beats or 2 pitches | clear | not_compared | the mode can never hit such a reference |
| the combined mode's two tests with the "unrelated" reference (MG-3806) | the reference lasts 4 beats | clear | not_compared | the mode needs 8 beats |

### Key Entities

- **Result**: one word per report: `hit`, `clear`, `not_all_compared`, `not_compared`, `not_screened`.
- **Reference left out**: the reference's name, the reason word and the sentence.

## Visible wording (for the owner; not approved)

- Window: "Outcome: not compared. No reference could be compared with the song in this mode."
- Window: "Outcome: not all compared. No shared passage was found, but some references could not be compared."
- Window, heading of the list: "References that were not compared"; each line: "- <name>: <sentence>"
- Sentences in every report:
  - "the song has no pitched notes to compare"
  - "the reference has no pitched notes to compare"
  - "no line of the song reaches the minimum of this mode (<minimum>)"
  - "no line of the reference reaches the minimum of this mode (<minimum>)"
  - "no rule of this mode fits both the song and the reference (<minimum>)"
  - minimum for Top line and Every voice: "7 notes, or 6 notes over 8 beats"; for All tracks together, for the song "8 notes with 3 different pitches", for
    the reference "8 notes over 8 beats with 3 different pitches"
  - with chosen bars or tracks: "the chosen part of the song" in place of "the song"
- Not in this feature: the description of the assistant tool `score.screen` still says "and outcome hit or clear". The new sentence waits for the owner.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In all three modes, 0 of the reports in which no reference could be compared say "clear".
- **SC-002**: In every report without a hit, the number of references listed as left out plus the number compared equals the number given.
- **SC-003**: Every report in which all references could be compared is byte for byte the report of the version before.
- **SC-004**: Each of the eight readers named in User Story 3 gives the new word, or its own word for "unknown", for a pair that could not be
  compared, and none of them says "clear" or counts a hit. The bundle export and the search for varied songs copy the word as it is.

## Planted faults

| Point | Fault put back | Must turn red |
|---|---|---|
| US1-1, FR-002 | the result is "clear" whenever a reference exists and nothing hit | core.mg5009.nothing_compared |
| US1-4, FR-001 | 6 notes are always too short | core.mg5009.limits |
| US1-5, FR-001 | All tracks together uses the limits of Top line | core.mg5009.limits |
| FR-001 | rhythm alone counts as compared | core.mg5009.limits |
| US2-1, FR-005 | the drums-only reference beside a good one isn't named | core.mg5009.some_compared |
| US2-2, FR-003 | a left-out reference turns a hit into `not_all_compared` | core.mg5009.some_compared |
| US2-3, SC-003 | the list is written also when it is empty | core.mg5009.same_bytes |
| US3-1 | the window shows "not screened" | backlog.mg5009.window_not_compared |
| US3-2 | the tool's list of possible results holds only hit and clear, so its own check refuses the answer | core.mg5009.readers |
| US3-3, FR-007 | the detector comparison turns the new word into "no match" | core.mg5009.readers |
| US3-4, FR-008 | every word except "clear" counts as found | research.r7_equiv_e32, evidence.mg5009.e32_only_hit |
| FR-008 | an unknown word counts as not found | research.r7_equiv_e32, evidence.mg5009.e32_only_hit |
| FR-005 | with chosen bars the sentence says "the song" | core.mg5009.nothing_compared |
| FR-001 | a line ends with its last note, not with its latest end | core.mg5009.limits |
| FR-007 | the score 0.0 stands beside "unknown" | core.mg5009.readers |
| US3-5, FR-008 | a pair without a value is left out, or isn't counted | research.r7_equiv_e32 |

## Assumptions

- In the mode All tracks together `local_summary` still says "no local match" for a reference that was left out. This stays until MG-4008.
- The names `not_compared` and `not_all_compared` are used rather than research's `not_screened` and `not_all_screened`, because the lead asks for a
  name of its own, `not_screened` already means "no reference", and MG-4006 uses the same two words for albums. This can be changed
  until the feature joins.
- Three different pitches count as part of "long enough" in All tracks together: a reference on two pitches can never hit there, so
  "clear" would say more than the check can know.
- A line is judged as a whole. A long line whose fast parts can't reach 8 beats still counts as compared, because the rules did run on it.
- The published error counts (false hits and misses) count hits only and don't change.
- Showing a full copy below the minimum of All tracks together as a "short match" belongs to MG-4008, the mode for more routes to MG-4007, the
  time grid to MG-4009, albums to MG-4006. The album report itself calls a pair "clear" when nothing in it could be compared; this
  stays until MG-4006.
- This feature joins only together with the owner's sentence for `score.screen` and MG-4007.
- The reference guard's own pass rule isn't changed: it asks only whether an alarm fired. Its record shows the new word.
