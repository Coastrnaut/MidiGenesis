# Research: MG-3764

- Decision: trim the earlier note to the later start (default) rather than merge or drop the later note.
  Rationale: it is what a MIDI player and the MIDI export (`export_drop: same_pitch_overlap`) already do, every attack
  is kept, and the count reports the change. Alternatives: drop the later note (the pre-MG-665 projection; loses
  attacks); extend into one long note (loses an attack); keep lanes (the reported problem).
- Decision: same-start pairs leave out the earlier note in note order. Rationale: a zero-length note cannot be written;
  the later note keeps its length; deterministic by (start, pitch, id).
- Decision: CLI-only default change. Rationale: the AI verb layer and the metamorphic harness rely on lossless
  decompile round trips (MG-665); their pinned results stay valid.
- Decision: the flag name `--overlap-lanes`. Rationale: names the MG-665 result ("overflow lanes") the user gets back.
