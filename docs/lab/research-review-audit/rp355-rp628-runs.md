# Two offline runs: plan against seed (RP-355), and versions of a lead part (RP-628)

Written 2026-12-22 13:48 EST, before the first result. The protocols are R1 in `rp-loop-q.md` and P-M3 in `rp-loop-m.md`.
No model or network call. No listening: nothing here says how the music sounds.

**Programs.** Research copies of `midigenesis.exe` (sha256 `0f8e3df438520f92...`) and `midigenesis_ws.exe` (`33bab5a161840a32...`),
source commit `d68d11025a`. One program at a time, in batches of about one minute, each after a check that no quiet window is set.
A failed program start or a timeout is tried once more and logged.

**Files.** Working folder `C:/GIT/MidiGenesis-tmp/research-r/runs-1/`: copies of the inputs, `inputs.sha256` (one hash per input,
sha256 of the list `914a4672a3837d05...`), `run.py` (`0dfa64eba491d596...`), `analyse.py` (`754ea73dc71c0f05...`) and `calls.jsonl` (every call and its exit code).

## R1. Does the plan or the seed decide more?

- **Input.** 23 briefs, P002-P012 and P015-P026, with two Claude plans each (46 plans) from the rerun of 2026-12-08. All 46 copies
  match the hashes in that run's manifest. These are rerun plans, not the lost X8 plans.
- **Commands.** `midigenesis mgl compile PLAN --seed N --out FILE.mid` for seeds 1 to 10 (460 files), then
  `midigenesis_ws studio metrics batch --list LIST --all --out TABLE --jobs 4`, 20 files per list.
- **Measure.** Metrics that are empty in any file or constant are dropped; the rest are divided by their standard deviation over all
  files. Distance is the mean absolute difference. *Between*: the two plans of a brief at the same seed (10 pairs per brief).
  *Within*: two seeds of one plan (90 pairs per brief). The ratio is the median of all between distances divided by the median of
  all within distances. The interval comes from 2,000 resamples of whole briefs, random seed 20261222.
- **Controls.** (1) Each plan is compiled and measured twice at seed 1: files and metrics must be equal, so the distance is 0.
  (2) The 20 files of each brief are dealt at random to the two plan labels and ten seed places: the interval must contain 1.
  If either fails, the run stops there.
- **Pass rule.** "The plan decides more than the seed" only if the whole interval is above 1; the reverse if it is below 1;
  otherwise "not shown". A brief with a plan that does not compile is listed and left out. Under 15 briefs, no ratio.

## P-M3. Do the versions of a lead part differ?

- **Input.** The songs `main-05` to `main-24`, read with `midigenesis_ws import FILE --into DIR --format mgl --seed 1`. The lead part
  is the first track with the lead role.
- **Command.** `midigenesis_ws studio part alternatives --track ID --start-bar 0 --end-bar 4 --n 5 --seed 20261203 --base-revision ID --json`
  on a copy, then `studio snapshot --revision ID --out FILE.json` for each version.
- **Measure, per version.** Share of the old notes kept (same onset and pitch), of the old onsets kept and of the old pitch classes
  kept. Two versions are identical if all onsets, lengths, pitches and velocities in the bars are equal.
- **Controls.** (1) The same request on two fresh copies of `main-01`, a song outside the set, gives the same notes. (2) A song against
  itself keeps everything and counts as identical; a planted note change in another part, or after the bars, is found.
- **Pass rule.** No two identical versions in at least 18 of 20 songs, and no note changed outside the bars.

## Changes to the protocols, made before any result

1. **No `--context` arm.** This build refuses the option; it came later (MG-3852). Only the plain arm runs, so the run compares versions of
   one kind. It cannot compare kinds of variant.
2. **The dry run returns counts, not notes.** As the protocol allows, the command runs on a copy without `--dry-run`.
3. **The program itself leaves out identical versions** and tries up to 20 seeds to find five. "No two identical" is therefore met by
   design. A song passes here only if five versions come back and none are identical. A refused song does not pass. Both counts are given.
4. **Most leads are silent in the first four bars,** so nothing can be "kept" there. The protocol's bars stay the main result. An added
   count without a pass rule uses the four bars from the bar in which the lead first plays.
5. **R1 asks for a row per preset; the briefs name none.** Their genre hint is used. It differs for all 23, so the table has one row per brief.
6. **Added check for R1.** The ratio is also given on only those metrics that the seed can change in at least one plan. The verdict uses
   all kept metrics.

