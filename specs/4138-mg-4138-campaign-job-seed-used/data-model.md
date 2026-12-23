# Data model: MG-4138

## CampaignConfig (include/midigenesis/evolution/campaign.h)

| Field | New | Meaning |
|---|---|---|
| version | yes | 1 or 2, from the file's `version` (absent = 1) |
| seedNotes | yes | one sentence per version 1 job that gave `seed`; never written to campaign.json, so not in the config hash |

## Rules

- campaignFromJson: version other than 1 or 2 → `campaign.bad_version` (as today). Version 2 job with `seed` in the
  shorthand or in `request` → `campaign.seed_ignored`: "job 'ID': campaign version 2 has no job seed; remove 'seed' (or
  request.seed): evolutionSeed sets this job's songs". Version 1 job with `seed` → note "job 'ID': seed S has no effect;
  evolutionSeed E sets this job's songs (campaign version 1)".
- campaignToJson: writes `version` = cfg.version; for version 2 each job's `request` has no `seed` key. Version 1 output is
  the same bytes as today.
- result.json: for version 2 `request` has no `seed` key; version 1 unchanged.
- CampaignReport gains `notes` (copied from cfg.seedNotes); reportToJson writes `notes` only when not empty.
