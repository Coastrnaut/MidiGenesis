# Composition campaigns (MG-129)

A campaign is a list of compose + evolve jobs that MidiGenesis runs one after another without supervision,
for example overnight. After every finished job it writes a checkpoint, so you can stop a campaign and
resume it later. Each run reports the wall time and CPU time it measured.

> **No overnight run has been performed.** The only real campaign recorded for MG-129 was short:
> 8 jobs, about 48 s of wall time in total, split into an interrupted run and a resume. Nothing here
> describes or extrapolates an overnight execution.

## Campaign file

```json
{
  "schema": "midigenesis.campaign",
  "version": 1,
  "name": "my campaign",
  "timeBudgetSeconds": 0,
  "evolution": {"population": 32, "generations": 12, "survivors": 12, "elites": 3,
                "diversityWeight": 0.3, "mutationRate": 0.8, "crossoverRate": 0.3, "stagnationLimit": 5},
  "jobs": [
    {"id": "trance-1", "preset": "progressive_trance", "seed": 2026, "evolutionSeed": 1},
    {"id": "jazz-1", "preset": "jazz", "seed": 17, "form": "a1:8,a2:8,b:8,a3:8", "evolutionSeed": 5}
  ]
}
```

- `id`: 1-64 characters from `[A-Za-z0-9._-]`, unique within the campaign. It is also the job's directory name.
- A job can give the shorthand fields `preset`, `seed`, `form`, `title` and `tempo`, or a full `request`
  object in the format of `generation_settings.json`.
- `weightProfile` (optional): the analysis weight profile used for scoring. The default is the job's preset.
- `timeBudgetSeconds`: the time limit for one session. When it is used up, no new job is started. A job
  that is already running is never cut short, and the first job of each session always runs.
- `theme` (optional, campaign or job; MG-671): `{"recurrenceCeiling": 0..1}`, the plan's upper bound on exact melodic
  recurrence. A job's `theme` overrides the campaign's. Without one there is no ceiling and the job's guard block says
  "no recurrence ceiling declared". Values outside 0..1 are refused (`campaign.bad_theme`, exit 5).
- `guard` (optional; MG-671): `false` runs the unguarded arm. It is written to the file only when false, so a
  campaign file without `theme` or `guard` keeps its configuration hash. The command line sets it with `--guard off`.
- Evolution has no time budget inside a job, so its results don't depend on machine speed.
  See `tests/fixtures/campaign_small.json` and `.autonomy/evidence/MG-129/real-campaign/campaign_input.json`.

## Run, interrupt, resume

```powershell
midigenesis campaign campaign.json --dir out\camp              # run all jobs
midigenesis campaign campaign.json --dir out\camp --max-jobs 3 # stop after 3 jobs in this session
midigenesis campaign --resume out\camp                         # finish the remaining jobs
```

You can also interrupt a campaign by killing the process. Any job that was still running is discarded,
and on resume it is re-run from its seed. Exit codes: 0 ok (finished or cleanly interrupted), 2 usage,
3 I/O or missing campaign, 4 parse error or corrupt checkpoint, 5 validation error or config mismatch,
6 generation failure.

Output directory:

| File | Contents |
|---|---|
| `campaign.json` | Canonical copy of the config. Its SHA-256 is recorded in the checkpoint. |
| `checkpoint.json` | Schema `midigenesis.campaign-checkpoint` v1: `configSha256`, the completed jobs (best MIDI SHA-256, score, generations), per-session measurements, `integritySha256` |
| `jobs/<id>/best.mid` | The job's best candidate |
| `jobs/<id>/result.json` | Request, seeds, weight profile, score per generation, lineage of the best candidate |
| `campaign_report.json` | Schema `midigenesis.campaign-report`: status, stop reason, this session, all sessions, totals, jobs, best job |

All files are written atomically (a temp file, then a rename). Resume refuses to continue in these cases:
- `campaign.json` no longer matches the checkpoint's config hash (`campaign.config_mismatch`). The same
  error applies when `runCampaign` is pointed at a directory that holds a different campaign.
- The checkpoint is truncated, edited, or has the wrong schema or version (`campaign.checkpoint_corrupt`).

## Campaign guard (MG-671)

