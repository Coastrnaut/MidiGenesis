# Can the program know early whether a song will still finish before a limit?

Exploratory. A replay of one afternoon (2026-12-22, EST) for the planned feature MG-4166. No program ran, nothing was sent,
nothing was listened to. No registered entry, no claim about the quality of a song. Songs 922 to 941 are a blind listening pair and
appear only inside totals. The feature is off by default because the owner lets runs go on to 100%; this page does not argue against that.

## Plan (written before any rule was tried)

**Question.** At the moment a song starts, can a simple rule tell from what was known then whether the weekly limit will cut it?

**What I had already seen, so the plan is not blind to it.** The counts of `write-early-wording.md` (28 songs cut, first refusal 17:19:11,
longest run 81.6 minutes); the list of the cut songs with end times; the log of the run's own brake `taper.py` (it wrote "room for 0"
from about 17:02); the readings typed by hand; one record of a cut song. I had not computed any rule, any slope or any count of held songs.

**Inputs, read only.** The records and streams of the lanes c, w and g in `MidiGenesis-tmp/f200` (groups as in `write-early-wording.md`), read with that page's
own `cells.py` (sha256 7c1b6525...). Usage readings: every `rate_limit_event` with a weekly figure in those streams (time = `written_at`),
and `readings-manual.tsv` (/usage and the owner's page). `taper.log`. Copies of the last two are in the work folder, with sha256 below.
Lanes f, p and m are left out: they ran at another effort or under a 60-minute wall. No account or credential file is opened.

**Definitions.**
- Kind = model and wording (c, w, g). Whole = song or held (complete text). Cut = ended by the weekly limit. Other = token maximum or safety stop.
- Known at T = readings written by T, runs ended by T, and the age of the runs in progress at T. Nothing later may be used.
- Reading U(T) = the highest reading of the 15 minutes up to T (songs report figures some points apart; the taper used the same rule). None = no estimate.
- Slope over 30 (or 60) minutes = U(T) less U(T - 30 min), divided by the time. Not above 0 = no limit in sight, start. Time left = (100 - U) / slope.
- Length of a run, from the ended runs of the same kind, whatever their outcome, at least 5 needed: `max` = longest so far; `p90` = 90th percentile of the last 20;
  `med` = median of the last 20; `req` = 90th percentile of the last 20 of the time from the start of the run to the start of its last request.
- No estimate means: the song starts, and the case is counted. It is never held on a guess.

**Rules, all fixed here.** Hold the new song if:
1. `none`: never (what the owner wants; the comparison).
2. `U85`, `U90`, `U95`: U(T) has reached that figure.
3. `S30-max`, `S30-p90`, `S30-med`, `S30-req`, and the same four with 60 minutes: time left is less than the length.
4. `budget`: tokens left are less than the mean output of the ended songs of the kind. Tokens left = (100 - U) x tokens per point, less what the running songs still need.
   Tokens per point = all output so far / (U - 2), from what was known at T (needs U of 7 or more). Need of a running song = mean rest of the ended songs of its kind that lasted
   longer than its age now, at least 5 minutes' worth. This is the idea of `taper.py`, with nothing from later put in.
5. `taper`: the last line of `taper.log` before T said "room for 0". This is what the run's own brake said. It already steered the starts, so it can not be judged like the others.

**Step 0, how the limit cuts.** The one record seen suggests that a request under way is finished and only the next request is refused. Check: of all runs in
progress at the first refusal, was a run cut exactly when it began a new request after that moment? Exceptions are counted.

**Part A, the real limit.** For each rule: held (whole, cut, other), started (whole, cut, other), no estimate. Exact 95% intervals for the share of cut songs held and of whole songs held.
Songs that ran side by side are not independent, so the intervals are too narrow; the page will say so. Decisions are replayed one by one on the usage as it was recorded.

**Part B, made-up limits.** One afternoon has one limit. To see whether a rule only fits 17:19, the same rules are run with a limit put at 30, 40, 50, 60, 70, 80 and 90%: the made-up limit falls at the first reading at or
above it, thresholds become limit less 15, 10 and 5, and a song counts as cut if it began a request after that moment. These seven cases share songs, readings and hours. They are not seven limits.

**Part C, usage left unused.** Points = output tokens / tokens per point (all output until the first refusal / 98). Demand = 2 + the points of all songs a rule starts; a cut song counts with the mean output of
the whole songs of its kind that used more than it had. Unused = 100 less demand, if above 0. Then no started song would have been cut. This is arithmetic on averages, not a measurement.
Also: points spent on cut songs, and points of the whole songs a rule holds.

**Part D, the readings.** Number, gaps, how far readings of the same 5 minutes lie apart, and /usage against the nearest event within 3 minutes.

**Part E, what one run knows.** Each lane was a run of its own. For each start: ended songs in its own lane, and whether its own lane had a reading under 10 minutes old.

**A rule is called "useful on this record"** if it holds at least 14 of the 28 cut songs and fewer whole songs than cut songs. It is called "steady" if it also holds at least half of the cut songs, and fewer whole than cut, in at least 5 of the
7 made-up cases. Otherwise it is not. No rule is called best. Possible answers: yes on this record, no, or not estimable.

**Planted failures.** (1) Made-up songs with a known answer for every rule. (2) A very long run and a high reading that lie after T: a version of the script that looks ahead must give another answer, and the test must notice.
(3) On the real data, 40 starts are decided again from files cut off at T: any difference voids the result.

**Change from the brief.** The brief asks for one table; step 0 and parts B to E are added here, before the look. The five-hour limit cannot be tested: every record shows a weekly window only.

| input | sha256 |
|---|---|
| taper.log (copy, 18:35 EST) | 58cce6d4b0d774ffd0851c5a9f6115d1f305283af713c8c2c720e57ab50fdb1e |
| readings-manual.tsv (copy) | 16b9a8bde2b7be29ff8b6968fe6a800ca26a3715a3930debd3fe51fcf19309e6 |
| cells.py | 7c1b65259d6b7f4aca0676c22d1da89a83e9dbc5c0cd216aa461641f1f866145 |
| readings.py | 7819be8987ac56f81dcd0e04647829f07b9e2231cf5b48d1716d27488760837d |
| rules.py | 9e59c451ba8a503d650672874cc2781708a96bd4f40ac0ac4b645c0ece093ed8 |
| tables.py | 57fd484538ad1987a60f25d9e6543295c2dee85a5600d7769cfc4818940b244b |
| toytest.py | 336145d1bc16729e3bdca0e1b5e01ec5202543f18b027a964a9c2577bf9a03b2 |
| toydata.py | 52409b3caef2eebd50f09bd3c69757db043dac5a3de58176bccc0a240f2c3ce5 |
