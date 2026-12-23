# Technical faults and likeness in the finished songs of 22 December: results

**Read this first.** Exploratory: no registered entry, no claim that one song is better than another, no CHART score, no ranking by quality.
Nothing was listened to. Likeness is no copyright verdict. The rules, tables of range and script hashes are in
`song-faults-and-likeness-plan.md`, committed before any count (30ccccf327). Songs 922 to 941 are a closed listening pair: they
count in totals and are never named. Song number = lane number + cell - 1 (`w2142-funk:001` is 2142).

**Songs.** All 271 finished songs of groups c, w and g (66, 151, 54), among them the 15 held songs with their pieces put end to end and the
repaired copy of 2094. All 271 make a MIDI file. Run twice on 2026-12-22, 18:46 to 19:01 EST: texts, MIDI files, program remarks and both result files were
the same by hash. The 256 MIDI files that the older page also made are the same as there.

## Answer

1. **The MIDI files are almost free of the faults we looked for.** No stuck note, no zero-length note, no doubled pitch in a lane, no drum off channel 10, no
   written part that stays silent, no wrong metre or swing, no song outside 2:30 to 3:45. Two songs have three vibraphone notes above a three-octave instrument.
2. **Two real faults were found in the program's own remarks, not by our rules:** in 85 songs short bass notes play long, because the request asks for a mark that the program
   ignores on grid lines; in 22 songs a pattern jumps to loudness 100 in the middle.
3. **Tempo in 12/8 and 6/8 is read in two ways.** 16 of 28 such songs run at 1.5 times the brief's number, 12 at the number itself. The request does not say which beat is meant.
4. **No pair of songs is alike over a whole theme.** The marked pairs share stock figures: octave-bouncing eighth notes in the bass and rising sixteenth-note scales in the strings. Neighbouring
   numbers and songs of one lane are not more alike than others.

## Part 1: faults

| rule | surely, by the rule | perhaps meant | after looking |
|---|---|---|---|
| 1 stuck note | 0 of 271 [0, 1.4%] | 0 | the writer closes every note |
| 2 zero length, or under 10 ms | 0 | 0 | the writer leaves out notes under 5 ticks (see fault 3) |
| 3 same pitch twice in a lane | 0 | - | the writer ends the first note 4 ticks early: 1,546 times in 115 songs |
| 4 range | 2 songs | 0 | three vibes notes; real, small |
| 5 drums | 0 | 0 | |
| 6 never plays | 0 | 2 songs | one unused bass pattern each, a leftover draft |
| 7 silence | 5 songs | 1 song | **the rule was too strict**: rests inside a solo |
| 8 ending | 1 song | 5 songs | a snare cannot ring; the other five "stop dead" on purpose |
| 9 length | 0 | - | shortest 151.7 s, longest 221.5 s |
| 10 tempo, metre, swing | 0 | 16 songs | tempo only, all by the factor 1.5 |
| 11 left bent | 0 | - | |
| 12 turned down | - | 0 | |

240 songs have no row at all, 263 no "surely" row. Of the 8 songs with a "surely" row, 2 keep it after a look: 0.7% [0.1, 2.6]. The interval treats songs as
independent; songs of one lane are not. The closed pair has no "surely" row.

**The cases, by song.**

- **Range.** 574, bar 70: VIBES Gb6 in the last chord of a stop. 2142, bars 13 and 15: VIBES G6, twice, in the theme. A common vibraphone ends at F6; a larger one or a
  synth plays them. "Reach" is this page's own table, not a sourced one. All six lanes with a range in the request (BASS, TPT, SAX, BONE, SOLO, VOX) stay
  inside it in all 271 songs; the outermost notes sit exactly on its edges. The program does not enforce this: a planted C2 for the trumpet passed without a remark.
- **Silence.** 1084 bars 50-51, 1106 bars 65-66, 1542 bars 52-53, 2001 bars 51-52 (2.15 to 2.30 s, in the closing solo), 2062 bars 46-47 (2.34 s, kick alone). Each is
  shorter than one bar. All five are places where the brief or the text asks for one instrument alone. Median of the longest gap in a song: 0.94 s.
- **Ending.** 2034 bar 76: the brief gives the last hook to the SNARE and wants the last note to ring; a snare note cannot. The fault is in the brief. Empty last bar after a hard stop: 391,
  525, 1999, 2064 (and one closed song). All four briefs ask for a song that "stops dead".
- **Never used.** 2038 `bassB2`, 2155 `liftDraft`.
- **Tempo.** Song at 1.5 times the brief: 312, 755, 873, 944, 996, 1297, 1437, 1455, 1474, 1705, 1792, 1911, 1993, 2064, 2077, 2129. The brief of this work spoke of 21 of 255; the files give 16 of 271.

**Tempo in compound metre** (*table not planned*). In 3/4, 4/4, 5/4 and 7/8 all 243 songs have the brief's number.

| metre | songs | header = 1.5 x brief (beat = dotted quarter) | header = brief (beat = quarter) |
|---|---|---|---|
| 12/8 | 16 | 14 | 2 |
| 6/8 | 12 | 2 | 10 |