Every candidate a job evaluates goes through one guard (`mg.campaign_guards.v1`). It measures exact recurrence: the
share of 4-note windows of the melody line, compared on exact pitch and on onset gaps snapped to a sixteenth-note
grid, that occur more than once (no transposition; durations are ignored because the humanizer varies them). A
candidate is flagged when that value is above the ceiling, or when a hard song-scope melody guard of
`mg.melody_guards.v1` fails. With the guard on (the default) a flagged candidate is rejected: it scores -1 inside the
search, so it is never selected, and nothing is repaired. A job whose best candidate is still flagged fails
(`campaign.job_failed`, "no candidate passed the guards"). With `--guard off` nothing is rejected.
`jobs/<id>/result.json` holds a `guard` block: `state`, `version`, `melodyGuards`, `ceiling`, `ceilingSource`
(`job`, `campaign` or `none`), `selected` (id, `exactRecurrence`, `overCeiling`, codes), `flagged[]` (evaluation
index, `exactRecurrence`, codes, `action` `rejected` or `recorded`; the first 64) and `flaggedTotal`. Staged
campaigns (MG-282) apply the same guard to their evolve and refine stages; a staged job whose final result is still
flagged ends `failed` with failure `guard_rejected` and is not a finalist. The bands are heuristic guards, not
judgements of musical quality.

Each job is deterministic. The best-candidate hashes of an interrupted-then-resumed campaign are the
same as those of an uninterrupted run. This is covered by `test_campaign` and was confirmed on the real
run (`determinism-check.json`).

## What is measured

- **In the engine** (`campaign_report.json`): wall seconds from a steady clock, and process CPU user and
  kernel seconds from `GetProcessTimes`. On other platforms the source is `std::clock`, which doesn't
  separate kernel time. Windows CPU times have a granularity of about 15.6 ms.
- **Externally** (`cmake/campaign.cmake`): the wall time of the whole CLI run, measured by the runner, plus the
  engine's own report (status, jobs and CPU totals) copied into the summary.

```powershell
cmake -DCONFIG=campaign.json -DDIR=build/camp -DMAX_JOBS=3 -DOUT_DIR=meas -DLABEL=phase1 -P cmake/campaign.cmake
cmake -DRESUME=ON -DDIR=build/camp -DOUT_DIR=meas -DLABEL=phase2 -P cmake/campaign.cmake
```

The runner writes `<label>-summary.json` and the CLI's stdout and stderr (`<label>-stdout.log`,
`<label>-stderr.log`), and exits with the campaign's exit code (1 if it stopped the campaign at its `TIMEOUT`, default
86400 s; 2 if it refused to start). It is a portable CMake script, so it no longer samples the process CPU percentage
or the working set once per interval and no longer reads GPU utilization through `nvidia-smi` (these need
operating-system APIs or an extra tool); the engine's CPU times in `campaign_report.json` remain. The MidiGenesis
engine runs on the CPU only, on a single thread, so a GPU reading was expected to be near zero anyway.

The recorded run below was measured with the earlier PowerShell runner, which also sampled CPU percentage, working
set and GPU readings; those columns are historical.

## Recorded short campaign (2026-11-30, Release build)

Evidence: `.autonomy/evidence/MG-129/real-campaign/`. This was 8 full-length jobs (8 presets, population 32,
up to 12 generations) on a 32-logical-processor machine with an NVIDIA RTX A6000.

| Run | Jobs | Wall s (script) | Process CPU s | CPU % of machine (sampled mean / max) | GPU util % (mean / max, device-wide) |
|---|---|---|---|---|---|
| phase 1, `--max-jobs 3` | 3 of 8 | 37.599 | 36.609 | 3.067 / 3.151 | 1.629 / 14 |
| phase 2, `--resume` | 5 (8 of 8 done) | 11.433 | 10.891 | 3.118 / 3.147 | 0 / 0 |
| uninterrupted reference | 8 of 8 | 48.936 | 47.406 | 3.073 / 3.167 | 0.13 / 6 |

One fully busy core on this machine is about 3.1 % of the machine. The best-candidate SHA-256 of all
8 jobs was identical between the interrupted+resumed run and the uninterrupted run.
