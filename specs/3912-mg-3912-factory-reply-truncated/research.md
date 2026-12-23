# Research: MG-3912

- Decision: the final stop reason of the result event decides, not the stop reasons of single turns.
  Rationale: Claude Code can continue after a cut-off turn; the last stop reason says how the whole reply ended. The
  stream reader already prefers the result event, then the last assistant message.
  Alternatives considered: any turn with `max_tokens` (would hold songs that were finished in a second turn).
  Changed on 2026-12-22 for continued answers: they are held by the rules of FR-008 (lead brief, owner decision 364).
- Decision: the factory ends the process at the synthetic message.
  Rationale: research found no documented switch that turns the continuation off.
  Alternatives considered: `--max-turns` (not documented for this case and it changes the arguments); a higher output limit
  (128,000 is the highest).
- Finding: Claude Code 2.1.355 gives `stop_reason` null and a first count of output tokens on each assistant line; only the
  result line has totals. Source: the stream of one factory song of 2026-12-22, read for its structure only.
- Finding: in an older continued song the first reply ended in the middle of a line, and the factory joined it as `cut_line`.
  `reply.txt` held only the second half, which starts inside a line. The joined text is the song, but where the line break
  belongs was an assumption.
- Decision: `model_context_window_exceeded` counts as cut off too.
  Rationale: the song is just as incomplete; other parts of the product already treat both alike.
  Alternatives considered: `max_tokens` only (a full context window would still pass as a finished song).
- Decision: held, not failed. Rationale: the partial text is worth reading and the state is the one the lead asked for.
- Decision: the bench state is `stopped`. Rationale: `done` would count a half song, `refused` would blame the model.
- Decision: the attempt import refuses the class. Rationale: the import writes the outcome `ok`. The from-cell builder
  already takes state `replied` only.
