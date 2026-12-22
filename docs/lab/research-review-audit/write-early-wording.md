# The "write early" wording: does a song come back, and when? Results

**Read this first.** These lanes were run to write songs, not as a controlled trial. No cell was assigned at random. The
wordings ran at different hours of one afternoon (2026-12-22), on different titles, in lanes whose start and stop were
not planned for a comparison. A difference between groups is a description. It is not shown to be an effect of the wording.
Exploratory: no registered entry, no claim that one song is better than another, nothing was listened to, no model call.

**Plan.** `write-early-wording-plan.md` is the plan with all definitions, committed before any table (ec60618385; script hashes
added before the run). It is unchanged; it was moved to its own page only to keep both pages short. The outcome counts were known from
the brief before the plan was written.

**Groups.** c = claude-opus-5-6, old wording. w = claude-opus-5-6, "write early" wording. g = claude-fable-5-2, old wording. All at
effort max, 128,000 output tokens a turn, Claude Code 2.1.355 (the same version in all three). Songs 922 to 941 are a blind
listening pair (c and g) and appear only inside group totals. No title is named.

**It is not one sentence.** The brief for this work spoke of one sentence. The files show that the whole "HOW TO WORK" block was rewritten,
except its last step. The main changes: "Thinking that hits the limit is lost; text you have written is kept. So do the
work in the text, not in your head."; "Think only as long as you need to choose the pocket, the hook and the form. Then start
writing"; "Do not draft the whole song in your thinking and copy it out afterwards."; and "Before you answer, check" became "Check
each pattern as you write it". The full list is in the plan. Every planned cell of each group (2,142, 1,674, 71) has its group's text.

## Results

Run twice on 2026-12-22, 18:03 to 18:08 EST. Cells, chart tables, copies and MIDI files were the same by hash both times.

**Answer.** Under the old wording 66 of 138 cells came back with a whole song, under the new wording 77 of 79. In the new
group the text began at a median of 31.5 minutes instead of 69.0. The start time does not explain all of it, but the shared
hours are thin, no title ran under both wordings, and a whole block of the prompt changed, not one sentence. So the page describes a large
difference; it does not show which words made it, or that words alone did.

### T1 Outcomes (all ended cells)

| | c | w | g |
|---|---|---|---|
| ended (lanes with an ended cell) | 138 (67) | 181 (119) | 56 (26) |
| song | 61 | 141 | 54 |
| held: whole, but the record could not join its pieces | 5 | 10 | 0 |
| token maximum | 72 | 2 | 0 |
| cut by the weekly limit | 0 | 26 | 2 |
| lost to a safety stop | 0 | 2 | 0 |
| first and last start (EST) | 12:16 - 15:13 | 14:18 - 17:07 | 12:38 - 16:48 |

The counts seen before come out again if "song" means song or held (66, 151, 54). No cell was left open and none had a
wrong text or a wrong request hash. Of the 72 token-maximum cells of c, 59 had no text at all and 13 had a cut chart. Of the 26 w cells
cut by the weekly limit, 14 already had text. First refusal by the weekly limit: 17:19:11.

### T2 Main figure (started by 16:07, at least 72 minutes before the limit)

| | c | w | g |
|---|---|---|---|
| song or held | 66/138 = 47.8% [39.3, 56.5] | 77/79 = 97.5% [91.2, 99.7] | 49/49 = 100% [92.7, 100] |
| song only | 61/138 = 44.2% [35.8, 52.9] | 71/79 = 89.9% [81.0, 95.5] | 49/49 |

The longest c run was 71.8 minutes, so 72 is enough for c and w. One g run took 81.6 minutes. With a margin of 82 minutes: c the same, w 60/61, g
47/47 (song or held). g had the old wording and a different model: the old text does not stop every model from finishing.

### T3 Can the start time explain it?

By the rule: **no**, not all of it. Song or held, by hour of start, T2 cells (the "by the hour" script counts songs only; held cells added
from the same file):

