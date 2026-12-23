# Research: MG-4180

- **Decision**: keep a rejected job in `CampaignCheckpoint::completed` with `status = "rejected"`.
  **Rationale**: the resume rule (skip every listed id) then repeats nothing (FR-004) without a second list; the
  integrity hash covers the entry. **Alternatives**: a separate `rejected` array in the checkpoint (two lists to keep in
  step; rejected).
- **Decision**: `status` and `codes` are written only for a rejected job; `bestMidiSha256` is empty for it and
  `loadCheckpoint` accepts an empty sha only with status `rejected`. **Rationale**: FR-005 byte identity of every other
  checkpoint. **Alternatives**: always write status (changes every checkpoint; rejected).
- **Decision**: exit 6 (the campaign's existing code for a failed job) when any job is rejected, after the report is
  written. **Rationale**: AC-3 with a code scripts already treat as a failure. **Alternatives**: a new code 7 (no reader
  needs to tell the two apart; rejected).
- **Decision**: the "no candidate" case keeps `campaign.job_failed`. **Rationale**: an evolution with no candidate at
  all is a program fault, not a guard verdict (AC-2).
- **Decision**: test on the command line with a fixture whose second job uses preset experimental, request seed 3,
  evolution seed 11, population 6, mutation and crossover 0 and a job recurrence ceiling of 0. **Rationale**: MG-671's
  check shows that seed population has no zero-recurrence song, so the job is rejected for sure.