## Results

Run on 2026-12-22, 13:49 to 13:57 EST. 917 program calls, all with exit code 0; none was repeated. Nothing was left out and the scripts were not
changed after the first result. No quiet window was set.

### R1: the plan decides more than the seed

Controls: all 46 plans gave equal files and equal metrics twice. With the labels shuffled the ratio was 0.68, interval 0.41 to 1.22, which
contains 1. This second control is weak: its interval is wide, because shuffled pairs fall in two groups, near and far, and the median can
land in either.

All 46 plans compiled. Of 133 metrics, 96 were kept, 32 were empty in at least one file and 5 were constant.

| | Between plans | Between seeds | Ratio | 95% interval |
|---|---|---|---|---|
| All 96 metrics (the verdict) | 0.514 | 0.083 | 6.17 | 5.25 to 7.34 |
| Only the 94 metrics that the seed can change (added check) | 0.520 | 0.085 | 6.10 | 5.17 to 7.30 |

The whole interval is above 1, so the pass rule gives: **the plan decides more than the seed**, on these metrics. The ratio is above 1 in
all 23 briefs, from 2.35 to 28.76.

| Genre hint | Brief | Between plans | Between seeds | Ratio |
|---|---|---|---|---|
| ambient | P022 | 0.5772 | 0.1383 | 4.17 |
| baroque | P019 | 0.5270 | 0.0183 | 28.76 |
| celtic | P021 | 0.4826 | 0.0748 | 6.45 |
| chiptune | P016 | 0.3422 | 0.0676 | 5.07 |
| chorale | P010 | 0.5116 | 0.0735 | 6.96 |
| cinematic | P003 | 0.6636 | 0.0655 | 10.13 |
| electronic | P012 | 0.3186 | 0.1358 | 2.35 |
| folk | P009 | 0.4818 | 0.0836 | 5.76 |
| funk | P008 | 0.8838 | 0.1209 | 7.31 |
| gospel | P024 | 0.2177 | 0.0837 | 2.60 |
| hiphop | P020 | 0.5305 | 0.1153 | 4.60 |
| house | P005 | 0.5779 | 0.1005 | 5.75 |
| indie | P015 | 0.4935 | 0.1103 | 4.47 |
| jazz | P004 | 0.6135 | 0.1278 | 4.80 |
| lullaby | P006 | 0.4442 | 0.0833 | 5.33 |
| minimal | P011 | 0.7761 | 0.0458 | 16.96 |
| pastoral | P026 | 0.4721 | 0.1029 | 4.59 |
| pop | P002 | 0.3324 | 0.0812 | 4.09 |
| reggae | P018 | 0.6094 | 0.0761 | 8.01 |
| rock | P007 | 0.4812 | 0.0951 | 5.06 |
| swing | P017 | 0.7125 | 0.0848 | 8.40 |
| synthwave | P025 | 0.2210 | 0.0768 | 2.88 |
| tango | P023 | 0.8239 | 0.0583 | 14.14 |

What this does not show:
- Which song is better, or how large the difference is to a listener.
- What the original X8 plans would give. These are rerun plans from one model, two per brief.
- Anything about chords or form. Most of the 32 empty metrics are of that kind; the MIDI files give them no value.
- A result for other kinds of plan. 45 of the 46 plans write their tunes out as themes, which leaves the seed less to decide.

### P-M3: the pass rule is met, but it is an easy one

Controls passed: the same request twice gave the same five versions; planted changes in another part and after the bars were found; a song against
itself kept everything and counted as identical.

- **Pass rule:** 20 of 20 songs gave five versions with none identical (95% interval 0.84 to 1.00), always from the first five seeds. No note
  outside the bars changed in any of the 100 versions. **Met.**
- **What is kept in bars 1-4:** only 7 songs have lead notes there. Median of the song medians: 0.17 of the notes (0.08 to 0.28), 0.83 of the
  onsets (0.75 to 0.86) and all of the pitch classes (0.75 to 1.00). In the other 13 songs the lead was silent there and the command wrote a
  new line.
- **Added count, the four bars where the lead first plays, 20 songs:** 0.28 of the notes (0.13 to 0.37), 0.83 of the onsets (0.81 to 0.88), all
  of the pitch classes (1.00 to 1.00). Again five different versions in 20 of 20 and no change outside.

Each share is the median of five versions, with the lowest and highest in brackets.

