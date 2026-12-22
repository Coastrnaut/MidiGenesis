# Research: MG-3348

- **Decision**: build alerts from the existing report, not from the screen engine. **Rationale**: every item is already
  in the report (matches with passage, sources, threshold, run_rule); one source of truth, no new measurement.
  **Alternatives**: a new field inside the screen report (rejected: changes the golden and every caller's bytes).
- **Decision**: stage is a caller-given name of 1..64 bytes without control characters. **Rationale**: the screen runs in
  several places (command, MCP tool, bundle export, studio panel); the caller knows which. **Alternatives**: a fixed enum
  (rejected: would need a contract change per caller).
- **Decision**: opt-in flag `--alerts`. **Rationale**: keeps the MG-669 golden and all existing outputs byte-identical.
- **Decision**: a match that hits on both rules gives one alert with two features. **Rationale**: one passage, one alert.
