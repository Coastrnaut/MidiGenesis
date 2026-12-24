# The same song ideas for two models and two effort levels: a plan

Draft for the owner, 23 December 2026 (EST), group R130. **Nothing was sent, nothing is approved, no price is agreed.** Exploratory: not a registered study, no claim for the papers.

## Answer
- **Three versions of each idea are enough:** Opus at "max", Opus at "high", Fable at "max". 20 new ideas, so 60 songs.
- **This shows only large differences.** If 10% fail in one version, about 60% must fail in the other before 20 ideas show it 8 times in 10. It cannot settle whether Opus or Fable fails more often: 10% against 6% would need several hundred ideas.
- **It is still worth doing for effort.** "Max" costs about 5.50 USD of usage value a song. If "high" costs near 0.70 and most songs come back whole, 20 ideas show that well enough to act on.
- **Wait for X3 and X4 first.** They send 76 songs with Opus at "high" from Thursday, 24 December, 16:00 EST. Then the cost and failures of "high" are known, and the guesses below can go.

## What is planned already, and what this adds

1. **RP-345** (effort as a factor) is open: no second effort level was ever fixed in advance. RP-351 and RP-408 (models, effort) were closed without a measurement of songs. This plan would belong to RP-345.
2. **X3 and X4** measure Opus 5.6 at "high" but compare no models and no effort levels (`x3-x4-start-sheet.md`).
3. **20 funk ideas did go to both Opus and Fable** at "max", with the old wording: the blind pair (`write-early-wording.md`, T3). It is closed until the owner has listened. I did not open it. Its usable songs can be counted afterwards without a new send.
4. **RP-344** asks how much one idea changes from try to try. RP-334 (plan formats) and RP-784 (hidden orders) are other questions.
5. **New here:** "high" against "max" on the same ideas, the newer wording for both models, four styles, and a measure fixed before sending.

## The protocol

**Questions.** (1) With Opus, does "high" give fewer or more usable songs than "max"? (2) At "max", does Fable give fewer or more than Opus?

| Version | Model | Effort | Further replies allowed |
|---|---|---|---|
| A | claude-opus-5-6 | max | yes |
| B | claude-opus-5-6 | high | yes |
| C | claude-fable-5-2 | max | yes |

- **Why not four.** Fable at "high" would only tell whether effort works differently in the two models. 20 ideas cannot show that. If there is room for two versions only, take A and B.
- "Max" with continuation (further replies) is always named as such, and no sentence says it is better. It is allowed in all three, so that effort is the only setting that differs between A and B. How often it is used is reported.
- **Ideas.** 20 new ones, 5 each for house, synthwave, jazz-hop and piano, never sent before and checked against the whole title list. No artist or song as a target. The ideas so far were written by Opus, which could favour Opus: let each model write half, and note the author.
- **Same for all three:** the exact text sent (the "sparse" sheet of 23 December), program, version of Claude Code, reply limit (128,000 tokens) and time limit (4 hours). One try each, no new send.
- **Order by lot.** The program draws the order of A, B and C within each idea; the number that starts the draw is written down first. The three songs of an idea follow each other directly. Four lanes run side by side, one per style. `factory interleave` takes several versions and a fixed order; I read this in the code and did not run it.
- **Before the first song:** a trial without sending must show that "high" is really passed. Older songs had "high" in their plan, but the program did not pass it.
- **No start** when the usage left would not cover all open songs. An idea is started with all three versions or not at all.

**Main measure: share of usable songs.** Usable means all of: the program alone made a MIDI file from the reply; the chart check finds no error; the fault check gives no flag. Everything else that was sent counts as **failed**: cut off by the reply, time, five-hour or weekly limit, a safety stop, pieces that do not join, held at filing, repaired by hand. Checks and limits are frozen before the first song.
- Second reading 1: without ideas in which the account's own limit cut a song. Second reading 2: songs held only for a pause that the idea asks for count as usable. If a reading changes the answer, the page says so and draws no conclusion.
- **Test:** exact McNemar test on the pairs, 2.5% for each question, and the difference with its 95% interval. A result without a clear difference is written as "not shown", never as "equal".

