# MGChart format reference

What this is: the normative reference for MGChart, the plain text chart that the song factory writes and the product
builds into MIDI. It covers both dialects (funk and industrial) and the chart versions CHART 1, 2 and 3.
How to use it: look up a directive by its id, for example `pattern.pump`. Every id in the no-LLM conformance
catalogue (`midigenesis_ws studio nollm generate`, MG-3674) has exactly one entry below, under a heading that holds
the id in backticks. The test `core.chart_reference` keeps this list and the catalogue in step.

This document describes the product's reader, builder and `studio chart check` as they are. Where it and the
product disagree, the product is wrong or this document is out of date. Either way, report it: it is a defect. The
prompt guides in `resources/factory/guides/` teach a writer how to use the format. They do not define it.

A chart is **accepted** when `studio chart check` reports no finding with the severity *error*. An error holds
delivery. A *warning* or a *note* does not. A refused line is reported and skipped, and reading goes on with the next
line, unless the entry says otherwise. Skipped does not always mean without a trace: of a refused `M` line the notes
before the bad word stay, a refused `BAR`, `BARS` or `PUMP` line keeps its bad value, and a refused `DROP` line removes
the drums named before the bad name. The check and the export refuse such a chart anyway; only `midi-export
--legacy-reader` builds it.

## Shared syntax

### Lines, comments and the end

- The text is read as UTF-8; bytes that are not UTF-8 become the replacement character. Lines end at any line break.
- Each line is cut at its first comment, then stripped of spaces at both ends. A comment starts at `//`, at `;`, or
  at `#` followed by a space, but only at the start of the line or right after a space. So `C#4` and `x//y` hold no
  comment.
- After the cut, a line is skipped when it is empty, when it starts with three backticks (a code fence), or when it
  starts with `#`.
- A line that reads `END OF SONG` in any mix of upper and lower case ends the chart. Lines after it are not read.
  Without it the check reports `chart.syntax.truncated` (error): the text may be cut off.
- The first word of a line is everything up to its first space. The rest of the line is everything after that space,
  stripped. Words are case sensitive, apart from `END OF SONG`.

### Where a line belongs

A chart has three places: the header, a pattern and a section.

1. **Header words** are `SONG`, `TEMPO`, `METRE`, `SEED`, `KEY`, `PART`, `SOUND`, `LAYER`, `PAT` and `SECTION`.
   The funk dialect, and every chart with CHART 3, add `SWING`. A header word is read as a header line wherever it
   stands, with one exception: inside a section, `TEMPO`, `METRE` and `SWING` (where `SWING` is a header word) are
   section lines.
