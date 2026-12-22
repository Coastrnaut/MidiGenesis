# Can the program know early whether a song will still finish before a limit?

Exploratory. A replay of one afternoon (2026-12-22, EST) for the planned feature MG-4166. No program ran, nothing was sent,
nothing was listened to. No registered entry, no claim about the quality of a song. Songs 922 to 941 are a blind listening pair and
appear only inside totals. The feature is off by default because the owner lets runs go on to 100%; this page does not argue against that.

## Answer in short

- **Partly.** On this one afternoon seven of the simple rules hold more than half of the 28 cut songs and fewer whole songs than cut ones, and seem steady on made-up limits. None is exact.
- **Holding back hardly gives more songs.** Most rules leave about as much usage unused as they save, or more. Even with hindsight the gain is about 9 songs on 271, by averages.
- **The reading is the weak part, not the rule.** Figures read in the same 5 minutes lie 7 points apart (median). All 28 cut songs together burned 5.6 points.
- **A single run cannot do it alone.** No run had 5 ended songs of its own at any start. The estimate needs the songs and readings of all runs on the machine.
- One limit on one afternoon is one case. It proves nothing about the next limit, and nothing at all about a five-hour limit.

## Plan (written before any rule was tried; unchanged since)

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

## Results

Run twice on 2026-12-22, 18:37 to 18:39 EST: cells, readings and tables were the same by hash. All made-up cases passed. 40 real starts decided again from cut-off data: no difference.
375 runs in 212 lanes: 271 whole, 28 cut (26 w, 2 g), 76 other. First refusal 17:19:11. The cut songs started from 16:30 on; the last start of all was at 17:07, because the brake had set the number of
songs to 0. Starts between 17:07 and the limit are therefore missing from the record.

### Step 0: the limit cuts only at the next request

39 runs were in progress at the first refusal. All 28 that then asked for another reply were refused; all 11 that needed no further reply came back whole, up to 13.9 minutes
later. No exception. The cut songs also went on, up to 16.5 minutes, before they were refused. So what matters is when a song sends its last request, not when it ends. Usage read 104% in the end.

### Part A: the real limit (375 starts)

| rule | whole held | cut held | cut songs started | no estimate | first hold | unused, points | useful |
|---|---|---|---|---|---|---|---|
| none | 0 | 0 | 28 | 0 | - | 0 | no |
| U85 | 28 = 10% [7, 15] | 27 = 96% [82, 100] | 1 | 0 | 16:36 | 8.1 | no |
| U90 | 6 = 2% [1, 5] | 15 = 54% [34, 72] | 13 | 0 | 16:53 | 0.7 | yes, just (14 needed) |
| U95 | 0 [0, 1] | 4 = 14% [4, 33] | 24 | 0 | 17:05 | 0 | no |
| S30-max | 52 = 19% [15, 24] | 28 = 100% [88, 100] | 0 | 61 | 16:06 | 13.0 | no |
| S30-p90 | 19 = 7% [4, 11] | 23 = 82% [63, 94] | 5 | 61 | 16:27 | 5.3 | yes |
| S30-med | 10 = 4% [2, 7] | 18 = 64% [44, 81] | 10 | 61 | 16:46 | 2.4 | yes |
| S30-req | 11 = 4% [2, 7] | 20 = 71% [51, 87] | 8 | 61 | 16:46 | 3.0 | yes |
| S60-max | 51 = 19% [14, 24] | 28 = 100% [88, 100] | 0 | 89 | 15:52 | 12.8 | no |
| S60-p90 | 23 = 8% [5, 12] | 24 = 86% [67, 96] | 4 | 89 | 16:01 | 6.3 | yes |
| S60-med | 12 = 4% [2, 8] | 19 = 68% [48, 84] | 9 | 89 | 16:46 | 3.0 | yes |
| S60-req | 19 = 7% [4, 11] | 24 = 86% [67, 96] | 4 | 89 | 16:40 | 5.4 | yes |
| budget | 0 [0, 1] | 6 = 21% [8, 41] | 22 | 63 | 17:02 | 0 | no |
| taper (steered the starts itself) | 0 | 5 = 18% [6, 37] | 23 | 251 | 17:03 | 0 | no |

Of 76 other runs only S30-max (1) and S60-max (2) held any. The songs ran up to 60 at once, so the intervals are too narrow. The longest run is a poor length: one slow song makes the rule hold for over an hour.

### Part B: made-up limits (seven cases on the same afternoon, not seven limits)

"Good" = at least half of the cut songs held, and fewer whole than cut.

| rule | good in | rule | good in |
|---|---|---|---|
| U, limit less 15 / 10 / 5 | 7 / 5 / 2 of 7 | S60-max / p90 / med / req | 4 / 6 / 6 / 6 of 7 |
| S30-max / p90 / med / req | 5 / 7 / 7 / 7 of 7 | budget | 4 of 7 |

