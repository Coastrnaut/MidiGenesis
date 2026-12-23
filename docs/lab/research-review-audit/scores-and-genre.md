# Do our scores only tell genres apart? (RP-785)

2026-12-23. Exploratory, no registered entry. Plan, written first: `scores-and-genre-plan.md`. Scripts and tables: `scores-and-genre/`. Nothing here says that a song or a score is good.

## Answer

**Not only, but a large part.** (ran)

- When the program writes the same request under eight genre presets, the preset explains **84%** of the variance of the composite score (95% interval 82 to 88%); the request explains 2%.
  Two presets on one request differ by 0.061 on average, two requests under one preset by 0.022. For half of the 109 metrics the preset explains 71% or more.
- In the 24 test songs, written one by one, genre explains about 66% of the variance of the same composite, but the interval runs from 27 to 91%. For the composite of E09 it is 27%, from none to 74%. With three songs
  per genre these two stay **open**.
- So a difference in score between two pieces of different genres must not be read as anything else before genre is held fixed.

## Numbers

Share = part of the variance that lies between genres. With no effect it is about 0. The raw share (between genres / all variation) is on average 0.304 with no effect, never 0.

| Set | Songs | Composite | Raw share | Share, 95% interval | Chance p | Reading by the plan |
|---|---|---|---|---|---|---|
| A | 24 songs, E09, mean of 20 seeds | fitness, 4 metrics | 0.484 | 0.275 [-0.126, 0.744] | 0.099 | open |
| B | the same 24 songs after MIDI import, E59 | weight profile, one default profile for all | 0.750 | 0.662 [0.274, 0.910] | 0.002 | open |
| C | songs the program wrote from the 24 briefs, E10 `start`, mean of 3 seeds | weight profile of the genre itself | 0.958 | 0.945 [0.836, 0.987] | 0.0002 | mostly genre, partly built in |
| D | 24 requests x 8 presets, files of E65 | weight profile, one default profile for all | - | 0.842 [0.821, 0.884] | 0.001 | mostly the preset |

| Metrics | Counted | Share, median | 0.5 or more | 0.75 or more | Pass p < 0.05 |
|---|---|---|---|---|---|
| A, all | 99 | 0.405 | 34 | 8 | 57 (shuffled labels: median 4, at most 32) |
| A, marked by E64 / not marked | 34 / 65 | 0.562 / 0.299 | 19 / 15 | 5 / 3 | 28 / 29 |
| B, all | 83 | 0.402 | 28 | 3 | 43 (shuffled labels: median 3, at most 23) |
| B, marked by E64 / not marked | 34 / 49 | 0.488 / 0.300 | 14 / 14 | 1 / 2 | 22 / 21 |
| D, all | 109 | 0.706 | 77 | 51 | 104 |
| D, marked by E64 / not marked | 33 / 76 | 0.636 / 0.778 | 18 / 59 | 12 / 39 | 32 / 72 |

- Highest in A: `longform.form_balance` 0.89, `tension.pc_dispersion` 0.89 (marked), `melody.contour_variety` 0.88 (marked), `harmony.chromaticism` 0.88 (more than half of the songs share one value; on ranks only 0.49).
  Chamber songs all have 28 bars, so form is part of the label. In only 4 of the 99 metrics is the whole interval above 0.5 (3 of 83 in B).
- About 0 in A: `arrangement.role_separation`, `tension.resolution_lag`, `form.motif_recurrence`, `song.melody_in_scale_time`.
- In D, `seam.closing_tonic`, `seam.pitch_jump`, `longform.form_balance` and `development.repetition_balance` hardly follow the preset (0.011 or less).
- On ranks: A 0.188, B 0.553, C 0.956. Without main-03 and main-15 (they share a theme with a song of their genre): A 0.236, B 0.859, C 0.973. B rises because main-15 scores far below the two other ambient songs.
- The metrics marked by E64 stay marked. Nothing here clears one.

## The comparison with genre held fixed (E59)

How often a song scores above a random-note control:

| | All pairs (as published) | Only controls of the same genre |
|---|---|---|
| 24 songs, 72 controls | 0.869 [0.672, 1.000] | 0.880 [0.671, 1.000] |

The number does not come from genre. That was fixed in advance for a set with equally many songs and controls per genre: genre can only hide a difference there. But the number is **uneven**: 1.00 in six genres,
**0.48 in rock and 0.56 in jazz** (3 songs, 9 controls each). The published interval (0.740 to 0.975) draws songs one by one; drawn by genre it is wider. The chord and arpeggio patterns beat every song in every genre, as published.

E09, 0.996 of the variance lies between briefs: 27% between genres, 72% between songs of one genre, 0.4% seeds. Inside one genre the share between songs is still 0.994. The published sentence holds.
Four of the 24 songs have a composite of three metrics; two are folk, two ambient, so part of this genre share may come from the missing metric (read, not separated).

## What went differently from the plan

