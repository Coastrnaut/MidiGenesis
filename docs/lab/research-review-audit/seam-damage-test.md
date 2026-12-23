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
