# Feature Specification: The judge names the bar of every finding

**Feature Branch**: `spec/chart-language-n`

**Created**: 2026-12-25

**Status**: Draft

**Input**: MG-4577 (Music; T4). AC-1: every judge finding names its bar.

## Clarifications

### Session 2026-12-25

No person was asked: this was an unattended run. Each answer is the recommended default and can be changed.

- Q: What is a finding? → A: Each line of the judge that isn't a pass: a hold, a remark, or a read-back that isn't ok.
- Q: Some findings have no bar, such as "the song is too long". What then? → A: They say "whole song", or give the line of the chart. Bar 1 is never used as a stand-in.
- Q: Are today's sentences changed? → A: No. The place is added beside them. The sentences are stored in song records and compared with the older judge.
- Q: How many places? → A: The first 6, then "and N more". A program gets the total number.
- Q: Do verdicts change? → A: No. Limits, counts, verdicts and rule names stay.

### Session 2026-12-25, after the second reading

No person was asked, except where the lead is named.

- Q: Stored songs are proved again by making their record anew and comparing it. Doesn't a new field make each old song differ? → A: It would. So a new record
  says that it has places, and a record that doesn't say so is made again without them. (Lead.)
- Q: How is the longest copied run found when the model itself has a bar twice? → A: Each bar is compared with every earlier bar, not only with the first
  equal one. The two sides of a run don't overlap.
- Q: Which bars does a silence name? → A: The first to the last bar that it touches; the same rule as in MG-4575. A bar of which it covers 12 ticks or less
  isn't named.
- Q: The read-back also has the ghost gap, the hat spread, the chop lengths and the horn stabs. Which place? → A: "Whole song" with the lanes: they
  are values over the whole song.
- Q: Is "not measured" or "not applicable" a finding? → A: No. It has no place, like a pass.
- Q: May an AI get the places? → A: No. If a text for an AI has findings, it keeps today's fields only. (Lead.)
- Q: When are two bars equal? → A: By the judge's own comparison: lane, step and pitch of all notes. An empty bar equals nothing and ends a run. (Research.)
- Q: Which bars does the kick and bass read-back name? → A: Those with a pair of notes more than 15 ms apart, the judge's own limit; the first 6 in the order
  of the song, and how many there are. (Lead.)
- Q: Which fields does a place have? → A: Those of the chart checks (ruling 301): `lane`, `section`, `section_bar`, `song_bar`, `places`. No field is
  called just `bar`.
- Q: When does this join? → A: Last, after MG-4575 and MG-4576. (Lead.)

## Background (facts at 59a1d5d98b, by reading)

- No finding of the judge names a bar. Four give clock times: silence (the first only), clashes (up to 6), notes out of range (the first of each
  lane), and the stuck note. One more, for the machine parts of industrial songs, gives the first time.
- Copied bars, equal chorus bars, moments that need three hands, and the read-back lines on stuck notes, very low notes, and kick with bass give no
  place at all.
- The judge knows the bars: it counts them itself, with the changes of metre.
- Its result is stored with each factory song. The sentences of the holds are stored a second time as reasons.

**Words used.** *Bar*: bar of the song, first bar 1, counted with the metre. *Hold*: the judge stops the song. *Remark*: it only tells. *Read-back*:
measured values that the judge prints beside its verdicts.

## Border to other features

- MG-4575 warns of a silence before the render, by the same rule. MG-4576 names notes out of range before the render, by the same list. Both
  speak about a chart; this feature speaks about the judge's result.
- The judge puts a note that sounds up to 12 ticks before a bar line into the next bar. MG-4576 names the bar of the written step. For a note that is
  moved further, for example by `late=-20`, the two can name neighbouring bars. Each is right for what it speaks about: heard and written.
- MG-4024 does the same for MGL warnings.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - I open the song at the bar of a finding (Priority: P1)

**Why this priority**: it is the acceptance.

**Independent Test**: a made-up song for each finding, with the fault in a known bar.

**Acceptance Scenarios**:

