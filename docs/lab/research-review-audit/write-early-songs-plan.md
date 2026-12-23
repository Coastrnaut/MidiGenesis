# Does the "write early" wording change the songs? Plan

Written 2026-12-22, about 21:30 EST, before any measure was compared between the two wordings for this page. Exploratory: no
registered entry, no quality verdict, no listening, no model call. Results: `write-early-songs.md`.

**Already seen, so not blind.** `write-early-wording.md` (table T5) showed, for 61 old and 140 new songs, the medians of bars, tempo, seconds,
tracks, patterns, notes, written share, sections, comment share, thinking tokens and minutes. Among those, patterns, written share, comments,
thinking and minutes were clearly apart. New here: notes per bar, exact repeats, change between repeated sections, bends, swells, ghosts, tempo changes.

## Songs

Opus 5.6 at effort max in `f200`: c lanes (old wording) and w lanes ("write early", two texts: the second lost one sentence after 19:07).
Every cell **started** before 20:00 EST has ended. (Choosing by end time would favour quick songs.) Two samples:
- **Main:** all c cells, and w cells started up to 16:07 or from 17:30. Between 16:07 and 17:19 the weekly limit cut runs, and quick songs were the ones that survived.
- **All finished songs**, as a check.

Songs in pieces use the joined text; held songs have their pieces put end to end. Songs that the program refuses to export are counted and
left out. MIDI: `check-1996e5c352`, one program at a time. Songs 922 to 941 are in totals only.

## Measures and the smallest difference that would matter

The limit is about half the spread of the middle half of 107 Opus 5.5 songs, which are not part of the comparison, rounded. The last three
are set by judgement. Nobody has shown that a listener would notice these amounts.

| | measure | matters from |
|---|---|---|
| 1 | seconds of music | 10 |
| 2 | bars | 8 |
| 3 | bars, as a multiple of the bars asked | 0.3 |
| 4 | sections | 1 |
| 5 | lanes that play | 2 |
| 6 | sounding notes per bar, all lanes | 5 |
| 7 | different patterns | 7 |
| 8 | notes written out, as a share of notes that sound | 3 points |
| 9 | bars of the whole band that exactly repeat an earlier bar | 4 points |
| 10 | the same for one lane at a time (bars where the lane plays) | 4 points |
| 11 | change between sections of the same name: share of lane-bars whose notes differ from the last time | 8 points |
| 12 | bends, falls and slides that sound, per minute | 4 |
| 13 | swells (controller 11) per minute | 0.5 |
| 14 | ghost notes on the snare lane, per bar (loudness 58 or less) | 0.4 |
| 15 | songs with a tempo change inside | 15 points |
| 16 | comments, share of the characters | 3 points |
| 17 | thinking tokens | 64,000 (half a turn) |
| 18 | writing tokens (output less thinking) | 3,000 |
| 19 | minutes of the run | 10 |

*Exact repeat:* same notes, places, lengths and loudness, within the few ticks and loudness steps by which the program itself loosens every note.
*Same name:* "A2" and "A", "Last Refrain" and "Refrain"; "Part 1" and "Part 2" are different names. Songs with no returning name do not count in 11.

## Comparison

- Number per group: the mean of the middle 60% of the songs (for 15 the plain share). Difference = new less old.
- Interval: 20,000 resamples of whole lanes, 99.74% wide, which adjusts for 19 measures (Bonferroni, 5% in all).
- Verdict by rule: **different, more than matters** (whole interval beyond the limit); **different, size unclear**; **different, too small to matter**;
  **no difference that matters** (whole interval inside the limit); **cannot tell**.
- Checks, same rule: adjusted for the request (metre, density, bars asked, tempo asked, front lanes; least squares); all finished songs; songs in one piece; each
  new text alone; only cells started 14:00 to 16:00.
- False alarms: 100 random splits of the w lanes into two made-up groups. At most about 5 should show any "different".

## The missing songs

About half of the old-wording cells gave no song; nearly all of the new did. The old songs are those that finished in time. So:
1. Do the requests of finished and unfinished old cells differ?
2. **Worst case:** suppose every request that finishes under the old wording also finishes under the new. Then the fair partner of the old songs is an unknown
   half of the new songs. Take the lowest half, then the highest half. If the difference keeps its sign in both, with a 95% interval for
   each, the missing songs alone cannot explain it. Otherwise: "missing songs alone could make it".
3. Does thinking go with any measure inside each group (rank correlation, described only)?

Even a difference that passes all this is not shown to come from the wording: the titles were not drawn at random and a whole block of the prompt changed.

## Tests before the run

`toytest.py`: 16 planted cases (repeats, louder repeat, changed section, bends, swells, ghosts, tempo line, names), 16 right. One fault was found and mended by them: a first bar whose
notes are pulled ahead of the beat did not count as equal to its repeats. `statstest.py`: a planted difference is found, none is found where there
is none, one that comes only from the metre vanishes after adjustment.

Work folder `C:/GIT/MidiGenesis-tmp/research-r/runs-45/`. sha256, first 16:
`measure.py` 4b09301e7b5d7695, `compare.py` 9fbcb5341dad8632, `collect.py` 167f4724323dd4c3.
