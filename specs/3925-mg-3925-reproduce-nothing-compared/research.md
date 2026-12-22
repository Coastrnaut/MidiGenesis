# Research: MG-3925

- **Decision**: count compared entries as the report already does (`compared.entries`: an entry with a result on at
  least one side). **Rationale**: the number is already published, so readers see the same number that decides the
  outcome. **Alternative**: count compared values (rejected: a table-only comparison with entries skipped would still
  count values from tables that left skipped lines out).
- **Decision**: a new outcome value rather than reusing `differs`. **Rationale**: nothing differed; a reader must see
  that nothing was compared. The source finding asks only that the outcome not be `reproduced` and the exit not be 0.
- **Decision**: with `--track`, `nothing_compared` forces the non-zero exit. **Rationale**: a track with no entries has
  no failing label and would otherwise pass vacuously.
