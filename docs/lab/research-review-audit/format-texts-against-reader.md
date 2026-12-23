# Do the format texts say what the reader does?

Group R60. Plan written 2026-12-23 at 02:17 EST (commit 9c3a507c92; its text says 02:19), before the verdicts were set down. By reading only: no program was run and nothing was built. Exploratory.

## Short result

- **Twenty differences can change the music without a message from the program** (D1 to D20). Ten more are reported by the program or change no note of a normal chart (E1 to E10).
- **The most common one:** on the industrial guitar lanes a chug (`X` or `x`) does not ring, whatever number of `-` follows. The sheet says "- keeps ringing". 73 of 125 finished
  songs with the industrial lanes write it. `chart.md` has this right, so the two texts disagree.
- **The one that goes against the text most directly:** `over` replaces the notes only. The bends, swells and controllers of the replaced pattern stay and act on the new notes. The sheets say "replaces what this lane plays there".
- **Same shape three times:** `over`, `CLEAR` and derived lanes treat notes; BEND, DIP, SWELL, CC and PUMP are left behind. Only `CLEAR` in `chart.md` says so.
- **`chart.md` is wrong in eleven places:** D7, D8, D12, D17, D20, E1 to E5 and, by 3 ticks at most, E7. 29 of its 50 entries agree in each rule read.
- **Note 2026-12-23 (R69):** all twenty and all ten are now tried with charts. All came out as read. Three statements were too short and carry a dated note: D18, D19 and E5.
- Rare in finished songs: apart from D1, D4, D6 and D14 no form was found in more than nine songs of a kind.

## Method (fixed before the results)

- **Texts.** (a) `docs/mgl/chart.md`, whole. (b) The format sheet sent to the model with a song request, funk and industrial, in the version that the newest requests carry.
  Which version that is gets checked by comparing the text of the requests with the sheets in `resources/factory/guides/`.
- **Code.** `src/mgl/chart_reader.cpp`, `chart_text.cpp`, `chart_expand.cpp`, `chart_smf.cpp`, `chart_check.cpp`, `chart_diagnose.cpp`, with `chart_codes.cpp` for codes and
  `src/cli/main.cpp` for what the export prints. All at main 86b04d6225.
- **What is checked.** Each rule in (b), and each rule in (a) that says what a line does, is refused or is ignored.
- **Verdicts.** *Same*; *text wrong*; *text silent* about something that changes the music; *(a) and (b) disagree*.
- **For each difference.** Could an author who follows the text lose notes or get other music, and does the program say so? The list is ordered by that.
- **Not listed again as new.** The silent cases S1 to S9 of `mgchart-paper-code-statements.md` and the results of `sheet-marks-audit.md` and `songs-vs-request.md`.
- **Planted check.** P1 (true): "On a guitar lane, `x` in a G line plays at 86". P2 (false): "`BARS 2` also removes the bends and swells that stand after bar 2".
  Result: P1 same (`chart_reader.cpp:1132`). P2 wrong: BARS removes written notes only (`chart_reader.cpp:1027-1030`). Both as planted.

Added after the plan: a count of the affected forms in finished songs, with a small text counter of my own (see "Songs").

## Which sheet the newest requests carry

| Short | Request | Written | Same text in the product? |
|---|---|---|---|
| F | funk, `f200/w1490-funk` (sha256 26fe13cb...) | 2026-12-22 19:00 EST | yes: `resources/factory/guides/funk-used-001-200.md`, line for line |
| I | industrial, `f200/e30-funk` (a9323b79...; the folder name says funk, the request is industrial) | 2026-12-22 22:07 EST | **no**. It is a changed `industrial-1212.md`: first line CHART 3, SWING, a rule for where BEND stands, and a line on 6/8 and `mute KIT` |
| El | electronic, `f200/e1-funk` (e6112c07...) | 2026-12-22 21:32 EST | no; sheet I with other lane descriptions and another example. Read only where it differs from I |

- F has no CHART line, so it is read as CHART 1. I and El are read as CHART 3.
- F and I lines below count from "THE TEXT FORMAT" = 1.
- The product still sends `industrial-1212.md` when its own industrial sheet is asked for (`factory_prompt.cpp:243`). The 100 industrial requests of 2026-12-19 carry it.
- `funk-1216.md` and `industrial-1216.md` are carried by none of the requests compared.

## Differences that change the music without a message

