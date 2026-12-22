# Research: MG-3912

- Decision: the final stop reason of the result event decides, not the stop reasons of single turns.
  Rationale: Claude Code can continue after a cut-off turn; the last stop reason says how the whole reply ended. The
  stream reader already prefers the result event, then the last assistant message.
  Alternatives considered: any turn with `max_tokens` (would hold songs that were finished in a second turn).
- Decision: `model_context_window_exceeded` counts as cut off too.
  Rationale: the song is just as incomplete; other parts of the product already treat both alike.
  Alternatives considered: `max_tokens` only (a full context window would still pass as a finished song).
- Decision: held, not failed. Rationale: the partial text is worth reading and the state is the one the lead asked for.
- Decision: the bench state is `stopped`. Rationale: `done` would count a half song, `refused` would blame the model.
- Decision: the attempt import refuses the class. Rationale: the import writes the outcome `ok`. The from-cell builder
  already takes state `replied` only.
