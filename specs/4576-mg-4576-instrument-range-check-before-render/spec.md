# Feature Specification: Notes out of an instrument's range are named before rendering

**Feature Branch**: `spec/chart-language-n`

**Created**: 2026-12-25

**Status**: Draft

**Input**: MG-4576 (Music; T4). AC-1: a note out of range is named with note, bar and lane before rendering.

## Clarifications

### Session 2026-12-25

No person was asked: this was an unattended run. Each answer is the recommended default and can be changed.

- Q: Which range counts, the instrument's or the sound library's? → A: Both, told apart. The instrument's range is always checked. The keys of a render kit are checked when the person names the kit's key map.
- Q: Does a note out of range make the check fail? → A: No. It's a warning. The judge of finished songs keeps its own limits.
- Q: Does each note get a line? → A: No. One line per lane and side (too low, too high), with the notes, the first place, and the number.
- Q: What if a lane has no known range? → A: The check says that the lane wasn't checked. It never says "fine".
- Q: Where do the instrument ranges come from? → A: From the judge's list, so that both agree. This spec sets no new range.

### Session 2026-12-25, after Music's answer and research's reading

The first five answers are the lead's or Music's. The lead has confirmed those on the kit's file, on a map for the other dialect, and on the names.

- Q: Which key map is there for the kit that Music renders with? → A: Music has measured one, in the form `mg.kit.keymap/1`. It stays outside the
  project and is given by its path. It speaks about one kit only. Its numbers aren't in this specification, and tests use a made-up map.
- Q: What does a key mean that the map leaves out? → A: "Not tested". Never "silent", and never "fine". So there are three states: sounds, silent, not
  tested.
- Q: What if the kit isn't the one that was measured? → A: The check says so and judges nothing by the map.
- Q: Which key does the map speak about? → A: The key that is written in the song. A renderer may play it on another instrument or another octave; the map
  only says whether the written note is heard.
- Q: How does a lane of the chart find its lane in the map? → A: By the lane number. Real maps name lanes like "11 Chord chops guitar", not "GTR".
  Comparing words gives the chord guitar no lane at all, and gives other lanes a wrong one.
- Q: How does the program learn which kit will be used? → A: The person may give the kit's file; its hash is compared with the one in the map. Without the
  file the map is used, and a line says that the kit wasn't compared.
- Q: What if a map for the other dialect is given? The numbers mean other instruments there. → A: It's recognised by its lane names, named, and not used.
- Q: How does this stand beside `studio chart check --lanes`? → A: That check stays. It compares a chart with a list of lanes that the caller writes, and
  calls a note outside an *error*. This one needs no list and only warns. One chart can therefore get an error there and a warning here.
- Q: Which names do the warnings have? → A: `chart.range.instrument`, `chart.range.kit_silent` and `chart.range.kit_untested` (lead). Until now this prefix stood for
  errors only; from here on it holds warnings too.
- Q: Which bar does a copied or layered note have? → A: That of its own written step, the layer's `later=` included. A TAKE note: that of its own start. (Research.)
- Q: `LANE GTR name="09 Guitar"` renames a track. Which number counts for the map? → A: The one in the dialect's own list, never the chart's `name=`. (Research.)
- Q: Two patterns put the same note at one place, and the export writes one. How many count? → A: One: only notes that the export writes. (Research.)
- Q: Which fields does a place have? → A: The same in all four checks (ruling 301): `lane`, `section`, `section_bar`, `song_bar`, `places`, with `line` and `message`
  beside it. No field is called just `bar`.
- Q: Does an export of a chart without a finding now print "No kit was checked"? → A: No: it stays silent, as today. `chart lint` prints the line, and
  the export does when it has a range warning or a key map was given. No person was asked.
- Q: Must this wait for another chart feature? → A: No. It needs neither `CHART 4` nor MG-4575. The place of a finding is made here, and MG-4575 uses it.

## Background (facts at 59a1d5d98b, and by run on the read-only build of fc642405e1)

- A chart with VIBES on E3 (the instrument starts at F3) and GTR on A#5 gives no message in `chart lint` or `midi-export`.
- The judge of finished songs has ranges for 20 lanes of the funk dialect and none for industrial. It gives the number of notes and the time of the
  first, not the note, and only when it's called.
- `studio chart check --lanes FILE` and the MCP tool `chart.check` compare a chart with a list of lanes that the caller gives, with lowest and highest
  note. A note outside is the error `chart.lane.out_of_range`, with line, lane and note, without a bar. Nobody has to give such a list, and
  without one nothing is said.
- A render kit can be silent on keys that the instrument has. The project has a file form for that (a key map) and two maps, both for industrial.
  A separate command compares a finished song with a map. The funk kit that Music renders with has no map in the project.
