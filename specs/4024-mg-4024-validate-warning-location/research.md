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
