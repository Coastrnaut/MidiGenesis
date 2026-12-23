# Does the "write early" wording change the songs? Results

**Read this first.** Exploratory: no registered entry, no quality verdict, nothing was listened to, no model or paid call. The titles differ between the two wordings and were not
drawn at random, the lanes ran at different hours, and a whole block of the prompt changed. **A difference here is a description, not a shown effect of the wording.**
Rules, limits and the list of numbers already seen: `write-early-songs-plan.md`, committed before the comparison (2691be1bb2).

**Songs.** Opus 5.6 at effort max. Old wording: 66 songs from 138 tries. New wording: 187 songs from 191 tries that the clock did not cut short (one more finished but makes no
MIDI file). Check with all finished new songs: 261. Songs 922 to 941 count in totals and are not named.

## Answer

1. **The size and shape of the songs: no difference that matters was found** in length, bars, bends, slides and falls, and snare ghosts.
2. **The new songs are written out more.** They have more patterns (95 against 79), more of the sounding notes stand in the text (43% against 36%), and one lane repeats
   its own earlier bars a little less often (52% against 57%).
3. **More text, less thinking, less time:** comments 20% against 14% of the characters, 15,500 against 11,600 writing tokens, 226,000 against 396,000 thinking tokens, 33 against 56 minutes.
4. **Only point 3 survives the worst case for the missing old songs.** Point 2 holds against differences in the requests, but half of the old tries gave no song, and that alone could
   in the worst case make it.
5. Whether less thinking makes a song better or worse cannot be said from this.

## Table

Middle mean = mean of the middle 60% of the songs. Interval 99.74% wide (adjusts for 19 measures, resampled by lane). "Matters from" was fixed before.

| measure | old | new | difference [interval] | matters from | verdict | same verdict after adjusting for the request? |
|---|---|---|---|---|---|---|
| seconds | 164 | 165 | 0.6 [-6.6, 6.5] | 10 | no difference that matters | yes |
| bars | 74.8 | 74.8 | -0.1 [-5.7, 6.8] | 8 | no difference that matters | yes |
| bars, times those asked | 1.25 | 1.34 | 0.09 [-0.14, 0.29] | 0.3 | no difference that matters | yes |
| sections | 9.4 | 8.7 | -0.7 [-1.7, 0.03] | 1 | cannot tell | yes |
| lanes that play | 18.4 | 18.9 | 0.6 [-1.5, 2.3] | 2 | cannot tell | no difference that matters |
| notes per bar | 44.6 | 43.3 | -1.2 [-6.9, 4.8] | 5 | cannot tell | no difference that matters |
| **patterns** | 79 | 95 | 15.6 [5.7, 23.9] | 7 | different, size unclear | different, more than matters |
| **notes written out / sounding** | 36% | 43% | 7 points [3.5, 10.5] | 3 | different, more than matters | yes |
| whole-band bars that repeat exactly | 1.6% | 1.0% | -0.6 [-1.8, 0.4] | 4 | no difference that matters (note 1) | yes |
| **one lane's bars that repeat exactly** | 57% | 52% | -4.5 [-7.4, -1.4] | 4 | different, size unclear | yes |
| change between sections of one name | 62% | 66% | 4 [-2, 11] | 8 | cannot tell | yes |
| bends, slides, falls a minute | 9.7 | 10.5 | 0.8 [-2.0, 3.1] | 4 | no difference that matters | yes |
| swells a minute | 1.0 | 1.7 | 0.7 [0.05, 1.3] | 0.5 | different, size unclear (note 2) | yes |
| snare ghosts a bar | 2.1 | 2.1 | 0.0 [-0.3, 0.3] | 0.4 | no difference that matters | yes |
| songs with a tempo change inside | 21 of 66 | 36 of 187 | -13 points [-34, 7] | 15 | cannot tell | yes |
| **comments, share of characters** | 14% | 20% | 6 [4.7, 7.7] | 3 | different, more than matters | yes |
| **thinking tokens, 1,000** | 396 | 226 | -170 [-210, -130] | 64 | different, more than matters | yes |
| **writing tokens, 1,000** | 11.6 | 15.5 | 3.9 [2.8, 4.9] | 3 | different, size unclear | different, more than matters |
| **minutes** | 56 | 33 | -23 [-28, -17] | 10 | different, more than matters | yes |

