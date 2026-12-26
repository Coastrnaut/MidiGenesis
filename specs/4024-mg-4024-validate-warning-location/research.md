# Research: MG-4024

## R1. What exists

By run on fc642405e1: text plan `9:7 "LEAD": warning …`; JSON plan `/tracks/0/params/density_mode: warning …`; `--json` has path, line,
column. No bar, no tick. By reading at 59a1d5d98b: the check is `checkPlan`; it is shared by command line, MCP, studio and AI repair.

## R2. One resolver or many sites

- **Decision**: one resolver from the pointer. **Rationale**: about 55 calls in 12 files make warnings; all but a few carry a pointer.
- **Alternative**: pass a bar at each site. Rejected as the only way: many edits, and a new site could forget it.
- **After research's reading**: the pointer alone can contradict the message. `lint.theme.strong_beat_chord` points to the track and names a
  bar in its text. Confirmed by reading. So these sites hand over their tick.

## R3. Place in the message text?

- **Decision**: no. The message is quoted in AI repair prompts whose bytes are pinned.

## R4. Routes (by reading at 59a1d5d98b)

- `--brief` adds its warnings in `cmdValidate` after `checkPlan` has returned. `--lint --json` prints `preview->diagnostics` and the lint
  report. The MCP schemas for diagnostics and findings are closed, and `mgl.format` shares the first one.
- **Decision**: cover them all. **Alternative**: only plain `mgl validate`; rejected, the same warning would have a bar in one form and none
  in the other.

## R5. "100% of the codes"

- The registry also holds warnings of the MIDI-to-plan direction, of the full build and of base songs. `mgl validate` can't give them.
- **Decision**: two tables that together hold every code. A wrong entry in the second table is found by the plans of the first.

## R6. After the second reading (by reading at 59a1d5d98b)

- `lint.theme.barline_crossing` counts bars of the theme, `mgl.harm.cadence_mismatch` bars of the harmony. **Decision**: song bar in the place, plus whose bar
  the message means. **Alternative**: change the message text; it's quoted in AI repair texts whose bytes are pinned.
- `lint.too_many_findings` has line 0 for text plans too. **Decision**: `list_cut` as a line reason.
- Severity in the registry isn't always the one of the finding. **Decision**: take the finding's.
- `--lint --json` writes the key `validation`, by a third function. The contract named `diagnostics`; corrected.

## R7. While writing the code (by reading at 7f5b04a1db, nothing built)

- The AI in the studio is given answers of `mgl.validate`: it is in the tool set of the role for form (src/mcp/role_tools.cpp). So it sees the new object
  `place`. The check text that a plan request gets back (src/orchestration/plan_tool_loop.cpp) uses line, code and message only and stays the same.
- `mgl.arr.too_many_tracks` is given as a warning and as the error that stops the layout. **Decision**: it stands in the first table, with the reason
  `plan_has_errors`. The plan had put it into the second.
- The pointer isn't enough for more sites than the plan names: the register checks need the engine, the two loop messages the section, and
  `mgl.compile.upbeat_silent` holds only the first time. They hand over what they know.
- Other commands that print the same messages (`mgl compile`, replay) print no place. **Reason**: only a plan check completes it, and an object that isn't
  complete is never written.
- **Decision**: an error prints its place only when the bar is known; else each line of a broken plan would end with the same reason.
- The lint had its own loop that laid out a theme. It's now one function, used by the lint and by the place, so that both find the same notes.