- That command finds the map's lane by words of the track name. By research's script, with a map that names lanes by their codes, the chord guitar
  gets no lane, and synth bass, lead guitar, electric piano and tenor sax get the lane of another instrument.
- Music reports finished renders with notes on keys where the kit is silent, most of them chord-guitar notes above its last sounding key. Nothing
  warned about them.
- Music's check of a render looks for silent seconds, so single silent notes inside a chord pass it.

**Words used.** *Lane*: one instrument line of a chart. *Instrument range*: lowest and highest note that the instrument plays. *Key map*: a file that
tells, for each lane of one render kit, which keys sounded and which were tested. *State of a key*: it *sounds*; it's *silent* (tested, and
below the map's limit for a sounding key); or it's *not tested* (the map leaves it out). *Lane number*: the number in front of a lane's name, such as 11 in "11 Chord chops guitar".

## Border to other features

- **`studio chart check --lanes`** (exists): the caller's own list, an error, used where a kit list is part of a check. It keeps its code, its severity
  and its rules. Here: the project's instrument list and a measured map, a warning, used before each export. Where both run, the error counts.
- **`studio sound check`** and `factory post --keymap` (exist): compare finished music with a key map and can hold a song. They keep their rules here. That
  they find lanes by words, and so can miss GTR, is MG-4847.
- MG-4575 adds four other warnings. The place (section, bar, song bar, lane) and the list of warnings are the same. Whoever joins first makes them,
  the other uses them.
- MG-4577 changes how the judge names a range finding. Ranges and verdicts stay the same there and here.
- MG-4586 and MG-4501 (`CHART 4`): no connection. This feature reads charts of every version that the program reads.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - I'm told which notes the instrument can't play (Priority: P1)

**Why this priority**: it is the acceptance, and a render costs far more time than a check.

**Independent Test**: a chart with VIBES on E3, F3 and F6 in two bars.

**Acceptance Scenarios**:

1. **Given** that chart, **When** it is checked, **Then** one warning names VIBES, section and bar, song bar 1, the note E3, the lowest note F3, and 2
   notes in bars 1 and 2.
2. **Given** F3 and F6, the exact ends of the range, **Then** they aren't named.
3. **Given** a use of the pattern with `up=12`, **Then** the sounding notes count, not the written ones.
4. **Given** a lane with notes too low and notes too high, **Then** two warnings.

### User Story 2 - I'm told which keys my kit doesn't sound (Priority: P2)

**Why this priority**: the note is playable, so nothing else finds it.

**Independent Test**: a made-up key map with the lane "11 Made-up chord guitar": keys 40 to 84 tested, 40 to 80 sounded. The guitar's own range goes up to E6 (key 88). A chart in which GTR plays G#5 (key
80) and A5 (key 81) in bar 1, and A5 again in bar 2.

**Acceptance Scenarios**:

1. **Given** chart and map, **Then** one warning names GTR, A5, "silent", section and bar, song bar 1, 2 notes in bars 1 and 2, and the map. G#5 isn't
   named.
2. **Given** a note on C#6 (key 85), which the map leaves out, **Then** the warning says "not tested". It says neither "silent" nor "fine".
3. **Given** a map that lists only keys that sounded and says nothing about the tested ones, **Then** every other key is "not tested".
4. **Given** that map, whose lane is named by a number and other words than the track, **Then** GTR is compared with lane 11 and with no other lane.
5. **Given** the line `LANE GTR name="09 Guitar"`, **Then** GTR is still compared with lane 11.
6. **Given** a map with a lane "09 Synth bass" and none for BASS, **Then** BASS is "not checked"; it's never compared with lane 9.
7. **Given** the kit's file, and a map with another hash for the kit, **Then** a line says that the map belongs to another kit, and no key is judged by
   the map. The instrument ranges are checked all the same.
8. **Given** a map without the kit's file, **Then** the map is used, and a line says that the kit wasn't compared.
9. **Given** a map whose lanes are those of the industrial dialect, and a funk chart, **Then** a line says so, and no key is judged by the map.
10. **Given** a lane that isn't in the map, or whose number stands there twice, **Then** one line says that the kit wasn't checked for it.
11. **Given** no map, **Then** only story 1 holds, and one line says that no kit was checked.
12. **Given** a map that can't be read, **Then** the command says so and ends as with any unreadable file.

### User Story 3 - Nothing is said about notes that don't sound (Priority: P2)

**Why this priority**: false warnings get ignored, and then the true ones too.

**Independent Test**: E3 on VIBES in a bar that is muted, and E3 on beat 1 of bar 2.

