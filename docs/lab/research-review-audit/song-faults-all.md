# Faults in all finished songs (group R44): results

**Read this first.** Exploratory: no registered entry, no quality verdict, no ranking of models, no song changed, nothing listened to. The rules are in `song-faults-all-plan.md`, committed before the run
(8183452880). This page extends `song-faults-and-likeness.md` (271 songs). Songs 922 to 941 are a closed group: they count in totals and are never named. **Numbers corrected 21:45 EST:** songs of lane f200 are 200 + cell; the first version named them one too low.

**Songs.** 527 finished songs (all lanes, ended by 21:05 EST on 2026-12-22). 7 make no MIDI file, so **520** are judged: 375 written in one piece, 145 joined from two. Run twice, 21:07 to 21:29 EST: 520 MIDI files and
all remarks are the same by hash; the result rows are the same (in one file two rows stood in another order).
My reader placed every note of the charts itself. All 1,792,694 notes in the files have their partner there, none is left over. So a note that is written but missing can be seen.

## Answer

1. **Most songs are clean.** 50 of 520 songs (9.6% [7.2, 12.5]) have a small real fault in the notes; 7 of these 50 are joined songs. In most of them it is one or a few places.
2. **No song has** a named lane that never plays, a section without notes, a stuck note, a tempo that jumps by more than 4%, a note left bent, a part left turned down by an old swell, or a long note swallowed by a short one.
3. **Three faults come from the text format; the writer is told about the first only:** a swell written below its notes never plays (20 songs), `mute KIT` also silences
   shaker, bell and congas (3 songs lose the very sound that should fill the hole), and of two snare hits on one place the soft one can win (10 songs).
4. **Joined songs do not have more faults:** 23 of 145 have a "sure" row, against 65 of 375 in one piece.

## Counts

"Sure" and "look" as in the plan. Exact 95% intervals in percent; songs of one lane are not independent.

| fault | sure: songs | look: songs | after reading |
|---|---|---|---|
| 1a a lane named in the plan never plays | - | 0 | see "Changes" |
| 1b silent in a section the plan names it for | - | 17 (23 rows) | all 23 read, **none is a fault**: the plan line speaks of a later section |
| 2a lane written, never plays | 0 [0, 0.7] | - | |
| 2b pattern never used | - | 5 [0.3, 2.2] | leftovers, no effect |
| 2c a line of a section gives no note | 5 [0.3, 2.2] | 3 | 3 songs lose a percussion sound (below); 2 only replace their own kick; the 3 "look" are planned rests |
| 3a section without a note | 0 [0, 0.7] | - | |
| 3b a silent bar | 0 | 7 | all 7 briefs ask for silences |
| 4 outside the instrument | 7 [0.5, 2.8] | 6 | 12 of 13 are VIBES above F6 or below F3; 1 lead guitar F6. In 9 of the 12 all these notes are copies of another lane, mostly with `up=12` |
| 5a three hands on the kit | - | 245 [42.8, 51.5], 837 moments | mostly hat plus ride or crash plus snare. Fine for a machine, not for one drummer |
| 5b four or more hands | 39 [5.4, 10.1], 70 moments | - | 34 of 39 lie in the last two bars: a last hit on everything, meant |
| 5c hi-hat closed and open at once | 12 [1.2, 4.0], 76 moments | - | real; 44 of the 76 in one song |
| 5d three hands on the hand drums | - | 5 | one moment each |
| 6a two patterns at once on a one-voice instrument | 2 [0.0, 1.4], 3 moments | - | real: a horn copy on top of a written horn part |
| 6b a chord for a one-voice instrument | - | 61 | 59 are VOX. **The rule was wrong for VOX**: "vowels" can be several singers. 2 are SYNB, one place each |
| 6c a note runs into the next | - | 4, 4 places | VOX and SYNB, small |
| 6d the bass plays two notes | - | 44 | normal on a bass |
| 7a a long note lost under a short one | 0 [0, 0.7] | - | closes the open question of fault 3 in the older page |
| 7b a note cut to a quarter step | 2 | - | a guitar scratch 0.17 steps long, just before a mute |
| 7c a drum accent lost under a softer hit | 10 [0.9, 3.5], 26 hits | - | real, all SNARE |
| 8a a ramp from another tempo | 1 | - | 126 to 122, small |
| 8b, 8c tempo stays changed, new fixed tempo | - | 0 | 159 of the 527 texts have a tempo change |
| 9a a bend, swell or controller that never acts | 20 [2.4, 5.9], 46 lines | 8 | the 8 only set a value back to normal: harmless |
| 9b to 9e no note under it in some places, too wide, left down, left bent | 0 | 0 | |
| 10a nothing in the last bar | 0 | 6 | the brief says "stops dead" in all six |
| 10b only drums in the last bar | - | 0 (48 as asked) | the brief ends on a drum lane |
| 10d last note should ring, is short | 3 | - | the brief gives a ringing last note to a kick or snare: a fault of the request |
| 12 stuck note | 0 | - | |