Order: how directly the text leads there, then how often it was found. "Songs" = finished songs whose text has the form (F of 682 funk, I of 125 with industrial lanes); it is not a count of audible faults.
"Silent" was judged by reading: no message for it in the reader, the expander, `chart_diagnose.cpp` or the export.

| No. | The text says | What the reader does | Verdict | Songs | Proposed sentence |
|---|---|---|---|---|---|
| D1 | I 33: "X accented chug, x soft chug, O open chord, - keeps ringing" | On GTL, GTR, GTW, GTS an `X` lasts 0.55 and an `x` 0.44 steps, whatever follows; only `O` rings (`chart_reader.cpp:1131-1136`). `chart.md:788-790` is right | (b) wrong; (a) and (b) disagree | I 73 (972 places) | "only O rings on with -; X and x are always short, and - after them is silence" |
| D2 | I 41: marks after a note: `'` short, `/` slides up, `\` falls off, `~` vibrato | On a chug (`X` or `x` of a guitar lane) these four marks are dropped; `!` works (`:1134`, empty marks). The example of El does it: `G X.x. ..X. O--- .... : A2 C3 E3/ G3`, where `E3/` falls on an `X`. `chart.md:788-791` names only `!` and, on `O`, `'` | both silent | I 4 (7 places) | "on guitar lanes / \ ~ ' work on O and on M lines, not on X or x" |
| D3 | F 65, I 48: "over = replaces what this lane plays there" | The notes go. BEND, DIP, SWELL, CC and PUMP of the replaced pattern are already written and stay (`chart_expand.cpp:296-299`; written at `:390-405`). They bend or fade the new notes. `chart.md:867` speaks of notes and does not mention controls, as it does for CLEAR and mute | (b) wrong; (a) silent | F 1, I 1 | "over replaces the notes; bends, swells and controllers of the old pattern stay in that bar" |
| D4 | I 50: a derived lane "takes the notes another lane plays here" (also F 74, I 57) | Notes and their marks are copied. BEND, DIP, SWELL, CC and PUMP lines of the source are not (`chart_expand.cpp:429-458`; controls go only to the pattern's own lanes, `:396, 404`). A doubled line clashes while the source bends, by up to 2 half steps. `chart.md:450-462` does not say it | both silent | F 2 with BEND or DIP, 21 with SWELL, CC or PUMP; I 3 with BEND or DIP | "the copy has the notes and their marks, not the BEND, SWELL, CC or PUMP lines of the source" |
| D5 | F 76, I 59: "CLEAR 4 ... removes notes there" | Bends, swells and controllers of bar 4 stay and act on the new notes (`chart_reader.cpp:1031-1035`). `chart.md:563-565` says so. The copy has no line of its own for them, and the check says nothing about controls of the base (`chart_diagnose.cpp:143`) | (b) silent | F 2, I 4 | "CLEAR leaves BEND, SWELL, CC and DIP lines in place: put them in a pattern of their own when they must go" |
| D6 | F 10-12, I 11: swing is "applied once, by the builder" | Notes and their marks move with swing and `late=`. BEND, DIP, SWELL and CC start on the straight step (`chart_expand.cpp:348` against `:396`). On an even step, at swing 56 the bend starts 14 ticks before the note, at 66 it is 38. `chart.md:190-198` does not say it | both silent | F 15, I 3 (BEND or DIP off the straight eighths) | "swing and late= move notes, not BEND, DIP, SWELL and CC" |
| D7 | F 81, I 64: loop and from= stand side by side; `chart.md:862, 890`: flags may be combined, "from= starts at that pattern bar" | With `loop`, `from=` and `once` do nothing: the pattern starts at its bar 1 and repeats (`chart_expand.cpp:311-315`) | (a) wrong for loop; (b) silent | 0 | "loop always starts at the pattern's bar 1; from= and once have no effect with it" |
| D8 | `chart.md:891`: "skip= leaves those section bars silent" | With `loop`, `skip=` leaves out the pattern bars that *start* in the skipped bar. If the two bar lengths differ, notes sound in the skipped bar and are missing in the next (`chart_expand.cpp:336-342`) | (a) wrong for loop | 0 | "with loop, skip= leaves out the pattern bars that start in those section bars" |
| D9 | F 84, I 67: "METRE 8 5/4 in a section: one bar of another length". `chart.md:857`: a pattern longer than "the section's first bar of the place gives the warning" | A use over bars 1-4 whose bar 4 is shorter loses the notes past that bar's end. There is no warning when the first bar has the pattern's length (`chart_expand.cpp:322-327`) | (b) silent; (a) right as far as it goes, silent about later bars | 0 | "a shorter bar cuts the pattern there. The warning comes only when the first bar of the place differs from the pattern's" |
| D10 | `chart.md:853`: events "outside the place's steps, are left out" | True for notes. A use such as `4:13-16 fill` still writes the BEND, SWELL, CC, DIP and PUMP of the whole bar, for steps 1 to 12 too (`chart_expand.cpp:390-405`) | (a) silent about controls | 0 | "the steps select notes only; the controls of the pattern bar are all written" |
| D11 | I 63: "PUMP 50: the lane ducks on every beat" | It ducks every four sixteenths, counted from the bar line (`chart_expand.cpp:398-404`). In 6/8 and 12/8 the beat has six. `chart.md:600-604` is right | (b) wrong in 6/8, 9/8 and 12/8; (a) and (b) disagree | I 5 | "ducks every four steps from the bar line (in 6/8 and 12/8 this is not the beat)" |
| D12 | `chart.md:652`: "a mark written after a length (`A4 4\`) counts for the note" | Not after a bracket: in `[E3 G3] 4\` the mark is taken off the length and thrown away (`chart_reader.cpp:1163-1168`) | (a) wrong for brackets | 0 | "... counts for the note, except after a bracket, where it is lost: write `[E3 G3]\ 4`" |
| D13 | I 50: "min=3 / max=1 only notes at least / at most that many steps long" | The sounding length is compared, not the written one: `E4' 3` sounds 1.2 steps and is left out by `min=3` (`chart_expand.cpp:436`; `chart_reader.cpp:1176`). `chart.md:452` says "length L" and gives the tolerance | (b) silent | not counted | "(the sounding length counts: a note marked ' is 40% of what is written)" |
| D14 | F 74, I 50: "later=3 echo three steps later" | An echo that would start past the last bar of the section (or of the bars given) is left out (`chart_expand.cpp:447`). `chart.md:461` says so | (b) silent | F 18, I 8 use later= | "(echoes past the end of the section are left out)" |
| D15 | I 50, first example: "1-4 SUB from BASS ... up=-12 half steps" | On SUB a pitch below 23 is raised by octaves until it is not. `SUB from BASS up=-12` on E1 (28) gives 16, then 28 again: the same note, not the octave below. A chord keeps its first written note, not its lowest (`chart_expand.cpp:442-445`). `chart.md:457` gives the octaves, but only "one pitch is kept" | (b) silent; (a) vague | 0 with a negative up= | (b) "SUB never goes below B0; lower copies are raised by octaves". (a) "the first written pitch is kept" |
| D16 | I 60, El example (`PAT pluckL GTL len=0.6`): "len=0.5 shorter machine notes". `chart.md:486`: `len=` is "the default note length" | No effect on guitar lanes: `O` lasts 0.85 steps, `X` and `x` as in D1 (`chart_reader.cpp:1131-1138`) | (a) and El silent | I 9 (42 places) | "len= has no effect on the guitar lanes GTL GTR GTW GTS" |
| D17 | `chart.md:886`: "notes that would fall outside 0..127 are dropped"; `:461` the same for copies | The whole chord is dropped when one of its notes falls outside (`chart_expand.cpp:353, 447`) | (a) wrong for chords | not counted | "a note or chord with a pitch outside 0..127 is left out whole" |
| D18 | `chart.md:83-89`: bars must lie in the section; steps count from 1 | Steps are not checked. `4:13-16 mute ALL` in 3/4, `4:9-5` and a step past the bar do nothing. In a mute, step 0 means the last step of the bar before (`chart_reader.cpp:411-416`; `chart_expand.cpp:470-475`). `4 mute` without a name is taken and does nothing (`chart_reader.cpp:1318-1324`). `from=0` is the last bar, and a `from=` past the end counts round (`chart_expand.cpp:319`). **Note 2026-12-23 (R69):** a *use* with such steps gives the general remark "no notes start in bar 2 (fine if meant)" when no other lane starts a note there; it does not name the line. A mute gives nothing | (a) silent | I 1 (a `from=` past the end) | "steps are not checked against the bar: a place whose steps lie outside it does nothing, without a message" |
| D19 | F 65 with F 81, I 48 with I 64: `over`, and "skip=4,8 (leave out these bars)", "once (don't repeat)" | `over` clears the whole place first, also the bars that `skip=` or `once` then leave out. They are silent; the old part does not come back (`chart_expand.cpp:296-299, 318, 342`). `chart.md:867, 870, 891` says this when read together. **Note 2026-12-23 (R69):** not fully silent: when nothing else plays in the bar the export says "no notes start in bar 2 4 (fine if meant)". With drums in the bar it says nothing | (b) silent | 0 | "with over, bars left out by skip= or once are empty; the old part does not play there" |
| D20 | `chart.md:75`: "`X*4` repeats a token four times" | In an M line `E1*4 4` plays one note (`chart_reader.cpp:1170-1177`), and in an N item too. When the lengths still fill the bar nothing is said | (a) wrong for M and N | not counted | "on G and S lines; on M and N lines a repeat count plays one note" |