| hour | c | w |
|---|---|---|
| 12 and 13 | 38/85 | none |
| 14 | 24/48 [35, 65] | 10/10 [69, 100] |
| 15 | 4/5 [28, 99] | 54/55 |
| 16 (to 16:07) | none | 13/14 |

Shared hours 14 and 15: c 28/53 = 53% [39, 67], w 64/65 = 98% [92, 100]; songs only 24/53 and 58/65. The rule asked for 10 cells a group;
w just has them at 14, c has only 5 at 15, and at 15 the two groups do not differ clearly. *Not planned:* in the half hours in which both
started (14:00, 15:00) c has 9/19 [24, 71] and w 24/24 [86, 100]. The c share did not fall over its own hours, and output
speed was steady (c 7,249 to 7,275 tokens a minute, w 7,318 to 7,422; medians by hour). A token maximum is reached by tokens,
not by the clock. Lanes, titles and order still differ. No brief ran in both c and w. Twenty briefs ran in both c and g; they are the blind pair, so
they are not broken out.

### T4 Timing (median, quartiles in brackets)

| | c | w | g |
|---|---|---|---|
| **all T2 cells**, n | 138 | 79 | 49 |
| text begins, minutes | 69.0 (51.8, never) | 31.5 (16.9, 34.0) | 41.5 (38.8, 57.9) |
| no text at all | 59 | 1 | 0 |
| first turn full, without text | 138 (100%) | 49 (62%) | 49 (100%) |
| **finished songs**, n | 61 | 141 | 54 |
| text begins, minutes | 51.6 (49.8, 64.6) | 30.9 (16.9, 33.5) | 41.5 (38.5, 57.8) |
| text begins, share of the run | 98% (97, 98) | 93% (90, 95) | 98% (98, 98) |
| thinking before text, 1,000 tokens | 373 (360, 469) | 223 (121, 243) | 242 (222, 335) |
| text begins in turn 1 / 2 / 3 / 4 | 0 / 8 / 30 / 23 | 56 / 73 / 9 / 3 | 0 / 39 / 11 / 4 |
| minutes in all | 52.9 (50.8, 65.8) | 32.5 (19.2, 35.9) | 42.4 (39.3, 58.8) |
| output, 1,000 tokens | 386 (372, 483) | 239 (144, 265) | 250 (229, 343) |
| text in two pieces | 14 (23%) | 66 (47%) | 7 (13%) |

- "Early" is relative. Under the new wording the text still begins after 93% of the run, and 62% of the cells still spent the whole
  first turn on thinking. What changed is how much thinking comes first.
- First line that is not a comment, one-piece songs only, an estimate (rule 4): c 51.8, w 31.3, g 41.3 minutes.
- The finished-song rows leave out the c cells that never wrote, and favour quick w cells after 16:07. The T2 rows do not.
- More w songs arrive in pieces. All 15 held cells broke at a space inside a line. *Not planned:* with their pieces put end to end,
  all 15 make a MIDI file of 159 to 220 seconds and end with END OF SONG. They are not lost.

### T5 What the finished songs hold (described, not judged; titles differ)

| median (quartiles) | c, n 61 | w, n 140 | g, n 54 |
|---|---|---|---|
| bars | 78 (64, 84) | 72 (63, 80) | 76 (68, 84) |
| bars asked in the brief, all ended cells | 52 (42, 72) | 54 (44, 72) | 54 (46, 76) |
| tempo | 110 (94, 122) | 105 (87, 116) | 102 (87, 116) |
| seconds | 161 (157, 172) | 164 (159, 178) | 163 (158, 181) |
| tracks with notes | 18 (15, 21) | 18 (17, 21) | 17 (15, 21) |
| patterns | 76 (67, 95) | 93 (82, 107) | 58 (47, 69) |
| of these, copies of another pattern | 2 (1, 4) | 3 (1, 5) | 1 (0, 2) |
| notes that sound | 3,078 (2,526, 3,993) | 3,081 (2,622, 3,749) | 3,662 (2,778, 4,531) |
| notes written out | 1,163 (930, 1,347) | 1,338 (1,186, 1,518) | 718 (632, 880) |
| written out / sounding | 35% (30, 40) | 43% (37, 50) | 20% (17, 25) |
| sections | 9 (9, 11) | 8 (8, 9) | 8 (7, 9) |
| chart characters | 15,478 (13,830, 17,739) | 22,090 (20,194, 23,799) | 10,298 (9,350, 11,236) |
| comment share of the characters | 14% (12, 16) | 21% (19, 23) | 18% (16, 21) |
| sections with a pattern named "hook" | 4 (3, 5), n 58 | 4 (3, 4), n 133 | 4 (3, 4), n 49 |
| 4/4, other metres | 45, 16 | 99, 41 | 41, 13 |