The 50 songs of the first answer: 9a sure, 7c, 5c, 4 sure, 6a, and the 3 songs of 2c. By the bare rules 88 songs have a "sure" row.

**The exporter's remarks** (songs, lines): both patterns sound together 180, 651; `'` without effect 143, 1,703; no note starts in a bar 116, 118; loudness not carried on 88, 412; control outside its pattern 21, 48;
loudness on a line of rests 17, 55; pattern never used 10, 13; note pushed before the start 6, 6; plus sign 3, 26; ramp past the end 1, 1. The first remark is nearly always harmless: only 2 of the 180 songs have a clash on a
one-voice instrument.

## The three faults worth a change

1. **A swell or bend below its notes.** `SWELL` belongs to the bar that comes next. Written under the last note line, it points behind the pattern and is never played: 46 lines, most of them ORGAN. The chord then
   stands at full level instead of rising. Known from `sheet-marks-audit.md` (8 songs there, without the older Opus 5.5 lanes); the smallest change to the sheet is given there. The exporter warns (`chart.control.outside`).
2. **`mute KIT` takes the hand percussion too, wherever it stands.** 56 songs mute the KIT without naming CONGA, PERC or ALL; 23 of them lose 95 hand-drum or percussion hits by it. Three songs write a percussion sound into exactly that hole and lose it: in
   1999 the lunch bell that its plan calls the surprise, in 2048 a scraper (twice), in 2123 a flick. No remark is given. Cause: `src/mgl/chart_expand.cpp:460-467` at 1996e5c352. Same
   family as the KIT `over` in `sheet-marks-audit.md`, but for `mute` it is new. Sheet: "mute KIT silences all seven drum tracks, CONGA and PERC too". Program: a remark when a mute removes every note of a line.
3. **Two hits of one drum at one place: chance decides.** The writer moves each snare hit by up to 2 ticks and keeps the one that starts later (`src/mgl/chart_smf.cpp:66-93`). When a fill is laid over the beat, the fill's
   accent can be dropped and the beat's ghost note stays. 125 written notes are missing in all songs, 111 of them drums; in 26 the lost hit is louder by 20 or more. No remark. Program: keep the louder one.
   Command: `midigenesis.exe midi-export w557-funk-003.mgchart --dialect funk --out OUT.mid`; bar 44, step 16: written 98 (line 555) and 34 (line 132), the file has 37.

## For the Music session

Song number, then bar or text line. How to repeat: export the song and open the bar, or `midigenesis.exe chart lint FILE.mgchart --dialect funk`.

| what | where |
|---|---|
| swell never plays: move the line above its notes, or write BAR before it (text lines) | ORGAN: 203 (79-82, 86, 87), 220 (143, 144), 228 (157), 231 (236), 247 (185), 259 (152), 298 (91, 95), 825 (356, 582), 1122 (230, 418), 1490 (302, 384), 1990 (168), 2035 (179, 220), 2058 (197), 2143 (137). TPT, BONE: 220 (166, 170). SYNPAD: 1490 (327, 402). STRINGS: 1490 (397) |
| bend back to normal never plays, looks harmless | TALK 213 (218); SYNB 1476 (45, 158, 290, 455) |
| percussion silenced by `mute KIT`: name the lanes to mute instead | **1999 bar 44, the lunch bell**; 2048 bars 48 and 60; 2123 bar 52 |
| snare accent lost: write `over`, or leave the ghost out of the bar | 289 (10, 38, 74), 559 (44), 921 (12, 16, 54), 1759 (40), 2020 (32), 2036 (20), 2053 (4, 68), 2125 (4), 2131 (12, 28, 48) |
| the snare row stands twice in one pattern (a correction beside the old row) | 2008, `snBreak`, lines 46 and 47; bars 50, 52, 74 |
| hi-hat closed and open together | 221 (49-52, 73-76, 81-83), 222 (16 bars, every second or fourth from 4), 280 (32, 36, 40), 298 (8, 16, 40, 56, 68), 889 (16), 858 (46), 1035 (14), 1314 (48), 1928 (3), 2053 (68), 2059 (52) |
| two notes at once in one horn | 228: BONE bar 20, SAX bar 36; 290: TPT bar 84 |
| VIBES 3 to 5 half steps outside F3 to F6 | 229, 249, 265, 289 (too low), 363, 1600, 2078 |
| four or more hands before the end | 332 (61), 541 (78), 755 (38), 2125 (64) |

## Songs without a file

291, 296, 308, 347, 504, 2002: the same as in `songs-vs-request.md`. 2094: one line break is missing (known, a repaired copy exists).

## Checks and changes

- **Made-up songs:** 42 of 42 right, before the run and again with the final rules.
- **Read by hand before any total:** 20 rows, at most 2 of one rule. All 20 agree with the text and the file. One was pointless (an unused pattern without notes).
- **Changes after that reading and after looking at rare rules one by one (counts were not yet made):** unused patterns need a note; a bend or level that only goes back to normal is "look"; double notes on the bass are a row of their own; "only drums at the end"
  is "as asked" when the brief ends on a drum. A gap was closed: controls behind the last bar of a pattern were not seen by the first version of rule 9a.
- **Rule 1a was narrowed.** The first version gave 570 rows, nearly all from lists of lanes that stay silent, or from "electric piano" read as PIANO. It now skips lines with words such as "silent" and needs the lane's name in capitals. A second look with plain words (trumpet, organ and so on) gave 3 lines, none a lane
  that is missing: one compares two saxophones, two say "piano" where the electric piano plays.
- All rows of rules 1b, 2 to 4, 5b to 5d, 6a, 6c and 7 to 10 were looked at as a list. Of 5a, 6b and 6d only the drawn ones.

## Not checked

- Whether any of this is heard. Harmony, wrong notes, balance. Whether a drummer with a second player could do it. Speed of the hands.
- A swell one bar too late that still finds a note: `sheet-marks-audit.md` counts 5 lines of that kind.
- Sung range of VOX, range of synths. "Reach" is this project's own table, not a sourced one.
- `manuscript.md` and `technical-report.md`: a word search (MGChart, same pitch) found only sentences about the engines and MGL. None is contradicted, no edit is proposed.

Work folder `C:/GIT/MidiGenesis-tmp/research-r/runs-44/`; `extra.py` (mute KIT, double rows) was not planned. sha256 (first 16) of the final scripts: `faults44.py` bdf85472ee5356e7, `count.py` 18e02bcb18810a96, `extra.py` f0d4769bd1254d16, `draw.py` 2162e037dc3e8145;
`model.py`, `check.py` and `toytest.py` as in the plan.