**Acceptance Scenarios**:

1. **Given** notes that a mute, `over` or a TAKE has removed, **Then** they aren't named.
2. **Given** drum lanes, **Then** the instrument range isn't checked, and nothing is said about it. The key map is checked if it lists the lane.
3. **Given** the industrial dialect, **Then** one line says that no instrument range is known for its lanes.
4. **Given** a note on beat 1 of bar 2 that sounds a little early, by looseness, by `late=-50` or by swing, **Then** the warning names bar 2.

### Edge Cases

- A bend: the struck note counts, not the bent pitch.
- The bar is that of the written step, not of the sounding start. A TAKE note has no written step; the bar is that of its own start.
- A copied or layered note has the bar of its own written step, the layer's `later=` included. With `later=16` the copy of a note in bar 1 is in bar 2.
- A `LANE` line gives a track another name: the lane keeps the name and number of the dialect's list.
- The same note from two patterns at one place: the export writes one, so one counts. A note that the export leaves out is never named.
- `midi-export --reader-check` writes no song and stays as it is: it prints no range line, and `--keymap` or `--kit` with it is a usage error.
- A note that `up=` lifts above key 127 isn't written into the song, as today. It isn't named here.
- The lane FX plays from 0 to 127: no note of it can be outside its range.
- A renderer that plays some notes on another instrument or octave: the written key counts, as in the map.
- The numbers of the lanes agree, but the map's words are other ones: the number counts. The warning names the map's lane, so that a wrong map is seen.
- A lane that both warnings hit with the same note: only the instrument warning; the kit warning lists the others.
- A map that moves keys (a shift): the key after the shift is looked up; the warning names the written note.
- More than 6 different notes in one line: 6 and "and N more". More than 6 bars: the same.
- When a map counts as one for the other dialect: more of its lane names are exactly the track names of the other dialect than of the chart's own.
  A map with none of either is used, by its lane numbers.
- A TAKE lane: its notes are checked like all others.
- A chart that can't be read: the error comes alone.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Before any render, the check of a chart and the export MUST name the sounding notes outside their lane's instrument range: one
  warning for each lane and side, with note names (at most 6, and how many more), lane, section, bar and song bar of the first place, the limit,
  the number of notes, and the song bars (at most 6, and how many more).
- **FR-002**: The ranges MUST be the judge's. There MUST be one list for the judge and for this check. `studio chart check --lanes` keeps the
  list that its caller gives.
- **FR-003**: When a key map is given, both commands MUST also name each sounding note whose key is silent in it, and each whose key is not tested, in
  two separate warnings.
- **FR-004**: One line MUST list the lanes with notes that weren't checked: against the instrument, melodic lanes without a known range ("no range known");
  against the kit, lanes without a sure entry in the map. Drum lanes have no instrument range, and nothing is said about that. `chart lint` gives this line always; the export only with a
  finding or a key map.
- **FR-005**: The range checks MUST look at the notes as they sound after mutes, `over`, TAKE and transposition, and count only those that the export
  writes. The place MUST be the bar of the note's own written step, `later=` of a layer included; for a TAKE note, of its own start.
- **FR-006**: The warnings MUST NOT change exit codes, strict mode, the judge's verdicts, stored records, or any note. No note is moved.
- **FR-013**: The severity of a finding, not the prefix of its name, MUST say whether it's an error: names with `chart.range.` hold errors and, from here on, warnings.
  The chart page MUST say so.
- **FR-007**: The JSON answer MUST carry severity, line, message, lane, notes, limit, number, song bars, the place
  (`lane`, `section`, `section_bar`, `song_bar`, `places`), the map's lane, and the name and hash of the key map with the result
  of the kit's comparison.
- **FR-008**: The map MUST be a file in the form `mg.kit.keymap/1`, given by its path. A key is *silent* only if the map says that it was tested and it didn't
  sound. Every other key without sound is *not tested*, also in a map that doesn't say what was tested.
- **FR-009**: A lane MUST be found in the map by its exact code or exact track name, else by its lane number. Name and number come from the dialect's
  own list, never from the chart's `name=`. Words of a name MUST NOT be compared. If two entries have
  the same number, or none has it, the lane isn't checked.
- **FR-010**: When the kit's file is given and its hash isn't the one in the map, or the map's names are those of the other dialect, a line MUST say so, and no key may be
  judged by the map. When the kit can't be compared, because no file is given or the map has no hash, a line MUST say this, and the map is used.
- **FR-011**: The export MUST print the warnings after its last possible refusal, so that the reason of a refusal stays the first thing in the error output.
  A key map or kit file that can't be read MUST be refused before the song is written. A chart without a finding and without a key map MUST be exported without
  a new line.
