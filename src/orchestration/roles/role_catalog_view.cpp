// MG-467 role catalog view: 20 role contracts, real capabilities and stored-work statuses (read-only).
#include "midigenesis/orchestration/role_catalog_view.h"

#include <algorithm>
#include <map>

#include "midigenesis/orchestration/agent_viz.h"
#include "midigenesis/orchestration/coordinator.h"
#include "midigenesis/orchestration/role_tools.h"
#include "midigenesis/orchestration/specialist_stage.h"
#include "midigenesis/orchestration/task_dag.h"
#include "midigenesis/orchestration/task_lifecycle.h"
#include "midigenesis/workspace/plan_bridge.h"

namespace mg::orch {

namespace {

constexpr std::string_view kUnknownStatus = "unknown status";

// Lifecycle order of the count words (MG-357 order, then skipped, then unknown status).
int stateOrder(std::string_view w) {
    int i = 0;
    for (auto s : allTaskStates()) {
        if (taskStateName(s) == w) return i;
        ++i;
    }
    if (w == "skipped") return i;
    return i + 1;
}

bool isOpen(std::string_view w) {
    return w != "succeeded" && w != "cancelled" && w != "skipped";  // unknown words count as open (needs attention)
}

std::string joinList(const std::vector<std::string>& v) {
    std::string s;
    for (std::size_t i = 0; i < v.size(); ++i) s += (i ? ", " : "") + v[i];
    return s;
}

}  // namespace

RoleCapability roleCapability(const RoleProfile& p) {
    RoleCapability c;
    c.proposesChanges = p.proposesChanges;
    c.mayUseProvider = p.mayUseProvider;
    for (auto k : allTaskKinds())
        if (roleForTaskKind(k) == p.id) c.taskKinds.emplace_back(taskKindName(k));
    if (auto stage = coordinatorStage(p.id)) c.coordinatorStage = sessionStageName(*stage);
    c.toolCount = roleToolNames(p.id).size();
    c.runnable = !c.taskKinds.empty() || c.coordinatorStage.has_value();
    return c;
}

std::string capabilityText(const RoleCapability& c) {
    std::string s = c.proposesChanges ? "proposes music changes" : "reviews and analyses only (no music changes)";
    if (c.mayUseProvider)
        s += "; may consult a model provider (" + std::to_string(c.toolCount) + " curated tools) or run offline";
    else
        s += "; never consults a model provider (offline algorithms, no tools)";
    if (!c.taskKinds.empty()) s += "; runs durable plan tasks: " + joinList(c.taskKinds);
    if (c.coordinatorStage) s += "; runs in the staged session at stage " + *c.coordinatorStage;
    if (!c.runnable) s += "; contract only - not run automatically by any current workflow";
    return s;
}

std::string_view roleCatalogStatusWord(RoleCatalogStatus s) {
    switch (s) {
        case RoleCatalogStatus::Available: return "available";
        case RoleCatalogStatus::Assigned: return "assigned";
        case RoleCatalogStatus::Skipped: return "skipped";
        case RoleCatalogStatus::Completed: return "completed";
        case RoleCatalogStatus::ContractOnly: return "contract only";
        case RoleCatalogStatus::Unknown: return "unknown";
    }
    return "unknown";
}

std::vector<RoleWorkItem> roleWorkFromSession(const SessionView& session) {
    std::vector<RoleWorkItem> out;
    out.reserve(session.tasks.size());
    for (const auto& t : session.tasks) {
        RoleWorkItem w;
        w.role = t.assignment.role.empty() ? t.record.role : t.assignment.role;
        w.state = t.record.status == ws::TaskStatus::Skipped ? std::string("skipped") : std::string(taskStateName(t.state));
        w.id = t.record.id.str();
        out.push_back(std::move(w));
    }
    return out;
}

std::vector<RoleWorkItem> roleWorkFromComposerSession(const ws::SessionRecord& record) {
    std::vector<RoleWorkItem> out;
    std::size_t n = 0;
    for (const auto& t : record.tasks) {
        std::string state;
        if (t.status == "queued" || t.status == "running" || t.status == "failed" || t.status == "interrupted")
            state = t.status;
        else if (t.status == "waiting_review")
            state = "waiting_approval";
        else if (t.status == "approved" || t.status == "done")
            state = "succeeded";
        else if (t.status == "skipped")
            state = "skipped";
        else
            state = std::string(kUnknownStatus);
        out.push_back({t.role, std::move(state), "composer task " + std::to_string(++n)});
    }
    return out;
}

std::string RoleCatalogEntry::countsText() const {
    if (total == 0) return "no task";
    std::string s;
    for (std::size_t i = 0; i < counts.size(); ++i) s += (i ? ", " : "") + std::to_string(counts[i].second) + " " + counts[i].first;
    return s + " of " + std::to_string(total);
}

std::string RoleCatalogEntry::line() const {
    const auto word = roleCatalogStatusWord(status);
    return std::string(vizCue(word).symbol) + " " + title + " - " + std::string(word) + " (" + countsText() + ")";
}

std::string RoleCatalogEntry::detail() const {
    std::string s = title + " (" + id + ")\nStatus: " + std::string(roleCatalogStatusWord(status)) + " - " + countsText() +
                    "\nStage: " + stage + "\nCapabilities: " + capabilityText(capability);
    for (const auto& specialist : songSpecialists(aiSongSessionRoles(), {}, {}))  // MG-3517
        if (specialist.role == id && !specialist.run) s += "\nAI song: not run; " + specialist.reason;
    s += "\nResponsibilities: " + joinList(responsibilities);
    s += "\nOutputs: " + joinList(outputs);
    s += "\nReads: " + joinList(inputs);
    s += "\nLimits: " + joinList(limits);
    return s;
}

const RoleCatalogEntry* RoleCatalog::find(std::string_view role) const {
    for (const auto& e : entries)
        if (e.id == role) return &e;
    return nullptr;
}

std::size_t RoleCatalog::countWithStatus(RoleCatalogStatus s) const {
    return static_cast<std::size_t>(std::count_if(entries.begin(), entries.end(), [s](const RoleCatalogEntry& e) { return e.status == s; }));
}

std::string RoleCatalog::text() const {
    std::string s = "Role catalog - statuses from: " + (source.label.empty() ? std::string("No session") : source.label) + "\n";
    if (!problemCode.empty()) s += "Source could not be read (" + problemCode + "): " + problemMessage + "; every status is unknown.\n";
    for (const auto& e : entries) s += e.line() + "\n";
    for (const auto& [role, n] : unknownRoles) s += "unknown role '" + role + "': " + std::to_string(n) + " task(s)\n";
    return s;
}

RoleCatalog buildRoleCatalog(const std::vector<RoleWorkItem>* work, RoleCatalogSource source) {
    RoleCatalog c;
    c.source = std::move(source);
    std::map<std::string, std::map<std::string, std::size_t>, std::less<>> byRole;
    if (work)
        for (const auto& w : *work) ++byRole[w.role][w.state];
    for (const auto& p : builtinRoleProfiles()) {
        RoleCatalogEntry e;
        e.id = p.id;
        e.title = p.title;
        e.stage = p.stage;
        e.responsibilities = p.responsibilities;
        e.outputs = p.outputs;
        e.inputs = p.inputs;
        e.limits = p.limits;
        e.capability = roleCapability(p);
        bool open = false, succeeded = false;
        if (auto it = byRole.find(p.id); it != byRole.end()) {
            for (const auto& [state, n] : it->second) {
                e.counts.emplace_back(state, n);
                e.total += n;
                open = open || isOpen(state);
                succeeded = succeeded || state == "succeeded";
            }
            byRole.erase(it);
        }
        std::stable_sort(e.counts.begin(), e.counts.end(), [](const auto& a, const auto& b) { return stateOrder(a.first) < stateOrder(b.first); });
        if (e.total == 0)
            e.status = e.capability.runnable ? RoleCatalogStatus::Available : RoleCatalogStatus::ContractOnly;
        else if (open)
            e.status = RoleCatalogStatus::Assigned;
        else if (succeeded)
            e.status = RoleCatalogStatus::Completed;
        else
            e.status = RoleCatalogStatus::Skipped;
        c.entries.push_back(std::move(e));
    }
    for (const auto& [role, states] : byRole) {
        std::size_t n = 0;
        for (const auto& [state, k] : states) n += k;
        c.unknownRoles.emplace_back(role, n);
    }
    return c;
}

RoleCatalog failedRoleCatalog(RoleCatalogSource source, std::string code, std::string message) {
    RoleCatalog c = buildRoleCatalog(nullptr, std::move(source));
    for (auto& e : c.entries) e.status = RoleCatalogStatus::Unknown;
    c.problemCode = std::move(code);
    c.problemMessage = std::move(message);
    return c;
}

Result<std::vector<RoleCatalogSource>> roleCatalogSources(ws::WorkspaceService& service, std::string_view branch) {
    std::vector<RoleCatalogSource> out;
    out.push_back({RoleCatalogSourceKind::None, std::nullopt, "No session", {}});
    std::vector<ws::WorkspaceSessionRecord> list;
    {  // the reader is released before the draft read (an adapter allows one open transaction)
        auto reader = service.store().read();
        if (!reader.ok()) return reader.error();
        auto sessions = reader.value()->sessions();
        if (!sessions.ok()) return sessions.error();
        list = sessions.value();
    }
    std::reverse(list.begin(), list.end());  // insertion order -> newest first
    std::stable_sort(list.begin(), list.end(), [](const auto& a, const auto& b) { return a.createdAt > b.createdAt; });
    for (const auto& s : list) {
        RoleCatalogSource src;
        src.kind = RoleCatalogSourceKind::Session;
        src.session = s.id;
        src.createdAt = s.createdAt;
        src.label = "Session " + s.id.str() + " (" + std::string(ws::sessionModeName(s.mode)) + ", " + std::string(ws::sessionStatusName(s.status)) +
                    ", " + ws::formatUtc(s.createdAt) + ")";
        out.push_back(std::move(src));
    }
    if (auto drafts = ws::latestDrafts(service, branch); drafts.ok()) {
        if (auto text = drafts.value().get(ws::kSessionDraftKey)) {
            RoleCatalogSource src;
            src.kind = RoleCatalogSourceKind::ComposerSession;
            auto rec = ws::parseSessionRecord(*text);
            src.label = rec.ok() ? "Composer session (" + rec.value().status + ", " + std::to_string(rec.value().tasks.size()) + " tasks)"
                                 : std::string("Composer session (unreadable record)");
            out.push_back(std::move(src));
        }
    } else {
        return drafts.error();
    }
    return out;
}

RoleCatalog roleCatalogFor(ws::WorkspaceService& service, const RoleCatalogSource& source, std::string_view branch) {
    switch (source.kind) {
        case RoleCatalogSourceKind::None: return buildRoleCatalog(nullptr, source);
        case RoleCatalogSourceKind::Session: {
            if (!source.session) return failedRoleCatalog(source, "orch.session.not_found", "no session id");
            auto reader = service.store().read();
            if (!reader.ok()) return failedRoleCatalog(source, reader.error().code, reader.error().message);
            auto view = loadSessionFrom(*reader.value(), *source.session);
            if (!view.ok()) return failedRoleCatalog(source, view.error().code, view.error().message);
            const auto work = roleWorkFromSession(view.value());
            return buildRoleCatalog(&work, source);
        }
        case RoleCatalogSourceKind::ComposerSession: {
            auto drafts = ws::latestDrafts(service, branch);
            if (!drafts.ok()) return failedRoleCatalog(source, drafts.error().code, drafts.error().message);
            auto text = drafts.value().get(ws::kSessionDraftKey);
            if (!text) return failedRoleCatalog(source, "ws.session.missing", "the latest checkpoint holds no composer session");
            auto rec = ws::parseSessionRecord(*text);
            if (!rec.ok()) return failedRoleCatalog(source, rec.error().code, rec.error().message);
            const auto work = roleWorkFromComposerSession(rec.value());
            return buildRoleCatalog(&work, source);
        }
    }
    return failedRoleCatalog(source, "orch.catalog.source", "unknown source kind");
}

}  // namespace mg::orch
