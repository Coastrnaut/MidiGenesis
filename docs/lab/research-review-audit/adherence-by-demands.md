# How much of a brief is met as the number of demands grows (RP-363)

Plan written on 2026-12-23, 07:21 EST, before any value split by number of demands was computed or seen. Exploratory: no test of
significance and no causal wording. Script: `adherence-by-demands/count.py` (Python standard library, reads only).

## Plan

**Question.** On songs that are already recorded, which share of a brief's demands is met, for briefs with few and with more demands?

**A demand** is something the brief's text states and a fixed rule can check on the song. The rules are the recorded ones:
tempo within 0.5 BPM, metre equal, length within one bar, sections equal in number and in bars by order, key as estimated from the
notes only. A stated genre has no fixed rule. It is not a demand here, but its count is given.

**The unit is the brief.** Several songs of one brief are averaged first.

**Sets**

| Set | Songs | Briefs by number of demands | Why it is used |
|---|---|---|---|
| 1 | E65-r2, preset not named: 1 song per brief. Beside it, the mean over the 56 named presets | 8 with 3 (tempo, metre, key), 8 with 4 (length too), 8 with 5 (sections too) | the levels were laid out in advance, three briefs per genre |
| 2 | E02-r2, arm "full", 5 engine seeds per brief | the same 24 briefs | songs written by an AI session to fit these briefs, played by the engines |
| 3 | RP-031 arms A, C, D and R, stored scores of the attribute rule E63 | P001-P030: 7 with 1 (tonic), 21 with 2 (tonic, mode), 2 with 3 (metre too) | plans written by a model that read the text; R is the offline engine |

**Left out, and why.** E02's other arms (damaged on purpose or cut down). E10 and E11 (the same 24 songs as set 2, some changed
by a search). E39-r2 (repeats E02 and E10). E15-r4 (its adherence calls name no brief). E56, E57 and E58 (not estimable, no data in
the run). X2 (every demand met, and each brief has the same number). RP-031's repeats, its route songs and the supplement blocks
(the same 30 briefs again). E43 and E63 are "not_run, holdout_sealed". Arm B has no plan for any brief, so it has no songs.

**Values.** Per number of demands: briefs, mean share met with a 95% interval, and briefs with every demand met with an exact 95%
interval. The interval of the mean draws briefs with replacement, 10,000 times, seed 20261223, percentile method. It is not given
for fewer than 5 briefs, and it says nothing when all briefs have the same value. In set 3 a brief without a song counts 0 in the
main row; a second row leaves it out.

**A look at the same demands at every level.** A longer list also holds other kinds of demands. So tempo, metre and key are
also counted alone at each level of sets 1 and 2, and the tonic alone at each level of set 3.

**What else can differ.** In sets 1 and 2 the program received all five values as data at every level; the level says only what the
prose states. These sets therefore cannot show how a reader copes with more demands. In set 3 the number of demands goes with the
wording, the genre and the key, and tonic and mode are judged from one key estimate.

**Check of the count.** The script judges each demand again from the recorded asked and found values and compares its verdict
with the recorded one. A made-up brief with one demand changed so that the song cannot meet it must lose exactly that one demand.

**Known before this plan.** E65: adherence passed in 87 of 1,368 cells, in 0 of 24 without a named preset (all five targets, song
and plan both judged). RP-031: medians per arm (manuscript Section 6, Slot G). The number of demands per brief. One E65 record
(main-01, no preset) was opened to learn its form; its sections were not met.

## Result (ran on 2026-12-23, about 07:25 EST)

**In short.** The table can now be made, but no recorded set answers the question. Where the share falls with more demands (set 1),
the fall comes from the kind of demand that is added, not from the count. In set 2 the share does not fall. In set 3 the groups are
small, two of the three demands are nearly one, and only two briefs have three demands.

"All met" means: every stated demand met in every song of the brief. Intervals are 95%, by brief. Full output: `adherence-by-demands/run.txt`,
values per brief: `adherence-by-demands/per-brief.csv`.

| Set | Demands | Briefs | Mean share met (interval) | Briefs with all met (interval) | Same demands at each level |
|---|---|---|---|---|---|
| 1a. E65, default preset | 3 | 8 | 1.000 (all equal) | 8 of 8 (0.631 to 1.000) | 1.000 |
| | 4 | 8 | 0.969 (0.906 to 1.000) | 7 of 8 (0.473 to 0.997) | 0.958 |
| | 5 | 8 | 0.750 (0.675 to 0.800) | 0 of 8 (0.000 to 0.369) | 0.917 |
| 1b. E65, mean of 56 other presets | 3 | 8 | 0.875 (0.836 to 0.910) | 0 of 8 (0.000 to 0.369) | 0.875 |
| | 4 | 8 | 0.875 (0.834 to 0.912) | 0 of 8 (0.000 to 0.369) | 0.833 |
| | 5 | 8 | 0.721 (0.688 to 0.750) | 0 of 8 (0.000 to 0.369) | 0.845 |
| 2. E02, full plans | 3 | 8 | 0.917 (0.792 to 1.000) | 6 of 8 (0.349 to 0.968) | 0.917 |
| | 4 | 8 | 0.938 (0.844 to 1.000) | 6 of 8 (0.349 to 0.968) | 0.917 |
| | 5 | 8 | 0.950 (0.875 to 1.000) | 6 of 8 (0.349 to 0.968) | 0.917 |
| 3. RP-031 arm A | 1 | 7 | 0.429 (0.143 to 0.857) | 3 of 7 (0.099 to 0.816) | 0.429 |
| | 2 | 21 | 0.371 (0.181 to 0.571) | 7 of 21 (0.146 to 0.570) | 0.371 |
| | 3 | 2 | 0.500 (not given) | 1 of 2 | 0.500 |
| 3. RP-031 arm C | 1 | 7 | 0.714 (0.429 to 1.000) | 5 of 7 (0.290 to 0.963) | 0.714 |
| | 2 | 21 | 0.867 (0.714 to 1.000) | 18 of 21 (0.637 to 0.970) | 0.867 |
| | 3 | 2 | 0.667 (not given) | 1 of 2 | 0.500 |
| 3. RP-031 arm D | 1 | 7 | 0.600 (0.229 to 0.886) | 4 of 7 (0.184 to 0.901) | 0.600 |
| | 2 | 21 | 0.762 (0.571 to 0.952) | 16 of 21 (0.528 to 0.918) | 0.762 |
| | 3 | 2 | 0.167 (not given) | 0 of 2 | 0.000 |
| 3. RP-031 arm R, no model | 1 | 7 | 0.286 (0.000 to 0.571) | 2 of 7 (0.037 to 0.710) | 0.286 |
| | 2 | 21 | 0.762 (0.571 to 0.952) | 16 of 21 (0.528 to 0.918) | 0.762 |
| | 3 | 2 | 0.667 (not given) | 1 of 2 | 0.500 |