Three further points where `chart.md` leaves out something an author would need. They are not faults of the program:

- **Last values stay.** After SWELL or CC the controller keeps its last value, in later bars and sections (nothing resets it, `chart_expand.cpp:215-220`). A section TEMPO also stays for the sections after it
  (`:280-288`), while a section's SWING and METRE do not. The sheets say it for SWELL and show it for TEMPO; `pattern.swell`, `pattern.cc`, `section.tempo` and `section.tempo_ramp` do not.
- **Shared channels.** 20 lanes share 15 channels: in funk BASS and SYNPAD, SYNB and VOX, GTL and TALK, GTR and VIBES, GTS and FX; in industrial METAL and CHOIR, IMPACT and STRINGS, BASS and PIANO, SUB and DRONE,
  SEQ and RISE (`chart_reader.cpp:19-29`). All drum lanes share channel 10. In a player with one sound per channel, a bend or swell on one reaches the other. `chart.md:101-102` gives the rule, not the effect.
- **LAYER and TAKE.** A LAYER or derived lane copies the source as the patterns wrote it. A TAKE on the source does not change the copy (`chart_expand.cpp:411-459` before `:496-540`). It follows from the order in `chart.md:232-243` but is not said.

## Differences that are reported, or change no note of a normal chart

| No. | The text says | What the program does | Verdict |
|---|---|---|---|
| E1 | `chart.md:430, 286, 433`: SOUND has no effect, "checked and then forgotten. No program ... is written" | The program number is kept, and `midi-export --sound-programs` writes it (`chart_reader.cpp:810`; `chart_expand.cpp:87-97`; `main.cpp:2792-2795`). Without the option the text is right. S4 has the behaviour; that the text is out of date is new | (a) wrong since MG-3747 |
| E2 | `chart.md:14-15`: a refused line is "skipped as if it were not written" | Not so for M (the notes before the bad word stay, and the bar does not move on: `chart_reader.cpp:1154-1182`), BAR, BARS and PUMP (the bad value is kept: `:1024, 1028, 1073`) and DROP (the names before the bad one are carried out: `:1037-1041`). The check and the export refuse such a chart; `--legacy-reader` builds it | (a) wrong |
| E3 | `chart.md:1015`: a TAKE note past the section's end stops the build | In a chart with MAP lines it may ring on, up to four quarters past the song's end (`chart_expand.cpp:512-518, 628-630`) | (a) wrong for imported songs |
| E4 | `chart.md:1089-1090`: LANE, PPQ and MAP elsewhere are "the `chart.syntax.outside` error" | Only outside a pattern or section. Inside, they are an unknown word, an unknown drum or an unreadable place (`chart_reader.cpp:553, 578-641`) | (a) wrong in the code named |
| E5 | `chart.md:391-392`: the other PART options "are read as integers and then ignored" | `vol=`, `rev=` and others are not read at all, so `vol=loud` passes (`chart_reader.cpp:819-833, 884-885`). **Note 2026-12-23 (R69):** the text is right in part. `pan=` is always read as an integer, `kit=` on a `drums` part, `open=` on a `guitar` part or when `program=` is missing. Elsewhere they are not read, and names outside the syntax are never refused | (a) wrong in part |
| E6 | `chart.md:1093`: LANE takes `channel=` and `program=` | It also takes `name="TEXT"` as its last option: the track name (`chart_reader.cpp:650-666`) | (a) silent |
| E7 | `chart.md:722`: a glide that starts with a note begins at that note's real start | Only when the note is early; for a late note it begins at the written step, up to 3 ticks before (`chart_expand.cpp:592-593`) | (a) wrong by 3 ticks at most |
| E8 | `resources/factory/guides/harness-industrial-example.txt`, PAT replies: `BEND 11 0 > -1 6` after the last G line | It is never played: it stands in bar 3 of a two-bar pattern. The check warns (`chart_diagnose.cpp:144-150`). The newest sheet I has moved it; the product's own example teaches the wrong order | (b, product copy) wrong |
| E9 | I 61: BEND, SWELL, CC and DIP "below the last note line ... are never played" | True after G, M, S and A lines. After drum rows and N lines the bar does not move on, so they are played | (b) too broad; no loss |
| E10 | I 36: "every fourth step is a little louder" | Every fourth sixteenth: every second step with `unit=2`, every eighth with `unit=0.5` (`chart_reader.cpp:1243`) | (b) too broad |

