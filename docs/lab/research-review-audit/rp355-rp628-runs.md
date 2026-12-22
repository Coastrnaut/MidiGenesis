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

Not run yet.
