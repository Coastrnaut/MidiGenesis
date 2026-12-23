# Research: MG-2356

- **Decision**: staleness compares line id, text and sent flag, plus retention facts/source/date, by id (order-independent).
  **Rationale**: ids are stable (privacy_summary.h); text alone would miss a sent-flag change. **Alternatives**: hashing
  the whole text (cannot name the differing line, rejected).
- **Decision**: the rights condition is an input flag set by the caller from `sendrights::materialOf(...).imported()`.
  **Rationale**: privacy_summary has no song; MG-3449 already defines imported material. **Alternatives**: passing the
  Composition (widens the input and couples the notice to the score, rejected).
- **Decision**: disclosure is certified from `summaryContextFields` (MG-2480) over the real summary text, with a fixed map
  field -> required words in the `score_context` line: tempo->"tempo", metre->"meter", key->"key", sections->"sections",
  chords->"chords", track_summaries->"per track"; title -> the `title` line starts "Sent:". **Rationale**: reads what is
  actually sent, not the notice's own claims. **Alternatives**: parsing the summary again (duplicate parser, rejected).