`funk-1216.md:51` and `industrial-1216.md:31` say that PUMP acts on the bar where the next line starts (it holds for the whole pattern, `chart_reader.cpp:1072-1074`) and that a control after the last line "is lost without a message" (there is one now).

## All of (a), by entry

"Same" means: each rule read in the entry agrees. Rules already found unclear or silent in the earlier pages are not repeated.

- **Shared parts, same:** lines and comments; where a line belongs; numbers; options; lane tables, drum names and loudness letters; timing formulas; precedence 1 to 4 and 6 to 8; table of codes
  (it leaves out `chart.lane.out_of_range`, `chart.lane.articulation`, `chart.lane.layout` and `chart.lane.unresolved`, which come only with a lane manifest or layout, and `chart.expand.other`).
- **Shared parts, different:** opening text (E2), marks and repeats (D20), places (D18), timing (D6), precedence 5 (D3), imported songs (E3, E4, E6).
- **Entries, same (29):** `header.chart`, `song`, `tempo`, `metre`, `swing`, `seed`, `key`; `pattern.pat_swing`, `pat_late`, `drum_row`, `bar`, `clear`, `drop`, `program`, `grid`, `stream`, `exact`, `ring`, `anvil`, `copy`;
  `section.section`, `metre`, `swing`, `chords`; `take.preserve`, `order`, `empty`, `overlap`; `other.unknown`.
