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
