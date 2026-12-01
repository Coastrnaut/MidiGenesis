# Contract: agent handoff (`midigenesis/orchestration/agent_handoff.h`, namespace `mg::orch`)

- `Result<HandoffView> buildHandoffView(ws::WorkspaceService& song, SessionService& sessions, const ws::SessionId& session)`
  — errors orch.session.not_found, orch.session.corrupt, ws.*; damaged records become notes; stores nothing.
- `Result<std::vector<std::string>> traceUpstream(const HandoffView&, std::string_view key)` and `traceDownstream` —
  all direct and indirect prerequisites / dependents over the stored edges, queue order, excluding the task itself;
  error orch.handoff.unknown.
- `std::string_view outputDecisionName(OutputDecision)` -> undecided | approved | rejected | revise requested.
- Texts never contain "chain of thought", "thinking", "reasoning trace" or "thought process"; a recorded summary appears
  only after `kRationaleHeading` with `kRationaleDisclaimer`.

## Panel (`src/gui/agent_handoff_panel.h`)
`AgentHandoffPanel(ws::WorkspaceService&, orch::SessionService&)`; `showSession(QString)`; `selectTask(QString key)`;
`detailText()`; object names `agentHandoffPanel`, `agentHandoffTable`, `agentHandoffDetail`, `agentHandoffText`,
`agentHandoffStatus`.