- **Entries, different (21):**

| Entry | See | Entry | See | Entry | See |
|---|---|---|---|---|---|
| `header.part` | E5 | `pattern.bend_place` | D6 | `section.use_flag` | D3, D7 |
| `header.sound` | E1 | `pattern.dip` | D6 | `section.use_options` | D7, D8, D17, D18 |
| `header.layer` | D4, D15, D17 | `pattern.swell` | D6, last values | `section.mute` | D18 |
| `pattern.pat` | D16 | `pattern.cc` | D6, last values | `section.derive` | D4, D17 |
| `pattern.bars` | P2: does not say that controls stay | `pattern.pump` | D10 | `section.tempo` | last values |
| `pattern.melody` | D12, D20 | `pattern.guitar_grid` | D2, D16 | `section.tempo_ramp` | last values |
| `pattern.bend` | D6, E7 | `section.use` | D9, D10 | `take.take` | E3 |

## All of (b), by line

Lines with advice on taste (instrument ranges, starting loudness) are not rules and are left out. "Known" = found by `sheet-marks-audit.md` or `songs-vs-request.md`.

| What | F | I | Verdict |
|---|---|---|---|
| Comments, steps, spaces and bar signs, note names | 3 | 3 | same |
| Song, tempo, metre, key | 7-9, 13 | 8-10, 12 | same (6/8 tempo: known for F, now said in I 68) |
| CHART 3 first | - | 7 | same |
| Swing | 10-12 | 11 | D6; 6/8 known |
| Lane list and where the drums go | 15-35 | 14-28 | same |
| SOUND | 36 | 29 | known |
| Loudness letters, `@` | 39 | 34, 35, 38 | F known; I same |
| A flat line is refused | 42 | - | known |
| Lengths and marks of the articulation advice | 45-47 | - | `'` known |
| PAT, new bar per line, fills whole bars | 50 | 32 | same |
| G lines | 51-52 | 33-34 | F same; I D1, D16 |
| M lines | 53 | 35 | length known; same |
| S lines | 54 | 36 | same; E10 |
| ANVIL | - | 37 | same |
| Drum rows, BAR | 55-56 | 38-39 | same |
| Chords after a name | 57 | 40 | same |
| Marks | 58 | 41 | F known; I D2 |
| Repeats | 59 | 42 | same |
| SECTION, uses, commas, drums add up | 62-64 | 45-47 | same |
| over | 65 | 48 | D3, D19; clears all drum lanes: known |
| up=, vel= | 66 | 49 | same |
| Section swing | 67 | - | same |
| mute, ring | 68 | 51, 68 | known; I 68 same |
| END OF SONG | 70-71 | 53-54 | same |
| LAYER and derived lanes | 74 | 50, 57 | D4, D13, D14, D15; skipped when busy: known for F, said in I 57 |
| N lines | 75 | 58 | spread and marks known |
| Copies, CLEAR, DROP, BARS | 76 | 59 | D5; vel= and len= on a copy known |
| unit=, metre=, len=, vel=, swing=, late= | 77-78 | 60 | F known; I D16 |
| Place of BEND, SWELL, CC, DIP | - | 61 | E9 |
| BEND, DIP, SWELL, CC, PUMP | 79-80 | 62-63 | D6, D11 |
| once, loop, from=, skip=, fade= | 81 | 64 | D7, D19 |
| Section TEMPO | 82 | 65 | same |
| Bar sizes | 83 | 66 | same |
| Bars of another length | 84 | 67 | D9 |
| Compound tempo | - | 68 | same |

