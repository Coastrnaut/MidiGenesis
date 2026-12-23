# The 400-song comparison repeated on a gated build (2026-12-23, 09:10 EST)

**Question.** The figures of MG-3666 for the 400 delivered songs came from a prototype build. The gate of 2026-12-18 tested the comparison tool on planted cases only. Does a gated build give the same figures?

**Answer.** Yes. On build 5a4c65af3e (gated 2026-12-23, 4,130 of 4,130 tests; program sha256 210ecea6...) all 400 rows equal those of December, and all 400 generated MIDI files have the same bytes. No model was called.

| | December, prototype | Today, gated, same song versions |
|---|---|---|
| Funk | 199 agree, 1 held (073); MIDI equal 200 | the same |
| Industrial | 193 agree, 7 held; MIDI equal 17, other conductor track 182, not built 1 (067) | the same |
| Report file, sha256 | 7853e87f... | 0ff62adc... |

The files differ only where they name the build and the hash of the status table (its folder paths point to my copy).

## What went wrong first

My first two runs gave 29 held funk songs instead of 1. The program was not the cause:

1. The song folders have received a later version of each funk song since December (`source-v3.txt`). The program takes the newest version. All 200 funk charts were different from those judged in December.
2. A copy of the folders without the later version changed nothing, because the program takes each song's folder from the status table and uses `--catalogue` only when that entry is missing (`factory_parity.cpp:411-419`, read).
3. The third run used a copy of the status table that names the copied folders. For 7 songs (001, 002, 031, 060, 061, 073, 146) the December version was an earlier v3, kept in `funk/old-v3-from-out`.

These two runs also show that the comparison can fail: with other charts it reported 28 changed rows.

**What the judge says about the later funk versions.** It holds 29 of the 200: 27 for `factory.judge.range` (notes outside the playable range of an instrument, for example 33 trumpet notes above the limit in song 005) and 2 for `factory.judge.flat_loudness` (021, 156). This is a rule's answer, not a verdict on the music; nobody listened to them for this page.

## For engineering

The report of a comparison does not say which songs it judged. Two runs with different charts carry the same `inputs`. Change: the report names the folder and the hash of the chart for each song, and a folder outside `--catalogue` is reported. Test: two catalogues that differ in one chart give reports that differ in that song's hash. Plant: a status table that names a folder outside `--catalogue`; the run must say so.

## Method

`parity-400-gated/`: copy the folders without the later versions, take the 7 kept versions, run and compare. Each chart was matched to December's by sha256 (400 of 400).

## Answer from Music (2026-12-23)

The higher notes in the later funk versions were allowed on purpose: decision 147 lets each lane that is not drums go up to 7 half steps beyond the range of the original song. That guard compares with the original, not with the instrument, which explains the 27 holds. Music then tested the keys one by one on the current funk kit (kit-funk5-R1, one note every 2 seconds, velocity 100): trumpet keys 76 to 89 and clavinet keys 28 to 53 all sound, the clavinet keys 28 to 37 with a weak fundamental. By Music's report these ranges cover every flagged trumpet and clavinet note in the 27 songs. The flagged TALK notes (017, 123) and SOLO notes (022) were not tested. The test shows that the notes sound, not that a player could play them. Research did not repeat it.

Engineering id for the task on this page (lead, 2026-12-23, in the ledger before the next gate): MG-4403.
