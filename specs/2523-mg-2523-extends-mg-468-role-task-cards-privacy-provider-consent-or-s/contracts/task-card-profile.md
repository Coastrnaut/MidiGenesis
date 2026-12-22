# Contract: MG-2523
- `TaskCard buildTaskCard(const SessionTaskView&, const std::vector<TaskAttemptView>&, const std::vector<StoredCandidate>&, const ai::ProviderProfileRegistry* profiles)`
- `Result<TaskCardSet> roleTaskCardsFor(ws::WorkspaceService&, const ws::SessionId&, const ai::ProviderProfileRegistry* profiles)`
- `profiles` defaults to null; existing calls equal `profiles == nullptr`. Errors unchanged.
- `RoleTaskCardsPanel::setProfileSource(std::function<ai::ProviderProfileRegistry()>)`: read at every refresh.