## Songs

Counted 2026-12-23 at 02:23 EST in the finished texts of `f200` (last attempt, with END OF SONG): 682 funk and 125 with the industrial lanes (industrial and electronic together). Songs 922 to 941 are in the totals and are not named.
The counter reads the text by itself. It was tried on two made-up songs that hold 17 of the cases, and found each. It can miss forms it was not taught, and it does not know whether the author minded.
D7 to D10, D12 and D19 were found in no finished song, so they are gaps in the texts, not faults in songs. Counter: `count.py`, sha256 88e4054c2b8a41f6..., in my scratch folder.

Read by hand, to see whether the counted places are real (seven texts):

- **D3, both songs are real cases.** `f200/e8-funk`, cell 1, "Last drop C", bar 8: `wallEnd over` has a held chord with `SWELL 1 127 > 15 16`, a fade. The replaced pattern `wallC` has `PUMP 75`, and its values
  75 to 127 on the same controller are still written in that bar. So by the code the fade is broken up. `f200/w510-funk`, cell 4, "Verse 1", bar 8: the new bass note on step 14 has no slide, but gets the old pattern's `BEND 14 -2 > 0 1`.
- **D4:** `f200/f200-funk`, cell 44: STRINGS swell from 50 to 115; ORGAN, derived from it, does not. Whether the writer wanted that is not known.
- **D5:** in `e13-funk`, cell 1, the writer put the same DIP into the copy again, so the bar has it twice and sounds the same.
- **D6:** in `c1958-funk`, cell 2, the bends sit inside held notes; the shift is about 10 ticks at swing 54.
- **D1:** counted as written, before repeat groups are written out: one `-` follows in 688 places, two or more in 271, up to eleven.

## What to change first (proposals; engineering and Music decide)

1. **Sheet I and El:** D1, D2, D3 and D4, one half sentence each. D1 matters most.
2. **Program:** a remark when `over` leaves controls of the replaced pattern in place, when a derived lane's source has a BEND or DIP, and when a `-`, `/`, `\` or `~` stands on a chug.
3. **`chart.md`:** the eleven wrong places. Then the silent ones: D3, D4, D6, D10, D16, D18 and the last values.
4. **Product example** `harness-industrial-example.txt`: move the BEND above its G line (E8), as sheet I has done.

## Not read or not checked

- Nothing was run. No difference was confirmed with a chart; D1 to D20 rest on reading the source. **Note 2026-12-23 (R69):** this was true of group R60; the trials are in the last two sections.
- Not checked: that the random draws equal CPython's, the full list of chord names that CHORDS accepts, the order of MIDI events at one tick (`take.order`), and the claims of `chart.md` about its own tests and examples.
- The brief (THE IDEA), the working advice and the system text of the requests are outside this page.
- The older sheets `funk-1213`, `funk-1216`, `industrial-1216` and `industrial-used-09-14` were read only for the notes above.
- Whether the difference is heard was not tested.

## Tried with charts by the research lead (2026-12-23, 02:31 EST)