The brief says "98 bpm (felt)", the format says "TEMPO: quarter notes per minute". Neither names the beat of a compound metre. In the 12 songs on the right the
two or four main beats of a bar pass at two thirds of the number, for example 1102, 2104, 2047, 2053, 2058, 2059, 2137, 557, 889. Some say so in their plan ("129 quarter notes a
minute. The 6/8 rocks in two (86)"). Which songs are "wrong" cannot be decided from the brief.

**When one synth plays the whole file.** The 20 pitched lanes share 15 channels, so in 151 of 271 songs at least two sounding lanes sit on one channel (for example BASS and SYNPAD). Then 259 notes in 55 songs
would clash on a pitch, and 91 notes in 30 songs would be bent by the other lane's bend. With one instrument per track, as in a DAW, none of this happens.
That checks do not see overlaps across tracks is known (MG-4163).

## Product faults

1. **The request asks for short notes the program does not play.** The request says: muted bass pickups are "g h with '", slaps and pops "X'". Those letters exist only on G (grid) lines, and there `'` has no
   effect: the note keeps the pattern's length. 85 of 271 songs (31% [26, 37]) wrote 3,753 such marks, 3,736 of them on BASS or SYNB, all in patterns of length 0.6 or more. Meant: about 40% of the length. The program knows it
   and says so at export (`chart.mark.short_ignored`, `src/mgl/chart_diagnose.cpp`, "FR-5"), but the song request still teaches it. Most marks: 1911 (139), 1923 (117), 486 (110), 755 (87),
   2154 (84). Command: `midigenesis.exe chart lint FILE.mgchart --dialect funk`. Either the request or the reader should change.
2. **A pattern jumps to loudness 100.** `@72` on an M line lasts only to the end of that line; the writers seem to expect it to go on. 22 songs (8% [5, 12]); in 16 open songs 31 patterns, mostly held ORGAN, SYNPAD and STRINGS chords.
   Checked in four MIDI files: 2022, ORGAN, plays 58-59 in bar 29 and 97-103 from bar 30. Same remark list: `chart.velocity.not_carried`. The request says "@95 sets the loudness from there on", which reads as if it lasted.
3. **A held note can vanish when another pattern plays the same pitch in the same lane.** `soundingGroups` in `src/mgl/chart_smf.cpp` leaves out a note if the next one of that pitch starts within 8 ticks. The
   writer moves starts by up to 3 ticks, so chance decides which of two equal starts survives. Planted: a C2 of 14 steps and a C2 of 1 step, both on step 1 of 8 bars. In 5 bars the long note sounds, in bars 2, 3 and 7 only the short one. No
   remark names the loss (`toy/two.mgchart`, `midi-export toy/two.mgchart --dialect funk --out OUT.mid`, run twice, same bytes). 110 of the 271 songs layer two patterns in one lane; how many notes they lose was **not** measured. The rule of
   MG-4039 ("shorten the earlier note, never lose the later one") does not cover it.

## Part 2: likeness

A passage is 8 notes in a row with the same steps between pitches and between onsets, so a moved or transposed copy matches. "Shuffled" = the pitches (for drums the beats) of each
bar change places, 20 times. 36,585 pairs, 28,920 of them between open songs.

| passages | pairs that share any | shuffled: mean (highest) | most in one pair | shuffled: most |
|---|---|---|---|---|
| **bass, 8 notes** | 81 = 0.22% | 4 (8) | 14 | 6 |
| **melody, 8 notes** | 705 = 1.9% | 10 (12) | 9 | 4 |
| bass, 6 / 12 notes | 353 / 12 | 30 / 2 | 12 / 12 | 10 / 3 |
| melody, 6 / 12 notes | 2,038 / 33 | 30 / 0 | 11 / 5 | 5 / 0 |
| bass, 8, pitch steps only | 1,573 | 236 | 14 | 7 |
| melody, 8, pitch steps only | 4,692 | 449 | 14 | 10 |
| drums, two bars | 815 = 2.2% | 831 (869) | 5 | 5 |

- Bass and melody are shared more often than chance gives. Drums are not: common bars match, and shuffled ones match just as often. The most used two bars are plain four-on-the-floor
  with the backbeat (25 songs).
- **Marked pairs** (over the highest shuffled pair): 6 by bass, 60 by melody; 54 of them between open songs. All 6 bass pairs are octave-bouncing eighths. Of the 48 open melody pairs, 46 are the same thing: a rising scale in even
  sixteenths, among 13 songs (486, 541, 889, 944, 1278, 1314, 1616, 1813, 1905, 1983, 2077, 2098, 2137), in STRINGS in 12 of them. The other two are 361 / 456 and 1278 / 1812 (one note repeated in quarters, moving by step).
- *Not planned:* with scale runs, octave bounces and repeated notes taken out, 10 pairs share a bass passage (shuffled 1 to 2) and 24 a melody passage (7 to 9). Between open songs only 361 / 456 has more than 3.
- **The example in the request** is not used: no song has one of its bass or melody passages, not even of 6 notes. One song has one of its two-bar drum figures.

**The ten most alike pairs** (bars of the longest shared run). None shares a hook or a pocket in its brief, and all ten come from different lanes. Nine are 95 or more numbers apart; 2098 / 2100 are near in number, but one is a c song and the other a w song.

| songs | shared bass, melody | where | what it is |
|---|---|---|---|
| 1565 / 1864 | 14, 0 | BASS 25-26 / SYNB 38-39 | octave eighths, with the same small push into the next root |
| 672 / 2134 | 9, 0 | BASS 78-79 / BASS 62-63 | octave eighths, same push |
| 361 / 456 | 0, 9 | STRINGS 21-24 / STRINGS 73-76 | a held note, then a four-note run up, each bar; 16 notes the same |
| 541 / 2025 | 7, 1 | BASS 25-26 / BASS 21-22 | octave eighths, one step up at the bar |
| 1616 / 2098 | 0, 7 | STRINGS 38 / STRINGS 72-73 | rising scale in sixteenths |
| 1813 / 2098 | 0, 7 | STRINGS 60 / STRINGS 72-73 | rising scale in sixteenths |
| 2098 / 2100 | 7, 0 | SYNB 17-18 / SYNB 53-54 | octave eighths |
| 1565 / 2100 | 7, 0 | BASS 26-27 / SYNB 54-55 | octave eighths, same push |
| 1616 / 1813 | 0, 7 | STRINGS 38-39 / STRINGS 60 | rising scale in sixteenths |
| 1864 / 2100 | 7, 0 | SYNB 40-41 / SYNB 54-55 | octave eighths, same push |

**Neighbours** (numbers at most 5 apart, same group; share of pairs with any shared passage): c 0 of 56, against 44 of 2,089; w 3 of 107, against 365 of 11,218; g 0 of 219, against 3 of 1,212. With numbers dealt out anew the near share for w was as high or
higher in 1,232 of 2,000 trials; for c and g it is zero. Nothing found. By groups: c-c 2.1%, w-w 3.2%, c-w 2.7%, w-g 0.9%, c-g 0.6%, g-g 0.2%. The titles differ, so this describes the groups and shows no effect of a model or wording.

## Papers

`manuscript.md` and `technical-report.md` were searched for likeness, near-duplicates, same-pitch overlaps and faults. What they say is about the seeded engines and MGL, not about MG Chart songs.
No sentence is contradicted. No edit is proposed.

## Not checked

- Whether any of this is heard. Harmony, wrong notes, balance, playability by a hand or a breath: not looked at.
- Notes lost in layered lanes (fault 3) in the real songs. A pattern longer than its last place, so cut at the end.
- Likeness under other rhythms, in chords, in scratch and chop guitar, clavinet, brass pad; likeness to music outside these 271 songs.
- The shuffle is a weak baseline: it destroys habits of the genre. "More than chance" does not mean "copied". Rounding to sixteenths makes triplets match more easily.
- One bar count was one too high (873: the file is 2 ticks longer than its last bar). It changes no row.
- Added after the plan: `extra.py`, `where.py`, `tables.py`, in the work folder.

## For the Music session: what to look at

| song | bar | part | what |
|---|---|---|---|
| 2022 | 30-32, 58-60; 51-52; 21-24 | ORGAN; STRINGS; STRINGS | chords jump from about 56-74 to about 100 |
| 1636 | 24-30, 47-54; 59-62; 51-54 | SYNPAD; SYNPAD; STRINGS | the same, from 64-70 |
| 2080 | 41-48, 65-68, 73-76; 57-60, 63-64; 25-28, 49-52, 73-76 | ORGAN; SYNPAD; STRINGS | the same, from 64-70 |
| 1829, 1420, 1033 | 33-36 and 43-44; 25-28; 37-40 | ORGAN | the same, from 66 |
| 558, 525, 2030, 346 | 13-16 and 45-48; 69-76 and 93-100; 53-56; 29-30 | ORGAN | the same, from 70-72 |
| 1905, 2057 | 23-34; 17-20, 31-38, 63-66 | EP | the same, from 70 and 78 |
| 1033, 2013 | 21-24; 33-52 | STRINGS | the same, from 78-86 |
| 2035, 2039, 2051 | 53-60; 67-70; 4-12, 17-20, 41-48, 54 | SOLO; TPT; SAX | small jump, from 86-90 |
| 1911, 1923, 486, 755, 2154 | all bass grids | BASS | many notes marked short that play long |
| 2142; 574 | 13, 15; 70 | VIBES | G6, G6; Gb6, above a three-octave vibraphone |
| 2034 | 76 | SNARE | brief wants a ringing last note |
| 361 and 456 | 21-24; 73-76 | STRINGS | the same four-note sweeps |
| 1102, 2104, 2047, 2053, 2058, 2059, 2137, 557, 889 | all | all | 6/8 or 12/8 at two thirds of the "felt" number, if the beat is the dotted quarter |
