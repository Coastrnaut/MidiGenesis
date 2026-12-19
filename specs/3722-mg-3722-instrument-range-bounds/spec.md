# Feature Specification: instrument range bounds and role mapping for the range check

**Feature Branch**: `feat/mg-3716-3718-v4-gates`

**Created**: 2026-12-19

**Status**: Draft

**Input**: User description: "MG-3722. Instrument range bounds and roles (owner decision 302 with Music's range fix;
research chart2 §18.1-18.4; research proposal P3). Bass 23-67. Synth basses open like pads (no bounds). Guitar 35-88;
industrial lead guitar up to 91. Winds and brass per GM program. Pads and synths open. Piano unchanged. Cite a standard
instrument-range source per bound in the spec. A lane's role comes from its GM program, not its role word: a planted
lane named winds with a bass program gets bass bounds; a per-lane role census of v1 is reported and no lane's range
margin exceeds 12 st without a role diagnostic. List every reader whose output changes; version every moved golden or
fixture explicitly. AC-1 each bound cites a source; AC-2 readers listed and changed outputs versioned; AC-3 §9 rerun
reports v1 165 before and after; AC-4 role mapping no longer assigns winds bounds to non-wind lanes."

## Background

The C0 range report (chart2/s9-range-c0.md) showed that the range fault of the CHART gate is mostly a bounds problem:
bass 28..67 (a four-string low E) refuses five-string and synth basses; guitar 40..83 (the nylon-guitar default) refuses
24-fret necks; every wind lane gets the flute's 60..96; pads get 36..96 although a synthesised pad has no physical
range. Margins up to 60 semitones on "winds" and 43 on "guitar" show that the lane's generic role word picked the wrong
instrument. Research proposed new bounds (§18.4) and that a lane's instrument come from its General MIDI program (P3);
the owner approved them with Music's range fix (synth basses open, industrial lead guitar to 91) as decision 302.

## Clarifications

### Session 2026-12-19

Autonomous run (CLAUDE.md "work autonomously"): each answer is the recommended default, recorded as a reversible lead
decision.

- Q: Which readers take the new bounds: every user of the shared instrument table, or the range check only? → A: The range check of the CHART (`target check`, `target score`, their located faults) and a new `target lanes` report. The generation, arrangement, MGL lint, voice-leading and `analyze`/evaluate gate readers keep the writing ranges of the instrument catalogue, which are targets for writing new parts, not limits for judging existing music; changing them would move generated output, outside decision 302. Each unchanged reader is listed below with its reason.
- Q: What decides a lane's instrument family when its program and its role word disagree? → A: The program (P3); a rules-file lane `program` still overrides the file's program. The role word is reported beside it and a disagreement is a role diagnostic.
- Q: How are GM programs without a named bound (chromatic percussion, organ, ethnic, percussive, sound effects) treated? → A: Chromatic percussion and organ (8-23) take the 88-key keyboard compass 21..108; ethnic, percussive and sound-effect programs (104-127) are open, since no standard range applies to a General MIDI patch of that kind.
- Q: What is "industrial lead guitar"? → A: A guitar-program lane (24-31) whose name contains "lead" (case-insensitive) in a song of the industrial chart dialect, or the industrial dialect's own lead guitar lane name "15 Guitar lead and squeals" in an exported MIDI file.
- Q: Do the drop tunings (MG-3538) still narrow or widen these bounds? → A: No; the new bass and guitar bounds already reach below every supported drop tuning's open string, so the range check ignores the song's tuning.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Real basses, guitars and synths are not out of range (Priority: P1)

Research reruns §9 and the range gate no longer refuses a five-string bass at B0, a synth bass at any pitch, a 24-fret
guitar at E6 or a pad anywhere.

**Independent Test**: planted lanes at each bound edge: bass 23 and 67 in range, 22 and 68 out; guitar 35 and 88 in,
34 and 89 out; industrial lead guitar 91 in, 92 out; synth bass (program 38) and pad (program 89) at 0 and 127 in.

**Acceptance Scenarios**:

1. **Given** a bass-program lane, **When** it plays 23, **Then** no range fault; at 22, one.
2. **Given** a synth-bass or pad or synth-lead program lane, **When** it plays any MIDI pitch, **Then** no range fault.
3. **Given** an industrial chart's lead guitar lane, **When** it plays 91, **Then** no range fault; a non-lead guitar
   lane at 91 has one.

### User Story 2 - The program decides, not the role word (Priority: P1)

A lane named "winds" (rules role winds) with a bass program is checked with bass bounds, and a wind program gets its own
instrument's bounds, not the flute's.

