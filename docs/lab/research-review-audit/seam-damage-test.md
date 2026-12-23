# Would the joining rule notice lost or repeated text at a cut?

Plan written 2026-12-22, 19:51 EST, before any real song was damaged. Results stand below the plan. Exploratory: no registered entry, no claim that
one song is better than another. Nothing was listened to. No model, network or paid call. No text of a real song is on this page.

## Question

A song that is too long for one reply comes in two pieces. The rule (MG-4182) decides how to join them when the cut lies inside a line. It builds two readings,
as sent and with one line break. If exactly one exports to MIDI, it takes that one. If both export with the same MIDI bytes, it takes the text as sent. Otherwise it
holds the song for a person. On cuts without damage the rule was right 240 times of 240. **How often does it accept a song whose text was damaged at the cut?**

## Plan

- **Songs.** The 197 finished songs of lanes c, w and g that came in one piece, in random order (seed 29), listed with hashes in `songs.json`. The first 64 are cut. The others only teach the
  value ranges and helped to write the checks. Songs 922 to 941 count in totals and are never named. The text runs from the line `SONG` to the end; the plan before it is left out.
- **Kinds of line, one random place each per song:** note line N, melody line M, grid line G, drum line, PAT line, section line, header, comment, line end, and BAR line (added
  by me: a real song was cut there today). Inside a line every character has the same chance. At a line end the break is lost.
- **Damage at that place:** none; 1, 2, 5, 10, 20, 40 characters lost; the last 1, 5, 20, 40 characters come again; the whole line lost; the whole line again. Added by me: the rest
  of the line lost, and the cut line begun again from its start. At a line end the lost characters are those after the break.
- **Result of a cut:** held; accepted with the bytes of the whole song ("right"); accepted with other bytes ("BAD"). The rule is run as four lines of Python around
  `midi-export`; the C++ of the branch has more rules and is not run.
- **What changed.** The program draws a small random shift (3 ticks) and loudness (3) for each note in turn, so one lost note changes the draws of every later note. Notes are
  therefore matched with a tolerance of 6 ticks, 6 in loudness and 12 ticks in length. A BAD song with nothing beyond that is counted as BAD and also shown apart.
- **Intervals.** One cut per song in every cell of the table, so the exact 95% interval is by song. Totals weight the kinds of line by their share of the characters; their
  intervals draw songs anew (300 times). The totals treat the 14 kinds of damage as equally likely. Nobody knows how often damage happens: every rate is "if there is damage".
- **Extra checks** (they see only the two texts, never the whole song): D digits on both sides; V a value beside the cut outside the range of the other songs; O steps out of order; L a note runs into
  the next; F the bar has no note in its last quarter; S the bar has fewer notes than every other bar of its part; P the length of the part fits none of its places; B the bar-number rule of
  branch `feat/mg-4182-one-reading` (7e323384ea, rewritten by me); B2 the same, but bars written without a BAR line count; R the last 3, 5, 8 or 12 characters come again; Q the same, not inside a grid;
  C a statement inside a comment; T the same line or drum twice; U, U2 a part never placed; H tempo, metre or swing differ from the brief; W the program gives a warning.
- **Price** = share of undamaged cuts at which a check objects: 40 cuts inside a line and 10 at line ends in each of the 64 songs.
- **The smallest set** is picked on songs 1 to 32 and measured on songs 33 to 64. Start empty; add the check that catches the most BAD songs not caught yet; a check may cost at most 3%, the set at most 5%; stop
  when the next one adds under 2 points.
- **Real songs.** All songs in two or more pieces: the rule and every check at each cut. An objection is a sign to look at, not proof. I read each marked place.
- **Repeat.** Songs 1 to 16 are run again into a new folder; all else runs twice. A difference voids the result.
- **Planted failure.** On a made-up song every check has one case it must find and one it must leave alone, and each kind of damage and of change is tested: 59 tests, 0 wrong after repairs.

**Seen before this plan.** The rule on 240 clean cuts. An older test of one song (`seam.py`). One real joined song, changed by hand in 11 ways to learn what the program says: a loudness of 333, a step of
144, a length of 44, a pitch of D9 and a missing BAR line all export without a warning. The price of the checks on the songs that are not cut: this is why Q and B2 exist (R objects in grids; B objects in
parts whose first bar has no BAR line). The branch's code and spec were read.

Program: `midigenesis.exe` of `build-proto-37b6567bed`, sha256 728a4267b6fa8a00..., equal to its SHA256SUMS. Work folder `C:/GIT/MidiGenesis-tmp/research-r/runs-29/`. sha256 of the scripts:

```
952f56f8573c09eb052106d1 *lib29.py
9fc74c5adbb4b84e4e552ff1 *checks.py
11f0ec2539b3bcfe1407a293 *run.py
3949c147d4246df523644c35 *price.py
a2bb095165648bad20793a77 *analyse.py
2569f144c94136a30e84eaca *real.py
c75193a04a60cdef9edd11e8 *songs.py
7739286159426033a03df3db *toytest.py
325d75fbea640cdfb72a7357 *ranges.json
ab7ec41221ca387d1089db37 *songs.json
```

### Amendment 1, 19:56 EST (time of its commit 7b296d1fd1), before any result was read

- **Order changed at the coordinator's wish:** whole lines and whole bars first, then the checks for them, then the real songs, then the table by characters. The coordinator's own quick test
  (`chk-seam2/damage.py`: 280 cuts, 248 held, 21 right, 11 with a wrong MIDI) is known to me now and is counted again.
- **New damage (`lines.py`), same songs:** 1, 2, 3, 4 or 5 whole lines lost or repeated from a random line (4 places per song and number), and one whole bar with its "|" lost or repeated inside an
  M line and inside a grid or drum line (3 places each per song). The line break at the cut is lost too; with the break kept the text is the same as the reading with a break. Every cut counts once here; several cuts of
  a song are not independent, so intervals draw songs anew.
- **New checks:** X the part is not 1, 2, 4, 8, 12, 16, 24 or 32 bars long; Y drum rows of one part differ in length; Z a BAR line with nothing under it. A part that is used and not defined needs no check: the program refuses it. A skipped bar number is B2.
- **Songs that do not export even when whole** cannot be cut. They are skipped and the next in the order is taken until 64 are done. The first is g2001-002: it uses a part it never wrote, and it came in one piece.
- Repairs: a path in `run.py`; made-up tests are now 68, 0 wrong. New hashes: checks.py 1a774f869b06d008; lines.py f83000ff14bb32ca; run.py 23bbf36ef4b16ad2; analyse.py 73c18083f43a6654; toytest.py 73544800e98f7bcf

### Amendment 2, 21:05 EST, after the first run of whole lines and bars was read

- **A fault of mine in the first count:** the check "the program warns" (W) had no price. About half of the undamaged songs have warnings. The set picked then (R8, W, X) is void. W2 counts only warnings other than
  `chart.mark.short_ignored` and `chart.velocity.not_carried`, and both W and W2 now have their price from the whole songs.
- **The second run tests the final join code** (source 8d64fa1dc1, program sha256 f0e8f64ac7bd71d8...), at the coordinator's wish. It has more rules than the four lines above: repeated lines are taken out or held, digits on both
  sides hold, bar numbers are read. `join3.py` is my copy of it in Python. On the 158 real songs in two pieces that the coordinator sent through the real program (`u4182/jx0`, `jx1`; 8 more ended there with another error of the
  stand-in) the copy decided the same every time, with the same joined text in all 148 joins. The same places are cut as in the first run; the old rule is counted beside it, so both runs can be compared.
- **Break lost or kept:** the new rule is asked twice for whole lines: the line break at the cut is lost, or it arrived.
- **New checks:** B3 is B2 for the part at the cut only. B5 is B3, and an empty BAR line written twice is no objection. They answer two finds of the coordinator: the program holds two good songs because bars written as M lines do not
  count, and one song for a doubled empty BAR line.
- **Choice of the set:** as planned, but also priced on the real joins: the share of real songs in two pieces to which the set objects.
- Made-up tests: 81, 0 wrong. checks.py ed8df822f6f4146e; join3.py cc7a9bbb191dc70e; second.py 4fc6bed206b3f532; redo.py e93e19ea66e3aa41; realport.py 2c0d47d0a8e14260; toytest.py a84e929246e4aacb

### Amendment 3, 22:08 EST, before any result of the table by characters was read

- The machine is so busy that one song with all 148 cuts takes 50 seconds. From song 20 on only every third pair of "kind of line" and "kind of damage" is cut, turning from song to song, so that every pair gets about the same number. 64 songs stay 64
  songs; a cell of the table has about 30 instead of 64. The table by characters runs once, with the final rule; two songs are run again.
- Four songs (numbers 14 to 17) may have been written while two of my runs overlapped for a few seconds with the same file names. They are put aside and cut again. File names now carry the process number.

## Results 1: whole lines and bars (64 songs, 3,124 cuts, run twice)

