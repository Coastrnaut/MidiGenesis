# Do our scores only tell genres apart? Plan (RP-785)

Written 2026-12-23, 08:10 EST, before any score was compared between genres. Results go to `scores-and-genre.md`. Exploratory: no registered entry, no quality
judgement, no claim about listeners. Nothing is generated, listened to or sent. Only recorded values are read.

## Question

How much of the difference between two songs in a score is explained by their genre alone?

## Songs and labels

The 24 songs of `tests/fixtures/r6/main/songs`: 8 genres with 3 songs each. The label is the field `hints.genre` in each song's target file, written with the brief before
the songs were measured: pop 01-03, rock 04-06, jazz 07-09, folk 10-12, ambient 13-15, house 16-18, hip-hop 19-21, chamber 22-24.

"Genre" here means everything that comes with the label: all three jazz songs are in 3/4, all house songs are at 120 to 127 BPM, all chamber songs have 28 bars. Metre, tempo, length and
instruments cannot be told apart from genre with these songs. All 24 were written by one model in one session, and the writer knew the genre.

**Left out, and why.**
- Funk and industrial runs: they also differ in request, model and engine. Genre and origin cannot be told apart there, so a difference would be no genre effect. Not computed.
- X1 to X7: every brief has another genre, so there are no two songs of one genre; 190 of the 240 were scored under one default profile.
- X8 and RP-031: 30 prompts with 28 genres; genre and prompt are the same thing there.
- E65 (24 songs, 57 presets): only a side count, how many different files each song gives over the presets. If one, the genre name asked for changed no note.
- Lakh, GigaMIDI, Groove: outside this task.

## Values, all already recorded

| Set | From | What |
|---|---|---|
| A | E09-r2 | 124 metrics and the four-metric fitness composite, 24 songs, 20 seeds. Per song the mean over the seeds. |
| B | E59-r2 | 124 metrics and the weight-profile composite of the same songs after MIDI import, one seed, all scored with the one default profile. |
| C | E10-r2, arm `start` | The weight-profile composite under each genre's own profile, 3 seeds. Here the genre also picks the weights, so part of any share is built in. |

A metric counts when it has a value in all 24 songs and is not the same in all of them. The others are listed. A metric where more than half of the songs share one value is flagged.

## Measure

- **Raw share** = variation between genre means / all variation (one-way analysis of variance, 8 groups of 3). It is never 0: with no effect it is on average 7/23 = **0.304**.
- **Adjusted share** = (MSB - MSW) / (MSB + 2 MSW), the share of the variance between songs that lies between genres. With no effect it is about 0 and can be negative (lowest -0.5). This is the main number.
- **Interval, 95%:** songs drawn again inside each genre. With 3 songs per genre that draw makes the spread inside a genre too small (by 2/3 on average), so it is scaled by 3/2. Its coverage is tested on
  made-up normal data at true shares 0, 0.3, 0.6 and 0.9. If it is not between 90% and 98% at all four, the exact interval from the F distribution is the main one, and the page says so.
- **Chance:** the labels are shuffled 5,000 times, all metrics together. Reported: per metric p, and how many metrics pass p < 0.05 against how many pass in shuffled data.
- **Repeats:** ranks in place of values; and without main-03 and main-15, because main-02/03 and main-13/15 share a theme inside one genre, which raises the share.

## The one comparison with genre held fixed

E59, the weight-profile composite: songs against the random-note controls (72). As published, every song is compared with every control (0.869). With genre fixed, a song is compared only with the
controls made for songs of its own genre (9 per song). Every genre has the same number of songs and of controls, so genre cannot create a
difference here; it can only hide one or make it uneven between genres. The second number can therefore be higher or lower. Interval: genres drawn again as blocks, and songs drawn again inside genres.
The chord and arpeggio controls beat every song in every pair, so nothing can change there; they are not counted as a result.

Beside it, set A: the published share of variance between briefs (0.996) split into genre, song within genre, and seed.

## Reading, fixed now

- Adjusted share of a composite 0.75 or more with an interval above 0.5: "mostly genre". Interval below 0.5: "mostly not genre". Otherwise: open, 24 songs do not decide it.
- A high share does not say that a metric is wrong. It says that a difference between two songs of different genres must not be read as anything else.
- Metrics marked by E64 stay marked. They are counted apart, never cleared.

## Plants, run before the real values

1. Genre number plus little noise: near 1. 2. Random: no higher than chance (5% of 1,000 pass p < 0.05). 3. Song number inside the genre, the same in all genres: raw share 0.
4. Half and half: near 0.5 on average. 5. For the comparison: (a) controls that differ
from songs only because one group has more songs of a high-scoring genre must give more than 0.5 over all pairs and 0.5 with genre fixed; (b) a true small difference under large genre steps must be larger with genre fixed.

## Seen before this plan

Labels, briefs' first lines, field names of the records, the published numbers above, the profile name in one E59 record, and one composite of X1 (not used here). No metric value of the 24 songs.
Script: `scores-and-genre/share.py`.

Corrected at 08:20 EST, still before any value was read: the first version said that the second number would fall if the first came from genre alone. In a balanced set it cannot. The clock time in line 3 was also wrong (08:15 for 08:10).

## Addition, 08:18 EST, after sets A to C were counted and before any value of this set was compared

The side count for E65 came out differently from what was expected: each request gave a different file for each of the 57 presets. So E65 holds the cleaner design that the 24 songs lack. The program wrote
the same request (key, tempo, metre, length, seed) under every preset. Only the program's own genre recipe changes. No metric was recorded there, so set D is measured:

- **Set D:** 24 requests x 8 presets = 192 files, read by `studio analyze` (build 751711186f), one at a time. The presets are those that E10 fixed for the eight labels: pop, rock, jazz, singer_songwriter, ambient, house,
  boom_bap, classical. The files carry no preset name, so all are scored under the one default profile.
- **Measure:** two-way analysis of variance, preset x request. Share of the preset = its variance part / (preset + request + rest). About 0 with no effect; parts below 0 count as 0. Interval: requests drawn again, 2,000 times;
  the 8 presets are a fixed set. Chance: presets shuffled inside each request, 1,000 times.
- **Limit:** this is the program's recipe for a genre, not the genre. A preset picks the engines. All files come from one seed.
- **Plants:** a value that is the preset number plus little noise: near 1; the request number plus little noise: near 0; noise: near 0.
- One file (`main-01-jazz`) was analysed to time the call; its values were not looked at.
- The reading rules above hold for the composite of set D as well.
