# Data model: MG-4180

- **JobResult** gains `status` ("done" default, or "rejected") and `codes` (guard codes of the selected candidate, in the
  guard's order). JSON: `status` and `codes` only when rejected; `bestMidiSha256` "" and `bestScore` 0 then.
- **CampaignReport** gains `jobsRejected` (count) and `rejected` (id and codes, in job order); `jobsCompleted` counts done
  jobs only; `bestJob` is chosen among done jobs. JSON: both new fields only when a job is rejected.
- **jobs/<id>/result.json** of a rejected job: schema `midigenesis.campaign-job`, id, status `rejected`, codes, flagged,
  the guard block, request, evolutionSeed, weightProfile; no best.mid beside it.
- State: a job is pending, then done or rejected; both are final for the campaign (a resume skips them).