All 3,124 verdicts of the four-line rule are the same in both runs, with two versions of the program. "Final rule" is my copy of the code at 8d64fa1dc1. Each entry is the share **accepted with another MIDI**, 95% interval by song.

| damage | n | four-line rule | final rule | final rule + proposed set | break kept: final rule -> with the set |
|---|---|---|---|---|---|
| 1 line lost | 256 | 60% [55, 66] | 52% [46, 58] | 35% [29, 41] | 57% -> 37% |
| 2 lines lost | 256 | 58% [51, 64] | 49% [43, 56] | 37% [30, 43] | 51% -> 38% |
| 3 lines lost | 256 | 48% [43, 54] | 40% [34, 46] | 21% [16, 27] | 44% -> 23% |
| 4 lines lost | 256 | 36% [30, 42] | 32% [26, 38] | 17% [13, 22] | 33% -> 17% |
| 5 lines lost | 256 | 27% [22, 32] | 22% [17, 27] | 7% [4, 11] | 25% -> 7% |
| one bar lost | 282 | 66% [58, 72] | 65% [58, 72] | 15% [10, 19] | - |
| 1 line again | 256 | 48% [41, 54] | 7% [4, 10] | 0 of 256 | 8% -> 0 of 256 |
| 2 lines again | 256 | 46% [39, 52] | 1% [0, 2] | 0 of 256 | 1% -> 1% |
| 3, 4, 5 lines again | 768 | 41%, 30%, 22% | 0 of 768 | 0 of 768 | 0 of 768 |
| one bar again | 282 | 55% [47, 62] | 54% [47, 62] | 11% [7, 15] | - |
| **all lost** | 1562 | | **44% [41, 47]** | **22% [19, 24]** | |
| **all again** | 1562 | | **11% [9, 13]** | **2% [1, 3]** | |

(The interim text of 20:25 gave 67% for one line lost and so on. That was weighted by the kind of line; the plan says every cut counts once, as here.)

**So the final rule stops repeated lines well, but not lost lines, and not a bar lost or repeated inside a line.** Losing more lines is noticed more often, because a part or a section line then breaks. A lost PAT line was
held every time (76 of 76, old and final rule). In most accepted cases notes are missing. The program itself says nothing useful: about half of the good songs have warnings, and the other coded warnings catch 4% (its line "pattern x is never used" has no code and is counted by U2 and U3 instead).

## Results 2: the smallest useful set

1. **Part length:** the part at the cut is not 1, 2, 4, 8, 12, 16, 24 or 32 bars long **and** its length fits none of its places (X and P together).
2. **A part that is written and never placed**, other than the part at the cut (U3).
3. **Drum rows of one part differ in length** (Y).
4. **A BAR line with nothing under it** (Z), unless the same BAR line follows.
5. **The same note line, drum row or BAR line twice** (T); M and G lines are left out, because two equal bars are normal.

**Instead of today's bar rule: B5.** Look only at BAR lines at the cut, count the bars of M, G, S, N and drum lines before them, and let an empty BAR line stand twice.

| | the five checks | B5 |
|---|---|---|
| accepted wrong songs caught, 64 songs | 484 of 857, 56% [53, 60]; of the lost ones 50% [46, 55] | keeps 53 of the 61 damaged cuts that only the bar rule holds; the five checks take 6 of the other 8 |
| the same on 24 fresh songs | 187 of 339, 55% [50, 60]; of the lost ones 47% [42, 53] | keeps 18 of 20; the five checks take 1 |
| objections to undamaged cuts, 64 songs | 0 of 3,200 | 5 of 3,200 (0.2%) |
| the same on 132 fresh songs, with B5 | 26 of 6,600 (0.4%), in 9 songs | included |
| objections to real joined songs | 1 of 158 (w962-002) | 0 of 158 |

- **The choice was not planned as it stands.** The planned procedure gave X, U2, Y, Z and T: 58% caught, 7 of 158 real songs held. Reading those 7 showed two needless objections: a part of 6 or 9 bars placed on just 6 or 9 bars, and
  a draft at the cut that the writer replaced. X with P and U3 leave these alone. Because I made them after seeing the results, I tested the set again on songs that were not used before; the fresh columns above are that test.
