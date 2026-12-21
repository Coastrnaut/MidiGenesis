# Research: MG-3039

- **Decision**: the planned places come from `mgl::compileArrangement`, which already applies the track's section list, the
  section overrides and mutes. **Rationale**: one rule for "this part plays here". **Alternatives**: reading the track
  statements again (a second rule that could differ).
- **Decision**: a place that the plan keeps silent is listed as a planned rest. **Rationale**: the report then has parts times sections
  lines, so a missing line is always an error. **Alternatives**: leaving planned rests out (a lost line looks like a rest).
- **Decision**: a planned part is found by its name, sections by name and order. **Rationale**: the plan has no other identity for them;
  a renamed part is shown on both sides of the report. **Alternatives**: matching by role (two guitars would be swapped silently).
- **Decision**: the verification does not reuse the report's counting: it asks for each place alone. **Rationale**: a shared mistake would
  otherwise pass. **Alternatives**: making the report twice and comparing.
