# Contract: plan bridge (mg_core) and studio plan paths

```cpp
namespace mg::ws {
inline constexpr const char* kPlanMirrorKey = "mgl.plan";
inline constexpr const char* kDraftBundleSchema = "mg.studio.drafts/1";
struct PlanView { PlanState state; std::string planText; std::string detachReason; };
PlanView planViewOf(const RevisionEnvelope&);
bool sameMusic(const Composition&, const Composition&);
Result<RevisionEnvelope> compiledEnvelope(const RevisionEnvelope& base, const mgl::Document&, Composition compiled);
struct CompileRequest { std::string source; std::uint64_t seed; std::string baseToken; std::string label; };
Result<CommitResult> compilePlan(DocumentBridge&, const CompileRequest&);
  // ws.plan.too_large | ws.plan.invalid | ws.plan.compile | ws.bridge.* | ws.service.* | ws.store.*
class DraftBundle { parse, dump, set, erase, get, all };   // ws.draft.schema | ws.draft.key | ws.draft.limit
Result<DraftBundle> latestDrafts(WorkspaceService&, std::string_view branch);
Result<CheckpointRecord> saveDraft(WorkspaceService&, std::string_view branch, std::string key, std::string text,
                                   CheckpointReason = Manual);
}
```

DocumentBridge (MG-327) rules added: a gesture whose music differs (`!sameMusic`) on an attached plan detaches it and
erases the mirror; a lock-only gesture keeps it attached; a detached plan stays detached with its first reason.

Studio:

| Member | Legacy | Attached |
|---|---|---|
| `StudioDocument::planStatus()` (struct PlanStatus: state, planText, detachReason) | state `legacy` with the stored `mgl.plan` text when present, else empty | `planViewOf(head)` |
| `StudioDocument::commitPlan(src, seed, baseToken, label, err)` | not used (editor/workbench keep their legacy paths) | `compilePlan` |
| `StudioDocument::saveDraft(key, text)` / `draft(key)` | `doc.ws.no_workspace` / empty | checkpoint draft bundle |
| `MglEditorPanel::applyPlan()` | unchanged | stale-preview check, then `commitPlan` with the token recorded at preview |
| `MglEditorPanel::saveDraft()` | refused "no workspace" | `saveDraft("mgl.source", text)` |
| `MglEditorPanel::planStateText()` | "Plan stored with the piece (no song workspace)" or "No accepted plan" | "Accepted plan" / "Detached: <reason>" / "No accepted plan"; " - draft (not compiled)" when the text differs from the accepted plan |
| `ComposerWorkbench::loadPlanText()` | unchanged | `commitPlan` |
