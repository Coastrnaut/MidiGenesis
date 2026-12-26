# Research: MG-4009

Read in this version (420db9ac30); nothing was run.

- **Decision**: a field on the source, not a conversion in the MCP tool. **Rationale**: ticks in the report stay those that the caller
  gave, and no rounding is added. **Alternative**: convert to 480 on entry; the reported ticks would no longer be the caller's.
- **Decision**: limits 1 to 32767. **Rationale**: the song format has the same (src/core/score.cpp:302, src/core/time.cpp:28).
- **Decision**: the check stands in the core, not only in the input form of the tool. **Rationale**: every route gets the same refusal with
  the label; the form alone can't name the reference.
- `studio screen` refuses unknown fields of a source (src/cli/studio/studio_screen.cpp:58-62). It reads files with their own grid, so it
  gets no field.
- The tool isn't among the tools that the in-app AI roles get, so no text sent by the studio changes.
- The overlap value uses ratios and stays the same; only a run of at least the minimum length can turn "clear" into "hit".