- **Real songs held today and free with B5:** w391-001 and w740-001 (M lines were not counted as bars) and w2063-001 (an empty BAR line twice). All three are good. So the final rule holds 3 of 158 real songs, all needlessly.
- w962-002 is a false hold: the text itself says that two older parts are replaced.
- **One more check, if wanted:** the last 8 characters come again, not inside a grid (Q8). It catches 3 points more, mostly a bar repeated inside an M line (11% left without it), and objects to 0.5% of undamaged cuts and 2 more real songs. I would leave it out.
- **What stays open:** a lost M or G line in a part that is then still 1, 2 or 4 bars long, a whole drum row lost, a placement line lost whose parts also play elsewhere. The text alone does not show these. Only a
  comparison with something outside the text (the bar counts in the writer's plan, or the reply's token count) could. Not tested.

## Results 3: the real joined songs

- 166 songs the coordinator sent through the real program; every one came in two pieces. 8 began the reply again and are taken alone. The other 158: 137 taken as sent, 10 with a break, 8 at a line end, 3 held. Run twice, equal.
- **No sign of a lost or repeated line of music.** X, P, S, T, U2, W2, Y, Z or R8 objected to 16 songs. I read the cut in 15; one is from the closed pair and was not read (its only objection is a remark of the program about a SWELL). Each of the 15 has a harmless reason: an uneven place, a
  draft that was replaced, a bell-like repeated chord, a SWELL that runs past its part.
- Two small signs that Claude begins a line again after a cut: the doubled BAR 3 in w2063-001, and a heading in a comment that starts again (w979-001). Both change no note.
- In five songs the part at the cut is never placed; four of them say so in the text (a new version follows). So a cut sometimes makes the writer start that part again under a new name. In 197 songs in one piece there is no unplaced part.
- **No real cut stands between two digits (0 of 150 inside a line); at random places 4.2% do (533 of 12,800).** Real cuts seem to fall between whole words of the model, so my random cuts are harder than real ones, and the digit rule costs nothing in practice.
- How sure is "none"? The final rule and the five checks together let through 22% (fresh songs 25%) of lost lines and bars. With 0 true cases in 158 songs, at most about 2.5% of joined songs can have such a loss (95%), if real losses look like mine.

## Results 4: characters, by kind of line (64 songs, 4,588 cuts, final rule, run once; 4 songs run again, equal)

Shares weighted by the kinds of line, 95% by song. "All" is the 14 kinds of damage together.

| damage | right | held | accepted with another MIDI | with the five checks |
|---|---|---|---|---|
| 1 character lost | 15% | 70% | 14% [10, 19] | 14% |
| 2, 5, 10, 20, 40 lost | 2 to 10% | 84 to 93% | 6%, 6%, 3%, 5%, 5% | 2 to 6% |
| last 1, 5, 20, 40 again | 10 to 34% | 65 to 88% | 1%, 2%, 5%, 3% | 1 to 2% |
| the whole line lost | 9% | 22% | 69% [64, 72] | 43% |
| the whole line again | 57% | 42% | 1% [0, 2] | 0% |
| rest of the line lost | 9% | 73% | 18% [14, 23] | 13% |
| the cut line begun again | 77% | 22% | 1% [0, 3] | 0% |
| all | 19% | 71% | 10% [9, 11] | 7% [6, 8] |

Accepted with another MIDI, of n songs (- lost, + again). For n = 33 the exact 95% interval is 0 to 11% for 0, 5 to 32% for 5, 16 to 49% for 10 and 68 to 95% for 28:

| kind | none | -1 | -2 | -5 | -10 | -20 | -40 | +1 | +5 | +20 | +40 | line lost | line again | rest lost | line begun again |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| N | 0/23 | 6/25 | 3/25 | 0/23 | 0/25 | 0/25 | 2/23 | 0/25 | 1/25 | 0/23 | 1/25 | 21/25 | 0/23 | 9/25 | 0/25 |
| M | 0/33 | 6/34 | 1/33 | 1/33 | 0/34 | 0/33 | 0/33 | 0/34 | 1/33 | 0/33 | 1/34 | 30/33 | 0/33 | 3/34 | 0/33 |
| G | 0/33 | 5/33 | 1/33 | 1/33 | 0/33 | 0/33 | 0/33 | 0/33 | 0/33 | 0/33 | 1/33 | 28/33 | 0/33 | 4/33 | 0/33 |
| drum | 0/33 | 4/33 | 3/34 | 5/33 | 3/33 | 7/34 | 5/33 | 0/33 | 0/34 | 10/33 | 3/33 | 34/34 | 0/33 | 16/33 | 3/34 |
| PAT | 0/33 | 3/34 | 0/33 | 0/33 | 1/34 | 0/33 | 0/33 | 0/34 | 0/33 | 0/33 | 0/34 | 0/33 | 0/33 | 0/34 | 0/33 |
| section | 0/34 | 4/33 | 5/33 | 6/34 | 4/33 | 4/33 | 3/34 | 4/33 | 1/33 | 4/34 | 1/33 | 17/33 | 3/34 | 4/33 | 1/33 |
| header | 0/33 | 7/33 | 13/34 | 11/33 | 6/33 | 8/34 | 7/33 | 1/33 | 6/34 | 1/33 | 0/33 | 15/34 | 0/33 | 7/33 | 0/34 |
| comment | 0/23 | 0/27 | 0/25 | 1/23 | 1/27 | 1/25 | 1/23 | 0/27 | 0/25 | 0/23 | 0/27 | 0/25 | 0/23 | 0/27 | 0/25 |
| BAR | 0/29 | 0/27 | 0/28 | 0/29 | 0/27 | 0/28 | 0/29 | 0/27 | 0/28 | 0/29 | 0/27 | 16/28 | 0/29 | 0/27 | 0/28 |
| line end | 0/33 | 1/33 | 3/34 | 2/33 | 1/33 | 4/34 | 2/33 | 0/33 | 1/34 | 1/33 | 0/33 | 16/34 | 5/33 | - | - |