Eleven differences were run on 1996e5c352, whose chart files equal those of 86b04d6225. **All eleven came out as read, and the export said nothing about the loss.** Script: `format-texts/run60.py`; lengths in sixteenths.

| No. | What the MIDI shows |
|---|---|
| D1 | `X---` sounds 0.55 and `x---` 0.43; `O---` sounds 3.85 |
| D3 | the old bend of two half steps runs under the new note |
| D4 | the doubled lane has the note, but no bend; the source falls by two half steps |
| D6 | at swing 66 the note starts 0.3 of a step after the bend |
| D7 | `loop from=2` starts with bar 1; `from=2` alone starts with bar 2 |
| D10 | place `1:13-16`: one note, but the bend of step 1 is written |
| D11 | in 6/8 the lane ducks every 4 sixteenths |
| D12 | `[E3 G3] 8!` is not louder; `E3 8!` is |
| D16 | `len=0.3` changes the bass, not the guitar |
| D17 | the chord C4 C8 moved up by 24 is gone, C4 too. The export says only "no notes start in bar 2 (fine if meant)" |
| D20 | `C2*4 4` on an M line is one note |

Not tried: D2, D5, D8, D9, D13, D14, D15, D18, D19, and E1 to E10. **Note 2026-12-23 (R69):** tried since, see the next section.

## The other nineteen, tried with charts (group R69)

Plan written 2026-12-23, 03:43 EST, before the first run.

- **What.** D2, D5, D8, D9, D13, D14, D15, D18, D19 and E1 to E10, each with small made-up charts and a control chart in which the thing works. Script: `format-texts/run69.py`.
- **How.** Each chart goes through `midigenesis.exe midi-export` twice; the two runs must be equal in bytes and message. Then the MIDI is read. The program is the build of 1996e5c352, whose chart files
  equal those of 86b04d6225. The same is done with the build of 5a4c65af3e.
- **Fixed before the run.** The script holds, for each item, one test for "the reader does what this page says" and one for "the program does what the text says".
- **Verdicts.** *As read*: the first test holds, the second does not, and the control works. *Not as read*: the first test fails while the control works. *Cannot be tried*: with the reason.
- **Message.** The whole output of the export is kept (standard output and standard error). The question is whether it names the loss.
- **Planted check.** P1 (true): "`!` on an `X` of a guitar lane adds 10 to its velocity". P2 (false): "`mute` also removes the bends of the muted lane". The trial must say yes to P1 and no to P2.

### Result (runs from 03:43 to 03:55 EST)

- **All nineteen came out as read. In each the control worked.** Both planted statements came out right: P1 yes, P2 no.
- **None of the nine D losses is named by the export.** The chart check (`midigenesis_ws studio chart check`) does not name them either; for D19 and D18 both give at most the general remark about empty bars. For D9 a warning comes only in the neighbouring case that this page describes.
- **The two programs do not differ**: the MIDI bytes, the export messages and the findings of the check are equal for all 165 charts. Each chart was exported twice by each program (660 exports), always with equal bytes and message.