1. **Given** a song at tempo 60 with one silence of 3 seconds inside bar 9 and one inside bar 20, **When** it is judged, **Then** the finding names both bars; today it gives the time of the first.
2. **Given** a song whose bars 41 to 48 repeat bars 17 to 24, **Then** the finding on copied bars names that run, the longest one, and how many
   copied bars there are. This holds too when the model repeats itself, as in A B A C D B A E.
3. **Given** a chorus with 9 equal bars from bar 25, **Then** the finding names bars 25 to 33.
4. **Given** clashes, notes out of range, stuck notes, machine notes off the chord, or moments with three hands, **Then** the finding names up to 6 bars
   with the lanes, and how many more there are.
5. **Given** a song that changes from 4/4 to 3/4, **Then** the bars are those that the exported song shows.

### User Story 2 - A finding without a bar says so (Priority: P1)

**Why this priority**: a made-up bar sends the reader to the wrong place.

**Independent Test**: a song that is too short and has a lane without changes in loudness.

**Acceptance Scenarios**:

1. **Given** that song, **Then** both findings say "whole song", and the second also names the lane.
2. **Given** a chart with an unreadable line that goes through the factory's steps, **Then** the finding gives the line of the chart, no bar. A warning
   of the check that has no line says "whole song".
3. **Given** a passed rule, or a read-back that wasn't measured or doesn't apply, **Then** it has no place.

### User Story 3 - Old results stay valid (Priority: P1)

**Why this priority**: stored songs were accepted with these results.

**Independent Test**: judge the kept test songs before and after.

**Acceptance Scenarios**:

1. **Given** any kept song, **Then** verdicts, values, sentences, rule names and the hash of the rules are the same as before.
2. **Given** a stored record without places, **When** it is read, **Then** it is accepted as before, and nothing is written into it.
3. **Given** a program that reads today's fields, **Then** it finds them unchanged; the places are extra.
4. **Given** a song record from before this feature, **When** it is proved again, **Then** nothing differs.
5. **Given** a song record with places, **When** it is proved again, **Then** nothing differs, and a changed place is found.

### Edge Cases

- A note that starts a little before a bar line belongs to the next bar, as the judge already counts.
- A silence over several bars: the first to the last bar that it touches. Notes in bars 1 and 4 only: bars 2 to 3.
- A loop of one bar, eight times: the run is bars 5 to 8 against 1 to 4, because the two sides may not overlap.
- Several clashes of the same two lanes in one bar: one place.
- Two copied runs of the same length: the first.
- Empty bars: they are no copies, as the judge counts today, and they end a run. A copied run of 3 bars in a song with 10 empty bars is still the longest.
- Copied bars: one run is written out; the total is the number of copied bars.
- A silence before the first note: from song bar 1 on.
- Two half bars of one bar with machine notes off the chord: one place.
- Copied single bars, no run: the bar and the bar that it equals.
- A song without notes: every finding says "whole song".
- The kick and bass read-back: each bar with a pair more than 15 ms apart is one place. The swing read-back is a median: "whole song".

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every hold, every remark and every read-back that isn't ok MUST carry a place: bars of the song, a line of the chart, or "whole song".
- **FR-002**: These MUST name bars: silence, copied bars, equal chorus bars, clashes, machine notes off the chord, notes out of range, stuck note, three
  hands; in the read-back stuck notes, very low notes, and kick with bass. Where a lane is concerned, the place MUST name it.
- **FR-003**: These MUST say "whole song": length, too few lanes, own parts, track names and order, missing end, flat loudness; in the read-back
  swing, ghost gap, hat spread, chop lengths and horn stabs, with their lanes. Unreadable lines and warnings of the check MUST give chart lines, or "whole
  song" when they have none. A read-back that is "not measured" or "not applicable" MUST have no place.
- **FR-012**: A place of chart lines MUST have the field `line` and no other.
- **FR-004**: At most 6 places are written out, in the order of the song, and the total number MUST be given. For copied bars the total is the number of copied
  bars. For kick with bass a place is a bar with a pair more than 15 ms apart.
