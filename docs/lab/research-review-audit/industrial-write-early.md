# The 20 industrial test songs of 22 December: results (group R48)

Written 2026-12-22, 23:29 EST. Rules: `industrial-write-early-plan.md`, committed before any song was opened, with one amendment of 23:22 EST (rule 16).
Exploratory. Nothing was listened to, so nothing here says whether a song is good. No model or paid call. No song was changed; repairs were tried on copies.

## In short

- **No song is without a MIDI file: all 15 songs that came back export at the first try.** No repaired copy was needed for that.
- 15 of 20 runs came back. Five (e12, e14, e21, e22, e26) were stopped by the weekly limit of the account. That is a failed run, not a fault of a song.
- Five songs have a sure technical fault: e18, e19, e20, e23 and e27. In four of them it is one line each; in e27 one habit in 18 lines. All repairs are in the list for Music below.
- Read by hand, the asked surprise is there in 14 songs and partly in one (e29). The asked ending is there in all 15.

## List for Music

First: songs that give no MIDI file: **none**.

**Sure faults** (each repair was tried on a copy; it exports, the fault is gone, and no other note is lost or moved to another step)

| song | line | what is wrong | how to repair |
|---|---|---|---|
| e27 | 47, 51, 57, 196, 200, 363-365, 737-739, 817-819, 864, 877, 882, 887 | A `G` line begins with dashes to hold the guitar note of the line before. The program ends that note at the bar line. 33 notes are too short, 23 beats of GTL in all. Five bends then move nothing (lines 55, 192, 862, 873, 883). | Write both bars in one `G` line. A bend for the second bar then goes below it, after a line `BAR n` with the number of that bar. |
| e18 | 163 | Pattern drSite2, bars 17 and 19, step 15: closed and open hi-hat together | take out the closed hit at step 15 of bars 1 and 3 of the pattern |
| e19 | 89 | Pattern chBeatC, bar 34, step 15: the same | take out the closed hit at step 15 of bar 2 |
| e20 | 72 | Pattern beatV1b, bars 21 and 23, step 15: the same | take out the closed hit at step 15 of bars 1 and 3 |
| e23 | 1088 | The slow-down begins at 168, but the song runs at 176: a small jump at the cadence | `TEMPO 1-3 176 > 96`, unless the jump is meant |

**To look at, perhaps meant**

| song | line | what | possible repair |
|---|---|---|---|
| e29 | 323-326, 338, 379-382, 385-388, 401, 405, 410-413 | dashes after a chug (`X-`, `X--`): a chug is always short, the dashes do nothing (25 notes) | `O` instead of `X` where the note should ring |
| e24 | 356 | the same, one note | the same |
| e15 | 745, 756, 769, 793 | Each of these mutes leaves some lanes out, so the song has no full stop. The only silence of a beat is the one before the last clank. | `mute ALL` at one of the four places |
| e19, e30 | - | BASS and GTL go below the sheet's lowest notes (e19: C#1 and C#2; e30: C1 and C2, in e30 bar 60 GTR too), because the keys are C# and C. About 190 notes in e19 and 230 in e30. | nothing in the text; check that the chosen sound has these keys |
| e29 | bar 16 | GTS plays F6, a half step above the sheet's range | the same check |

## What came back

| | songs | runs | minutes | output tokens (of these thinking) |
|---|---|---|---|---|
| Opus 5.6, back | e11, e13, e15 to e18, e23 to e25, e27, e28 | 11 of 16 | 22 to 57 | 156,336 to 383,294 (84 to 95%) |
| Fable 5.2, back | e19, e20, e29, e30 | 4 of 4 | 38 to 39 | 226,965 to 235,732 (91 to 93%) |
| Opus 5.6, stopped by the limit | e12, e14, e21, e22, e26 | 5 of 16 | 37 to 56 | 256,000 to 384,000 (99 to 100%) |

- **How far the five got:** e12 had begun to write (one piece, 5,318 tokens of text) after 55.7 minutes. The other four had no text at all: e14 (37.1 minutes), e21 (54.9), e22 (38.1), e26 (55.2). The piece of e12 was not opened or checked.
  A later second try is a second attempt and stands apart.