Every song lasts 2:30 to 3:45 and has the metre of its brief. The header tempo equals the brief's number in 57 of 61, 128 of 140
and 54 of 54; the rest were not looked into. Fifteen songs in all name no hook pattern ("not named"); that does not mean they have no hook. The new wording asks
for more comments and a longer plan, so longer w charts are partly asked for. One of the 141 w songs makes no MIDI file (fault 2).
The count of written notes was checked on 24 real songs (8 a group, none of the blind pair): it equals the MIDI notes in all 24 when
each pattern plays once.

### T6 Safety stops

Six w cells of 181 [1.2%, 7.1%], none of 138 c cells [0, 2.6%], none of 56 g cells [0, 6.4%].

| clock | minute of the run | thinking tokens before | text before | what came after |
|---|---|---|---|---|
| 16:25 | 18.8 | 136,750 | none | 10,256 characters, then the token maximum |
| 16:27 | 2.7 | 17,650 | none | second stop 0.1 min later, cell lost |
| 16:32 | 5.0 | 32,550 | none | second stop 0.2 min later, cell lost |
| 16:36 | 1.2 | 7,850 | none | a song |
| 16:57 | 33.1 | 240,600 | none | a song |
| 17:03 | 1.5 | 10,200 | none | a song |

All six came while the model was thinking. After the first stop Claude Code carried on once by itself. For the two lost cells the service
gave its own category, `reasoning_extraction`; for the other four stops-and-continues it gave none. **No cause is shown.** All six fall between 16:25 and
17:03. By 16:25 every c cell and 61 w cells had ended without a stop, so the wording and the hour cannot be told apart. Changing a
sentence because of this is a separate, untested step that waits for the owner.

## Product faults found on the way

1. **Every failed cell is recorded under a false reason.** All 104 cells that hit the token maximum, the weekly limit or a safety stop
   have the code `cli.model_swap`, "the CLI served a model other than the pinned one". No other model was served: Claude Code
   writes its own error message with the model name `<synthetic>`, and `src/ai/provider/claude_cli_stream.cpp:130` takes that for a swap. Line 221 then
   returns before the usage-limit check further down can run. Seen in the records and read in the code (9ee2d6c4, and unchanged on main e3683f3b42).
2. **Two whole lines glued together.** If a turn ends exactly at the end of a line and the next begins with a drum line, the join
   makes one line of them: `startsStatement` in `src/ai/factory/factory_join.cpp` (keyword list) knows no drum names. One of 87 joined songs; the record says
   `resolved: true`, and `midigenesis.exe midi-export w2094-funk-001.mgchart --dialect funk --out OUT.mid` refuses it at line 127.
3. **15 whole songs are held** because their cut fell after a space (same file, `joinTurns`, deliberate rule). Putting the pieces end to end was enough here.

## Papers

`manuscript.md` and `technical-report.md` were searched for the wording, the token limit, the weekly limit, safety stops and `model_swap`. No
sentence there is contradicted. No edit is proposed.

## Not checked

- Whether the wording causes the difference: that needs the same titles, random order and the same hours.
- Which of the changed sentences matters; whether songs differ in quality (nothing was scored or heard).
- Whether all lanes used one account; why c lanes were stopped; whether the 86 other joined songs were joined rightly (they do render).
- Whether thinking is really lost at a full turn, as the new text says. The stream does not show it.
- Added after the plan: `extra.py` (rule 4 estimate), `check_written.py` (24-song check), `notplanned.py` (held songs), all in the work folder.
