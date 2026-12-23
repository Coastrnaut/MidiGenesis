# Amendment 001: requirements gaps found by the make-up checklist (2026-12-13)

Found by `checklists/make-up.md` (CHK005, CHK006, CHK009-CHK012) during the Spec Kit make-up run the lead asked for on
2026-12-13 01:09. The gated spec text is left as it was; this amendment adds to it.

- **Superseded text (CHK005, CHK006)**: the Assumptions bullets "no ex_* strategy shapes them today ... a follow-up" and
  "exposing shaping in the studio commands or MCP tools is outside this lane", and Clarification Q1's "none of them
  produces tempo-map, sustain-pedal or controller events", are superseded by the 2026-12-12 amendment, which produces
  them (opt-in) and adds the `shape` command and MCP `shape_notes`.
- **FR-008 (new, locks, CHK010)**: `midigenesis shape` MUST refuse a locked track (`shape.locked`, exit 5, nothing
  written); a locked note MUST come back exactly as given (velocity, start, duration), the other notes shaped; and
  `--tempo-map` MUST be refused (`shape.locked_section`, exit 5) when the song has a locked section, because a tempo
  change alters how that section sounds. Pedal and CC11 change only the shaped track's controllers and are allowed.
- **MIDI files (CHK011)**: a MIDI file keeps no run record, so the second-run guard cannot see an earlier run. Shaping
  a MIDI file is allowed, with or without controls; the guard applies to projects only (as built). A note on standard
  error says so when controls are asked for on a MIDI input.
- **Tempo map without time shaping (CHK012)**: `--tempo-map` with one of the four strategies that do not shape time
  writes no tempo change; the summary prints `tempo_changes=0`.
- **SC-004 (new, CHK009)**: `ex_cadence_ritardando` with all three controls on the fixed part gives at least one tempo
  change, a pedal change (0 then 127) at every chord onset with the pedal up at the window end, and CC11 values within
  1..127 that never repeat consecutively (`core` check part 5; `cli.shape_expression` part 3). Written, not run.