- **FR-014**: Because of this silence, the help of `midi-export` and the chart page MUST say that no range line from the export doesn't mean that every note sounds, and that
  `chart lint` names what wasn't checked.
- **FR-012**: The feature MUST work without `CHART 4` and without MG-4575.

### Key Entities

- **Range finding**: lane, side, notes, limit, place, number, song bars, kind (instrument, kit silent, kit not tested), the map's lane.
- **Key map**: lanes with number and name, keys that sounded, keys that were tested, a shift, drum names as a remark, and the hash of the kit's file.

## Acceptance points and planted faults

| Point | Test turns red when this fault is planted |
|---|---|
| AC-1 note, FR-001 | only a number of notes is given |
| AC-1 bar, FR-001 | the bar of the section stands for the song bar |
| AC-1 lane, FR-001 | the lowest allowed note itself is named |
| FR-002 | one limit of the check differs from the judge's |
| FR-003, FR-008 | a key that the map leaves out counts as silent |
| FR-003, FR-008 | a key that the map leaves out is passed over as fine |
| FR-008 | a map without a word on tested keys makes all other keys silent |
| FR-003 | key 80 is named, or key 81 isn't |
| FR-009 | lanes are found by words (GTR gets none; synth bass gets the bass) |
| FR-009 | the number in the chart's `name=` is used |
| FR-001 | a note that two patterns put at one place counts twice |
| FR-005 | the copy of a layer with `later=16` gets the bar of the note that it copies |
| FR-011 | the song is written before an unreadable map is refused |
| FR-014 | the help says nothing about a silent export |
| FR-011 | a clean export prints a line |
| FR-009 | of two entries with the same number the first is taken |
| FR-010 | a map with another kit's hash is used all the same |
| FR-010 | an industrial map is used by its numbers for a funk chart |
| FR-010 | nothing is said when the kit isn't compared |
| FR-007 | the JSON answer lacks the map's hash |
| FR-011 | the warnings are printed before a refusal |
| FR-005 | the bar of the sounding start is given (an early note on beat 1 of bar 2 gets bar 1) |
| FR-004 | an unknown lane is passed over without a word |
| FR-005 | the written note is judged in place of the sounding one |
| FR-005 | a muted note is named |
| FR-006 | a range warning makes strict mode refuse |
| FR-006 | a range warning is counted in the check that is stored with a factory song |
| FR-006 | a note out of range is moved by an octave |
| FR-013 | a range warning is given with the severity error |

## Golden songs

None changes. The feature writes words, no notes.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the example, 100% of the notes out of range are named before rendering; today 0.
- **SC-002**: For each of the 19 funk lanes with limits, the lowest and highest note give no warning, and the next note beyond each does. FX has none.
- **SC-005**: With the made-up map, 100% of the notes on silent keys are named as silent, 100% of those on untested keys as not tested, and none on
  sounding keys.
- **SC-006**: With a map that names all 27 funk lanes by number and words, all 27 lanes are compared with the entry of their own number.
- **SC-003**: On the test charts, the number of notes out of range equals the judge's number.
- **SC-004**: All exported test songs keep their bytes.

## Visible wording for the owner (not approved)

1. `VIBES, section "A" bar 1 (song bar 1): E3 is below F3, the lowest note of the instrument (2 notes, song bars 1, 2)`
2. `GTR, section "A" bar 1 (song bar 1): A5 makes no sound in this kit (2 notes, song bars 1, 2; key map NAME, lane 11 Made-up chord guitar)`
3. `GTR, section "A" bar 1 (song bar 1): C#6 was not tested in this kit (1 note, song bar 1; key map NAME, lane 11 Made-up chord guitar)`
4. `Not checked, no range known: SEQ, PAD, ...` and `Not checked, not in the key map: BASS, ...`
5. `No kit was checked. Give its key map to check for silent keys.`
6. `The key map NAME was measured on another kit. No key was checked against it.`
7. `The key map NAME is for the industrial lanes, and this chart is funk. No key was checked against it.`
8. `The kit was not compared with the key map NAME. Give the kit file to compare them.`
9. In the help of `midi-export` and on the chart page: `No range line from midi-export doesn't mean that every note sounds. chart lint names what wasn't checked.`

## Assumptions

- Depends on no other open feature: not on MG-4586, because no note changes, and not on MG-4575.
- Nobody confirmed that the judge's ranges fit each sample library. That's what the key map is for.
- The key map for the funk render kit exists outside the project. It holds for that kit only, and a new kit needs a new one. Making one isn't part of
  this feature.
- A key map tells whether a key is heard, not how well it sounds.
