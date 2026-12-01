# Contract: plan editing (`midigenesis/orchestration/plan_editing.h`, namespace `mg::orch`)

Pure:
- `std::vector<PlanDiagnostic> validatePlanDraft(const PlanDraft&)` — every problem, errors and warnings.
- `PlanPreview previewPlan(const PlanDraft&)` — never stores; `graph` is empty when invalid.
- `Result<TaskGraph> planGraphFor(const PlanDraft&)` — the graph start uses (orch.plan.invalid on errors).
- `Json planDraftToJson(const PlanDraft&)`, `Result<PlanDraft> planDraftFromJson(const Json&)` (orch.plan.record).
- `std::string planDraftHash(const PlanDraft&)` — content hash (brief kind) of the canonical bytes.
- `PlanDraft defaultPlanDraft()` — intro 4 / verse 8 / chorus 8, 120 BPM 4/4, every kind enabled.

Durable (`PlanEditor`, constructed with `ws::WorkspaceService&`, `ws::IdGenerator&`, clock):
- `Result<PlanRecord> save(std::optional<std::string> plan, const PlanDraft&, std::string expectedHead, const TaskActor&)`
  — new plan when `plan` empty (expectedHead must be empty); errors orch.plan.not_permitted, orch.plan.invalid_text
  (draft fails text limits; saving incomplete but well-formed drafts is allowed), orch.plan.unknown,
  orch.plan.stale, orch.plan.started, ws.service.read_only, ws.store.*.
- `Result<PlanRecord> reject(plan, expectedHead, rationale, actor)` — orch.plan.not_permitted, orch.plan.stale,
  orch.plan.started, orch.plan.rationale, read-only.
- `Result<PlanRecord> createAlternative(plan, name, actor)` — copy of the head with a new name and source link.
- `Result<std::vector<PlanRecord>> list()` and `Result<LoadedPlan> load(plan)` (orch.plan.unknown, orch.plan.damaged).
- `Result<PlanStart> start(plan, expectedHead, DurableSessionConfig cfg, SessionService&, actor)` — cfg.brief is
  replaced by the plain-language brief; refuses invalid (orch.plan.invalid), rejected (orch.plan.rejected), stale,
  started; then records the decision. If recording fails after the session exists, error orch.plan.start_record
  names the session id.

Agents (`TaskActor::agent`) and the system are refused for every write. Reads work on read-only workspaces.
