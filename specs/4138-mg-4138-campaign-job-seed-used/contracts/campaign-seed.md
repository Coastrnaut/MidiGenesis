# Contract: campaign file versions and the job seed (MG-4138)

## C-1 Version 1 (`"version": 1` or absent)

- Accepted as today. Each job that gives `seed` gets one line on standard error:
  `campaign note: job 'ID': seed S has no effect; evolutionSeed E sets this job's songs (campaign version 1)`
  and the same sentence in campaign_report.json `notes`. No note, no `notes` key.
- campaign.json, checkpoint.json, best.mid and result.json: the same bytes as today.

## C-2 Version 2

- A job with `seed` (shorthand) or `request.seed`: exit 5, standard error
  `[campaign.seed_ignored] job 'ID': campaign version 2 has no job seed; remove 'seed' (or request.seed): evolutionSeed sets this job's songs`;
  nothing is written in `--dir`.
- Without a seed: runs, resumes; campaign.json has `"version": 2` and no request `seed`.
- Any other version: `campaign.bad_version`, exit 4 (as today).

## C-3 Test cli.campaign_seed (tests/cli/campaign_seed.cmake)

| Part | Checks | Planted fault (must be rejected) |
|---|---|---|
| v1_note | version 1 job seed 5, evolutionSeed 11: exit 0, the note on stderr and in `notes` | the same report with `notes` removed and stderr without the line (today's silent field) |
| v2_refuse | version 2 shorthand `seed` and `request.seed`: exit 5, `campaign.seed_ignored`, names evolutionSeed, no campaign.json | an answer with exit 0 and a written campaign.json (today's silent field) |
| same_bytes | one job without seed as version 1 and version 2: equal best.mid; version 1 without seed has no note | — |
| v2_resume | version 2 with 2 jobs, `--max-jobs 1`, then `--resume`: both exit 0, copy has version 2 and no `"seed"` | — |
| both | a job's own `seed` beside a `request` object: version 2 refuses it as in v2_refuse; version 1 gives the note for that seed | the version 1 run with its note removed from standard error and `notes` |
| v1_resume | version 1, one job with a seed and one without, `--max-jobs 1`, then `--resume`: the resumed run gives the note again, on both channels | the resumed run with its note removed |
| rejected | a rejected job of version 2: its result.json has status `rejected` and no request `seed` | that result.json with `"seed": 1` put into its request |

How a fault is fed and what rejected means: each check is a function of the script that takes the answer of a run (exit code,
standard error, and the report text, the result text or the output folder) and gives back a reason, empty when the answer is
right. The test first calls it with the answer of the real program and stops if there is a reason. It then builds the planted
answer: a copy of the real one with the named part removed or added (v2_refuse: exit 0, no message and a folder that holds a
campaign.json), and calls the same function again. The fault is rejected when that second call gives a reason; an empty reason
stops the test with "the planted ... was accepted". No program is rebuilt for this; the faults in the code are separate patches.
