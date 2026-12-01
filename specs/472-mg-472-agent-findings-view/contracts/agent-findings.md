# Contract: agent findings (`midigenesis/orchestration/agent_findings.h`, namespace `mg::orch`)

- `Result<std::size_t> recordCriticFindings(ws::WorkspaceService& song, ws::IdGenerator& ids, const ws::TaskId& task,
  const CriticReport& report, ws::UtcTime at)` — returns 1 when stored, 0 for an empty report or an identical existing
  record. Errors: orch.findings.task (no durable task row), orch.findings.record (finding out of range: bar/bars < 1,
  severity/confidence outside 0..1, text > 500 bytes or control characters, > 64 findings), ws.service.read_only,
  ws.store.*.
- `SeverityLevel severityLevelOf(std::optional<double>)`; `severityLevelName` -> "high" | "medium" | "low" | "not recorded".
- `std::vector<std::string> metricCaveats(std::string_view metric)`.
- `NavigationTarget resolveTarget(const Composition& score, std::string track, int bar, int bars, const std::vector<StableId>& notes)`.
- `Result<FindingsView> buildFindingsView(ws::WorkspaceService& song, SessionService& sessions, const ws::SessionId& session)`
  — errors orch.session.not_found, orch.session.corrupt, ws.*; damaged finding records become `notes`; stores nothing.
- Texts never make listening claims (MG-216 `claimsListening` false) and never contain "chain of thought", "thinking" or "reasoning"; quality is addressed by the measurement-basis caveat, not by banned words (registry direction texts say "never better").

## Panel (`src/gui/agent_findings_panel.h`)
`AgentFindingsPanel(ws::WorkspaceService&, orch::SessionService&)`; `showSession(QString)`; `activateRow(int)`;
signal `navigateRequested(QString track, qint64 fromTick, qint64 toTick, QList<qint64> notes)`; object names
`agentFindingsPanel`, `agentFindingsTable`, `agentFindingsCaveats`, `agentFindingsText`, `agentFindingsStatus`.