- Five of the 15 songs were joined from two pieces: e11, e16, e17, e18, e23. All others came in one. Every run was a first attempt.
- The 15 texts have 25,440 to 39,178 characters; 10 to 16% are comment lines.
- 15 of 20 came back: 51 to 91% (exact 95% interval, as everywhere below).

## Technical check

The 15 files hold 74,301 notes. My reader accounts for every one of them. (In e30 two PIANO parts play the same key at the same moment 9 times; the program writes it once.)

| check | new songs, of 15 | interval | without the 5 joined songs, of 10 | older industrial songs, of 80 with a file |
|---|---|---|---|---|
| gives a MIDI file | 15 | 78 to 100% | 10 | 80 of 100 |
| closed and open hi-hat together | 3 (e18, e19, e20) | 4 to 48% | 2 | 23 |
| bend or controller that never acts, sure | 1 (e27, 5 lines) | 0.2 to 32% | 1 | 77 (432 lines) |
| note held over the bar line in writing, cut in the file (rule 16) | 1 (e27, 18 lines) | 0.2 to 32% | 1 | 5 (10 lines) |
| slow-down starts from another tempo | 1 (e23) | 0.2 to 32% | 0 | 0 |
| outside the instrument, sure | 0 | 0 to 22% | 0 | 15 |
| drum accent lost under a softer hit | 0 | 0 to 22% | 0 | 6 |
| marks on a chug | 0 | 0 to 22% | 0 | 1 |
| held out of tune by a bend | 0 | 0 to 22% | 0 | 1 |

The older songs have another model, effort, sheet, build and other ideas. **A difference between the columns proves nothing about the new wording.**

- **The unfinished drum row** (14 of the 20 older songs without a file): not once in the 15 new songs. Up to 22% stays possible, and the sheet still does not warn of it.
- **All 9 sure rows read by hand:** all true. The five bends of e27 have the same cause as rule 16.
- **20 of 69 "look" rows drawn (seed 48) and read:** one is a real fault (the same cause in e27), one a chug with a dash that does nothing (e24), one the low bass of e30. The other 17 do no harm: bends that only go back to zero, SUB a half step or two above the sheet's
  range, three or four hands on the kit, endings with only drums or metal that the request asks for.

**New points of this sheet**

| point | result |
|---|---|
| CHART 3 | first line in all 15 and read as version 3; no remark about a mark or a loudness without effect |
| SWING | as asked in 15 of 15, in the line and in the file; the delay is not written twice anywhere |
| BEND, SWELL, CC, DIP above the notes | 327 lines in 15 songs, none below the last note line; 5 move nothing (e27) |
| `mute KIT` without MACH | 17 lines in 8 songs; in two places a tambourine or shaker pattern loses hits (e13 line 1233: 1 hit, e15 line 793: 7), both at a stop, probably meant |
| `over` with a KIT pattern | removes no machine hit in any song |
| other remarks of the program | SOUND lines "write nothing" (all 15), two PIANO, STRINGS or LEAD parts at once (e11, e18, e23, e24, e30), bars without a start (e15, e18, e23, e25, e28, e30), all harmless |

## Against the request

| field | met | near or missed |
|---|---|---|
| title, tempo, metre, swing, length, scale | 15 of 15 each | - (length 2:52 to 3:22; e11 has 8 bars of 3/4 for its waltz) |
| front lanes in half of the bars | 10 | near: ARP in e17 (36%), STAB in e20 (40%), GTS in e27 (46%), STRINGS in e25 (48%), PAD in e29 (48%) |
| form | 7 | near 6; e11 and e25 "missed": intro, outro or bridge have other names, and most songs have more bars than asked, as the sheet wants |
| 18 lanes or more; fast kicks; half-time bars | 15 each | all 15 use all 26 lanes |
| one full stop | 14 | e15 missed |
| last chorus the biggest | 9 | near in e11, e13, e17, e20, e23, e28: most lanes, but an earlier section has more notes times loudness per bar |

**Surprises and endings.** I read all 30 in text and file. I knew the rule's answer while reading, and I was the only reader. So "yes" means the asked idea is there in the notes, not that it works.

| | rule: met | near | missed | by hand: yes | partly |
|---|---|---|---|---|---|
| surprise | 12 | 2 (e27, e29) | 1 (e23) | 14 | 1 (e29) |
| ending | 10 | 5 (e17, e18, e19, e23, e27) | 0 | 15 | 0 |

