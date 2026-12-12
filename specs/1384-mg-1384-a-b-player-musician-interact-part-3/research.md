# Research: a fair pair

- **Decision**: side A comes from the existing contextual action (offline regeneration with a seed), side B from a second job
  on the same task with the same seed, tracks and starting version and a generator with one option switched on.
  **Rationale**: both records are written by the existing job service, which stores the seed and the tracks.
  **Alternatives**: one job with two variants (the service gives each variant its own derived seed, so it would not be fair).
- **Decision**: the settings are the two options of the offline generator (fit the other tracks; also repeat the song's
  motif). **Rationale**: they exist and need no provider. **Alternatives**: two models (no repeatable seed).
- **Decision**: the origin is looked up by the candidate's content hash in the job records. **Rationale**: it works for
  candidates made earlier or elsewhere too. **Alternatives**: keep the request in memory (lost at restart).
- **Finding**: if the program stops while side B is being made and the job is continued from the generation panel, that
  panel uses the plain generator. The record of the continued candidate names the job's label, so this path must not be
  used for a fair pair; the function never continues a job and starts a new pair instead.
- **Decision**: the motif setting is compared with "fits the other tracks", not with the plain generation. **Rationale**: the
  engine's motif option needs the context option, so against the plain generation two things would differ.
