# Feature Specification: Non-chord tones are classified by position and resolution, and only unexplained ones are flagged

**Feature Branch**: `feat/spec-ahead-9` (spec ahead)
**Feature id**: MG-3380 (Full-review group DRAFT-10b, 4 asks; scheduling group R7-G099, studio CLI)
**Created**: 2026-12-22
**Status**: Draft
**Input**: DRAFT-10b "Non-chord tones classified by position and resolution": passing, neighbour and suspended notes are
classified with the reason, not flagged as wrong.

## What exists on main

- MG-3320 `studio harmony notes` lists every note that is not a tone of the chord heard in its bar, by place only; it
  does not say why the note is there.
- MG-2039 judges each note over every chord under it; MG-3375 (spec ahead) lists those parts as segments with
  `chord_tone` true or false (`studio adherence --segments`).
- Nothing on main classifies passing, neighbour or suspended notes. The counterpoint specialist checks prepared suspensions only while generating.

## Clarifications

### Session 2026-12-22

Autonomous run; each answer is the recorded default (reversible lead-level choice, spec ahead).

- Q: Which note is "previous"? → A: the last note of the track that starts before this note's start (ties broken by
  lower pitch); "next" is the first that starts after it (ties by lower pitch).
- Q: Can a segment that starts inside a note (after a chord change) be passing, neighbour or appoggiatura? → A: no;
  those describe how a note is approached, so only the note's first segment can take them; a later non-chord segment
  under a new harmony is a suspension or unexplained.
- Q: Must a suspension's earlier part be a chord tone? → A: yes (prepared); an unprepared held note over a new chord is
  unexplained.
- Q: What does a passing or neighbour tone need from its neighbours? → A: the previous and next notes are chord tones
  of the chords sounding at their own onsets; an uncovered neighbour note does not count as a chord tone.
- Q: What does the text output add? → A: on each track's `--segments` line, ", flagged F".

### Session 2026-12-23 (after the independent reading)

- Q: Against which chord is a resolution judged? → A: always the chord sounding at the onset of the note it resolves to, for
  a suspension and for an appoggiatura.
- Q: What if a chord is written again under a held non-chord tone (a new event, the same pitch classes)? → A: MG-3375 cuts
  the note there, but the harmony did not change, so the later part takes the class, reason, resolution and flag of the part
  directly before it.
- Q: Can a suspension resolve to a note that starts before the suspended part does (overlapping notes of one track)? → A: no;
  what sounded earlier does not resolve it.
- Q: What do the counts say of a track that is not judged (no chord map, or no chord under it)? → A: `non_chord` and
  `flagged` are null and the text line has no ", flagged F": 0 would read as "nothing wrong".
- Q: Which public page names this, and what must it say? → A: docs/cli/README.md (`studio adherence`) and docs/mcp/README.md
  (`evaluate.adherence`), with the limit: in a track that plays chords (pad, comp) "previous" and "next" are single notes of
  a chord, so the classes mean little there.

## Which source ask each criterion stands for

| AC | Source ask | What it adds | Covered by |
|----|-----------|--------------|------------|
| AC-1 | CX007-0206 (assertion outline) | A resolving suspension is advisory; an unresolved wrong pitch is flagged. | US1 |
| AC-2 | CX008-0010 (cycle c02, bass common practice) | Walking-bass passing tones are classified, not counted as failures. | US2 |
| AC-3 | CX015-0259 (citation health, literature) | Each class carries its reason and the note it resolves to. | US1, US2 |
| AC-4 | codex-wave-019:33 (11.7.69 case 10) | A suspension held across a chord change and resolving after it: the first segment fits, the second is "suspension, resolves to B". | US1 |

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A suspension is explained, a wrong note is flagged (Priority: P1)

A person reads the chord fit segments of a song. The melody holds C from a C major bar into a G major bar and then
steps down to B. The C-chord segment fits; the G-chord segment is "suspension, resolves to B", advisory. In another
bar a melody note that is neither approached nor left by step and is not a chord tone is flagged.

**Why this priority**: counting every non-chord tone as wrong punishes ordinary voice leading.

**Independent Test**: fixture A (4/4; bar 1 C major, bar 2 G major, no planned tensions; melody C held from the start of
bar 1 to beat 2 of bar 2, then B to the end of bar 2) and fixture B (4/4; bar 1 C major, no planned tensions; melody quarter notes C, F sharp, C, E: the F sharp on beat 2
is approached and left by a leap of six semitones).

**Acceptance Scenarios**:

1. **Given** fixture A, **When** the person runs `studio adherence --segments`, **Then** the C note has two segments:
   the C-major one with `chord_tone` true, and the G-major one with `chord_tone` false, `class` "suspension", `reason`
   "held from the previous chord, where it was a chord tone, and resolves by step down", `resolves_to` {pitch B,
   start}, `flag` "advisory".
2. **Given** fixture B, **When** run with `--segments`, **Then** the F sharp segment has `class` "unexplained",
   `flag` "flagged", and the track counts 1 flagged tone.
3. **Given** fixture A, **When** run without `--segments`, **Then** the output is unchanged (as MG-3375 FR-004).
4. **Given** one bar of C major (4/4, no planned tensions) with melody quarter notes E, G, D, C, **When** run with
   `--segments`, **Then** the D on beat 3 (reached by a leap up from G, left by a step down) has `class` "appoggiatura" and
   `resolves_to` {pitch C, start}.
