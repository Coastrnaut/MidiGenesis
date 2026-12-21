# Research (MG-2826)

- Decision: a separate unit instead of edits in coordinator.cpp. Rationale: other slots work on AI runs; the records are pure functions of
  data the coordinator already exposes. Alternative: fields inside `RoleOutcome` (changes MG-1141 JSON; rejected).
- Decision: the limit compared is the session output limit. Rationale: each role's answer is bounded by what is left of it, so a smaller
  limit cuts later roles as a real provider would. Alternative: a mock flag "truncate role X" (does not compare limits; rejected).
- Decision: note identity (track, pitch, start, length, velocity), multiset per track. Rationale: realized MIDI events, independent of ids.