**Acceptance Scenarios**:

1. **Given** a lane whose rules entry says role winds and whose program is 33, **When** it plays 30, **Then** no range
   fault (bass bounds, AC-4).
2. **Given** a tenor saxophone (program 66) lane, **When** it plays 45, **Then** no range fault (flute's 60 no longer
   applies).
3. **Given** a lane out of range by more than 12 semitones, **When** the faults are listed, **Then** the fault line
   carries a role diagnostic naming the program, its family and the lane's role word.

### User Story 3 - Research gets the census and the before/after (Priority: P2)

`midigenesis target lanes FILE --rules R` lists each lane with its program, role word, family, bounds, out-of-range
note count and largest margin, and whether the role word agrees. Research counts the families and disagreements over
the v1 titles, and the combined §9 rerun reports the v1 165 before and after (AC-3).

### Edge Cases

- A lane with no notes: listed in `target lanes`, no fault.
- Drum lanes (channel 10 or drum role): never range-checked, as before.
- Program 0 (no program change in the file) is piano: 21..108, unchanged.
- A rules lane entry with a program overrides the file's program, as before.
- A program outside 0..127 cannot occur in MIDI; a rules-file override outside it is refused by the rules reader, as
  before.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The range check MUST take each non-drum lane's instrument family from its General MIDI program (0-based),
  after a rules-file lane `program` override, never from the lane's role word.
- **FR-002**: The bounds MUST be the table below; "open" means no bound (every MIDI pitch 0..127 is in range).
- **FR-003**: Industrial lead guitar MUST be bounded 35..91 (definition in Clarifications).
- **FR-004**: Each range fault line whose margin exceeds 12 semitones MUST carry a role diagnostic: the program, its
  family and the lane's role word, and whether they agree. The role word agrees when it maps to the program's family:
  bass to bass or synth, guitar to guitar, piano and chords to keyboard, strings to strings, winds to winds, brass to
  brass, pad, lead and arpeggio to synth or keyboard; a role word "other" or a drum role never agrees.
- **FR-005**: `midigenesis target lanes FILE --rules R [--dialect D] [--json]` MUST list, per non-drum lane in file
  order: name, program, role word, family, bounds (or open), notes, out-of-range notes, largest margin, role agreement.
  It writes nothing and exits 0 (2 usage, 3 input or rules error).
- **FR-006**: Every reader whose output changes MUST be listed (Readers below), and every moved golden or fixture MUST
  carry an explicit version note in this spec's Readers section; no hash is rewritten silently.
- **FR-007**: Readers not listed as changed MUST keep byte-identical output.

### Bounds (sounding MIDI note numbers; middle C = 60)