| Song | Lead part | Bars | Old notes | Notes kept | Onsets kept | Pitch classes kept |
|---|---|---|---|---|---|---|
| main-05 | RIFF_GTR | 1-4 | 26 | 0.08 (0.04-0.12) | 0.77 (0.77-0.85) | 1.00 (1.00-1.00) |
| main-06 | LEAD | 13-16 | 14 | 0.07 (0.00-0.07) | 0.79 (0.64-1.00) | 1.00 (1.00-1.00) |
| main-07 | HORN | 5-8 | 8 | 0.00 (0.00-0.00) | 0.88 (0.50-1.00) | 1.00 (0.83-1.00) |
| main-08 | LEAD | 5-8 | 8 | 0.38 (0.12-0.38) | 0.88 (0.38-1.00) | 1.00 (0.80-1.00) |
| main-09 | LEAD | 5-8 | 9 | 0.33 (0.22-0.44) | 0.89 (0.56-1.00) | 1.00 (0.86-1.00) |
| main-10 | FIDDLE | 3-6 | 14 | 0.29 (0.21-0.36) | 0.79 (0.79-0.93) | 1.00 (0.75-1.00) |
| main-11 | PIPE | 1-4 | 18 | 0.28 (0.22-0.28) | 0.83 (0.56-0.94) | 1.00 (1.00-1.00) |
| main-12 | VOICE | 1-4 | 14 | 0.36 (0.29-0.43) | 0.86 (0.79-0.93) | 1.00 (1.00-1.00) |
| main-13 | BELL | 9-12 | 3 | 0.67 (0.67-0.67) | 1.00 (1.00-1.00) | 1.00 (1.00-1.00) |
| main-14 | HIGH | 9-12 | 3 | 0.33 (0.33-0.33) | 1.00 (0.67-1.00) | 1.00 (1.00-1.00) |
| main-15 | MELODY | 17-20 | 6 | 0.50 (0.50-0.67) | 0.83 (0.67-1.00) | 1.00 (1.00-1.00) |
| main-16 | LEAD | 17-20 | 20 | 0.10 (0.05-0.10) | 0.80 (0.70-0.90) | 1.00 (1.00-1.00) |
| main-17 | LEAD | 33-36 | 8 | 0.38 (0.25-0.50) | 1.00 (0.62-1.00) | 0.75 (0.75-0.75) |
| main-18 | LEAD | 33-36 | 32 | 0.06 (0.03-0.12) | 0.81 (0.72-0.94) | 1.00 (0.80-1.00) |
| main-19 | LEAD | 9-12 | 20 | 0.15 (0.15-0.30) | 0.75 (0.65-0.95) | 1.00 (1.00-1.00) |
| main-20 | LEAD | 21-24 | 27 | 0.48 (0.41-0.52) | 0.81 (0.70-0.85) | 1.00 (0.83-1.00) |
| main-21 | LEAD | 9-12 | 12 | 0.50 (0.42-0.58) | 0.83 (0.75-1.00) | 0.80 (0.80-0.80) |
| main-22 | VIOLIN | 1-4 | 20 | 0.20 (0.15-0.30) | 0.75 (0.70-0.85) | 1.00 (1.00-1.00) |
| main-23 | LEAD | 1-4 | 10 | 0.00 (0.00-0.10) | 0.90 (0.70-1.00) | 1.00 (1.00-1.00) |
| main-24 | VIOLIN | 1-4 | 12 | 0.17 (0.17-0.25) | 0.83 (0.67-0.83) | 0.75 (0.75-0.75) |

For six of the seven songs with lead notes in bars 1-4 this is also the main result. The seventh, `main-10`, has 7 old notes there: 0.14, 0.71 and 0.75 kept.

What this does not show:
- **Whether the kinds of variant differ, the question of RP-628.** Only one kind could be run. It needs a build with `--context`.
- That the versions follow the song's tune. 19 of 20 lead parts are written themes with no recorded engine, so the program used its default,
  `contour_arch`. The theme is replaced, not varied.
- That the rhythm is kept on purpose. Seen after the run: in the added count the versions have more notes than the old bars in 17 of 20 songs, about
  twice as many at the median. A denser line meets more of the old onsets by chance.
- How the versions sound.

Record: `inputs.sha256`, `run.py` and `analyse.py` are unchanged from the hashes above; `calls.jsonl` is `de83e172117ccf50...`.