| No. | What the MIDI shows | Export message about the loss | Verdict |
|---|---|---|---|
| D2 | `X` with `'` `/` `\` `~`: the same file as without marks. On `O` all four work; `!` works on `X` (P1). The same for `x` on GTR, GTW and GTS | none | as read |
| D5 | the bend to -2 and the swell run under the new note G2. DIP and CC stay too, and PUMP goes on acting | none | as read |
| D8 | 3/4 pattern, `loop skip=2` in 4/4: notes sound on beats 1 and 2 of the skipped bar; beats 3 and 4 and beat 1 of bar 3 are missing | none | as read |
| D9 | bar 4 in 3/4: 15 of 16 notes. Bar 1 in 3/4, or bar 1 in 5/4 with bar 4 in 3/4: warning. Only a longer bar 1: no warning, nothing lost | none; "pattern a has bars of 16 sixteenths, the section 12" when bar 1 is the shorter one | as read |
| D13 | `C4' 3` sounds 1.2 steps and is left out by `min=3`; `D4 3` is copied. The edge: 2.6 steps is copied, 2.59 is not. LAYER does the same | none | as read |
| D14 | the echo of a note on step 15 is missing at the end of the section, and also at the end of the place `1` inside a longer section. LAYER does the same | none | as read |
| D15 | `up=-12` on E1 gives E1 again; on E2 it gives E1. The chord `[G2 E2]` gives G2. LAYER does the same for E1 | none | as read |
| D18 | `4:13-16 mute ALL` in 3/4, `2:9-5`, `2:17-20` and a bare `2 mute`: the same file as without them. `2:0-4 mute` also takes step 16 of bar 1. `from=0` starts with bar 3 of 3, `from=5` with bar 2 | none for a mute; for a use only the empty bar, see the note in the table | as read, one note |
| D19 | `over skip=2,4`: bars 2 and 4 are empty. `over once`: only bar 1 plays | "no notes start in bar 2 4 (fine if meant)"; nothing when drums play there | as read, one note |
| E1 | with `--sound-programs` the track gets program 81; without it none | "programs: 11 Sequenced synth bass=81"; without the option "SOUND writes nothing into the MIDI (a preview setting only)" | as read |
| E2 | without `--legacy-reader` refused. With it: C2 before the bad word stays and the next M line starts in the same bar; `PUMP 200` writes controller values; `DROP snare wobble` removes the snare; `BARS 65` and `BAR 99` leave bar 2 empty. A refused SWELL line leaves nothing | the refused line, not what stays behind | as read |
| E3 | with `MAP exact` a TAKE note rings up to exactly 1920 ticks past the song's end; at 1921 it is refused | "TAKE exceeds section" | as read |
| E4 | codes of the check: `chart.syntax.unknown_word`, `chart.instrument.unknown_drum`, `chart.syntax.place`; before the CHART line `chart.syntax.outside` | the line is quoted | as read |
| E5 | `vol=loud rev=x` passes. `kit=loud` and `open=loud` pass on a `notes` part with `program=`; `pan=loud` is refused, `kit=loud` on `drums` and `open=loud` on `guitar` too | none for what passes | as read, one note |
| E6 | the track is called "My own line"; `name=` before another option is refused | "LANE name= is the last option" | as read |
| E7 | 16 bass notes: for the five early and three exact ones the bend starts with the note, for the eight late ones on the written step, 1 to 3 ticks before the note | none | as read |
| E8 | the product's own example: no bend on the right guitar; with the line moved up it is there | yes: "BEND is never played", with line and advice | as read |
| E9 | after drum rows and N lines the control is written; after G, M, S and A lines it is not | yes, after G, M, S and A | as read |
| E10 | `unit=2`: written steps 1, 3, 5, 7 are louder; `unit=0.5`: 1, 9, 17, 25 | none | as read |

Seen beside the plan:

- **The advice of the warning works.** `BAR 1` before the SWELL gives the same file as the SWELL above the notes. Its text names only "G, M or S" lines; it comes after A lines too.
- **One message is out of date.** "SOUND writes nothing into the MIDI" is true only without `--sound-programs`. The chart check gives the same text and does not mention the option.
- **Funk, without a CHART line:** D5, D8, D9, D13, D14, D18, D19, E7, E10 and the advice of the warning give the same result.

### Changes made after the first run

- Three charts of mine were wrong in the first run. E3 had a MAP line in the place of END OF SONG, E5 had a part kind that does not exist, and in E2 no line followed `BAR 99`. So E2, E3 and E5 failed there; the first two said nothing
  about the program, and the third did not test the statement. They were put right and committed before the second run.
- Added later, each committed before its own run: D5 with DIP and CC, D9 with a longer first bar, D18 as a use, D19 with drums, E5 with `kit=`, `open=` and `pan=`, the advice of the warning, the funk charts, the chart check, and last D2 on the other guitar lanes, D5 with PUMP, and D13 to D15 as LAYER lines.
- One test in D18 (as a use) could not fail in the third run, because it looked for the word "warning", which every export prints as "warnings=0". It was put right before the fourth run.

### How it was checked, and what was not

- `run69.py` reads the MIDI by itself. `run60.py` read the same 290 files (4248 notes) and gave the same notes, bends and controllers for each.
- Files: `C:/GIT/MidiGenesis-tmp/research-r/chk-r69/` (charts, MIDI, output of the five runs; the last and complete one is `fifth-run.txt`). sha256 of the programs starts with f0e8f64a (1996e5c352) and 210ecea6 (5a4c65af3e).
- **Not tried:** whether any of it is heard; `skip=` with `loop` in uneven metres such as 7/8;
  the studio program and the MCP tools; the three further points below the D table (last values, shared channels, LAYER and TAKE).
- **By reading only:** the files and line numbers of the source. They were not checked again line by line; the parts of the reader and the expander that the charts rest on were read at 1996e5c352.
