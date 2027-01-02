# Research: MG-4009

Read at 420db9ac30 and again on the branch of MG-5009 (c05fc6c17b); nothing was run.

- **Decision**: a field on the source, not a conversion in the MCP tool. **Rationale**: ticks in the report stay those that the caller
  gave, and no rounding is added. **Alternative**: convert to 480 on entry; the reported ticks would no longer be the caller's.
- **Decision**: limits 1 to 32767. **Rationale**: the song format has the same (src/core/score.cpp:302, src/core/time.cpp:28).
- **Decision**: a mark on the source says that the notes were given as a list. **Rationale**: MG-4007 builds a whole song from such notes, and the
  report must not call its grid "song" then. **Alternative**: ask whether a song exists; wrong after MG-4007.
- **Decision**: the check runs with the label checks, before a time map is built. **Rationale**: the time map throws outside 1 to 32767.
- **Decision**: `hit_tracks` reads the exact run too. **Rationale**: the pair's outcome does (originality_screen.cpp:810), so a hit named no track.
- **Decision**: the check stands in the core, not only in the input form of the tool. **Rationale**: every route gets the same refusal with
  the label; the form alone can't name the reference.
- `studio screen` refuses unknown fields of a source (src/cli/studio/studio_screen.cpp:57-64). It reads files with their own grid, so it
  gets no field.
- The tool isn't among the tools that the in-app AI roles get, so no text sent by the studio changes.
- The overlap value uses ratios and stays the same; only a run of at least the minimum length can turn "clear" into "hit".