**Five secondary counts,** described only: (1) songs that needed a further reply or hit a limit; (2) minutes and usage value for each usable song; (3) share of bars that return; (4) notes a second; (5) tempo, metre and swing as asked. No quality score, and the CHART is not used.

## How many ideas

Start values from the first 330 songs of the big batch: not usable were 25 of 250 for Opus (10%: 20 without a released file, 3 flagged, 2 with chart errors) and 5 of 80 for Fable (6%).

| Ideas | Smallest gap that can count (all differing pairs one way) | Failures needed in the other version, against 10%, to be found 8 times in 10 | If no pair differs, the true share of differing pairs is at most |
|---|---|---|---|
| 10 | 7 songs, 70 points | 89% (87% if the same ideas are hard for both) | 31% |
| **20** | 7 songs, 35 points | 60% (52%) | 17% |
| 30 | 7 songs, 23 points | 48% (39%) | 12% |
| 40 | 7 songs, 18 points | 42% (32%) | 9% |

- **Plainly: every number we can afford shows only large differences.** For Opus against Fable, the chance to show 10% against 6% is under 1% with 20 ideas and at most 3% with 40. It would take about 200 to 800 ideas.
- Measurements per song do better. For returning bars, 20 ideas show a gap of about 10 points. In the big batch the gap was 12 to 20 points in three of four styles, so that question can probably be answered.
- 20 is the proposal: 10 show almost nothing, and 40 double the cost for a modest gain.

## Cost and time

Usage value is what the songs would cost by the price list. They run on the subscription; no API money is spent.

| Version | Per song | 20 ideas | Source |
|---|---|---|---|
| A, Opus max | 5.50 USD, 36 minutes | 110 USD | 304 songs of the big batch, mean of the four styles; 18 were cut off early, so a little too low |
| C, Fable max | 5.62 USD, 22 minutes | 112 USD | 100 songs of the big batch, same way |
| B, Opus high | **not known**: 0.73 to 5.50 USD, 5 to 36 minutes | 15 to 110 USD | Low end: 3 funk songs without a passed effort. High end: as "max". Both are guesses |
| **All** | | **237 to 332 USD** | |

- Time: 21 to 31 hours one song at a time, about 5 to 8 hours with four lanes.
- Share of the week: very roughly 7 to 14%, from 1.2 million reply tokens a point (`finish-before-limit.md`). Whether Fable uses it up at the same speed is not known.
- The start sheet gives 4 minutes and 0.64 USD for 5 songs without an effort setting. I found only 3 such records: 4.8 minutes and 0.73 USD (medians).

## Listening blind, for the owner only

This is information for the owner. It is not evidence, does not go into a paper and does not change the count above.
1. Only ideas with both songs usable. By lot 10 pairs "Opus high or max" and 10 pairs "Opus or Fable", mixed. Two more pairs hold the same song twice, as a check on guessing.
2. The program draws the order of the pairs and which song is A. Same sounds, same loudness, names like `pair-07-A`, no title, no comments from the chart.
3. The key lies outside the listening folder. Its checksum is noted before the first pair, and nobody opens it until all answers are written down.
4. For each pair: A, B or no difference, and for each song keep or not. About 2.5 hours in all, best in four sittings.
5. 8 of 10 or more for one side happens by luck about one time in nine. Read it as a hint.

## Three decisions only the owner can take

1. **Send it at all, and when?** Recommended: yes, after X3 and X4 are finished and the cost of "high" is known. Limit: 330 USD of usage value, to be lowered once that cost is known.
2. **How large?** Recommended: three versions and 20 ideas. If the week is short: A and B only, which is 125 to 220 USD.
3. **What follows from the result?** To be said before the first song. Recommended: if "high" gives at most two usable songs fewer than "max" out of 20, use "high" for first drafts and keep "max" for chosen ideas. Otherwise stay with "max". This is a working rule to save usage, not a finding. Between Opus and Fable nothing changes because of this count.

## Not checked
The program was not run. The five-hour limit was not looked at. How much two tries of one idea differ is unknown (RP-344), so a single pair says little; only the total counts. Scripts and outputs: `C:/GIT/MidiGenesis-tmp/research-r/R130/` (`costs.py`, `power.py`, `bill.py`).
