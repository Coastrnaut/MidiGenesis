# Contract: MG-2523
- `TaskCard buildTaskCard(const SessionTaskView&, const std::vector<TaskAttemptView>&, const std::vector<StoredCandidate>&, const ai::ProviderProfileRegistry* profiles)`
- `Result<TaskCardSet> roleTaskCardsFor(ws::WorkspaceService&, const ws::SessionId&, const ai::ProviderProfileRegistry* profiles)`
- The existing signatures remain and equal the new ones with `profiles == nullptr`. Errors unchanged.
