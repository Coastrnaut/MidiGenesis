# Data model: mg.edit.trace/1

`edit_trace`: {
  schema "mg.edit.trace/1",
  dialect, lane, section (1-based), begin_tick, end_tick,
  scope_sha256 (string|null),
  before_sha256, after_sha256 (the chart sources),
  directives [ {index (0..), op, request_index, lane, section} ],
  occurrences [ {
    occurrence_id,
    kind: added|removed|changed|reverted|trimmed,
    directive (index into directives),
    before {onset, duration, pitch, velocity} | null,
    after {onset, duration, pitch, velocity} | null   (for reverted: the attempted values),
    changed_fields [onset|duration|pitch|velocity...],
    paired (bool; false for an unresolved add/remove pair side),
    reason (string|null): locked_overlap, same_pitch_trim, an omission reason or "strategy",
    ids {scope_index|null, trace_key|null, midi_before|null, midi_after|null}
  } ],
  counts {unchanged, added, removed, changed, reverted, trimmed}
}

Ordering: occurrences by directive, then before (else after) onset, pitch, then occurrence_id. Keys are written sorted
(Json object order), so the bytes are deterministic.

State: none (computed per result).
