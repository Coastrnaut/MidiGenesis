# Faults in all finished songs: plan (group R44)

Written 2026-12-22, 21:20 EST, before any fault was counted. Results go to `song-faults-all.md`. It extends the fault list of `song-faults-and-likeness.md`
(271 songs, group R22). Exploratory: no registered entry, no quality verdict, no ranking of models. Nothing is listened to. No model or paid call. No song is changed.

## Songs

All 527 cells of `f200/<lane>-funk` that were finished by 21:05 EST (state "replied", or a `joined.txt` exists): lanes w 275, f 112, g 76, c 61, p 2, m 1. 147 of them are joined
from two pieces; counts are given with and without them. 30 are songs 922 to 941, a closed listening group: they count in totals and are never named. Held songs without a joined text are left out.
Song number = lane number + cell - 1. Songs of one lane are not independent.

MIDI files: `midigenesis.exe midi-export FILE.mgchart --dialect funk --out OUT.mid`, and `chart lint`, from `check-1996e5c352/bin` (newest drop).

## Method

`model.py` reads the chart and places every note the way the program's source does (`chart_reader.cpp`, `chart_expand.cpp` at 1996e5c352), without its small random spread. So each note in the file
can be traced to its pattern and line, and each written note that is missing in the file is seen. Check before the rules: every file note must have one placed note within 4 ticks.
**Seen before this plan:** this check on the first 137 songs (492,475 notes, none without a partner; 21 written notes are not in the files), the exporter's remarks on the 456 songs of group R31, and the plan lines of 5 songs.

## Rules

"Sure" = against the text, the brief or the instrument. "Look" = can be meant, a person should look. All limits are this page's own.

| rule | sure | look |
|---|---|---|
| 1a | - | the plan (the # lines above SONG) names a lane and the lane never plays |
| 1b | - | a plan line that begins with a section's name lists a lane (in capitals) that is silent in that section; lines with words such as "silent", "out", "until" are left out |
| 2a, 2b | a lane has patterns or a derived line, and no note | a pattern is never used |
| 2c | a line of a section gives no note, because a later `over` or `mute` removes all of it, or a derived line finds nothing to copy | the same, because the pattern has only rests there |
| 3a, 3b | a section in which no note starts; a whole bar with nothing sounding and no `mute ALL` | such a bar with `mute ALL` |
| 4 | more than 2 half steps outside what the instrument can reach (table of R22) | 1 or 2 half steps outside |
| 5a, 5b | four or more different snare, hat, cymbal and tom hits at one moment (12 ticks, about 15 ms) | three |
| 5c, 5d | hi-hat closed and open at the same moment | three different hand drums at one moment |
| 6a, 6b | two patterns of one lane start different notes together on SYNB, LEAD, TALK, TPT, SAX, BONE, SOLO or VOX | a chord written in one pattern there; both kinds on BASS |
| 6c | - | on these lanes a note runs half a step or more into the next one |
| 7a | a note is missing because the same pitch starts within 8 ticks in the same lane, and what sounds instead ends 2 steps or more too early | - |
| 7b | a note of 1 step or more that sounds a quarter step or less, cut by a restart of the pitch or by a mute | - |
| 7c | a drum hit is missing under another that is softer by 20 or more | - |
| 8a | a tempo ramp starts more than 3% away from the tempo the song has there | - |
| 8b, 8c | - | after a ramp the song stays at the new tempo for more than 4 bars, before the last section; a fixed tempo other than the header's |
| 9a, 9b | a BEND, SWELL or CC line under which no note ever sounds | no note in some of its places |
| 9c, 9e | a bend wider than the two half steps the file allows; a whole note held at a fixed bend | - |
| 9d | a whole note at expression 40 of 127 or less, left there by a swell of another line | 41 to 64 |
| 10a, 10b | nothing sounds in the last bar | the same when the brief says "stops dead"; only drums in the last bar |
| 10c, 10d | no END OF SONG; the brief lets the last note ring and it is under one quarter note | - |
| 11 | the exporter's own remarks, by kind (counts only; what they mean is known from R22 and R30) | |
| 12 | stuck notes | |

Not repeated: tempo in 6/8 and 12/8 (`songs-vs-request.md`), marks and `CHART 3` (`sheet-marks-audit.md`).

## Checks

1. `toytest.py`: made-up songs. Every rule has a case it must find, most have a near case it must not; a clean song must give no row.
2. After the run, and before any total is printed, 20 rows are drawn (seed 44, at most 2 of one rule and 1 of one song, open songs only) and read by hand in the text and the file. If a rule is wrong it is changed once, the change is written down, and the draw is repeated for that rule.
3. Rows of rules 1a and 1b are read one by one if there are 60 or fewer, else 30 drawn at random; only the ones confirmed count.
4. Everything runs twice into new folders and is compared by hash.
5. Intervals are exact 95% (songs taken as independent, so somewhat too narrow).

All 42 made-up cases are right (one made-up case was wrong at first and was corrected). Work folder `C:/GIT/MidiGenesis-tmp/research-r/runs-44/`, sha256:

- `songs.json` 2d18e601c9c55522cb8b999001595f92bf1a59defbd8fff41882c08a48ca4ef4
- `model.py` 0dfcad3ccdd5150d34718efaf50370ebebc971e6c5ed361b498832265690f336
- `check.py` 70781eae7b3b59b72a9e961e55b86a5a7c6e8763130d854d65acba5fc727810b
- `faults44.py` ddedf233cb82bd0ca026524d7d3030f6223fe9264a5b5e71985968bc5a3b2e54
- `toytest.py` b9684d2697cc18acabf3551de3c9b1ec51d9a2723881635c82756b966c86c8a4
- `snap.py` a4a855e5234c30965eb5c1da8d48a73026ed960c88b4df01059ff4405415def9
- `export.py` e24302e29646acfe172c033c9f3202cb56c9f421aa08394c8abcea6f2ca7a4de
- `lib.py` cdc7f699e6d38fc5f85993e32e6953662e610b59800b9a2941a1c0bc12d58957
- `check-1996e5c352/bin/midigenesis.exe` f0e8f64ac7bd71d825bd03d4cb62a6e4ef02095a0ab4cdbf2dc619ae50acd2a4
