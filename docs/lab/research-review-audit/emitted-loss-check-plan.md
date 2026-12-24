# Plan: did the 1,766 lines "outside" really leave nothing in the delivered MIDI? (R131)

Written 23 December 2026, before any control event in a MIDI file was read or counted. Only file names, hashes and the
builder script had been read. It is about Sections 5.1 to 5.3 of `docs/lab/paper/mgchart-manuscript.md`.

## 1. The pieces, and how text and MIDI are tied

The brief names `docs/lab/paper/mgchart-number-lineage.*`; that file does not exist. The number table is
`docs/lab/research-review-audit/rp289-number-lineage.tsv`. It leads to:

- the simulation: `research-r/r5codex/a_controls.py`, results per song in `a-per-chart.tsv`, totals in `a-strata.tsv`
- the 386 replies and the delivered MIDI: listed in `parity/proof-A-results-v2/funk.tsv` and `industrial.tsv`
- the builder of that time: `funk/tools/build_song.py`; for industrial the four versions kept in the history of the song repository

(All paths are under `C:/GIT/MidiGenesis-tmp`.) What was found before this plan:

| Check | Result |
|---|---|
| Built text equals the reply the simulation read (apart from line ends) | 383 of 386 |
| The other three | 035 (joined from two answers), 102 and 148 (repaired by hand) |
| Builder of that time, run again on the built text, gives the delivered MIDI byte for byte | 386 of 386 |
| Songs of the 92 "bend rebuilds" among the 386 | 78; the other 14 are songs 001 to 014, which were never simulated |
| First delivered MIDI of these 78, byte for byte from the older builder version | 77; one song (086) has the same bytes before and after |

So text and MIDI are tied for all 386 songs. The three songs whose reply was not the built text are not judged as first
replies; their built text gets a row of its own.

## 2. What each line should cause

One step is 120 ticks, times the `unit=` of the pattern. The event is on the track of the pattern's lane; a `KIT` pattern
means all drum tracks, `ANVIL` the two metal tracks.

| Line | Events | Tolerance |
|---|---|---|
| `SWELL s a > b n` | 17 values of controller 11 from a to b, evenly over n steps | every value equal, each tick within 1 |
| `CC c s a > b n` | the same with controller c | same |
| `BEND s a > b n` | 17 pitch bends from a to b half steps (4096 per half step), then back to 0 | at least 80% of the points, each tick within 4 |
| `DIP s d n` | 9 pitch bends down to d and back | same as BEND |

**Where:** bar starts come from the MIDI file itself (section markers and metre events), the bars that play a pattern from
the section lines of the text. A line inside is expected at its bar and step each time that bar is played.
A line outside has no bar of its own, so its events are searched on its track **in the whole song, at any tick**. That is
stricter than looking only where it may have been meant.

**What else can cause the same events:** another line with the same numbers on the same lane; a copy of the pattern
(`PAT b = a` takes the control lines along, and a longer copy can bring an outside line inside); `PUMP` (controller 11);
note marks: slide and fall (pitch bend), vibrato (controller 1); the reset to 0 after a bend. No default controller values are
written by this builder.

## 3. Two methods

1. **Reading.** An own small MIDI reader looks for the events in the delivered file. Verdicts: *present* (found, and no
   other line explains it), *absent* (not found anywhere on the track), *cannot tell* (found, but each place is also
   explained by another line that is played).
2. **Taking the line away.** The line is blanked in the text and the song is built again with the same builder. Equal bytes
   mean: this line changed nothing in the file. This decides the "cannot tell" cases too. It uses the old builder, so it is
   not independent of it; method 1 is. All outside lines of a song are also blanked together.

Per line the page also says whether the builder's remarks at the time (`remarks.txt`) named that line.

## 4. Is the check able to find anything?

- **Lines inside, in a bar that is played,** must be found. If the reader finds fewer than 90% of them, it says nothing about
  the others and the result is "open". Lines inside whose bar or pattern is never played are counted apart.
- **Planted songs:** small made-up songs, both dialects, all four kinds: a line inside, one after the last bar, one after the end of
  its bar, and one outside that a longer copy brings inside. Expected: found, absent, absent, found.
- **Planted changes:** for 100 inside lines (seed 131) their events are taken out of the list that was read: the verdict must
  change to absent. For 100 outside lines their events are put in: it must change to present.

## 5. Rows

Funk; industrial with the first and only MIDI; industrial with rebuilt bends, for the first MIDI and for today's MIDI; the
18 joined texts apart; the built text of 035, 102 and 148 apart; the 46 lines the simulation did not cover apart.
The line list must give the same counts per song as `a-per-chart.tsv`, or the work stops.

## 6. What would confirm and what would contradict the simulation

- **Confirmed:** at least 99% of the judged outside lines are absent by both methods, and the control in part 4 is passed.
- **Contradicted:** more than 5% of the outside lines are present or change the file.
- **Between:** the number in the paper has to be corrected to the counted one.
- Inside lines that left nothing are the other direction: they make the loss larger than 1,766. They are reported beside it, not added in silence.

The count is run twice and compared by hash. At least 20 lines from both groups are read by hand (seed 131).
Limit from the start: this is the MIDI of the old builder script, not of the program.