| GM programs (0-based) | Family | Bounds | Source |
|---|---|---|---|
| 0-7 (pianos, e-pianos) | keyboard | unchanged catalogue: 0-3, 6, 7: 21..108; 4, 5: 28..103 | 88-key piano compass A0..C8 (Steinway & Sons model D specification); MG-030 catalogue |
| 8-23 (chromatic percussion, organ) | keyboard | 21..108 | 88-key keyboard compass A0..C8, as above |
| 24-31 (guitars) | guitar | 35..88 | Seven-string guitar low B1 (35) to the 24th fret of the high E string, E6 (88): standard tuning E2 A2 D3 G3 B3 E4 plus low B1 (D. Brewster, Guitar Theory Basics; Gibson/Ibanez 24-fret neck specifications) |
| 24-31, industrial lead | guitar (lead) | 35..91 | 27-fret lead guitars (G6 = 91; Ibanez RG 27-fret specification), Music's range fix, decision 302 |
| 32-37 (basses) | bass | 23..67 | Five-string bass low B0 (23) to the 24th fret of the G string, G4 (67) (Fender/Ibanez 5-string, 24-fret specifications) |
| 38-39 (synth basses) | synth | open | No physical range (research §18.4, decision 302) |
| 40 violin | strings | 55..103 | Adler, The Study of Orchestration, 4th ed. (2016), violin G3..G7 |
| 41 viola | strings | 48..91 | Adler, viola C3..G6 |
| 42 cello | strings | 36..76 | Adler, cello C2..E5 (MG-030 catalogue) |
| 43 contrabass | strings | 28..67 | Adler, double bass E1..G4 (sounding) |
| 44-45, 48-49 (tremolo, pizzicato, ensembles) | strings | 28..103 | Adler, string section compass E1..G7 (MG-030 catalogue) |
| 46 harp | strings | 23..104 | Adler, harp Cb1..G#7 (B0..G#7) |
| 47 timpani | strings | 38..57 | Adler, timpani set D2..A3 |
| 50-51 (synth strings), 54 synth voice, 55 orchestra hit | synth | open | Synthesised: no physical range |
| 52-53 (choir, voice) | voice | 40..84 | SATB compass E2..C6 (Adler, choral ranges) |
| 56 trumpet, 59 muted trumpet | brass | 54..82 | Adler, trumpet in Bb F#3..Bb5 sounding |
| 57 trombone | brass | 40..77 | Adler, tenor trombone E2..F5 |
| 58 tuba | brass | 26..65 | Adler, tuba D1..F4 |
| 60 French horn | brass | 34..77 | Adler, horn in F B1..F5 sounding (MG-030 catalogue) |
| 61 brass section | brass | 34..84 | MG-030 catalogue (horn low to trumpet high) |
| 62-63 (synth brass) | synth | open | Synthesised |
| 64 soprano sax | winds | 56..87 | Adler, soprano saxophone Ab3..E6 sounding |
| 65 alto sax | winds | 49..81 | Adler, alto saxophone Db3..A5 sounding |
| 66 tenor sax | winds | 44..76 | Adler, tenor saxophone Ab2..E5 sounding |
| 67 baritone sax | winds | 33..69 | Adler, baritone saxophone (low A) A1..A4 sounding |
| 68 oboe | winds | 58..91 | Adler, oboe Bb3..G6 |
| 69 English horn | winds | 52..81 | Adler, English horn E3..A5 sounding |
| 70 bassoon | winds | 34..75 | Adler, bassoon Bb1..Eb5 |
| 71 clarinet | winds | 50..91 | Adler, clarinet in Bb D3..G6 sounding (MG-030 catalogue) |
| 72 piccolo | winds | 74..108 | Adler, piccolo D5..C8 sounding |
| 73 flute, 75 pan flute, 76 blown bottle, 79 ocarina | winds | 60..96 | Adler, flute C4..C7 (MG-030 catalogue); the flute compass stands for the other flue programs, which have no standard orchestral range |
| 74 recorder | winds | 72..98 | Soprano recorder C5..D7 (Adler, recorder family) |
| 77 shakuhachi | winds | 62..93 | Standard 1.8 shakuhachi D4..A6 |
| 78 whistle | winds | 74..98 | Tin whistle in D, D5..D7 |
| 80-103 (synth leads, pads, effects) | synth | open | Synthesised (research §18.4) |
| 104-127 (ethnic, percussive, sound effects) | other | open | No standard range for these General MIDI patches |

### Readers

- **Changed**: `target check` and `target score` (range gate row and the located `range` faults, src/analysis/
  v4_target_faults.cpp); new `target lanes` (src/cli/target_cli.cpp). Rules files are not changed by this feature.
- **Unchanged, with reason**: `analyze`/evaluate `gate.range` (src/analysis/analysis.cpp) and `analyze` `ranges`
  (src/cli/main.cpp) report the MGL writing ranges and tunings; MGL lint (src/mgl/lint.cpp), the register planner
  (src/arrange/register_planner.cpp), voice leading (src/theory/checkers_voice.cpp, src/cli/studio/studio_theory.cpp)
  and generation use the catalogue as writing targets; src/analysis/chart_analysis.cpp and src/cli/studio/
  studio_range.cpp read no instrument bounds (their "range" is the metric range profile).
- **Moved goldens and fixtures**: none. The targeted tests (build caa5967027, 23/23) moved no existing golden or
  fixture; this feature only added analysis.range_bounds_program and cli.target_lanes.

### Key Entities

- **Range family**: family name, bounds or open, and the cited source, chosen from the program.
- **Lane report**: name, program, role word, family, bounds, notes, out-of-range notes, largest margin, agreement.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Every bound in the table has a source (AC-1).
- **SC-002**: The planted edge cases of User Stories 1 and 2 pass (analysis.range_bounds_program), and `target lanes`
  lists a planted MIDI file's lanes with family, bounds and agreement (cli.target_lanes).
- **SC-003**: The combined §9 rerun reports the v1 165 CHART before and after and the C0 range refusals under the new
  bounds (AC-3); the per-lane role census of v1 is reported as counts only.
- **SC-004**: No lane of the v1 census has a margin above 12 semitones without a role diagnostic.

## Assumptions

- Ranges are sounding pitches of the General MIDI patch; written transpositions do not apply to MIDI files.
- Evidence: the test log of analysis.range_bounds_program and the combined §9 report in MidiGenesis-tmp/chart2; only
  aggregate counts are committed.
- Offline, deterministic, Qt-free core; the new CLI command reads files only.