5. **Given** one bar of C major (4/4, no planned tensions) with melody quarter notes C, D, C, E, **When** run with
   `--segments`, **Then** the D on beat 2 has `class` "neighbour" and its reason does not say "accented".
6. **Given** fixture A, **When** an assistant calls evaluate.adherence with its plan and segments true, **Then** instrument holds the same
   class, reason, resolves_to and flag as the command (FR-006).

### User Story 2 - Walking-bass passing tones are classified (Priority: P1)

A bass player reads the segments of a walking bass and sees its passing notes explained, not counted as mistakes.

**Why this priority**: without it every walking bass looks worse than a plain one.

**Independent Test**: two bass lines over the same harmony (four bars, C major, F major, G major, C major, one chord
per bar, no planned tensions, 4/4): a root-fifth bass in half notes (C G | F C | G D | C G) and a walking bass in
quarter notes (C D E G | F G A C | G A B D | C D E C), whose beat-2 notes D, G, A, D are passing tones.

**Acceptance Scenarios**:

1. **Given** the walking bass, **When** run with `--segments`, **Then** each non-chord tone is `passing` (or
   `neighbour`) with its reason, the track's flagged count is 0, and `non_chord` counts them by class.
2. **Given** the root-fifth bass, **When** run with `--segments`, **Then** it has no non-chord tones and a flagged
   count of 0, so the walking bass is not judged worse for its passing tones.

### Edge Cases

- A non-chord segment with no previous or no next note in the track: only the classes that need the missing note are
  ruled out; with none left it is `unexplained`.
- A note whose next note starts before it ends (overlap in one track): the next note is the next by start after this
  note's start; ties broken by lower pitch.
- A chord written again (a new event with the same pitch classes) cuts the note too: a later part of a note whose chord has
  the same pitch classes as the chord before it takes the class of the part directly before it, when that part has one.
- A suspension whose next note starts before the suspended part: `unexplained`.
- An uncovered segment (no chord): not classified (no `class` key), as it is not judged.
- A chord tone: no `class` key at all.
- A suspension whose next note is not a step down or up to a chord tone: `unexplained` (an unresolved suspension is a
  wrong-sounding hold), flagged.
- Percussion and unpitched tracks: no segments (MG-3375).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: With `--segments`, each covered segment with `chord_tone` false MUST carry `class`, `reason`, `flag` and,
  where the class has one, `resolves_to` {pitch, start}.
- **FR-002**: The classes MUST be decided in this order, using the note's previous and next note in the same track,
  "step" meaning 1 or 2 semitones and "strong" meaning the onset reading's strong-beat rule (bar start, or beat 3 in a
  bar of 4). A chord written again with the same pitch classes is no change of harmony: a later part under it takes the class
  of the part before it, so the note keeps one class. Otherwise:
  1. `suspension`: the segment starts at a chord change inside the note, the note was a chord tone of the chord before
     (prepared), and the next note is a step down or up to a tone of the chord sounding at that next note's onset
     (`resolves_to`; the reason says "down" or "up").
  2. `passing`: the segment starts at the note's start; the previous and next notes are chord tones of their own
     chords and both a step away, on opposite sides (the line keeps its direction); the reason adds "accented" when
     strong.
  3. `neighbour`: as passing, but the previous and next notes have the same pitch (the line returns); "accented" when
     strong.
  4. `appoggiatura`: the segment starts at the note's start on a strong position, the note is approached by a leap
     (more than 2 semitones) and left by step in the opposite direction to a tone of the chord sounding at that next note's
     onset (`resolves_to`).
  5. `unexplained`: none of the above.
- **FR-003**: `flag` MUST be "advisory" for classes 1-4 and "flagged" for `unexplained`.
- **FR-004**: Each track MUST carry, with `--segments`, `non_chord` {suspension, passing, neighbour, appoggiatura,
  unexplained} counts and `flagged` (the unexplained count), both null when the track is not judged; the text line of a
  judged track adds ", flagged F".
- **FR-005**: The chord at a tick and the chord-tone rule MUST be MG-2039's; MG-3375's segments, shares and the default
  output MUST NOT change.
- **FR-006**: MCP `evaluate.adherence` with `segments` MUST give the same keys.
- **FR-007**: Only these documented common-practice classes are used; no style-specific rule and no metric registry
  row is added (decision 325).

### Key Entities

- **Classified segment**: an MG-3375 segment that is not a chord tone, with its class, reason, flag and resolution.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Fixture A gives exactly one advisory suspension resolving to B and 0 flagged tones.
- **SC-002**: Fixture B gives exactly 1 flagged tone.
- **SC-003**: The walking bass gives 0 flagged tones and exactly 4 passing tones (the beat-2 D, G, A, D); the
  root-fifth bass 0 non-chord tones.
- **SC-004**: Outputs without `--segments`, and MG-3375's segment fields and shares, are unchanged.

## Assumptions

- Depends on MG-3375 (segments and `--segments`); implement on top of it.
- "Previous" and "next" note are in the same track only; other voices are not consulted.
- Echappée, cambiata, anticipation and pedal tones are not classified; they come out `unexplained` until research asks
  for them (out of scope: style rules beyond documented ones).
- MG-1054 (key-level chromaticism findings) is related; its findings are not changed.
- The studio window's view of classes goes to the studio window slot as a split.
