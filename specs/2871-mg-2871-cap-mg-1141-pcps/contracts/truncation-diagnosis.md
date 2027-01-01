# Contract: truncation_diagnosis.h (mg_core, Qt-free)

- `RoleDiagnosis diagnoseReply(const ReplyFacts&)` per data-model rules.
- `Json batchReport(const std::vector<BriefOutcome>&)`: `briefs[]`, `totals` {delivered, delivered_partial, no_answer,
  no_viable_candidate, no_candidate}.
- `int countLineages(const std::vector<ReplyFacts>&)`: distinct non-empty lineage ids.
- `Json fallbackRecordToJson(const FallbackRecord&)`: role, supply, source, model, limits.
- `std::vector<std::string> stageLines(const std::vector<StageFacts>&)`: `<stage>: model <id|unknown>, <n> tokens` or
  `tokens not reported`.
- `std::string reasoningShareLine(int64 reasoning, int64 output, int64 limit)`.
- `Json roleDiagnosisToJson(const RoleDiagnosis&)`: status, material, cause, recoverable_notes ("yes"/"no"), recovered_notes.
  The name `uncertain` is reserved in `cause` for MG-4907's log lines (a request whose arrival nobody knows); `diagnoseReply` never gives it.
- No text field of a reply is an input; outputs hold codes and counts only.