2. `CHART` is read as the version line only before the first `PAT` or `SECTION` line, and so is `HITS` (see "Drum hits
   that meet").
3. A `PAT` line starts a pattern and a `SECTION` line starts a section. Each ends the pattern or section before it.
   This happens even when the `PAT` or `SECTION` line itself is refused, so the lines under a refused `PAT` or
   `SECTION` line are outside any pattern or section.
4. Any other line is a section line when a section is open, a pattern line when a pattern is open, and otherwise
   refused with `chart.syntax.outside` (error).

### Numbers

- **Integers** (bars, velocities, SEED, PUMP, `vel=`, `up=`, `from=`, TAKE values): optional `+` or `-`, then
  digits. A single `_` between digits is allowed. Anything else is refused with `chart.syntax.line` (error).
- **Numbers** (lengths, steps, tempo, swing, `unit=`, `len=`, `late=`, bend and controller values, derived lane
  options): an optional `-`, digits, optionally `.` and digits, optionally `/` and digits. `4/3` is four thirds.
  CHART 3 also allows a leading `+`. Anything else is refused with `chart.syntax.number` (error). Division by zero
  is refused with `chart.syntax.line` (error).
- Before CHART 3, an option written `name=+N` is refused with `chart.number.plus_sign` (error) where the option is a
  number, and warned with `chart.number.plus_sign` (warning) where it is an integer that is still read. In CHART 3,
  `+` is read everywhere and nothing is reported.

### Note names, chords and marks

- A note name is a letter `A` to `G`, then optionally `#` or `b`, then optionally `-`, then one digit. Middle C is
  `C4` = MIDI 60, and `C-1` = 0. The pitch must be 0 to 127 (`chart.range.midi_note`, error).
- A chord shape may follow the name: `++` root, fifth and octave; `+` root and fifth; `t` root and tritone; `o` root
  and octave; `f` root and fourth; `m` minor triad; `M` major triad. `E2+` is E2 and B2.
- A bracket lists notes: `[D3 A3 F4]`. On `N` lines, see `pattern.exact`.
- Marks follow the note, shape or bracket:
  - `!` adds 10 to the velocity, once per `!` (G, M and S lines).
  - `~` writes controller 1 (modulation) = 70 at 40% of the note's length and 0 at its end.
  - `/` is a scoop: a pitch bend from 2 half steps below up to the note. It runs over the first half of
    min(length, 2) sixteenths.
  - `\` is a fall: a pitch bend from the note down 2 half steps over the last min(length, 2) sixteenths. It is held
    40 ticks.
  - `'` is short: see `pattern.melody`, `pattern.grid` and `pattern.stream`.
- A note list token `.` or `r` is a rest.
- `X*4` repeats a token four times on `G` and `S` lines. On `M` and `N` lines it plays one note: write the notes out
  there. A count above 100000 stops reading (`chart.fatal`, error). A repeat group `(A B)x3` gives `A B A B A B`. Groups are
  expanded from the innermost one out, and a group without a count counts once. A count above 64 is read as 64.
  Grids on `G` lines expand one level of groups only.
- `|` is a bar separator for the reader's eye. It is removed from grids and drum rows and read as a space in G, M
  and S note lists. It never checks anything.

### Places

A place names bars and steps inside a section or pattern: `<a>`, `<a>-<b>`, `<a>:<s>`, `<a>:<s>-<e>` or
`<a>-<b>:<s>-<e>`. Bars and steps count from 1.

- The bars must satisfy 1 ≤ a ≤ b ≤ the number of bars, or the line is refused with `chart.range.bars` (error).
- `:<s>-<e>` keeps steps s to e of each bar, both included. `:<s>` alone runs to the end of the bar. With no step
  part the whole bar is meant.
- A place that does not have this form is refused with `chart.syntax.place` (error).

### Options

Options are written `name=value` after the line's other words. An option the line does not know, or a word without
`=` where an option is expected, is refused with `chart.syntax.option` (error). When an option is written twice,
the last one counts.

## Lanes and drums

Each dialect has a fixed list of lanes. Every lane becomes one MIDI track, in this order, even when it is empty.
**Looseness** L means each placed note starts up to L ticks early or late. **Spread** S means each pitch's velocity
moves by up to S either way. Both are random draws; see the Timing section. Drum lanes play on MIDI channel 10. The
other lanes take channels 1 to 16 in turn, skipping 10, by their position in the list.

| Industrial lane | Track | L | S | | Funk lane | Track | L | S |
|---|---|---|---|---|---|---|---|---|
| KICK | 01 Kick | 0 | 3 | | KICK | 01 Kick | 0 | 3 |
| SNARE | 02 Snare | 1 | 3 | | SNARE | 02 Snare and ghost notes | 2 | 3 |
| HATS | 03 Hats | 2 | 3 | | HATS | 03 Hi-hat | 2 | 3 |
| CYM | 04 Cymbals | 2 | 3 | | CYM | 04 Cymbals | 2 | 3 |
| TOMS | 05 Toms | 2 | 3 | | TOMS | 05 Toms | 2 | 3 |
| MACH | 06 Machine percussion | 0 | 3 | | CONGA | 06 Hand drums, congas and bongos | 3 | 3 |
| METAL | 07 Metal hits | 0 | 3 | | PERC | 07 Shaker, tambourine, cowbell, claps | 3 | 3 |
| IMPACT | 08 Big impacts | 0 | 3 | | BASS | 08 Electric bass, finger and slap | 3 | 3 |
| BASS | 09 Picked bass | 3 | 3 | | SYNB | 09 Synth bass | 0 | 1 |
| SUB | 10 Sub bass | 0 | 1 | | GTL | 10 Scratch guitar | 3 | 3 |
| SEQ | 11 Sequenced synth bass | 0 | 1 | | GTR | 11 Chord chops guitar | 3 | 3 |
| GTL | 12 Guitar left chug | 3 | 3 | | GTS | 12 Lead guitar | 3 | 3 |
| GTR | 13 Guitar right chug | 3 | 3 | | CLAV | 13 Clavinet | 2 | 3 |
| GTW | 14 Guitar wide chords | 3 | 3 | | EP | 14 Electric piano | 2 | 3 |
| GTS | 15 Guitar lead and squeals | 3 | 3 | | ORGAN | 15 Organ | 2 | 3 |
| CLEAN | 16 Clean guitar | 3 | 3 | | PIANO | 16 Acoustic piano | 2 | 3 |
| LEAD | 17 Lead synth | 2 | 3 | | TPT | 17 Trumpet | 2 | 3 |
| LEAD2 | 18 Lead double or harmony | 2 | 3 | | SAX | 18 Alto sax | 2 | 3 |
| ARP | 19 Arpeggio | 0 | 1 | | BONE | 19 Trombone | 2 | 3 |
| STAB | 20 Stabs | 0 | 3 | | SOLO | 20 Tenor sax | 2 | 3 |
| PAD | 21 Dark pad | 0 | 3 | | STRINGS | 21 Strings | 2 | 3 |
| CHOIR | 22 Choir | 0 | 3 | | LEAD | 22 Mono synth lead | 1 | 3 |
| STRINGS | 23 Strings | 2 | 3 | | SYNPAD | 23 Brass pad | 0 | 3 |
| PIANO | 24 Piano and bells | 2 | 3 | | VOX | 24 Vocal answer oohs | 2 | 3 |
| DRONE | 25 Drone | 0 | 3 | | TALK | 25 Talking synth | 1 | 3 |
| RISE | 26 Risers and reverse effects | 0 | 3 | | VIBES | 26 Vibes | 2 | 3 |
| | | | | | | FX | 27 Percussion pickup | 0 | 1 |

**Lane kinds.** The kind of a pattern's lane decides which pattern lines it takes.

| Kind | Industrial | Funk |
|---|---|---|
| drums | KICK SNARE HATS CYM TOMS MACH, and KIT (all six) | KICK SNARE HATS CYM TOMS CONGA PERC, and KIT (all seven) |
| guitar | GTL GTR GTW GTS | none: funk guitars are notes lanes |
| anvil | ANVIL (METAL and IMPACT) | none |
| notes | every other lane | every other lane |

**Drum names and pitches.** These names are shared by both dialects: kick 36, kick2 35, snare 38, snare2 40, rim
37, clap 39, hat 42, pedal 44, open 46, crash 49, crash2 57, china 52, ride 51, ridebell 53, splash 55, tom1 50,
tom2 48, tom3 47, tom4 45, tom5 43, tom6 41, cowbell 56, tri 80, triopen 81, agogo 67, agogolow 68, block 76,
blocklow 77, cabasa 69, shaker 70, tamb 54 and vibra 58. Funk adds sidestick 37, conga 63, congamute 62, congalow 64,
bongo 60, bongolow 61, timbale 65, timbalelow 66, claves 75, guiro 73, guirolong 74 and maracas 70.

**Drum lanes in a KIT pattern.** A KIT hit goes to a lane by its pitch. The pitch's first name in the list above
decides, by how that name starts:

| Lane | Industrial names | Funk names |
|---|---|---|
| KICK | kick… | kick… |
| SNARE | snare…, rim…, clap… | snare…, rim…, sidestick… |
| HATS | hat…, pedal…, open… | hat…, pedal…, open… |
| CYM | crash…, china…, ride…, splash… | crash…, china…, ride…, splash… |
| TOMS | tom… | tom… |
| CONGA | none | conga…, bongo…, timbale… |
| every other drum | MACH | PERC |

A pitch with no drum name in the dialect stops the build: `chart.expand.unknown_drum_pitch` (error, no MIDI). A
pattern on a single drum lane, such as `PAT s SNARE`, puts every hit on that lane.

**Loudness letters.**

| Letter | Drum row, industrial | Drum row, funk | Note grid, industrial | Note grid, funk |
|---|---|---|---|---|
| X | 120 | 120 | 112 | 112 |
| O | CHART 3 only: 106 | 106 | 104 | 104 |
| x | 94 | 94 | 90 | 90 |
| o | 72 | 72 | 72 | 72 |
| g | 40 | 40 | 46 | 44 |
| h | CHART 3 only: 26 | 26 | CHART 3 only: 28 | 28 |

`.` is a rest. On note grids, `-` holds the note before it (see `pattern.grid`). On drum rows `-` is a rest too.

## Timing

- **Ticks.** 480 ticks per quarter note and 120 ticks per sixteenth. A **step** is one sixteenth unless a pattern's
  `unit=` says otherwise.
- **Bars.** A metre `<n>/<d>` has d = 2, 4, 8 or 16. It gives a bar of n × 16 ÷ d sixteenths (rounded down) and
  n × 1920 ÷ d ticks: 4/4 is 16 steps, 3/4 is 12 and 7/8 is 14. A joined metre such as `5/8+6/8` is one bar holding
  the sum: 11/8 when every part has an even number of sixteenths, and otherwise the sum in sixteenths over 16.
- **Song time.** Sections are laid end to end in the order written, from tick 0. Each section's bars follow one
  another with their own metres. Patterns sound only where a section places them.
- **unit=** on a PAT line sets how many sixteenths one written step is: `unit=2` writes eighths, `unit=0.5`
  thirty-seconds and `unit=4/3` eighth-note triplets. A pattern's bar always lasts its metre. With `unit=2` a 4/4
  bar holds 8 written steps.
- **Swing** applies in the funk dialect and in every CHART 3 chart. The pattern's `swing=`, if given, counts first,
  then the section's `SWING`, then the header `SWING`, then 50 (straight). Swing is 50 (straight) when the
  pattern's `unit=` is not 0.5, 1 or 2, and when the pattern's metre is 6/8, 9/8, 12/8 or any n/8 with n a
  multiple of 3. With swing W, a note at sixteenth p inside its bar (p counted from 0, after `unit=`) moves to
  position p′. Let q be p's place inside its pair of sixteenths, so that p = 2k + q with 0 ≤ q < 2. Let a = W ÷ 50.
  When q ≤ 1, p′ = 2k + q × a. Otherwise p′ = 2k + a + (q − 1) × (2 − a). At swing 66, the second sixteenth of
  each eighth starts 1.32 sixteenths after the eighth: 158 ticks after it, rounded down.
- **late=** on a PAT line (funk, or any CHART 3 chart) moves every note of the pattern by late% of a sixteenth.
  Minus is ahead.
- **Looseness and spread.** Random draws come from CPython's `random.Random(n)`, where n is SEED without its sign
  (SEED is 1 when not written). Each `randint` call is one draw. The draws are taken section by section. Inside a
  section they follow the order notes were placed (Precedence 6): each pattern use in turn, bar by bar, and inside a
  bar the pattern's events in written order (a KIT hit is one placed note per drum, an anvil hit one per layer);
  then each derived lane and LAYER copy in turn. Notes removed by `over` or a mute take no draw; notes a TAKE
  replaces still take theirs. For each placed note the order is: one draw for looseness (when the lane's L is above 0), then one draw
  per pitch for spread (when the lane's S is above 0). TAKE notes take no draws. A draw for looseness is a tick
  offset from −L to L; a draw for spread is added to the velocity, then the velocity is kept to 1..127.
- **Note ticks.** A note's start is its tick rounded down, and never below 0. Its length is its length in
  sixteenths × 120, rounded down, and never below 20.
- **Same-pitch trim (the MIDI writer).** On each lane, a note that is not from a TAKE ends 4 ticks before the next
  note of the same pitch starts, and is left out when that leaves under 5 ticks. TAKE notes keep their length.
- **Timing rules version.** The built song records `mgchart-timing/1` for CHART 1 and 2, and `mgchart-timing/2`
  for CHART 3: swing in both dialects, and ramps cut at their pattern's end.

## Precedence

When two directives act on the same notes, these rules decide:

1. **Swing.** The pattern's `swing=` comes first, then the section's `SWING`, then the header `SWING`. See Timing.
2. **Header lines.** `SONG`, `TEMPO`, `SWING`, `SEED` and `KEY` hold one value for the whole song: the last line
   written wins. Two exceptions. `METRE` applies to the `PAT` and `SECTION` lines written after it, so a pattern
   keeps the metre in force when it was defined. `steps=` on a LAYER or derived lane needs a usable KEY line
   somewhere above it.
3. **Repeated TEMPO in one bar.** Each `TEMPO` section line writes its own tempo event at the start of its first bar.
   Events at the same tick stay in the order written, and the later one is in effect. A section `TEMPO 1` and the
   header `TEMPO` also share tick 0 for the first section: the header event comes first, so the section's tempo is
   in effect.
4. **Pattern lines in order.** `CLEAR`, `DROP` and `BARS` act on the events written above them in the same
   pattern. Lines below them add events again.
5. **Pattern uses in a section** are placed in the order written; comma-joined uses go left to right. A use marked
   `over` first removes the notes already placed on its lanes inside its place. Without `over`, two patterns on one
   notes lane sound together (note `chart.note.overlap`).
6. **Order inside a section build.**
   1. Bars, the time signature and the section marker.
   2. Tempo events.
   3. Pattern uses, with their controller events.
   4. Derived lanes (`<lane> from <lane>` lines, in line order).
   5. LAYER lines (in header order). A LAYER is skipped in a section where a pattern use already placed notes on its
      target lane; the check names each such section where the LAYER's source lane plays, the LAYER's line and the use that
      leaves it out (`chart.note.layer_skipped`, MG-4187): one use on the lane, even a short one, leaves the layer out of the
      whole section. A derived lane or layer can
      copy the output of one written before it.
   6. Mutes, in line order. They remove notes from steps 3 to 5 but no controller events.
   7. Notes are written to the lanes, with looseness, spread and the marks' bends and controllers.
   8. TAKE lines, in the alphabetical order of their lane codes. A TAKE replaces that lane's notes of this section,
      whatever wrote them (pattern, derived lane or layer). It keeps the lane's controller and bend events,
      and the notes of every other lane.
7. **TAKE KICK versus a KIT pattern's kick.** A KIT pattern spreads its hits over the drum lanes, and its kick hits
   land on KICK. `TAKE KICK` in the same section replaces all of the section's KICK notes. The KIT pattern's other
   drums stay on their lanes.
8. **TAKE preserve edges.** Without `preserve`, every note the section wrote on the lane goes, including a loose note
   that starts just before the section. With `preserve`, only notes that start and end inside the section go; notes
   that start before it or ring past its end stay. A kept note that a TAKE note restates (same start tick and pitch)
   is replaced by it.

## Refusals and codes

`studio chart check` reports each finding with a code, a severity and a line. The codes below are the ones the
directive entries name.

| Code | Severity | When |
|---|---|---|
| `chart.syntax.outside` | error | a line outside any pattern or section |
| `chart.syntax.unknown_word` | error | an unknown pattern line word in a notes, guitar or anvil pattern; an unknown flag on a use |
| `chart.instrument.unknown_drum` | error | an unknown word or drum name in a drum pattern, or in DROP |
| `chart.syntax.place` | error | a place that cannot be read; any unknown first word in a section |
| `chart.syntax.line` | error | an integer that cannot be read; a missing word; a division by zero |
| `chart.syntax.number`, `chart.syntax.note`, `chart.syntax.option`, `chart.syntax.metre` | error | a number, note, option or metre that cannot be read |
| `chart.syntax.truncated` | error | no END OF SONG line |
| `chart.syntax.grid_char`, `chart.syntax.grid`, `chart.syntax.grid_notes` | error | a grid letter the line does not take; a G line without `:`; a rest or no note in a G note list |
| `chart.syntax.melody`, `chart.syntax.control` | error | M line and BEND/DIP/SWELL/CC shape errors |
| `chart.syntax.section`, `chart.syntax.tempo`, `chart.syntax.use`, `chart.syntax.fade`, `chart.syntax.derive` | error | SECTION, TEMPO, use, fade= and derived lane shape errors |
| `chart.range.tempo`, `chart.range.swing`, `chart.range.late`, `chart.range.value`, `chart.range.bars`, `chart.range.unit`, `chart.range.length`, `chart.range.midi_note` | error | a value outside its range |
| `chart.lane.unknown`, `chart.lane.line_kind`, `chart.lane.copy_kind` | error | an unknown lane; a line the pattern's kind does not take; a copy to a lane of another kind |
| `chart.reference.unknown_pattern`, `chart.reference.duplicate_pattern`, `chart.reference.key_missing` | error | a missing or repeated pattern name; `steps=` before any KEY |
| `chart.reference.unknown_section` | error | a LAYER names a section that does not exist (found while building) |
| `chart.count.hits_notes`, `chart.count.bar_fill` | error | grid hits and notes differ; a G, M, S or A line not filling whole bars. The line's notes are still kept |
| `chart.count.bar_steps` | warning | a drum row longer than a bar that stops inside a bar; it is read as if dots followed to the end of that bar (MG-4253). When several replies are joined to one song it is still an error, because text may be lost there |
| `chart.version.unknown` | error | a CHART line other than 2 or 3; the chart is never built |
| `chart.chords.bars`, `chart.chords.symbol`, `chart.chords.overlap` | error | CHORDS shape, symbol and overlap errors |
| `chart.dialect.part_line` | error | PART in a funk chart |
| `chart.dialect.funk_only` | error | industrial before CHART 3: `O` in a drum row, a bracket chord in N, a mark after an M length |
| `chart.number.plus_sign` | error or warning | before CHART 3: `name=+N` (see Numbers) |
| `chart.read.other` | error | every TAKE refusal, except a value that is not an integer |
| `chart.fatal` | error | the reader cannot go on (no free lane for a PART, a repeat count above 100000, an integer too large); nothing is built |
| `chart.expand.builder_stopped` | error | the build stops (for example a TAKE past its section's end); no MIDI |
| `chart.expand.unknown_drum_pitch` | error | a KIT pitch that is no drum; no MIDI |
| `chart.count.metre_mismatch` | warning | a pattern's bars are longer than the section's bars where it is used |
| `chart.reference.unused_pattern` | warning | a pattern no section uses |
| `chart.write.zero_length_note` | warning | a lane writes verbatim (TAKE) notes of length 0; one per lane with the count and first tick (MG-3726) |
| `chart.directive.no_effect` | warning | CHART 3: a SOUND line that reads cleanly, or a PROGRAM line; it writes nothing into the MIDI, except that `midi-export --sound-programs` writes the program number of a SOUND line |
| `chart.control.outside`, `chart.control.ramp_past_end`, `chart.clear.open_end`, `chart.mark.short_ignored`, `chart.velocity.not_carried`, `chart.velocity.rest_only` | warning | see the entries that name them |
| `chart.mark.exact_ignored` | note | `!` or `'` on an `N` line; an `N` line takes its loudness and length from its own fields (MG-4187) |
| `chart.option.len_unused` | note | `len=` on a pattern whose lines are only `M`, `N` or drum rows; `len=` reaches only `G` hits and `S` lines (MG-4187) |
| `chart.option.copy_unused` | note | `vel=` or `len=` on a copy (`PAT b = a vel=-8`) with no line of its own; the copied notes keep their values (MG-4187) |
| `chart.swing.compound_metre` | note | a header, section or pattern SWING other than 50 that reaches only music in 6/8, 9/8 or 12/8, where swing is not played (MG-4187) |
| `chart.syntax.exact` | (reserved) | reserved and never produced: a bad step or length on an `N` line gives `chart.syntax.note` |
| `chart.note.overlap`, `chart.note.empty_bars`, `chart.note.early_start`, `chart.note.program`, `chart.note.key_scale`, `chart.note.own_part_lane`, `chart.check.chord_fit` | note | observations |
| `chart.note.over_kit` | note | a KIT use with `over` removes the notes of patterns on other drum lanes (CONGA, PERC and the like) written above it in the section; one note per use names each pattern, lane and count (MG-4187) |
| `chart.note.layer_skipped` | note | a LAYER is left out of a section because a pattern already plays on its target lane there; it names the LAYER's line, the section and the use that leaves it out (MG-4187) |
| `chart.note.louder_hit_lost` | note | two drum hits meet at one place and the softer one is in the MIDI, so a louder one is not; one note per drum and pair of lines lists every section, bar and step for the chart's SEED (MG-4221, see "Drum hits that meet") |
| `chart.velocity.late_at` | note | before CHART 3: an `M` line whose own `@` stands after its first note, so those first notes play at 100 after an earlier `@` (MG-4187) |

MG-4187's seven notes describe the chart and change nothing in it: no note, no byte, no count of errors or warnings, no
exit code and no `--strict-warnings` result. They came with check rules versions `mgchart-check/10`, `/11` and `/12`
(`/13`, `/14` and `/15` when a drum row is filled, MG-4253); a record made under an older version (`/3`, `/4`, `/6`,
`/7`, `/8`, `/9`) is re-proved by its own version, and `factory reprove` refuses a record that names a version this
build does not know. `studio chart check-corpus` names in each row the version that row was checked under; its JSON
`rules` is that version when every row used one, the filled version when rows of one chart version differ only in a
filled drum row, and `mixed` for rows of several chart versions; only then does `rules_used` list every version that
occurs. On a CHART 1 chart the table's `raw_notes` and `source_notes` leave out the seven notes of MG-4187 and MG-4221's
`chart.note.louder_hit_lost`, so an older corpus table keeps its bytes; the JSON names their sum in `marks_notes` (`raw`,
`source`) when there are any.

MG-4221's note `chart.note.louder_hit_lost` also changes nothing in the chart, no count of errors or warnings, no
exit code and no `--strict-warnings` result. Only the chart check lists it; `midi-export` does not print it. It came with check rules
versions `/16`, `/17` and `/18` (`/19`, `/20` and `/21` when a drum row is filled). A record made under `/3` to `/15` is
re-proved without the note, and with `HITS` as the unknown line it was then.

When the check finds `chart.dialect.funk_only` or the error form of `chart.number.plus_sign` on a line, that code
replaces the line's `chart.syntax.grid_char`, `chart.syntax.note` or `chart.syntax.number` error.

## Drum hits that meet

Two hits meet when they strike the same drum on the same drum lane (industrial `KICK` `SNARE` `HATS` `CYM` `TOMS` `MACH`;
funk `KICK` `SNARE` `HATS` `CYM` `TOMS` `CONGA` `PERC`) at the same tick after swing and `late=`, before the small random
timing shift of SEED. A MIDI file can hold only one of them:

- **Without a `HITS` line** the hit that starts later after the random shift stays. That can be the softer one. The chart
  check then gives `chart.note.louder_hit_lost` (note).
- **With the header line `HITS louder`** the hit with the highest written loudness stays (after `vel=` and `fade=`, before the
  random spread), with its own length. Of equally loud hits the one placed first stays. SEED does not decide.
- A TAKE note always stays, also when it is the softer one; with `HITS louder` the pattern hit at its place gives way, and the
  check gives the note when that hit was louder.

`HITS louder` stands in the header, before the first `PAT` or `SECTION` line, in both dialects and in every chart version. Any
other word is refused with `chart.syntax.option` (error). Hits at different places, for example a flam made with `late=20`, both
sound, and pitched lanes stay as they are. Two hits less than 9 ticks apart but not at one place do not meet: the later one
stays there, with the line too. Programs from before MG-4221 refuse a chart with the line.

## Notes out of range and silent keys

`midigenesis chart lint` and `midigenesis midi-export` name notes that will not be heard as written, before anything is rendered (MG-4576).
They look at the notes as the export writes them: after mutes, `over`, TAKE and `up=`. The lines go to standard error and are
**warnings only**: no note is moved, no exit code changes, `--strict-warnings` does not count them, and nothing is stored.

| Code | When |
|---|---|
| `chart.range.instrument` | a note lies outside what the lane's instrument plays (funk lanes; the same list as the judge of finished songs) |
| `chart.range.kit_silent` | the key map says that the key was tested and makes no sound |
| `chart.range.kit_untested` | the key map does not say whether the key sounds |

Names that begin with `chart.range.` stand for errors in the written text too (see "Refusals and codes"). The word in front of the name,
or `severity` in the JSON answer, tells which one it is.

A kit is checked only when you name its **key map**, a file of the form `mg.kit.keymap/1` that lists for each lane which keys sounded
(`ranges` or `keys`) and which were tested (`probed`):

```text
midigenesis chart lint song.mgchart --dialect funk --keymap kit-map.json --kit kit-file
midigenesis midi-export song.mgchart --dialect funk --out song.mid --keymap kit-map.json --kit kit-file
```

- **Lane.** A lane is looked up by its code, then by its exact track name, then by its number (11 for GTR in funk). The words of a name
  are not compared, and a new name given with `LANE ... name=` does not count.
- **Kit.** `--kit` names the kit's own file. If its hash is not the one in the map, the map belongs to another kit and is not used. Without
  `--kit` the map is used, and a line says that the kit was not compared.
- **Place.** Each line gives the lane, the section with its bar and the bar of the song of the first such note. The bar is that of the written step,
  also when the note sounds a little earlier.
- **Not checked.** Lanes without a known range and lanes that the map does not have are listed. `chart lint` always says when no kit was
  checked; `midi-export` prints nothing for a song without a finding when no key map is given. No range line from `midi-export` doesn't
  mean that every note sounds. `chart lint` names what wasn't checked.

`studio chart check --lanes FILE` is another check: it compares the chart with a list of lanes that you write, and a note outside that list is
the error `chart.lane.out_of_range`.

## Bends that fall back, mutes and silences

`midigenesis chart lint` and `midigenesis midi-export` also say where a chart probably sounds other than meant (MG-4575). The lines go
to standard error and are **warnings only**, like those of the section above: no note, no exit code and no count changes, and nothing is stored.

| Code | When |
|---|---|
| `chart.bend.falls_back` | a BEND ends away from 0 and falls back a quarter of a sixteenth later, while its note rings on for half a sixteenth or more. The line gives the second BEND that holds the pitch; when none in the pattern can, it says to end the note with the pattern or to make the pattern longer |
| `chart.mute.more_lanes` | `mute KIT` also takes notes of a lane that has a pattern of its own, such as PERC. A lane that you write into the KIT pattern isn't named |
| `chart.song.silence` | all lanes are silent for more than 2 seconds, also before the first note. The factory holds a finished song for the same silence. A `#` line that says stop, rest, break, gap, hole or silence allows up to 4 seconds |

- **Place.** Each line gives the lane, the section with its bar and the bar of the song, both counted from 1, the number of places when there
  are more, and the line of the chart. A silence names the first and the last bar of the song that it touches.
- **A bend that holds.** The warning gives the second BEND that holds the pitch until just before the note ends: `BEND 9 0 > -2 4` under a
  note of 16 steps is followed by `BEND 13 -2 > -2 3.7`. Start and length count in the steps of the pattern (`unit=`). The bend never runs
  past the end of its pattern; when no such bend can hold the note, none is given.
- **Controls that are never played** (`chart.control.outside` and the four others) name the place where their pattern is used in front of
  their text: `LEAD, pattern used at section "A" bar 1 (song bar 1), 2 places: BEND is never played: ...`. They still count, and
  `--strict-warnings` still refuses them.

## Where a finding of the judge is

`midigenesis factory post` judges the finished song and writes the result into `attempt-N/post.json`. Each hold, each remark and each read-back value
to inspect says where it is (MG-4577). The sentence is the same as before; the place stands beside it in `where`:

| `where` | Meaning |
|---|---|
| `bars 9, 20` | two bars of the song, counted from 1 with the metre |
| `bars 2 to 3` | one place that covers both bars, such as a silence |
| `bar 12 BASS and GTR, bar 13 BASS and EP, and 5 more` | the first six places with their lanes, and how many more there are |
| `bars 41 to 48 equal bars 17 to 24; 14 copied bars in all` | the longest run of copied bars and the bars that it repeats |
| `chart lines 14, 22` | lines of the chart text |
| `whole song, SNARE` | a value of the whole song; it has no bar |

- For a program, `kind` is `bars`, `chart_lines` or `whole_song`, `at` lists up to six places (`lane`, `lanes`, `section`, `section_bar`, `song_bar`,
  `last_song_bar`, `equals_song_bar`; for a line of the chart only `line`), and `places` is the number of all places.
- A note that sounds up to 12 ticks before a bar line counts for the next bar. `chart lint` names the bar of the written step, so the two can differ by one bar.
- A passed rule and a value that was not measured have no place. The reason of a hold has the same `where`.
- `"places_rules": "mg.factory.places/1"` marks a result with places. `factory reprove` makes a record without the mark again without places, so an older
  song shows no difference.

## Header directives

### `header.chart`

- **Syntax**: `CHART <version>`, with the version 2 or 3.
- **Where**: the header, before the first PAT or SECTION line. Later, `CHART` is an unknown word.
- **Accepted**: funk and industrial. A chart without a CHART line is CHART 1. `CHART 1` is not a valid line.
- **Units and ranges**: 2 or 3, written exactly so.
- **Effect**: CHART 2 adds CHORDS lines and the chord-fit notes of the check. CHART 3 adds everything CHART 2 does,
  plus the funk grammar in both dialects:
  - SWING, `swing=` and `late=`;
  - the funk loudness letters `O` and `h`;
  - bracket chords on N lines, and marks after M lengths;
  - `@` carried across M lines;
  - `'` on G and S lines;
  - a leading `+` on numbers;
  - BEND, DIP, SWELL and CC at a bar:step place;
  - empty takes;
  - ramps cut at the pattern end.
  When CHART is written twice before the first PAT, the last one counts.
- **Precedence**: decides the version for the whole chart.
- **Refusals**: any other value gives `chart.version.unknown` (error). The chart is then never built, and no MIDI is
  delivered.

### `header.song`

- **Syntax**: `SONG <title>`, usually `SONG "Title"`.
- **Where**: header.
- **Accepted**: funk and industrial, CHART 1 to 3.
- **Units and ranges**: free text. Double quotes at both ends are removed.
- **Effect**: the title becomes the track name of the first (conductor) track. The default is `Untitled`.
- **Precedence**: the last SONG line wins.
- **Refusals**: none.

### `header.tempo`

- **Syntax**: `TEMPO <bpm>`
- **Where**: header, which includes a TEMPO line under a pattern. Inside a section, TEMPO is `section.tempo`.
- **Accepted**: funk and industrial, CHART 1 to 3.
- **Units and ranges**: quarter notes per minute, a number from 20 to 400 inclusive. The default is 120.
- **Effect**: one tempo event at tick 0 of 60000000 ÷ bpm microseconds per quarter, rounded down.
- **Precedence**: the last header TEMPO wins. A section TEMPO on bar 1 of the first section follows it at tick 0,
  so the section's tempo wins.
- **Refusals**: outside 20..400 gives `chart.range.tempo` (error). Not a number gives `chart.syntax.number` (error).

### `header.metre`

- **Syntax**: `METRE <n>/<d>` or `METRE <n>/<d>+<n>/<d>`
- **Where**: header. Inside a section, METRE is `section.metre`.
- **Accepted**: funk and industrial, CHART 1 to 3.
- **Units and ranges**: d is 2, 4, 8 or 16; n is digits. The default is 4/4.
- **Effect**: sets the metre for the PAT and SECTION lines that follow it. See Timing for bar sizes.
- **Precedence**: it applies from its line on; it does not change patterns or sections already written.
- **Refusals**: any other form gives `chart.syntax.metre` (error).

### `header.swing`

- **Syntax**: `SWING <percent>`
- **Where**: header (funk at every version; industrial in CHART 3). Inside a section, SWING is `section.swing`.
- **Accepted**: funk at CHART 1 to 3; industrial at CHART 3 only.
- **Units and ranges**: a number from 45 to 75 inclusive. 50 is straight, and 66 is a triplet feel. The default is 50.
- **Effect**: the song's swing for every pattern use that has no pattern or section swing. See Timing.
- **Precedence**: the last header SWING wins. A section's SWING and a pattern's `swing=` come first.
- **Refusals**: outside 45..75 gives `chart.range.swing` (error). In industrial charts before CHART 3, SWING is not
  a word of the format: outside a section it gives `chart.syntax.outside` (error); inside a section it is read as a
  place and gives `chart.syntax.place` (error); in a pattern it is an unknown word.

### `header.seed`

- **Syntax**: `SEED <integer>`
- **Where**: header (also when written inside a pattern or section).
- **Accepted**: funk and industrial, CHART 1 to 3.
- **Units and ranges**: any integer; its sign is ignored. The default is 1.
- **Effect**: seeds the looseness and spread draws (see Timing). Nothing else.
- **Precedence**: the last SEED line wins.
- **Refusals**: not an integer gives `chart.syntax.line` (error).

### `header.key`

- **Syntax**: `KEY <note> <note> <note> <note> <note> ...`, at least five note names without octaves, for example
  `KEY D E F G A Bb C`.
- **Where**: header.
- **Accepted**: funk and industrial, CHART 1 to 3.
- **Units and ranges**: names C, B#, C#, Db, D, D#, Eb, E, Fb, F, E#, F#, Gb, G, G#, Ab, A, A#, Bb, B and Cb.
- **Effect**: sets the scale used by `steps=` (see `header.layer`). When the notes match a built-in scale, counted
  from the first note as the tonic, a key signature event is written at tick 0. A KEY line makes no notes.
- **Precedence**: the last usable KEY line wins for the build. `steps=` needs a usable KEY line above it.
- **Refusals**: fewer than five names, or an unknown name, gives the note `chart.note.key_scale`. The line is then
  ignored.

### `header.part`

- **Syntax**: `PART <name> <kind> [program=<n>] [pan=<n>] [open=<n>] [kit=<n>]`, with the kind `drums`, `anvil`,
  `guitar` or `notes`.
- **Where**: header.
- **Accepted**: industrial only, CHART 1 to 3.
- **Units and ranges**: `program=` (or, without it, `open=`) picks the lane, and pan above 70 prefers the right-hand
  guitar. `program=` and `pan=` must be whole numbers in every PART line, `kit=` in a drums line, and `open=` in a guitar
  line or where `program=` is missing. Anywhere else `kit=` and `open=` are not read, and neither is any other option, so
  even `vol=loud` passes.
- **Effect**: gives a lane a second name (an alias). A later `PAT <x> <name>` uses that lane, and mutes accept the
  name. The lane is:
  - for a name that is an old two-letter code (`KT` KIT, `MT` ANVIL, `BA` BASS, `SB` SUB, `SQ` SEQ, `GL` GTL,
    `GR` GTR, `GW` GTW, `GS` GTS, `GC` CLEAN, `LD` LEAD, `LH` LEAD2, `AR` ARP, `ST` STAB, `PD` PAD, `CH` CHOIR,
    `SR` STRINGS, `PB` PIANO, `DR` DRONE, `RI` RISE), that code's lane;
  - for `drums`, KIT, and for `anvil`, ANVIL;
  - for `guitar`, the first free one of GTL GTW GTS GTR (pan 70 or less) or GTR GTW GTS GTL (pan above 70);
  - for any other kind, the first free lane of a list chosen by `program=` (default 81), then every notes lane.
    The lists by program are:
    - 24-28: CLEAN GTS;
    - 29-31: GTS GTW CLEAN;
    - 32-37: BASS SUB;
    - 38-39: SEQ SUB;
    - 80-87: LEAD LEAD2 STAB ARP;
    - 52, 53, 54 and 91: CHOIR PAD STRINGS;
    - 48-51: STRINGS PAD;
    - 40-45: STRINGS LEAD2;
    - 88-95: PAD DRONE ARP;
    - 96-103: ARP DRONE PIANO;
    - 0-23: PIANO ARP CLEAN;
    - 55-63: STAB LEAD2 LEAD;
    - 119-122: RISE DRONE;
    - 112-118: METAL IMPACT;
    - any other program: LEAD2 STAB ARP.

  A lane is free when no earlier PART took it.
  Once any PART line exists, PAT lines no longer read the old two-letter codes as lanes.
- **Precedence**: a second PART line with the same name keeps the lane the first one chose.
- **Refusals**: in funk charts, `chart.dialect.part_line` (error). A newly chosen lane gives the note
  `chart.note.own_part_lane`. When no lane is free, reading stops with `chart.fatal` (error), and nothing is built.

### `header.sound`

- **Syntax**: `SOUND <lane or KIT> [<program>] [vol=<n>] [pan=<n>] [rev=<n>] [cho=<n>]`
- **Where**: header.
- **Accepted**: funk and industrial, CHART 1 to 3.
- **Units and ranges**: every value is an integer from 0 to 127.
- **Effect**: none in a normal export: no program, volume or pan event is written. With `midi-export --sound-programs`
  the program number is written as one program change at the start of the lane's track. A line for the drum lane itself
  goes before `SOUND KIT`, and the `program=` of a LANE line goes before both. The other values are only checked.
- **Precedence**: none.
- **Refusals**: an unknown lane gives `chart.lane.unknown` (error). A value outside 0..127 gives `chart.range.value`
  (error). An unknown option gives `chart.syntax.option` (error). In CHART 3 a line that reads cleanly gives
  `chart.directive.no_effect` (warning).

### `header.layer`

- **Syntax**: `LAYER <to> from <from> [options] [in <section> <section> ... | in all]`, with section names bare or
  in double quotes.
- **Where**: header.
- **Accepted**: funk and industrial, CHART 1 to 3.
- **Units and ranges**: both lanes are lane codes (not KIT or ANVIL). The options, all read as numbers, are:
  - `up=` half steps;
  - `steps=` scale steps on the KEY scale;
  - `min=` and `max=` the source length window in sixteenths (defaults 0 and 999);
  - `vel=` added velocity;
  - `later=` delay in sixteenths;
  - `len=` a fixed length in sixteenths;
  - `top=` non-zero keeps only the highest pitch of each note.
- **Effect**: in every named section (all sections when no `in` part is written, or with `in all`), each note
  placed on `<from>` gets a copy on `<to>`, worked out this way:
  1. Only source notes whose length L in sixteenths satisfies L ≥ min − 0.4 and L ≤ max are copied.
  2. With `top=`, only the highest pitch is kept.
  3. With `steps=`, each pitch first drops to the nearest scale note at or below it, then moves that many scale
     steps.
  4. `up=` is added, as a whole number.
  5. When `<to>` is `SUB`, one pitch is kept and raised by octaves until it is at least 23.
  6. The copy starts `later=` sixteenths after its source and keeps the source's length (or `len=`), marks and
     velocity plus `vel=`.

  Copies that would start in the section's last tick or later are dropped. A note or chord with a pitch outside 0..127 is
  left out whole. Copies get
  their own looseness and spread.
- **Precedence**: skipped in a section where pattern uses already placed notes on `<to>`. LAYER lines run after the
  section's derived lanes, in header order, and before mutes. A TAKE on `<to>` replaces the copies.
- **Refusals**:
  - A shape other than `<to> from <from>` with known lanes gives `chart.syntax.derive` (error).
  - An unknown option gives `chart.syntax.option` (error).
  - `steps=` with no usable KEY above gives `chart.reference.key_missing` (error).
  - An option written `=+N` before CHART 3 gives `chart.number.plus_sign` (error).
  - A section name that no section has gives `chart.reference.unknown_section` (error), found while building.

## Pattern directives

### `pattern.pat`

- **Syntax**: `PAT <name> <lane> [metre=<m>] [unit=<u>] [vel=<v>] [len=<l>]`, plus `swing=` and `late=`
  (`pattern.pat_swing`, `pattern.pat_late`).
- **Where**: anywhere. It ends the open pattern or section and starts a pattern.
- **Accepted**: funk and industrial, CHART 1 to 3.
- **Units and ranges**:
  - The name is any word.
  - The lane is a lane code, `KIT`, `ANVIL` (industrial) or a PART name.
  - `metre=` is a metre (the default is the METRE in force).
  - `unit=` is sixteenths per written step, above 0 (default 1).
  - `vel=` is an integer added to every note's velocity (default 0).
  - `len=` is the default note length in written steps, above 0 (default 0.8).
- **Effect**: a new pattern of one bar. Its lines (`pattern.*`) add events. Its length is the furthest bar any line
  reached, unless `BARS` sets it. A pattern sounds only where a section uses it.
- **Precedence**: options apply to the lines written after the PAT line. A pattern's own metre sets its bar length
  wherever it is used.
- **Refusals**:
  - A missing or unknown lane gives `chart.lane.unknown` (error).
  - A repeated name gives `chart.reference.duplicate_pattern` (error).
  - `unit=` or `len=` of 0 or less gives `chart.range.unit` (error).
  - An unknown option gives `chart.syntax.option` (error). In industrial charts before CHART 3 this includes
    `swing=` and `late=`.
  - When the line is refused, the lines under it are outside a pattern (`chart.syntax.outside`).
  - A pattern no section uses gets the warning `chart.reference.unused_pattern`.

### `pattern.pat_swing`

- **Syntax**: `PAT <name> <lane> swing=<percent>`
- **Where**: a PAT line.
- **Accepted**: funk at CHART 1 to 3; industrial at CHART 3 only.
- **Units and ranges**: 45 to 75 inclusive.
- **Effect**: the pattern's swing, wherever it is used. See Timing.
- **Precedence**: first in the swing order: before the section's SWING and the header's.
- **Refusals**: outside 45..75 gives `chart.range.swing` (error). In industrial charts before CHART 3,
  `chart.syntax.option` (error). Written `swing=+N` before CHART 3, `chart.number.plus_sign` (error).

### `pattern.pat_late`

- **Syntax**: `PAT <name> <lane> late=<percent>`
- **Where**: a PAT line.
- **Accepted**: funk at CHART 1 to 3; industrial at CHART 3 only.
- **Units and ranges**: −50 to 50 inclusive: percent of a sixteenth. Minus is ahead.
- **Effect**: every note of the pattern, wherever it is used, moves by late × 120 ÷ 100 ticks, before rounding
  down.
- **Precedence**: added after swing.
- **Refusals**: outside −50..50 gives `chart.range.late` (error). In industrial charts before CHART 3,
  `chart.syntax.option` (error).

### `pattern.drum_row`

- **Syntax**: `<drum> <letters>`, for example `kick X...x...x...x...`
- **Where**: a pattern on a drum lane or KIT.
- **Accepted**: funk and industrial, CHART 1 to 3.
- **Units and ranges**:
  - `<drum>` is a drum name of the dialect.
  - Letters are the drum-row loudness letters, plus `.` and `-` for rests.
  - Spaces and `|` are removed, and repeat groups are expanded.
  - The row may run for at most 64 bars of the pattern.
- **Effect**: each letter is one written step from the start of the current bar (the last `BAR` line, or bar 1).
  A loudness letter makes a hit of half a written step at the letter's velocity plus the pattern's `vel=`. A row
  longer than a bar runs on into the next bars. Drum rows do not move the current bar, so several rows under one
  BAR all start together.
- **Precedence**: KIT hits go to lanes by pitch (see Lanes and drums).
- **Refusals**:
  - An unknown drum gives `chart.instrument.unknown_drum` (error).
  - A letter the dialect does not take gives `chart.syntax.grid_char` (error). In industrial charts before
    CHART 3, `O` gives `chart.dialect.funk_only` (error) instead.
  - More than 64 bars gives `chart.range.length` (error).
- **Rows that stop inside a bar** (MG-4253): a row longer than one bar that is not whole bars is filled with rests to the end of its
  last bar, as a row shorter than a bar always was. It gives `chart.count.bar_steps` (warning) with the steps found and the
  steps of a bar. "1 step over (maybe a miscount)" means that the row has one step more than whole bars: then a step too many
  may have moved the hits after it, so look at the row.

### `pattern.bar`

- **Syntax**: `BAR <n>`
- **Where**: a pattern.
- **Accepted**: funk and industrial, CHART 1 to 3.
- **Units and ranges**: n from 1 to 64.
- **Effect**: the next drum rows, N lines, controls and G, M, S and A lines start at bar n of the pattern. The
  pattern is at least n bars long.
- **Precedence**: G, M, S and A lines move the current bar on by the bars they fill; BAR sets it again.
- **Refusals**: outside 1..64 gives `chart.range.bars` (error). Not an integer gives `chart.syntax.line` (error).

### `pattern.clear`

- **Syntax**: `CLEAR <place>`, for example `CLEAR 2` or `CLEAR 2:5-8`
- **Where**: a pattern.
- **Accepted**: funk and industrial, CHART 1 to 3.
- **Units and ranges**: a place in the pattern's bars and written steps. The bars must lie within the pattern's
  length so far.
- **Effect**: removes the events written so far whose start lies in the place. `CLEAR 2` clears bar 2,
  `CLEAR 2:5-8` clears steps 5 to 8 of bar 2, and `CLEAR 2:5` clears bar 2 from step 5 to its end. Controls are not
  removed.
- **Precedence**: acts only on events written above it.
- **Refusals**:
  - Bars beyond the pattern give `chart.range.bars` (error).
  - An unreadable place gives `chart.syntax.place` (error).
  - In CHART 3, `CLEAR a:s` gives the warning `chart.clear.open_end`: it clears to the end of the bar, not one step.

### `pattern.drop`

- **Syntax**: `DROP <drum> [<drum> ...]`
- **Where**: a pattern.
- **Accepted**: funk and industrial, CHART 1 to 3.
- **Units and ranges**: drum names of the dialect.
- **Effect**: removes the events written so far that are a single pitch equal to that drum's pitch. In a notes
  pattern this also removes single notes of that pitch: `DROP snare` removes D2 (38).
- **Precedence**: acts only on events written above it.
- **Refusals**: an unknown drum gives `chart.instrument.unknown_drum` (error).

### `pattern.bars`

- **Syntax**: `BARS <n>`
- **Where**: a pattern.
- **Accepted**: funk and industrial, CHART 1 to 3.
- **Units and ranges**: n from 1 to 64.
- **Effect**: sets the pattern's length to n bars and removes the events written so far in bars after n. Later lines
  may make the pattern longer again.
- **Precedence**: acts on the events above it; a use repeats the pattern every n bars.
- **Refusals**: outside 1..64 gives `chart.range.bars` (error).

### `pattern.pump`

- **Syntax**: `PUMP <depth>`
- **Where**: a pattern.
- **Accepted**: funk and industrial, CHART 1 to 3.
- **Units and ranges**: an integer from 0 to 127.
- **Effect**: on every lane the pattern covers (all drum lanes for KIT), each placed bar gets controller 11
  (expression) in groups of four sixteenths. Each group starts at a multiple of four steps that is less than the
  bar's sixteenths (or, for a `loop` use, the rest of the use's place). The four values are: depth; depth +
  (127 − depth) × 0.3; depth + (127 − depth) × 0.8; and 127. Each value is rounded down. When the bar's sixteenths
  are not a multiple of 4, the last group runs past the bar's end.
- **Precedence**: a property of the whole pattern; the last PUMP line wins.
- **Refusals**: outside 0..127 gives `chart.range.value` (error).

### `pattern.program`

- **Syntax**: `PROGRAM <anything>`
- **Where**: a pattern.
- **Accepted**: funk and industrial, CHART 1 to 3.
- **Units and ranges**: not read.
- **Effect**: none. No program change is written.
- **Precedence**: none.
- **Refusals**: none. The note `chart.note.program` says the line is not used. In CHART 3 the line also gives
  `chart.directive.no_effect` (warning).

### `pattern.grid`

- **Syntax**: `G <letters> : <notes>`, for example `G X-x-O-o- : C2`
- **Where**: a pattern on a notes lane (or a guitar lane, see `pattern.guitar_grid`).
- **Accepted**: funk and industrial, CHART 1 to 3.
- **Units and ranges**: letters are the note-grid loudness letters, plus `-` (hold) and `.` (rest). Spaces and `|`
  are removed. The notes are note names, shapes or brackets with marks, and must have no rests.
- **Effect**: each loudness letter is a hit at its written step. Hits take the notes in order. One note given for
  many hits is used for every hit.
  - **Length**: the number r of `-` right after a hit gives a length of r + 0.85 steps. A hit with no `-` lasts the
    pattern's `len=`. In CHART 3, a note marked `'` lasts (r + 1) × 0.4 steps.
  - **Velocity**: the letter's value, plus 10 per `!`, plus the pattern's `vel=`.
  - The line fills whole bars from the current bar and moves the current bar on.
- **Precedence**: notes are placed with swing and `late=` when the pattern is used.
- **Refusals**:
  - Another letter gives `chart.syntax.grid_char` (error), and a missing `:` gives `chart.syntax.grid` (error).
  - A rest or no note in the list gives `chart.syntax.grid_notes` (error).
  - When the numbers of hits and notes differ, `chart.count.hits_notes` (error); hits without a note are left out.
  - A line that does not fill whole bars gives `chart.count.bar_fill` (error), and the notes are kept.
  - On a drum pattern, `chart.lane.line_kind` (error).
  - Before CHART 3, `'` gives the warning `chart.mark.short_ignored`.

### `pattern.melody`

- **Syntax**: `M [@<velocity>] <note> <length> <note> <length> ...`, for example `M @90 C2 2 E2 2 . 4`
- **Where**: a pattern on a notes or guitar lane.
- **Accepted**: funk and industrial, CHART 1 to 3.
- **Units and ranges**: lengths are numbers above 0, in written steps. `@` takes an integer velocity, and the default
  is 100. `.` or `r` is a rest of the given length.
- **Effect**: notes one after another from the start of the current bar.
  - **Length**: a note sounds for max(0.6 × length, length − 0.15) steps, or 0.4 × length with `'`.
  - **Velocity**: the current `@` value, plus 10 per `!`, plus the pattern's `vel=`.
  - `@` lasts to the end of the line before CHART 3. In CHART 3 it lasts until the next `@` in the same pattern.
  - In the funk dialect and in CHART 3, a mark written after a length (`A4 4\`) counts for the note. After a bracket
    such a mark is lost: write `[E3 G3]\ 4`, not `[E3 G3] 4\`.
  - On a guitar lane the notes are open.
  - The line fills whole bars and moves the current bar on.
- **Precedence**: as `pattern.grid`.
- **Refusals**:
  - A note without a length gives `chart.syntax.melody` (error), and a length of 0 or less also gives
    `chart.syntax.melody` (error).
  - A mark after a length in industrial charts before CHART 3 gives `chart.dialect.funk_only` (error).
  - Not filling whole bars gives `chart.count.bar_fill` (error).
  - Before CHART 3 there are two warnings: `chart.velocity.not_carried` for a later M line without an `@` that plays at
    100 after an earlier `@`, and `chart.velocity.rest_only` for an `@` on a line of rests only. A later M line whose own
    `@` stands after its first note gets the note `chart.velocity.late_at` (its first notes play at 100; MG-4187).

### `pattern.stream`

- **Syntax**: `S <note> <note> ...`, for example `S C2 D2 E2 F2`
- **Where**: a pattern on a notes lane.
- **Accepted**: funk and industrial, CHART 1 to 3.
- **Units and ranges**: one note or rest per written step.
- **Effect**: each note sounds for the pattern's `len=`, or 0.4 steps with `'` in CHART 3.
  - **Velocity**: 84, plus 16 on every written step whose position × `unit=` is a multiple of 4 sixteenths (counted
    from 0), plus 10 per `!`, plus the pattern's `vel=`.
  - The line fills whole bars and moves the current bar on.
- **Precedence**: as `pattern.grid`.
- **Refusals**: on a guitar or drum pattern, `chart.lane.line_kind` (error). Not filling whole bars gives
  `chart.count.bar_fill` (error). Before CHART 3, `'` gives the warning `chart.mark.short_ignored`.

### `pattern.exact`

- **Syntax**: `N <step>:<length>:<notes>:<velocity> ...`, for example `N 1:2:C2:100 5:2:E2,G2:90`
- **Where**: a pattern of any kind. On an ANVIL pattern each item plays as `f`.
- **Accepted**: funk and industrial, CHART 1 to 3.
- **Units and ranges**:
  - `<step>` is a number from 1, counted from the current bar. A step past the bar's end lands in a later bar.
  - `<length>` is a number above 0, in written steps.
  - `<notes>` is note names joined by `,`. On drum patterns, drum names are also allowed. In the funk dialect and
    in CHART 3, a bracket `[E3 A3]` is read as `E3,A3`.
  - `<velocity>` is an integer.
- **Effect**: one event per item at exactly the given step and length, with the velocity plus the pattern's `vel=`,
  kept to 1..127. Only the first note's marks count. On a guitar lane, an item shorter than 0.9 sixteenths is a
  mute, and a longer one is open. N lines do not move the current bar.
- **Precedence**: as `pattern.grid`.
- **Refusals**: an item that cannot be read, a step below 1 or a length of 0 or less gives `chart.syntax.note`
  (error), and only that item is skipped. A bracket in industrial charts before
  CHART 3 gives `chart.dialect.funk_only` (error).

### `pattern.ring`

- **Syntax**: `N <step>:<length>:<note>:<velocity>` with a length beyond the pattern or section, for example
  `N 13:64:G1:80`
- **Where**: a pattern.
- **Accepted**: funk and industrial, CHART 1 to 3.
- **Units and ranges**: as `pattern.exact`.
- **Effect**: a note keeps its full length even past the end of its use and its section. It rings into the next
  section until the next note of the same pitch on the lane, which cuts it 4 ticks early (same-pitch trim). The
  pattern itself stays as long as the bars its notes start in.
- **Precedence**: a mute in the same section cuts it at the mute's start unless the mute names `ring`. A TAKE on its
  lane in its own section removes it, unless the TAKE has `preserve`. A TAKE in a later section does not remove it.
- **Refusals**: as `pattern.exact`.

### `pattern.bend`

- **Syntax**: `BEND <step> <from> <to> <length>`, also written `BEND <step> <from> > <to> <length>`
- **Where**: a pattern.
- **Accepted**: funk and industrial, CHART 1 to 3.
- **Units and ranges**:
  - `<step>` is a written step in the current bar.
  - `<from>` and `<to>` are half steps, where ±2 is the bend range.
  - `<length>` is written steps.
- **Effect**: on every lane the pattern covers, a pitch-bend glide of 17 points from `<from>` to `<to>` over the
  length. It is held 30 ticks, then returns to 0, or returns at the start of the next note on the lane that starts at
  or after the glide's end, if that comes first. A glide that starts with a note begins at that note's real (loose)
  start when the note comes early. When the note comes late, the glide begins at the written step, up to 3 ticks before
  the note. The bend value is 8192 + half steps × 4096, kept to 0..16383. When glides overlap, the later one
  wins inside its span.
- **Precedence**: placed with each use of its bar. In CHART 3 a glide that would run past the pattern's end is
  shortened to end there.
- **Refusals**:
  - Not four numbers gives `chart.syntax.control` (error).
  - A step beyond the bar, or a bar after the pattern's last notes, gives the warning `chart.control.outside`. The
    bend is then never played.
  - Before CHART 3, a glide that runs past the pattern's end gives the warning `chart.control.ramp_past_end`.

### `pattern.bend_place`

- **Syntax**: `BEND <bar>:<step> <from> <to> <length>`
- **Where**: a pattern.
- **Accepted**: funk and industrial, CHART 3 only.
- **Units and ranges**: bar from 1 to 64 in the pattern; the rest as `pattern.bend`. DIP and SWELL take the same
  `<bar>:<step>` form, and CC takes it in its second place.
- **Effect**: as `pattern.bend`, at the given bar instead of the current bar.
- **Precedence**: as `pattern.bend`.
- **Refusals**: before CHART 3, the `:` makes the step unreadable: `chart.syntax.number` (error). A bar outside
  1..64 gives `chart.range.bars` (error).

### `pattern.dip`

- **Syntax**: `DIP <step> <depth> <length>`
- **Where**: a pattern.
- **Accepted**: funk and industrial, CHART 1 to 3.
- **Units and ranges**: depth in half steps, where ±2 is the range; length in written steps.
- **Effect**: a pitch-bend dip of 9 points. It goes from 0 to the depth at the middle and back to 0 over the length.
- **Precedence**: as `pattern.bend`.
- **Refusals**: not three numbers gives `chart.syntax.control` (error); the `chart.control.*` warnings as
  `pattern.bend`.

### `pattern.swell`

- **Syntax**: `SWELL <step> <from> <to> <length>`
- **Where**: a pattern.
- **Accepted**: funk and industrial, CHART 1 to 3.
- **Units and ranges**: from and to are controller values; each written value is rounded down and kept to 0..127.
- **Effect**: controller 11 (expression) in 17 even steps from `<from>` to `<to>` over the length, on every lane
  the pattern covers.
- **Precedence**: as `pattern.bend`; PUMP on the same pattern also writes controller 11, and both sets of events are
  written.
- **Refusals**: not four numbers gives `chart.syntax.control` (error); the `chart.control.*` warnings as
  `pattern.bend`.

### `pattern.cc`

- **Syntax**: `CC <controller> <step> <from> <to> <length>`
- **Where**: a pattern.
- **Accepted**: funk and industrial, CHART 1 to 3.
- **Units and ranges**: the controller number is not checked, so keep it to 0..127; values as `pattern.swell`.
- **Effect**: that controller in 17 even steps from `<from>` to `<to>` over the length, on every lane the pattern
  covers.
- **Precedence**: as `pattern.bend`.
- **Refusals**: not five numbers gives `chart.syntax.control` (error); the `chart.control.*` warnings as
  `pattern.bend`.

### `pattern.guitar_grid`

- **Syntax**: `PAT <name> GTL`, then `G <letters> : <notes>`, for example `G X-x-O-.- : E2`
- **Where**: a pattern on a guitar lane.
- **Accepted**: funk and industrial, CHART 1 to 3. Only industrial has guitar lanes. In funk, GTL is a notes lane and
  the line is `pattern.grid`.
- **Units and ranges**: letters `X`, `x` (muted), `O` (open), `-` (hold) and `.` (rest).
- **Effect**: `X` is a mute at velocity 112 and `x` a mute at 86. They last 0.55 and 0.44 sixteenths when `unit=`
  is above 1, and 0.55 and 0.44 written steps otherwise.
  `O` is an open note at 108 lasting r + 0.85 steps (r = the following `-`), or (r + 1) × 0.4 steps with `'` in
  CHART 3. `!` adds 10, and the pattern's `vel=` is added. The line fills bars like `pattern.grid`.
- **Precedence**: as `pattern.grid`.
- **Refusals**: other letters give `chart.syntax.grid_char` (error); the rest as `pattern.grid`.

### `pattern.anvil`

- **Syntax**: `PAT <name> ANVIL`, then `A <letters>`, for example `A A.a.f...`
- **Where**: an ANVIL pattern.
- **Accepted**: industrial only, CHART 1 to 3.
- **Units and ranges**: letters `A` (large), `a` (small), `f` (far), `.` and `-` (rests); one written step each.
- **Effect**: each hit writes layered notes, each at the layer velocity × the use's velocity factor ÷ 100:
  - large: IMPACT 40 at 100 for 3 sixteenths, METAL 30 at 124 for 3, and METAL 37 at 112 for 2;
  - small: METAL 38 at 120 for 2, and METAL 49 at 100 for 2;
  - far: METAL 30 at 84 for 3, and METAL 37 at 60 for 2.

  The use's velocity factor is 100 plus the pattern's and the use's `vel=`, times `fade=`. The line fills bars and
  moves the current bar on.
- **Precedence**: an ANVIL use covers METAL and IMPACT for `over` and mutes.
- **Refusals**: in funk charts, `PAT <name> ANVIL` gives `chart.lane.unknown` (error), so the A line under it is
  `chart.syntax.outside` (error). An A line in another pattern gives `chart.lane.line_kind` (error). Other letters
  give `chart.syntax.grid_char` (error).

### `pattern.copy`

- **Syntax**: `PAT <new> [<lane>] = <base> [options]`, for example `PAT b2 = b`
- **Where**: anywhere, like `pattern.pat`.
- **Accepted**: funk and industrial, CHART 1 to 3.
- **Units and ranges**: `<base>` is an existing pattern. `<lane>`, if written, must be of the same kind as the base's
  lane. The options are those of `pattern.pat`, written after `<new>` or after `<base>`.
- **Effect**: a new pattern with the base's lane (or `<lane>`), metre, unit, velocity offset, length, swing, late,
  events, controls, PUMP and bars. Lines under the copy add to it from its bar 1. Options change the copy's settings
  for its later lines; the copied events keep their velocities and lengths.
- **Precedence**: later changes to the base do not reach the copy.
- **Refusals**: an unknown base gives `chart.reference.unknown_pattern` (error). A lane of another kind gives
  `chart.lane.copy_kind` (error). A repeated name gives `chart.reference.duplicate_pattern` (error).

## Section directives

### `section.section`

- **Syntax**: `SECTION "<name>" bars=<n> [metre=<m>]`
- **Where**: anywhere. It ends the open pattern or section and starts a section.
- **Accepted**: funk and industrial, CHART 1 to 3.
- **Units and ranges**: bars from 1 to 200. The name is quoted or one word. `metre=` gives every bar its metre; the
  default is the METRE in force.
- **Effect**: a stretch of song time after the previous section. A time signature event is written at each bar
  whose metre differs from the last one written. A marker event with the name is written at the first bar. A
  section with no notes still takes its time. Bars where no note starts give the note `chart.note.empty_bars`. A pattern note that its own negative `late=` pushes ahead of the section's first beat belongs to the section's first bar and sounds at the end of the previous section; in the song's first section it starts at the song's start and gives the note `chart.note.early_start` (MG-4037). Any other note before or after its section's bars refuses the chart, naming the lane, the pattern and the tick.
- **Precedence**: sections play in the order written, each once.
- **Refusals**: a missing name gives `chart.syntax.section` (error), and a missing `bars=` gives `chart.syntax.line`
  (error). Bars outside 1..200 give `chart.range.bars` (error). When the line is refused, the lines under it are
  outside a section.

### `section.use`

- **Syntax**: `<place> <pattern>`, for example `1-4 groove`. Several uses on one line are joined with commas:
  `1-4 groove, bass`.
- **Where**: a section.
- **Accepted**: funk and industrial, CHART 1 to 3.
- **Units and ranges**: a place in the section's bars and steps.
- **Effect**: each bar of the place plays the pattern bar in turn: the first bar plays pattern bar 1 (or `from=`),
  and the bars cycle through the pattern's length. Events past the end of a section bar, or outside the place's
  steps, are left out. Pitches stay as written except for `up=`.
- **Precedence**: see Precedence 5 and 6. Without `over`, a notes pattern on a lane that already has notes in the
  place gives the note `chart.note.overlap`, and both sound.
- **Refusals**: an unknown pattern gives `chart.reference.unknown_pattern` (error). Nothing after the place gives
  `chart.syntax.use` (error). An unreadable place gives `chart.syntax.place` (error). A pattern with longer bars than
  the section's first bar of the place gives the warning `chart.count.metre_mismatch`.

### `section.use_flag`

- **Syntax**: `<place> <pattern> over`, `<place> <pattern> loop` or `<place> <pattern> once` (flags may be combined)
- **Where**: a section.
- **Accepted**: funk and industrial, CHART 1 to 3.
- **Units and ranges**: the words `over`, `loop` and `once`.
- **Effect**:
  - `over` first removes the notes already placed on the pattern's lanes (all drum lanes for KIT) inside the place.
    For KIT this includes patterns of their own drum lanes (CONGA, PERC and the like) written above the KIT use; the
    check names them and their removed notes (`chart.note.over_kit`, MG-4187). Write them after the KIT use to keep them.
  - `loop` lays the whole pattern end to end in time from the place's first bar, ignoring section bar lines, and
    stops at the end of the place's last bar. It always starts at the pattern's bar 1; `from=` and `once` have no
    effect with it.
  - `once` plays each pattern bar at most once, and the bars after that stay silent.
- **Precedence**: `over` acts on the uses written before it, not on derived lanes, layers or TAKEs.
- **Refusals**: any other flag word gives `chart.syntax.unknown_word` (error).

### `section.use_options`

- **Syntax**: `<place> <pattern> [up=<n>] [vel=<n>] [fade=<a>><b>] [from=<n>] [skip=<places>]`
- **Where**: a section.
- **Accepted**: funk and industrial, CHART 1 to 3.
- **Units and ranges**:
  - `up=` is an integer in half steps.
  - `vel=` is an integer.
  - `fade=` is two numbers in percent.
  - `from=` is a pattern bar from 1.
  - `skip=` is section places joined by commas, bars only.
- **Effect**:
  - `up=` moves every non-drum pitch. A note or chord with a pitch outside 0..127 is then left out whole.
  - `vel=` is added to each note's velocity.
  - `fade=a>b` multiplies velocities by a percent that moves in a straight line from a at the place's start to b
    at its end.
  - `from=` starts at that pattern bar. It has no effect with `loop`.
  - `skip=` leaves those section bars silent. With `loop` it leaves out the pattern bars that start in those section
    bars; when the two bar lengths differ, notes can sound in a skipped bar and be missing in the next one.
  - Velocities are worked out as (velocity + `vel=`) × fade ÷ 100, rounded down and kept to 1..127. Spread is
    added afterwards.
- **Precedence**: options apply to this use only.
- **Refusals**: an unknown option gives `chart.syntax.option` (error). A fade without two parts gives
  `chart.syntax.fade` (error). An integer written `=+N` before CHART 3 gives the warning `chart.number.plus_sign`.

### `section.mute`

- **Syntax**: `<place> mute <lane> [<lane> ...]`, with lanes, KIT, ANVIL, PART names, `ALL` or `ring`
- **Where**: a section.
- **Accepted**: funk and industrial, CHART 1 to 3.
- **Units and ranges**: a section place.
- **Effect**: in each bar of the place, notes of the named lanes that start inside the place's steps are removed.
  Notes that started earlier and ring into it are cut at its start. With `ring` among the names, those ringing
  notes keep their length.
- **Precedence**: mutes run after pattern uses, derived lanes and layers, and before TAKEs. They do not remove
  controller events. A TAKE on a muted lane still writes its notes.
- **Refusals**: an unknown name gives `chart.lane.unknown` (error).

### `section.derive`

- **Syntax**: `<place> <to> from <from> [options]`, for example `1-8 SUB from BASS up=-12`
- **Where**: a section.
- **Accepted**: funk and industrial, CHART 1 to 3.
- **Units and ranges**: the options of `header.layer`.
- **Effect**: as `header.layer`, for the notes of `<from>` that start in the place's bars. Copies that would start in
  the last tick of the place's last bar or later are dropped.
- **Precedence**: derived lanes run in line order, after the section's pattern uses and before the LAYER lines. A
  derived lane runs even when `<to>` already has notes.
- **Refusals**: as `header.layer` (`chart.syntax.derive`, `chart.syntax.option`, `chart.reference.key_missing`,
  `chart.number.plus_sign`).

### `section.tempo`

- **Syntax**: `TEMPO <bars> <bpm>`, for example `TEMPO 5 96`
- **Where**: a section.
- **Accepted**: funk and industrial, CHART 1 to 3.
- **Units and ranges**: a section place (only its first bar counts) and a tempo from 20 to 400.
- **Effect**: a tempo event at the start of the place's first bar.
- **Precedence**: Precedence 3. Two TEMPO lines on one bar write two events at the same tick, in line order, and
  the later one is in effect.
- **Refusals**: a tempo outside 20..400 gives `chart.range.tempo` (error). No value, or three or more, gives
  `chart.syntax.tempo` (error). An unreadable place gives `chart.syntax.place` (error).

### `section.tempo_ramp`

- **Syntax**: `TEMPO <bars> <a> > <b>`, for example `TEMPO 3-4 148 > 74`
- **Where**: a section.
- **Accepted**: funk and industrial, CHART 1 to 3.
- **Units and ranges**: as `section.tempo`; both tempos are 20..400.
- **Effect**: tempo events every 2 sixteenths (240 ticks) from the start of the place's first bar.
  - Let T be the place's length in ticks, from the start of its first bar to the end of its last. The ramp has
    n = max(1, T ÷ 240 rounded down) steps.
  - Event k (0 to n) carries a + (b − a) × k ÷ n, at 240 × k ticks.
  - The last event comes 1 tick early.
- **Precedence**: as `section.tempo`.
- **Refusals**: as `section.tempo`.

### `section.metre`

- **Syntax**: `METRE <bars> <metre>`, for example `METRE 4 7/8`
- **Where**: a section.
- **Accepted**: funk and industrial, CHART 1 to 3.
- **Units and ranges**: a section place (bars only count) and a metre.
- **Effect**: those bars of the section take that metre, so they change length.
- **Precedence**: the last line for a bar wins over `metre=` on the SECTION line.
- **Refusals**: an unreadable metre gives `chart.syntax.metre` (error), and an unreadable place gives
  `chart.syntax.place` (error).

### `section.swing`

- **Syntax**: `SWING <percent>`
- **Where**: a section.
- **Accepted**: funk at CHART 1 to 3; industrial at CHART 3 only.
- **Units and ranges**: 45 to 75 inclusive.
- **Effect**: the swing for the uses of this section whose pattern has no `swing=`.
- **Precedence**: second in the swing order. The last SWING line of a section wins, and it applies to the whole
  section, uses above it included.
- **Refusals**: outside 45..75 gives `chart.range.swing` (error). In industrial charts before CHART 3 it is read as a
  place: `chart.syntax.place` (error).

### `section.chords`

- **Syntax**: `CHORDS <bars> <chord>`, for example `CHORDS 1-4 Em7`
- **Where**: a section.
- **Accepted**: funk and industrial, CHART 2 and 3.
- **Units and ranges**: whole bars of the section (no `:` step part), and one chord name the product reads (root,
  quality, extensions, `/bass`).
- **Effect**: declares the chord for those bars. It makes no note and changes no timing. The song's chord list
  holds it. For each section and bass lane with notes on strong beats under a declared chord, the check writes one
  note `chart.check.chord_fit` that counts how many of them are chord tones.
- **Precedence**: a CHORDS line takes no statement number, so the ids of the uses around it stay the same.
- **Refusals**:
  - A step part or a missing chord gives `chart.chords.bars` (error).
  - An unreadable chord gives `chart.chords.symbol` (error).
  - Two chords on one bar give `chart.chords.overlap` (error).
  - Before CHART 2, CHORDS is read as a place: `chart.syntax.place` (error).

## Take directives

### `take.take`

- **Syntax**: `TAKE <lane> <start> <duration> <pitch> <velocity> [<start> <duration> <pitch> <velocity> ...]`
- **Where**: a section, once per lane.
- **Accepted**: funk and industrial, CHART 1 to 3.
- **Units and ranges**: all integers.
  - **start**: ticks at 480 per quarter (120 per sixteenth), or at the chart's PPQ line (CHART 3), counted from the
    start of the section's first bar. 0 to 100000000.
  - **duration**: ticks, 1 to 100000000; CHART 3 also takes 0 (the note-off follows the note-on at the same tick).
  - **pitch**: 0 to 127.
  - **velocity**: 1 to 127.
  - At most 4096 notes on one line.
- **Effect**: replaces every note the section wrote on the lane (Precedence 6.8, 7 and 8) with exactly these notes.
  - The notes take no swing, `late=`, looseness or spread, and no same-pitch trim.
  - The lane's controller and bend events stay.
  - The notes count for `chart.note.empty_bars`.
- **Precedence**: Precedence 7: `TAKE KICK` replaces the KICK notes of a KIT pattern; the other drums stay.
- **Refusals** (`chart.read.other`, error, unless named otherwise):
  - The lane is not a lane, for example KIT.
  - The groups are not whole groups of four.
  - A value is out of range.
  - The lane already has a TAKE in this section.
  - A value is not an integer: `chart.syntax.line` (error).
  - A note that ends after the section's end stops the build: `chart.expand.builder_stopped` (error, no MIDI). In a
    chart with MAP lines it may ring on, up to four quarter notes past the end of the song.
  - A pattern or TAKE note in a neighbouring section that starts inside a TAKE note of the same pitch also stops
    the build.

### `take.preserve`

- **Syntax**: `TAKE <lane> preserve <start> <duration> <pitch> <velocity> ...`
- **Where**: a section.
- **Accepted**: funk and industrial, CHART 1 to 3.
- **Units and ranges**: as `take.take`.
- **Effect**: as `take.take`, but only the lane's notes that start and end inside the section are removed. Notes
  that start before the section or ring past its end stay. A kept note with the same start tick and pitch as a TAKE
  note is removed, so the note does not sound twice.
- **Precedence**: Precedence 8.
- **Refusals**: as `take.take`.

### `take.order`

- **Syntax**: `TAKE <lane> preserve order <count> <key> ... <key> <start> <duration> <pitch> <velocity> ...`
- **Where**: a section.
- **Accepted**: funk and industrial, CHART 1 to 3.
- **Units and ranges**: count from 1 to 128, then that many distinct MIDI keys 0..127.
- **Effect**: as `take.preserve`. Also, in the MIDI file, the lane's events at one tick are ordered by pitch in this
  key order: listed keys first, then the others in their usual order. It changes no note, only the order of events
  at one tick.
- **Precedence**: applies to the whole lane, for the whole song.
- **Refusals** (`chart.read.other`, error):
  - `order` without `preserve`, or without a count.
  - A count outside 1..128, or fewer keys than the count.
  - Keys that repeat, or fall outside 0..127.
  - A second order for the same lane in another section stops the build: `chart.expand.builder_stopped` (error).

### `take.empty`

- **Syntax**: `TAKE <lane> preserve empty` (also `TAKE <lane> preserve order <count> <keys> empty`)
- **Where**: a section.
- **Accepted**: funk and industrial, CHART 3 only.
- **Units and ranges**: nothing after `empty`.
- **Effect**: as `take.preserve` with no notes: the lane is silent in the section, apart from the notes that start
  before it or ring past its end.
- **Precedence**: Precedence 8.
- **Refusals** (`chart.read.other`, error): before CHART 3; without `preserve`; anything after `empty`; or an
  unknown lane.

### `take.overlap`

- **Syntax**: `TAKE TOMS 0 480 45 90 240 480 45 90`: a TAKE line with two notes of one pitch that overlap.
- **Where**: a section.
- **Accepted**: never: no dialect or version accepts it.
- **Units and ranges**: notes of one pitch must come in time order, each starting at or after the end of the one
  before.
- **Effect**: none. The whole line is refused and the lane keeps its section notes.
- **Precedence**: none.
- **Refusals**: `chart.read.other` (error).

## Other lines

### `other.unknown`

- **Syntax**: a line whose first word the format does not have, for example `WOBBLE 1`.
- **Where**: anywhere.
- **Accepted**: never: no dialect or version accepts it.
- **Units and ranges**: none.
- **Effect**: none. The line is skipped.
- **Precedence**: none.
- **Refusals**, by where it stands:
  - outside a pattern or section: `chart.syntax.outside` (error);
  - in a notes, guitar or anvil pattern: `chart.syntax.unknown_word` (error);
  - in a drum or KIT pattern: `chart.instrument.unknown_drum` (error), since the word is read as a drum row;
  - in a section: `chart.syntax.place` (error), since the word is read as a place.

## Imported songs: LANE, PPQ and MAP

`midigenesis chart-import` (MG-3714) writes three CHART 3 header lines so that a whole MIDI song survives the round
trip exactly. They stand before the first PAT or SECTION line. In a chart before CHART 3 they are the
`chart.syntax.outside` error there. After the first PAT or SECTION line they are read like any other line: in a notes,
guitar or anvil pattern `chart.syntax.unknown_word`, in a drum or KIT pattern `chart.instrument.unknown_drum`, in a
section `chart.syntax.place` (all errors). A chart without them builds exactly as before. Every refusal below is
`chart.read.other` (error).

- **LANE**: `LANE <lane> channel=<1..16> [program=<0..127>] [name="TEXT"]`. `name=` is the last option and gives the
  lane's track its name (1 to 200 bytes, no double quote). The lane's notes, controllers and bends use that MIDI
  channel, and with `program=` the lane's track gets one program change at tick 0, right after its track name.
  Refused: an unknown lane, a second LANE line for one lane, a missing channel, a value out of range, an unknown or
  repeated option.
- **PPQ**: `PPQ <1..32767>`. The MIDI file's ticks per quarter note; TAKE starts and durations and bar sizes use it.
  With a PPQ other than 480 the chart holds no PAT or LAYER line, and its sections hold only TAKE, METRE and CHORDS
  lines; every bar must be a whole number of ticks. Refused: a second PPQ line, a value out of range.
- **MAP**: `MAP exact`, `MAP TEMPO <tick> <microseconds per quarter>`, `MAP METRE <tick> <n>/<d> <clocks> <32nds>`
  (d a power of two) and `MAP KEY <tick> <sharps or flats> <mode>`. Any MAP line makes the MAP events the song's whole
  tempo, time-signature and key map, each written as given at its absolute tick: the header TEMPO, the bar metres
  and KEY then write no such events, and a section TEMPO line is refused. Refused: events out of time order, a value
  out of range, a denominator that is not a power of two, an event after the end of the song (stops the build).

## Examples

The test `core.chart_reference` builds each example below with the product. It checks the facts stated with it,
and that the text here matches its own copy.

**Swing order.** Section "one" has its own SWING 54, section "two" uses the header's 60, and section "three" uses
pattern b's `swing=66`. KICK has no looseness. So the kick notes start at ticks 0 and 129 (54), 1920 and 2064 (60),
and 3840 and 3998 (66).

Dialect: funk

```chart example swing_precedence
SONG "Swing order"
SWING 60
PAT a KICK
kick xx..............
PAT b KICK swing=66
kick xx..............
SECTION "one" bars=1
SWING 54
1 a
SECTION "two" bars=1
1 a
SECTION "three" bars=1
1 b
END OF SONG
```

**TAKE over a KIT kick.** KICK holds exactly the two TAKE notes: ticks 0 and 960, 240 ticks long, at velocities
100 and 90. SNARE keeps the KIT pattern's two snare hits.

Dialect: funk

```chart example take_over_kit
SONG "Take over kit"
PAT d KIT
kick X...X...X...X...
snare ....X.......X...
SECTION "one" bars=1
1 d
TAKE KICK 0 240 36 100 960 240 36 90
END OF SONG
```

**Two TEMPO lines on one bar.** The tempo events are, in order: tick 0 at 600000 microseconds per quarter (100),
then tick 1920 at 666666 (90), then tick 1920 at 428571 (140). The later one, 140, is in effect from bar 2.

Dialect: industrial

```chart example tempo_twice
SONG "Tempo twice"
TEMPO 100
PAT b BASS
N 1:4:E1:100
SECTION "one" bars=2
1-2 b
TEMPO 2 90
TEMPO 2 140
END OF SONG
```

**An unknown word outside.** Line 2 gives `chart.syntax.outside` (error); the chart is not accepted.

Dialect: industrial

```chart example unknown_outside
SONG "Unknown word"
WOBBLE 1
PAT b BASS
N 1:4:E1:100
SECTION "one" bars=1
1 b
END OF SONG
```

**An unknown word in patterns.** Line 4, in a BASS pattern, gives `chart.syntax.unknown_word` (error). Line 7, in a
KIT pattern, gives `chart.instrument.unknown_drum` (error).

Dialect: industrial

```chart example unknown_pattern
SONG "Unknown word in patterns"
PAT b BASS
N 1:4:E1:100
WOBBLE 1
PAT d KIT
kick X...............
WOBBLE 1
SECTION "one" bars=1
1 b
1 d
END OF SONG
```

**An unknown word in a section.** Line 6 gives `chart.syntax.place` (error).

Dialect: funk

```chart example unknown_section
SONG "Unknown word in a section"
PAT b BASS
N 1:4:E1:100
SECTION "one" bars=1
1 b
WOBBLE 1
END OF SONG
```