Where rule and hand differ (the rules stay as they are):
- **e23 surprise:** the minuet is there with CLEAN, STRINGS and tambourine, and it plays the riff. The rule failed it for a few far-off guitar, tom and kick notes in bars 69, 75 and 76, before "the door".
- **e27 surprise:** MACH is exact, the band falls behind by almost two steps and is back on beat four of the last bar. The rule compares with the nearest step and lost count when the delay grew towards a whole step.
- **e17 ending:** SEQ plays its five-note figure at half speed and stops after four. The rule looked for an earlier bar less one note.
- **e18 ending:** PIANO alone, then one low guitar note at loudness 45. The rule wanted five piano notes before it; the phrase has four.
- **e19 ending:** the lanes drop out note by note until CLEAN has two notes. The rule looked at four starts instead of two.
- **e23 ending:** the cadence is there in PIANO, CLEAN and STRINGS, then one chord on 16 lanes. The rule mixes several low lanes into one line and did not find B and E next to each other.
- **e27 ending:** the riff takes 4, 5, 6, 7 and 8 beats and then stays down. The rule found two of the passes. (This is also where most held notes are cut, see the list.)

**e29, "partly":** the hook is there far below and comes up an octave at a time, but the closed filter is on 3 of 9 tuned lanes only (LEAD, PAD, SEQ). BASS, SUB, CHOIR and the drums are only softer.

What only listening could tell stays open: "the best groove" (e19), "so heavy that it seems to be another song" (e13), "like an audience" (e16).

## What 15 songs cannot show

- **Nothing can be said about the surprises and endings of e12, e14, e21, e22 and e26.** Five of the 20 ideas are missing.
- The five missing runs were all still thinking when the limit came, or had just begun to write. So the 11 Opus songs are not a fair draw of 16: long-thinking runs are missing. What holds for these 11 need not hold for the other five.
- "None" now means up to 22% (with 20 songs it would have been 17%), and "all" means at least 78%.
- All four Fable songs came back, but 4 of 4 still allows 40%. This is no comparison of the models.
- No control group has these ideas with the old wording. Nothing here can be credited to the wording, to CHART 3 or to a model.

## For the sheet (still open, from the plan)

1. A drum row must fill whole bars, like G, M, S and A lines.
2. `X` and `x` on a guitar are always short: dashes and marks on them do nothing. Use `O` to let a note ring.
3. New: dashes at the start of a `G` line do not hold the note of the line before. Write both bars in one line.

## Checks

- All 15 songs were exported and judged twice in new folders. All MIDI files and logs are the same byte for byte. Two of 15 result files (e11, e17) differ only in the order of a list of lane names. The 80 older songs: the same (13 files, order only).
- Rule 16 was tried on 9 made-up cases first (9 of 9). The final repaired copies were exported twice (`run2-fixed/`, `run3-fixed/`), byte for byte the same. `run1-fixed/` is an earlier try: its e27.mid lacks part of the repair (found by Music). Do not use it.
- Work folder `C:/GIT/MidiGenesis-tmp/research-r/runs-48/`: songs `new/`, results `run1-new/`, `run2-new/`, older `run2-old/`, `run3-old/`, repaired copies `new-fixed/`. sha256 (first 16): `new.json` e778f786189b2075, `amend48.py` edfe2f923fc4dc6d,
  `read48.py` 17dd6a05311cc214, `fixnew48.py` ad945023dc274459. All scripts named in the plan are unchanged.

## Repeated by the research lead (23:32 EST)

- The 15 texts were taken again from the runs' own reply files and exported: 15 of 15 give a file, each with the same hash as above. The five sure faults stand in the named lines.
- The five repaired copies were exported again and compared note by note with an own reader. e18 loses 2 closed hits, e19 1 and e20 2; e23 changes no note; e27 keeps all 4,273 notes and 33 of GTL get longer, 22.98 beats in all.
- **Not said above:** in e18 and e20 the repair also changes other notes a little, 822 and 1,000 of them. With a hit gone the program draws its small differences in time and loudness anew. The most is 6 ticks of 480 to a beat and 6 steps of loudness.
  No note is lost by it. Whoever has already mixed one of these songs should know that the new file is not the same everywhere.
- Not repeated by me: the readings of surprises and endings, the table of the older songs, and the softer points.
