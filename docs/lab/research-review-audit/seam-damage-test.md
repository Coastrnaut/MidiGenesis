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

### Amendment 1, The system cannot accept the date entered.
Enter the new date: (mm-dd-yy) EST, before any result was read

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
  \`chart.mark.short_ignored\` and \`chart.velocity.not_carried\`, and both W and W2 now have their price from the whole songs.
- **The second run tests the final join code** (source 8d64fa1dc1, program sha256 f0e8f64ac7bd71d8...), at the coordinator's wish. It has more rules than the four lines above: repeated lines are taken out or held, digits on both
  sides hold, bar numbers are read. \`join3.py\` is my copy of it in Python. On the 151 real songs in two pieces that the coordinator sent through the real program (\`u4182/jx0\`, \`jx1\`; 8 more ended there with another error of the
  stand-in) the copy decided the same every time, with the same joined text in all 148 joins. The same places are cut as in the first run; the old rule is counted beside it, so both runs can be compared.
- **Break lost or kept:** the new rule is asked twice for whole lines: the line break at the cut is lost, or it arrived.
- **New checks:** B3 is B2 for the part at the cut only. B5 is B3, and an empty BAR line written twice is no objection. They answer two finds of the coordinator: the program holds two good songs because bars written as M lines do not
  count, and one song for a doubled empty BAR line.
- **Choice of the set:** as planned, but also priced on the real joins: the share of real songs in two pieces to which the set objects.
- Made-up tests: 81, 0 wrong. checks.py ed8df822f6f4146e; join3.py cc7a9bbb191dc70e; second.py 4fc6bed206b3f532; redo.py e93e19ea66e3aa41; realport.py 2c0d47d0a8e14260; toytest.py a84e929246e4aacb

## Interim results, 20:25 EST (run once; the repeat is not finished, so nothing here is confirmed)

- **Whole lines and bars, 64 songs, 3,124 cuts:** held 48% [46, 50], right 7% [6, 8], **accepted with another MIDI 45% [43, 47]**. One line lost: 67% [65, 69]; two lines lost 58% [53, 62]; five lines lost 27% [23, 30];
  one line again 51% [48, 54]; one bar lost 66% [59, 72]; one bar again 55% [48, 61]. So the rule does not protect against the loss of a whole line or bar.
- **Repeats** are nearly all found by one check: the last 8 characters come again. **Losses** are harder. The set of checks is **open**: my first count gave the check "the program warns" no price, but about half
  of the undamaged songs have warnings. It is being counted again.
- **The bar-number rule of the branch** objects at about 5% of undamaged cuts (4.6% inside a line). It does not count a first bar written without a BAR line, or bars written as M lines. (My Python copy of the rule, not the C++.)
- **Real songs in two pieces, 137, one cut each:** 125 cuts inside a line: 114 taken as sent, 10 with a break, 1 held (the reply was begun again). No sign of lost text found. In 5 songs the part at the cut is never
  played; in the 4 of them read closely enough to tell, a new version follows, or the text says so. In one, a BAR line stands twice.
- **Not done:** the table by characters and kind of line, the repeat of every run, the check of the coordinator's quick test.