- **Note 1.** Bars of the whole band almost never repeat exactly in either group (111 of the 253 songs have none), so this measure had little room to differ. The Opus 5.5 songs used to set the limits had 9%.
- **Note 2.** Weak: the verdict becomes "cannot tell" with all finished songs, and with either new text alone. A song has about three to five swells. Do not build on it.
- Sections: with all 261 finished new songs the verdict becomes "different, size unclear" (-0.9, about one section fewer).
- Section change can be measured only in songs where a name returns (53 old, 141 new).
- More patterns does not mean larger ones: the middle song has 14 written notes a pattern in both groups, and 3.5% of the patterns are copies of another in both.
- Songs in pieces: with one-piece songs only (47 and 97), patterns, written share, comments, writing, thinking and minutes keep a difference of the same direction. The lane-repeat
  difference stays the same way (-3.7 points) but becomes "cannot tell".
- The two new texts (77 and 110 songs) give the same picture as each other against the old songs.
- Same hours only (14:00 to 16:00, 28 and 64 songs): written share, comments, writing, thinking and minutes stay different; patterns (+12) and lane repeats (-3.7) become "cannot tell".

## The missing old songs

72 of the 138 old tries hit the token limit and gave no song. The old songs are the ones that got done in time.

- **Do the missing requests look different?** Not clearly. In metre, density, bars asked, tempo asked and number of front lanes, finished and unfinished tries differ by at most 1.5 standard errors.
  Odd metres are 14% of the finished and 24% of the unfinished. The old and new requests are alike as well (at most 0.7). This says nothing about what is not in that list.
- **Worst case.** If the fair partners of the old songs are an unknown half (49%) of the new songs, the difference lies between these ends:

| measure | lowest half | highest half | can missing songs alone make it? |
|---|---|---|---|
| comments | +3.6 points | +9.0 points | no |
| thinking tokens | -229,000 | -127,000 | no |
| writing tokens | +2,100 | +5,800 | no |
| minutes | -31 | -16 | no |
| patterns | +3 | +29 | yes, just (outer 95% limit: -3) |
| notes written out | +1 point | +14 points | yes, just (outer 95% limit: -1) |
| one lane's repeats | -10 points | +1 point | yes |
| all others | | | yes |

The ends are extreme: they need the missing songs to be exactly those with the most (or the fewest) patterns. The method also assumes that a request which finishes under the old wording would finish under the new one.
**It cuts both ways:** "no difference that matters" is true of the songs that exist. With the worst case it cannot be promised for the requests that never came back.

## Does thinking go with what is in the song?

Inside each group, hardly. Of 32 rank correlations (16 measures, two groups) the largest is 0.28 (more thinking, more lanes, old songs only); in the new songs none is above 0.21 either way. Five of the 32 pass the usual line for chance, where one or two would by luck. Patterns, written share and lane
repeats show no clear link with thinking in the new songs. So nothing here suggests that a song that was thought about for longer is built differently. The order "Work one pattern at a time: decide it, write it" and the request for more comments are
closer explanations of points 2 and 3, but this was not tested.

## What cannot be said

- That the wording causes any of it. That needs the same titles under both wordings, in random order, in the same hours.
- That more patterns or fewer repeats are better or worse, or that anybody hears it. The limits are half the usual spread between songs, not hearing thresholds.
- Anything about the 72 songs that were never written.

## How far the numbers can be trusted

- 16 of 16 planted cases and all planted differences come out right (`toytest.py`, `statstest.py`).
- False alarms: 100 random splits of the new songs into two made-up groups gave a false "different" in 7; about 5 were expected.
- Another SEED in 16 songs (it moves every note a little): lane repeats move by at most 1.1 points, whole-band repeats by 2.5, all others by less than a tenth of their limit. These are errors of single songs.
- Texts and MIDI files were made twice: 328 texts, 327 MIDI files and all measures the same. The comparison itself was run once in full; it uses a fixed random start.
- Medians of patterns, written share, comments and minutes agree with `write-early-wording.md` (T5), which had 61 and 140 songs of the same groups. So those are not a second, independent finding.

## Not checked

- One song makes no MIDI file (347, line 252: `PAT hatP HAT`; the lane is HATS). It was already listed in `songs-vs-request.md`.
- Harmony, melody, and whether the changes in returning sections are the ones the plan lines promise.
- Whether the joined songs were joined rightly; new songs started after 20:00.
- The papers were not searched again; `write-early-wording.md` found no sentence there about this wording.

Work folder `C:/GIT/MidiGenesis-tmp/research-r/runs-45/`: `python -I collect.py run1 100`, then `python -I compare.py run1` (about two minutes; output `res1.txt`).