- **FR-005**: Verdicts, values, limits, rule names, the hash of the rules and today's sentences MUST stay the same.
- **FR-006**: The place MUST be in the judge's stored result and beside each stored reason of a hold, as an extra field. Records without it
  MUST stay readable, and no stored record may be changed.
- **FR-008**: A record with places MUST say so by a mark of its own. A record without the mark MUST be proved again without places, so that a song from before
  the feature shows no difference. The rule names of today MUST stay.
- **FR-009**: The longest copied run MUST be the longest stretch in which each bar equals the bar a fixed number of bars earlier. This number MUST be at least the length
  of the stretch. Two bars are equal by the judge's comparison (lane, step, pitch), and an empty bar equals nothing.
- **FR-010**: The bars of a silence MUST come from the rule of MG-4575, by the same code.
- **FR-011**: No text that is sent to an AI may hold a place or the mark. Only today's fields may be sent.
- **FR-007**: A check MUST fail when a rule of the judge exists that has no test with a place or "whole song".

### Key Entities

- **Finding place**: kind (bars, chart lines, whole song); for each place `lane`, `section`, `section_bar`, `song_bar` and the last song bar, or for a chart line only `line`; and `places`, the total
  number.

## Acceptance points and planted faults

| Point | Test turns red when this fault is planted |
|---|---|
| AC-1, FR-001 | silence gives a clock time only |
| AC-1, FR-001 | bars are counted from 0 |
| AC-1, FR-001 | bars are counted as if all were 4/4 |
| AC-1, FR-002 | copied bars give their share only |
| AC-1, FR-002 | the shorter of two copied runs is named |
| AC-1, FR-003 | "too long" gives bar 1 |
| FR-004 | the seventh place vanishes without a number |
| FR-005 | the place is written into the sentence |
| FR-006 | the reason of a hold lacks the place |
| FR-006 | a record without places is refused |
| FR-008 | an old record is proved again with places |
| FR-009 | each bar is compared with the first equal bar only (the run in A B A C D B A E has 2 bars in place of 8) |
| FR-009 | the two sides of a run overlap |
| FR-009 | empty bars count as equal and give the longest run |
| FR-004 | kick with bass names a bar whose pairs are all within 15 ms |
| FR-010 | a silence before the first note has no bars |
| FR-010 | the bar of the next note is named too |
| FR-003 | the line isn't found behind the code that the factory puts in front, so an unreadable line says "whole song" |
| FR-012 | an unreadable line gives its number in the text only, not as `line` |
| FR-003 | a value that wasn't measured says "whole song" |
| FR-011 | the ready text of a place gets into a request to an AI |
| FR-007 | a new rule is added without a case |

## Golden songs

None changes. The judge writes no notes. The expected judge results of the kept songs gain a field and lose nothing.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the judge's findings carry a place; today 0 name a bar.
- **SC-002**: For the made-up songs, 100% of the named bars are the bars where the fault was put.
- **SC-003**: For all kept songs, every field of today is the same before and after. Kept songs are those that the judge's tests make
  (`factory_judge_check`) and the made-up chart of the test that proves records again (`funk-002`).
- **SC-004**: 100% of the test records from before the feature are proved again with 0 differences.

## Visible wording for the owner (not approved)

1. `bars 9, 20`; for a silence over a bar line `bars 2 to 3`
2. `bars 41 to 48 equal bars 17 to 24; 14 copied bars in all`
3. `bar 12 BASS and GTR, bar 13 BASS and EP, and 5 more`
4. `whole song`; with lines of the chart `chart line 9, and the whole song`
5. `whole song, SNARE`
6. `chart lines 14, 22`; `chart line 14`; more than six `..., and 1 more`
7. For one copied bar `bar 2 equals bar 1; 1 copied bar in all`

## Assumptions

- The place stands in a field of its own beside today's sentence. If the owner wants one sentence, the stored texts and the comparison with the
  older judge change too; that would need a new name for the rules.
- Independent of MG-4586. Joins after MG-4575 (it moves the silence rule) and MG-4576 (it moves the ranges).
- "Every finding names its bar" is read as "every finding that has one". The lead may rule otherwise.
