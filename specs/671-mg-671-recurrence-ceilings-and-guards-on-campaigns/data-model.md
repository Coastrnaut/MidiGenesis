# Data model: MG-671

Campaign config (`midigenesis.campaign` v1) additions, written only when non-default (hash unchanged otherwise):
- `guard`: false (absent = true)
- `theme`: {`recurrenceCeiling`: number 0..1}; same `theme` object allowed on each job (overrides). Errors: `campaign.bad_theme` (validation, exit 5).
Staged config (`midigenesis.staged-campaign` v1): same `guard` and `theme` fields (`campaign.config_invalid` on a bad theme).

Guard block (`guard` in jobs/<id>/result.json; staged: in evolve.json, refine.json and result.json):
- `state`: on|off; `version`: mg.campaign_guards.v1; `melodyGuards`: mg.melody_guards.v1
- `ceiling`: number|null; `ceilingSource`: job|campaign|none; `note` (when none: "no recurrence ceiling declared")
- `selected`: {`id`, `exactRecurrence`: number|null, `recurrenceKnown`, `overCeiling`, `codes`[]} (staged finalize: id = job)
- `flagged`: [{`evaluation`, `exactRecurrence`|null, `codes`[], `action`: rejected|recorded}] (first 64)
- `flaggedTotal`
JobResult (checkpoint): `guard` (on|off, default on), `flagged` (int, default 0).
Codes: `evolve.guard.recurrence_over_ceiling`, plus MG-622 reject codes `evolve.guard.<measure>`.
