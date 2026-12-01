# Contract: per-role configuration (`midigenesis/orchestration/role_configuration.h`, namespace `mg::orch`)

- `RoleConfigPreview previewRoleConfiguration(const RoleConfiguration&, const std::optional<StoredRoleConfiguration>& current,
  const ai::ProviderProfileRegistry&, const ai::ConsentPolicy&)` — pure.
- `Json roleConfigurationToJson(const RoleConfiguration&)`, `Result<RoleConfiguration> roleConfigurationFromJson(const Json&)`
  (orch.roleconfig.json; refuses secret-looking keys).
- `RoleConfigService(ws::WorkspaceStore&, ws::IdGenerator& = processIdGenerator(), Clock = {})`:
  `current(role)`, `history(role)`, `all()`, `save(config, expectedVersion, actor, consentConfirmed, registry, policy, reason)`
  (expectedVersion 0 = no configuration yet).
- `Result<RoleApplyPlan> planRoleApply(ws::WorkspaceService&, SessionService&, const ws::SessionId&, const RoleConfiguration&, budgetLabel)` — the MG-461 handoff preview.
- `RoleConfigApplier(ws::WorkspaceService&, SessionService&, ws::IdGenerator& = processIdGenerator(), Clock = {})::apply(session,
  role, expectedVersion, actor, consentConfirmed, registry, policy, budgetLabel)` — MG-461 applyHandoff; returns the plan.
- `ProviderBudget roleProviderBudget(const RoleConfiguration&)` — the per-task limit runners read (maxCalls, maxOutputTokens).
- Nothing contacts a provider.

Panel (`src/gui/role_config_panel.h`, `mg::gui::RoleConfigPanel(ws::WorkspaceService&, SessionService&, const ai::ProviderProfileRegistry&,
ai::ConsentPolicy)` with `setConsentPrompt(std::function<bool(const QString&)>)`): object names `roleConfigPanel`,
`roleConfigRole`, `roleConfigProvider`, `roleConfigModel`, `roleConfigRequests`, `roleConfigTokens`, `roleConfigTools`,
`roleConfigReason`, `roleConfigPreview`, `roleConfigSave` (Alt+S), `roleConfigSession`, `roleConfigBudgetLabel`, `roleConfigApply` (Alt+A),
`roleConfigStatus`.
