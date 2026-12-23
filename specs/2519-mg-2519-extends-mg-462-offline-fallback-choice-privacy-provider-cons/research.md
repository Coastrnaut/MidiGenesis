# Research: MG-2519

- Decision: the stop decision lives in mg_core and the tool calls it. Rationale: the rule (when a song is finished offline and
  how it is announced) becomes testable without Qt and the planted "reverted to MG-462" decision can be compared against it.
  Alternatives: keep the inline branch in real_validation.cpp; rejected (untestable without full mock runs).
- Decision: the stopped-run finish needs `--finish-offline yes`. Rationale: MG-462's rule is offline continuation by explicit
  decision; an interrupted run resumes by default (MG-642). Alternatives: finish offline automatically on interruption; rejected
  (would replace a resumable paid run without the person deciding).
- Decision: with the choice, the stop hook stops the campaign at its first before-send point. Rationale: the campaign's own
  stop seam already guarantees nothing is sent after it; offline stages before that point may still run, which sends nothing.
- Decision: notes compared by (start, duration, pitch, velocity) per track name, as multisets. Rationale: ids differ between
  separately made songs; these five values are what is heard.
