# Research: The louder of two meeting drum hits stays (MG-4221)

Read: `src/mgl/chart_reader.cpp`, `chart_expand.cpp`, `chart_smf.cpp`, `chart_check.cpp`, `chart_diagnose.cpp` and their callers at
8792d50a38, and the ruling (3c17bc53e8). Today's behaviour was run with the read-only build of 9ad061f557 on seven made-up charts
with SEED 1 to 20 (tests/fixtures/chart_hits; its chart code is that of main 5a4c65af3e).

## D1. Where the loss happens

- **Finding**: `Part.note` adds a random -L..L to each start (L is 0 to 3 on drum lanes). The writer then sorts by start, ends each
  note 4 ticks before the next of its pitch and leaves it out when that leaves under 5 ticks. Two hits at one place are at most 6
  ticks apart, so exactly one stays: the later one. Seen: `funk.loud_first`, SEED 1: 43, 37, 37, 120 at the four steps written 120.

## D2. When to take the softer hits out

- **Decision**: at the end of the build, after every draw and every TAKE, before the check of overlapping TAKE notes.
- **Rationale**: every other note keeps its random draws, so the line changes only the meeting hits. A TAKE's pattern hits are gone
  already where the section owns them; what is left meets over a section line.
- **Alternatives considered**: taking them out before the draws (moves every later draw, so other notes change); a new rule in the
  writer (it knows no place before the shift, and every other reader of the built notes would still see the lost hit).

## D3. What a place is

- **Decision**: the note's tick after swing and `late=`, rounded down and never below 0, as `Part.note` rounds it.
- **Rationale**: two hits 0.3 ticks apart start at the same tick, so for the MIDI they are at one place. Hits pushed before the song's
  start all start at 0.
- **On the written grid** (`ExpandOptions::writtenGrid`, used to pair unisons and for section reports) the place is still the real one:
  otherwise the rows of a flam would meet there and the two builds would hold different notes.

## D4. Loudness and the equal case

- **Decision**: the written loudness, after `vel=` and `fade=`, before the spread of up to 3. Equal: the hit placed first.
- **Rationale**: with the spread, 100 and 98 could change places with SEED; the ruling asks that SEED never decides.

## D5. TAKE notes

- **Finding**: today a TAKE note is always written. A pattern hit that ends up inside it stops the build ("TAKE overlaps a same-pitch
  note"): 11 of 20 SEEDs of `funk.take`. When it starts earlier it is cut away.
- **Decision**: with the line the pattern hit gives way before that check, so the chart builds for every SEED. Without the line nothing
  changes. The TAKE's place is its exact start.

## D6. Where the note is made

- **Decision**: in the check only (`checkChart`), as `chart.check.chord_fit` is.
- **Rationale**: `midi-export` prints the expander's remarks on standard error, and `cli.chart_early_note_bytes` holds the hash of that
  text for every fixture. The ledger asks for a remark of the chart check.
- **Alternatives considered**: a remark of the expander as MG-4187's KIT note (changes what `midi-export` prints for existing charts).
- One note per drum, louder line(s) and staying line, with every step in it: a pattern repeated 100 times would otherwise fill the list
  of 500 findings. It comes last in the list, so earlier entries keep their order.

## D7. Rules versions

- **Decision**: `/16`, `/17`, `/18` (chart version 1, 2, 3) and `/19`, `/20`, `/21` with a filled drum row. The table of MG-4187 gets one
  more column, `hits`. A version without it checks without the note and reads `HITS` as the unknown line it was.
- **Rationale**: a record names the rules it was made under and is proved by them; a chart refused for an unknown `HITS` line must stay
  refused in that proof.

## D8. The line

- **Decision**: `HITS louder`, read before the first `PAT` or `SECTION`, beside `CHART`, in both dialects and every version.
- **Rationale**: the ruling's example name. The place rule is `CHART`'s, `LANE`'s and `MAP`'s, so nothing inside a pattern or section
  changes its meaning. An unknown word gives `chart.syntax.option` as other options do, so no new code is needed.
- `src/composer/song_text*` (MG-3545) is a second reader for older charts; it knows neither `CHART` nor `HITS` and names the line as a
  mistake. It is left as it is: it refuses, it does not misread.

## D9. Joining replies

- **Finding**: the joiner finds the start of a chart at `SONG`, or at a `CHART` line above it with only blank and comment lines between. A
  `HITS louder` line there would cut off itself and the `CHART` line above it without a word.
- **Decision**: exactly the line `HITS louder` counts there as part of the header. No reply written so far holds it.

## D10. What stays open

- Hits near each other but not at one place (under about 9 to 15 ticks, for example `late=5`) still follow today's rule. The ruling covers only
  the same place.