- **No undamaged cut was taken with another MIDI (0 of 307).** 12 were held: 10 for two digits, 2 because both or neither reading fits.
- What changes: 172 of 422 times notes are missing, 105 a controller or mark, 45 a pitch, 42 the place in time (a shifted bar is part of this), 26 more notes, 24 a loudness, 2 a length, 6 nothing beyond the program's small random shifts.
- **The coordinator's quick test, counted again from `damage.json`: 248 held, 21 right, 11 wrong, as reported.** 11 of 280 is 4% [2, 7]. My figure for 1 to 40 characters inside a line under the same old rule is higher: 202 of 2,772, 7% [6, 9].
  I take rare kinds of line (header, section, BAR) as often as note lines. With the final rule it is 175 of 2,772, 6% [5, 8].
- One more cheap check helps here: a value beside the cut that no other song uses (V). It catches 6 points more and objects to 0.1% of undamaged cuts and no real song. It is worth having only if damage by characters is feared; whole words of the model are the likelier loss.

## Repeated by the research lead, with the real program

22:33 to 22:37 EST. Songs that had joined correctly were cut again at a random line and sent through `factory run` of build 1996e5c352 with the stand-in for
Claude (`u4182/dml.py`, seeds 11 and 12, 40 cuts each). The real C++ rule decided, not the Python copy. Different songs and places from those above. Some songs
were drawn in both seeds, so the intervals are a little too narrow.

| damage | n | accepted with another MIDI | held | right |
|---|---|---|---|---|
| 1 line lost | 40 | 25 (62%, 46 to 77%) | 12 | 3 |
| 1 line again | 40 | 0 (0 to 9%) | 12 | 28 |

This fits the table above (52% and 7%). The table's columns for the final rule were also counted again from the raw verdicts and are equal. The five checks and
B5 were not built into the program and not repeated.

### The three needlessly held songs, read line by line (22:44 EST)

- **w391-001:** four M lines of 16 steps each around the cut, then BAR 4. Nothing is missing.
- **w2063-001:** "BAR 3" stands twice, with nothing between. Nothing is missing.
- **w740-001:** the cut left a trace that the checks did not name. In a part written in octaves the chord at the cut reads `[E4` + `]`; it is the only bracket with one note
  among the 84 of this song. The upper note is missing there. Three lines later the writer adds it: `BAR 3`, `N 11:5:E5:93`, the same place, length and nearly the same loudness. In the
  exported MIDI both notes start together. So the music is complete, and this is a third small sign that text can go astray at a cut.
- The metre of w740 is 7/8 and one M line there lasts 28 steps, so **two** bars. A rule that counts M lines must count their length, not the lines.

## What was not checked

- Header cuts lie at character 42 or later, so TEMPO and SWING lines are hardly tested, and check H was never put to work.
- Songs in three or more pieces, the industrial dialect, and a loss of more than 5 lines. One loss that starts inside one line and ends inside another is tested only up to 40 characters.
- The C++ code was run on damaged songs only for one lost or repeated line (section above). My copy agrees with it on 158 real joins; a copied rule can still differ where no real song goes. B5 and the five checks exist only in `checks.py`.
- The table by characters has no full second run. Nothing was listened to. No sentence of the papers was found to depend on this (searched for "cut in two", "seam" and "joined" in the two papers).
