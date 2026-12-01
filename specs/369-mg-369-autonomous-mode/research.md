# Research: MG-369 Autonomous mode

Note: `docs/round3/research/mg-369-autonomous-mode.md`. Sources S683 (new) and S681 (MG-367).

## Decision 1: explicit stopping conditions checked before every request

- **Decision**: request count, elapsed time and counted cost limits, checked before each request intent; a stop is
  recorded and blocks further starts.
- **Rationale**: S683 (Anthropic, Building effective agents, 2024) says agents commonly include stopping conditions
  such as a maximum number of iterations to keep control, that autonomy brings higher cost and compounding errors, and
  recommends testing with guardrails. MidiGenesis applies explicit bounds and keeps the canonical decision (promotion)
  with the person.
- **Alternatives**: a single token budget (rejected: requests, time and money are separate risks named in
  autocreator.md section 6).

## Decision 2: count from durable journal rows

- **Decision**: counters derive from MG-340 journal attempts and its counted amounts, never from in-memory counters.
- **Rationale**: survives restart; unknown costs keep their conservative reservation (autocreator.md section 6).

## Decision 3: isolation and promotion

- **Decision**: draft only (MG-359), staging via MG-368 helpers, promotion only by the person.
- **Rationale**: S681 - automate generation and draft implementation, not the canonical selection.
