# Research: MG-2871

- Decision: status and cause are separate fields. Rationale: an empty clipped reply is both `no_answer` (what was delivered)
  and `reasoning_exhausted` (why). Alternatives: one merged code (rejected: the ask is to tell them apart).
- Decision: reasoning exhaustion threshold 90% of output tokens with an empty visible answer. Rationale: a clipped reply whose
  room went almost entirely to reasoning; reversible default. Alternatives: any reasoning share (rejected: too broad).
- Decision: the unit takes facts only (counts, codes, booleans). Rationale: no reply text in records (privacy). Alternatives:
  parse reply text here (rejected: the parsers already exist upstream and text must not be stored).
- Decision: lineage counting dedupes by lineage id. Rationale: a resumed project repeats replies of one request.
- Decision: no change to MG-1141's RoleOutcome or MG-2826's report. Rationale: gated features; the wiring is a split.
