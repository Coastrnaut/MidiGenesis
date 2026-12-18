# Research: MG-3691

- **Decision**: put the label logic in review_evidence (`gen171_provenance`), not in accept.verdict.
  **Rationale**: one hashed rule with its own id (`gen171_3691`), so its source hash names its version, and the batch
  path shares it. **Alternative**: inline in verdict(). Rejected, because the rule would then be visible only through
  the 128-142 hash.
- **Decision**: a generator directive is any op outside `write`, `replace`, `changes`, `policy`, `input_policy`.
  **Rationale**: chart-morph writes the strategy id as the op (src/mgl/chart_writer.cpp, the MG-3649 trace), and
  chart-morph accepts only enabled registry strategies, so the op is a catalogue generator id by construction.
  **Alternative**: query the registry from the script. Rejected: an extra process start, and no extra certainty.
- **Decision**: generator notes are matched across edits by (lane, section, onset, duration, pitch) of the trace's
  section-relative notes. **Rationale**: the occurrence ids are MIDI-local event ids, which change with the bytes. The
  note values are what the next trace's `before` shows. **Alternative**: event ids. Rejected for that reason.
- **Decision**: the attack-count rule is checked against the parent only; counts against O are reported.
  **Rationale**: the traces cover the step's own edit; earlier steps were judged at their time.
- **Decision**: a refused label never makes an error verdict. **Rationale**: spec FR-002; the step can still pass when
  its counts do not change.
- **Known limit**: generator output that enters a chart through chart-write (op `write`) reads as `none`. Recording a
  generator id for written output is a chart-tool change outside this feature.
