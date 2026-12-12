# Research: Bar-copy and looping findings for leads

- **What exists**: `melody.figure_repetition` and `melody.ngram_repetition` count interval figures; MG-671 compares leads
  with a reference; nothing counts copied bars. A figure repeated at a new pitch is development, not a loop, which is why
  AC-1 names the interval reading as the failure.
- **Decision**: bar content = start in bar, duration, pitch. **Alternative**: onset and pitch only, rejected because a note
  held twice as long is heard as a change.
- **Decision**: finding from three consecutive copies. **Alternatives**: any copy (fails AC-2), a share threshold (a long
  song with one stuck passage would pass). The value is one named constant and not calibrated.
- **Decision**: report block in `studio analyze --all --json`. **Alternatives**: the critic's report (its bytes are compared
  by existing records), a new registered metric (not asked; would enlarge the registry), default `analyze` (fixed output).
- **Decision**: use `Finding` from the MG-1054 record, severity advisory, status violated, evidence notes.
