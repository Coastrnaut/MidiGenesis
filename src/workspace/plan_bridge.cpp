// MGL bridge (MG-328). See include/midigenesis/workspace/plan_bridge.h and
// specs/328-mg-328-mgl-bridge/contracts/plan-bridge.md.
#include "midigenesis/workspace/plan_bridge.h"

#include <algorithm>

#include "midigenesis/core/json.h"
#include "midigenesis/mgl/diagnostic.h"
#include "midigenesis/mgl/format.h"
#include "midigenesis/orchestration/workbench.h"

namespace mg::ws {

namespace {

Composition withoutLocks(Composition c) {
    for (auto& t : c.tracks) {
        t.locked = false;
        for (auto& n : t.notes) n.locked = false;
    }
    for (auto& ch : c.chords) ch.locked = false;
    for (auto& s : c.sections) s.locked = false;
    c.metadata.erase(kPlanMirrorKey);
    return c;
}

bool validKey(std::string_view k) {
    return !k.empty() && k.size() <= kMaxDraftKeyBytes && std::all_of(k.begin(), k.end(), [](char c) {
        return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '.' || c == '_' || c == '-';
    });
}

}  // namespace

PlanView planViewOf(const RevisionEnvelope& e) {
    PlanView v;
    v.state = e.planState;
    if (e.plan) {
        auto f = mgl::formatText(*e.plan);
        v.planText = f.ok() ? *f.text : mgl::dumpCanonical(*e.plan);
    }
    if (e.planState == PlanState::Detached) v.detachReason = e.detachReason;
    return v;
}

bool sameMusic(const Composition& a, const Composition& b) { return toJson(withoutLocks(a)).dump() == toJson(withoutLocks(b)).dump(); }

Result<RevisionEnvelope> compiledEnvelope(const RevisionEnvelope& base, const mgl::Document& plan, Composition compiled) {
    auto f = mgl::formatText(plan);
    if (!f.ok()) return Result<RevisionEnvelope>::fail("ws.plan.print", "the plan cannot be printed as canonical MGL text");
    compiled.metadata[kPlanMirrorKey] = *f.text;
    return attachPlan(base, mgl::Project{plan, std::move(compiled)});
}

Result<CommitResult> compilePlan(DocumentBridge& bridge, const CompileRequest& req) {
    using R = Result<CommitResult>;
    if (req.source.size() > kMaxDraftTextBytes) return R::fail("ws.plan.too_large", "the plan text exceeds 1 MiB");
    const Composition& current = bridge.score();
    auto loaded = orch::wb::loadPlan(req.source, req.seed, &current);  // existing compiler; locks kept or refused
    if (!loaded.ok()) {
        std::string msg = "the plan was not compiled";
        for (const auto& d : loaded.diagnostics)
            if (d.severity == mgl::Severity::Error) {
                msg += ": " + mgl::formatDiagnostic(d);
                break;
            }
        return R::fail("ws.plan.invalid", msg);
    }
    auto st = orch::wb::planState(*loaded.composition);
    if (!st.project) return R::fail("ws.plan.compile", "the compiled plan could not be read back");
    auto env = compiledEnvelope(bridge.head().envelope, st.project->plan, *loaded.composition);
    if (!env.ok()) return env.error();
    return bridge.commitEnvelope(std::move(env).take(), ChangeKind::MglCompile, req.baseToken, req.label);
}

// ---------------- drafts ----------------

Result<DraftBundle> DraftBundle::parse(std::string_view json) {
    using R = Result<DraftBundle>;
    if (json.size() > kMaxDraftBundleBytes) return R::fail("ws.draft.limit", "the draft bundle exceeds 4 MiB");
    auto j = Json::parse(std::string(json));
    if (!j || !j.value().isObject()) return R::fail("ws.draft.schema", "the draft is not a draft bundle");
    const auto& o = j.value();
    if (!o.contains("schema") || !o["schema"].isString() || o["schema"].asString() != kDraftBundleSchema)
        return R::fail("ws.draft.schema", "unknown draft bundle schema");
    DraftBundle b;
    if (o.contains("drafts")) {
        if (!o["drafts"].isObject()) return R::fail("ws.draft.schema", "drafts must be an object");
        for (const auto& [k, v] : o["drafts"].asObject()) {
            if (!v.isString()) return R::fail("ws.draft.schema", "draft values must be text");
            if (auto s = b.set(k, v.asString()); !s.ok()) return s.error();
        }
    }
    return b;
}

std::string DraftBundle::dump() const {
    Json d = Json::object();
    for (const auto& [k, v] : drafts_) d[k] = Json(v);
    Json o = Json::object();
    o["schema"] = Json(kDraftBundleSchema);
    o["drafts"] = std::move(d);
    return o.dump();
}

Status DraftBundle::set(std::string key, std::string text) {
    if (!validKey(key)) return Status::fail("ws.draft.key", "draft keys are 1..64 characters [a-z0-9._-]");
    if (text.size() > kMaxDraftTextBytes) return Status::fail("ws.draft.limit", "a draft is limited to 1 MiB");
    std::size_t total = text.size();
    for (const auto& [k, v] : drafts_)
        if (k != key) total += v.size();
    if (total > kMaxDraftBundleBytes) return Status::fail("ws.draft.limit", "all drafts together are limited to 4 MiB");
    drafts_[std::move(key)] = std::move(text);
    return okStatus();
}

void DraftBundle::erase(std::string_view key) {
    if (auto it = drafts_.find(key); it != drafts_.end()) drafts_.erase(it);
}

std::optional<std::string> DraftBundle::get(std::string_view key) const {
    auto it = drafts_.find(key);
    if (it == drafts_.end()) return std::nullopt;
    return it->second;
}

Result<DraftBundle> latestDrafts(WorkspaceService& service, std::string_view branch) {
    auto cp = service.latestCheckpoint(branch);
    if (!cp.ok()) return cp.error();
    if (!cp.value() || !cp.value()->draft) return DraftBundle{};
    auto b = DraftBundle::parse(*cp.value()->draft);
    if (!b.ok()) return DraftBundle{};  // a non-bundle draft (other writer) is not ours to interpret
    return b;
}

Result<CheckpointRecord> saveDraft(WorkspaceService& service, std::string_view branch, std::string key, std::string text,
                                   CheckpointReason reason) {
    auto b = latestDrafts(service, branch);
    if (!b.ok()) return b.error();
    if (auto s = b->set(std::move(key), std::move(text)); !s.ok()) return s.error();
    return service.checkpoint(branch, reason, b->dump(), Actor::user());
}

}  // namespace mg::ws
