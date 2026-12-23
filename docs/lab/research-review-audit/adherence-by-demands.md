# How much of a brief is met as the number of demands grows (RP-363)

Plan written on 2026-12-23, 07:23 EST, before any value split by number of demands was computed or seen. Exploratory: no test of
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