Useful and steady by the rule fixed before: U90, S30-p90, S30-med, S30-req, S60-p90, S60-med, S60-req. "Limit less 10" fits because 40 to 60 songs ran at once, each
costing about 0.2 to 0.3 points. With one or two songs at a time the same figure would hold back far too early. The slope rules do not have a fixed figure, but were also seen only at this load.

### Part C: what holding back is worth

A point was 1.20 million output tokens (`taper.py` had 1.2). A whole song costs 0.34 (c), 0.18 (w) or 0.23 (g) points. The cut songs burned 5.6 points. All started songs together would have needed 103.5 points.

If a rule leaves usage unused, its started songs would all have had room. Songs finished this week would then be: none 271 (as recorded), U90 278, S30-med 271, S30-req 268, S60-med 268, S30-p90 257, S60-req 256, S60-p90 252,
U85 244, S30-max 219. For U95, budget and taper the limit is still reached, so the number is not estimable. *Not planned:* with full hindsight, holding exactly the last 19 starts (from 16:54) brings demand to 100: 280 songs.
So the most a perfect rule could add here is about 9 songs, 3%, by averages. What a rule gives is less waste of a song's work, not many more songs. Unused usage ends with the week, unless something else uses it.

### Part D: the readings

- 999 readings in the songs' streams, 14 from /usage and 3 from the usage page, before the refusal. Median gap 0.2 minutes, longest 13.8. Number is not the problem.
- Readings of the same 5 minutes differ by 7.0 points (4.0, 9.0), n 56. /usage reads 6.0 points higher (3.0, 7.0) than the nearest stream reading, n 14.
- *Not planned:* a stream writes its figure when a request **ends**, a median of 17.4 minutes after it began, but the figure fits the usage at the **start** of the request. Usage was estimated from output. For all 738 readings whose request
  spanned more than 3 points, the start fits better. Median error 1.9 points low from the start, 7.7 low from the time of writing. /usage was 0.7 low. This is a fit, not something the service states.
  Dating the figures to the start does not remove the spread inside 5 minutes (still 7.0), so part of it stays unexplained.
- *Not planned:* with the latest reading instead of the highest of 15 minutes, the rules hold far fewer cut songs (U90 7, S30-p90 7, budget 0). "Newest" is the wrong choice while many songs run.
- *Not planned:* the slope rules waver. After its first hold S30-p90 still started 32 of the next 74 songs. The rules on a fixed figure did not waver.

### Part E: what one run knows

At the start of a song its own lane had 0 ended songs in 212 cases, 1 in 111, 2 in 48, 3 in 4. With at least 5 asked for, a run on its own would never have had an estimate. Its own lane had a reading under 10 minutes old in 129 of 375
starts (34%); all lanes together always had one.

## What MG-4166 would need (for engineering, nothing here is a decision)

1. Songs and readings shared between all runs on the machine and account, by model and wording. Otherwise "no estimate" is the honest answer, in the spirit of AC-3.
2. A /usage reading every few minutes near the end. Stream figures dated to the start of their request. Never the newest figure alone.
3. The time of the last request, not of the end, as the length of a song. Show the estimate as a range: an error of a few points is as large as the whole effect.
4. AC-5 is answered in part: on this record U90 or a slope with the 90th percentile or the median warns usefully, but no rule earns a recommendation to hold songs by default. That fits the feature being off.

## Missing readings

- Any five-hour limit: this account showed no such window (0 of 1,065 stream readings). Any second weekly limit.
- /usage once a minute in the last hour; the readings had steps of 10 minutes there.
- What Fable and Opus output each cost in points; other use of the same account (points were laid on these songs alone).
- Output of a song in progress, as counted by the service. What a request does that begins between 100% and the refusal.

## Product fault seen on the way (code read only, e3683f3b42)

`usageLimitText`, `src/ai/provider/claude_cli_stream.cpp:21-25`, looks for "usage limit", "hit your limit" or "limit reached". The service wrote "You've hit your **weekly** limit". None of the three matches. So once the known false
`cli.model_swap` (see `write-early-wording.md`, fault 1) is gone, such a song would be recorded as `cli.error_result`, a server error, not as a limit. The record also carries `api_error: usage_limit_reached`, which is not read. Whether a fix is
already under way was not checked. The program reads no `rate_limit_event` at all (search of `src`: 0 hits).

## Papers

`manuscript.md` and `technical-report.md` were searched for weekly, usage and five-hour limits and usage readings: nothing there is contradicted, no edit proposed.

## Not checked

- What would really have happened with songs held back: usage would have risen more slowly and the readings would differ. The replay keeps the recorded usage.
- Whether a cut song would have come back whole; whether the afternoon's brake changed which songs started when; other work loads.
- Confirmed twice, with separate code: the counts of U90 and S30-p90 (`extra.py`). The other rules rest on one script, its made-up cases and the repeated run.
- Scripts of the looks not planned: `extra.py` (sha256 1ff326f0...), `extra2.py` (e9e1c3b5...), run twice, same output. All files are in `MidiGenesis-tmp/research-r/runs-23`.