- **Interval.** Drawing songs again inside each genre covers the true value in only 75 to 86% of made-up sets, not 95%. As planned, the F interval is used for A to C (94 to 95%). It assumes normal data.
- **Set C is not the 24 songs.** The plan said so by mistake. E10 `start` holds songs that the program wrote from the briefs' key, tempo, metre and form with the genre's preset.
- **Set D was added** after A to C were counted: the side count showed that E65 holds 57 different files per request, where the plan expected one. It was planned and committed before it was measured.
  The first try stopped with an error (`--composite` was missing) before any value was kept.
- The plan first expected the E59 number to fall if it came from genre. That was wrong for a balanced set and was corrected before any value was read.

## Checks

- **Made-up data** (`plants.txt`): genre number plus little noise 0.998; random -0.003 (raw 0.305, expected 0.304), 5.0% above the 5% line; song number inside the genre raw 0; half and half 0.455 (the ratio is a little low on
  average); preset plus noise 0.998 in the two-way count, request plus noise 0. Unequal groups that differ by genre only: 0.750 over all pairs, 0.500 with genre fixed.
- **Second way:** the shares of B and D from squared differences between pairs of songs: 0.662 and 0.842, the same. The whole count of A to C ran twice with the same result.
- **Newer build against E59:** build 751711186f gives the same composite for all 24 songs; one metric differs (`melody.leap_recovery`, 3 songs). In 24 of the 192 files of D the same four metrics had no value, so the weights were the same there; the other 168 were not checked.

## Limits

- Genre comes with metre, tempo, length and instruments in A and B. They cannot be told apart. In D they are fixed, but D tests the program's recipe for a genre, one seed, eight presets, no human music.
- One model wrote the 24 songs, and it knew the genre.
- Funk against industrial was not computed: those songs also differ in request, model and engine, so it would be no genre effect. X1 to X8 and RP-031 have no or almost no two briefs of one genre.
- The many metrics are related to each other. Counts of p < 0.05 are read against shuffled data, not one by one.

## Proposed changes to the papers

No sentence is wrong. Six lack this limit. Tried on copies: each old text occurs once, no line added or removed, `check_tables.py` 0 problems.

**1. metrics, `manuscript.md`**

```text
OLD: not its novelty, surprise or value.
NEW: not its novelty, surprise or value. Two pieces of different genres can differ in a score through genre alone: when the program wrote 24 requests under eight genre presets each, the preset explained 84% of the variance of the composite (one seed, exploratory; `research-review-audit/scores-and-genre.md`).
```

**2. E09, `manuscript.md`**

```text
OLD: Says where the score varies, not what it measures; three of its four metrics were gameable in earlier studies
NEW: Says where the score varies, not what it measures; about 27% of the variance lies between the eight genres of the briefs, but with three songs per genre the interval runs from none to 74% (exploratory); three of its four metrics were gameable in earlier studies
```

**3. E59, `manuscript.md`**

```text
OLD: random notes 0.869 [0.740, 0.975] | 24 songs, 72 controls per generator
NEW: random notes 0.869 [0.740, 0.975], uneven over the genres: 1.00 in six, 0.48 in rock and 0.56 in jazz (three songs each, exploratory) | 24 songs, 72 controls per generator
```

**4. metrics, `technical-report.md`**

```text
OLD: So we treat all metrics as diagnostics, not as quality measures.
NEW: So we treat all metrics as diagnostics, not as quality measures. A difference in score between pieces of different genres can come from genre alone: with 24 requests written under eight genre presets each, the preset explained 84% of the variance of the composite and the request 2% (one seed, exploratory; `research-review-audit/scores-and-genre.md`).
```

**5. E09, `technical-report.md`**

```text
OLD: in 4 of 24 briefs the score rests on three metrics, not four
NEW: in 4 of 24 briefs the score rests on three metrics, not four; about 27% of the variance lies between the eight genres (interval from none to 74%, exploratory)
```

**6. E59, `technical-report.md`**

```text
OLD: so the random-notes interval may be off | 24 songs, 72 controls per generator
NEW: so the random-notes interval may be off; the random-notes figure is 1.00 in six genres, 0.48 in rock and 0.56 in jazz (three songs each, exploratory) | 24 songs, 72 controls per generator
```

Listed only, not changed: the sentence after "Consequences fixed before the runs" (`manuscript.md`) and the narrowing after E59.

**RP-785** can be closed: share per metric and for the composites, one comparison with and without genre held fixed, a planted genre-only metric caught.

## Second reading by the research lead (2026-12-23, 08:24 EST)

- **Checked by hand:** the per-genre values of E59 fit the published figure: six times 1.00, 0.48 and 0.56 give 0.88 within genre, beside 0.869 over all pairs. The other figures were read, not repeated.
- **How to read the 84%:** the program follows a genre preset closely and a request hardly at all in this set. That is partly the purpose of a preset. It says that the composite must not be compared
  across genres; it does not say that the score is useless within one genre.
- All six pairs are applied. RP-785 is closed.