The last column counts tempo, metre and key alone in sets 1 and 2, and the tonic alone in set 3. In set 3 a brief without a song
counts 0. Briefs with a song only, for 1, 2 and 3 demands: arm A 1.000, 0.867, 1.000 (3, 9 and 1 briefs); arm C 0.833, 0.910,
0.667 (6, 20, 2); arm D 0.840, 0.941, 0.333 (5, 17, 1); arm R as in the table. With 7 or 8 briefs a group these intervals are
rough and probably too narrow.

### What the numbers do and do not show

- **Set 1: the fifth demand is the section plan, and it was met in 0 of 8 songs.** Judged on all five targets, also where the prose does
  not state them, the sections were met in 0 of 24 songs with the default preset, at every level. This look was added after the first
  run. The run's own records say why: in 24 of 24 of these songs the genre's section plan was kept, with a warning. Tempo, metre and length were met in every song that
  asked for them. The key was met in 8, 7 and 6 of 8.
- **Set 2: the added demands were always met**, so the share rises a little because the key counts for less. Two of 8 briefs
  miss the key at every level. The songs were written to fit these briefs, so this says little about a program that must read one.
- **Set 3: tonic and mode are nearly one demand.** In the 21 briefs that state both, the two had the same mean in all four arms. So
  "two demands" is close to one demand asked more exactly.
- **Set 3, arm R** met the tonic in 2 of 7 briefs that name no mode and in 16 of 21 that name one. More was met with more
  demands. This engine reads no plan, so it may be the wording that differs. Not looked into.

### What else differs between the groups

- Sets 1 and 2: genre is balanced (one brief per genre and level). Keys are not: a church mode is asked for by no brief with 3, by one
  with 4 (E dorian) and by one with 5 (A mixolydian). Both miss the key in both sets.
- Set 3: all 7 briefs with one demand name no mode; the 21 with two name major (10) or minor (11); the 2 with three name mixolydian
  and minor. The genre stands in the text of 6 of 7, 14 of 21 and 2 of 2 briefs. It is one more demand that nobody scored.

### Checks

- **Planted brief** (`--planted`, output in `planted.txt`). The tempo asked for was raised by 7 BPM in all 24 briefs, which the
  recorded songs cannot meet. In sets 1 and 2 the tempo fell from 1.000 to 0.000 at every level, all other demands kept their values,
  and 1,489 verdicts changed, one per song (1,368 cells, 120 songs of set 2 and the extra song of main-01). In set 3 the metre (or the tonic where no metre is stated) was made impossible: that
  demand fell to 0.000 in every arm and the others kept their values.
- **Verdicts judged again.** Where the recorded verdict is about the brief, ours agrees in 5,531 of 5,531 (sets 1 and 2) and 645 of 645
  (set 3). For 424 more the plan had already left the brief, so no recorded verdict exists; those rest on our rule alone.
- **Known totals.** Briefs with a song in set 3 are 13, 28, 23 and 30, as in the manuscript.

### Changes from the plan

- The plan called set 1a "preset not named". The recorded cells name the default preset, synthwave; only main-01 has one extra song without a
  preset. That extra song is left out.
- The row with all five targets was added after the first run.

### Papers and item

- No pair. Neither paper nor `experiments.md` says that adherence by number of demands was measured or not measured (searched for "number of
  constraints", "constraint load", "more constraints", "number of demands"). The hypothesis at manuscript line 1588 stays untested.
- Line for RP-363: "closed: declared form measured in RP-215 (145 of 145 sections); share met by number of demands tabled
  (adherence-by-demands.md); whether more demands lower it is not measured, because no recorded reader met the same briefs with few and with many."
- What would answer it: a model reads the 24 main briefs, whose levels are laid out in advance. That needs a provider and an owner's yes.

Ran: `count.py`, twice in full. Read: sidecars, recorded adherence reports, stored scores, `xc13_adherence.py`. Not opened: prompts, replies,
request logs, songs, E43, E63.

## Second reading by the research lead (2026-12-23, 07:30 EST)

- The table and the checks were read, not recounted.
- **RP-363 stays open.** The closing line above leaves out one part of its acceptance: how many ideas stated in a plan are realised in the MIDI. No other open item asks this.
