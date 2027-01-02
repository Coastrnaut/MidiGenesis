// Task assignment (MG-360). See include/midigenesis/orchestration/task_assignment.h and
// specs/360-mg-360-task-assignment/contracts/task-assignment.md.
#include "midigenesis/orchestration/task_assignment.h"

#include <algorithm>
#include <set>

#include "midigenesis/orchestration/role.h"
#include "midigenesis/orchestration/session_service.h"

namespace mg::orch {

namespace {
constexpr std::size_t kMaxAssignmentJsonBytes = 12288;

Error fail(const char* code, std::string message) { return Error{code, std::move(message)}; }

bool hasControl(std::string_view s) {
    for (unsigned char c : s)
        if (c < 0x20 || c == 0x7f) return true;
    return false;
}

Json regionJson(const TaskRegion& r) {
    Json j = Json::object();
    if (r.song) {
        j["song"] = Json(true);
    } else {
        j["label"] = Json(r.label);
        j["from"] = Json(r.fromBar);
        j["to"] = Json(r.toBar);
    }
    return j;
}

std::optional<TaskRegion> regionFrom(const Json& j) {
    if (!j.isObject()) return std::nullopt;
    if (j["song"].isBool() && j["song"].asBool()) return TaskRegion::wholeSong();
    if (!j["label"].isString() || !j["from"].isInt() || !j["to"].isInt()) return std::nullopt;
    return TaskRegion::section(j["label"].asString(), static_cast<int>(j["from"].asInt()), static_cast<int>(j["to"].asInt()));
}

Json footprint(const TaskAssignment& a, bool withConstraints) {
    Json j = Json::object();
    j["region"] = regionJson(a.scope.region);
    Json tracks = Json::array();
    for (const auto& t : a.scope.tracks) tracks.push(Json(t));
    j["tracks"] = tracks;
    if (withConstraints) {
        Json ids = Json::array();
        for (const auto& c : a.constraints) ids.push(Json(c.id));
        j["constraints"] = ids;
    }
    return j;
}

// True when `inner` lies within `outer` (the whole song contains everything).
bool within(const TaskRegion& inner, const TaskRegion& outer) {
    if (outer.song) return true;
    if (inner.song) return false;
    return inner.fromBar >= outer.fromBar && inner.toBar <= outer.toBar;
}

Status baseOnBranch(ws::StoreReader& r, const ws::BranchId& branch, const ws::RevisionId& base) {
    auto bs = r.branches();
    if (!bs.ok()) return bs.error();
    std::optional<ws::RevisionId> cur;
    for (const auto& b : bs.value())
        if (b.id == branch) cur = b.head;
    for (std::size_t steps = 0; cur && steps <= kMaxBaseHistorySteps; ++steps) {
        if (*cur == base) return okStatus();
        auto rev = r.revision(*cur);
        if (!rev.ok()) return rev.error();
        if (!rev.value() || rev.value()->parents.empty()) break;
        cur = rev.value()->parents.front();
    }
    return fail("orch.assign.base", "the base revision is not on the session's target branch history (first parents, at most 1000 steps)");
}
}  // namespace

bool isValidProviderProfileId(std::string_view id) {
    if (id == kOfflineProfile) return true;
    if (id.size() != 19 || id.substr(0, 3) != "pp_") return false;
    return std::all_of(id.begin() + 3, id.end(), [](char c) { return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'); });
}

Status validateAssignment(const TaskAssignment& a) {
    const RoleProfile* role = findRoleProfile(a.role);
    if (!role) return fail("orch.assign.role", "role '" + a.role + "' is not a built-in role profile");
    if (!isValidProviderProfileId(a.providerProfile))
        return fail("orch.assign.profile", "a provider profile is 'offline' or an opaque id 'pp_' + 16 lowercase hex digits");
    if (a.providerProfile != kOfflineProfile && !role->mayUseProvider)
        return fail("orch.assign.role_offline_only", "role '" + a.role + "' never consults a provider; it stays offline");
    if (auto s = validateRegion(a.scope.region); !s.ok()) return fail("orch.assign.scope", s.error().message);
    if (a.scope.tracks.size() > kMaxScopeTracks) return fail("orch.assign.scope", "a scope names at most 64 tracks");
    std::set<std::string> seen;
    for (const auto& t : a.scope.tracks) {
        if (t.empty() || t.size() > kMaxTrackNameBytes || hasControl(t)) return fail("orch.assign.scope", "track names are 1..64 bytes without control characters");
        if (!seen.insert(t).second) return fail("orch.assign.scope", "track '" + t + "' is listed twice");
    }
    if (a.constraints.size() > kMaxTaskConstraints) return fail("orch.assign.constraints", "a task has at most 32 constraints");
    if (auto e = validateConstraints(a.constraints); !e.ok()) return fail("orch.assign.constraints", e.message);
    if (a.baseRevision.isNull()) return fail("orch.assign.base", "an assignment needs a base revision");
    if (assignmentToJson(a).dump().size() > kMaxAssignmentJsonBytes) return fail("orch.assign.constraints", "the assignment exceeds 12 KiB");
    return okStatus();
}

Json assignmentToJson(const TaskAssignment& a) {
    Json j = Json::object();
    j["role"] = Json(a.role);
    j["providerProfile"] = Json(a.providerProfile);
    j["scope"] = footprint(a, false);
    j["baseRevision"] = Json(a.baseRevision.str());
    Json cs = Json::array();
    for (const auto& c : a.constraints) cs.push(constraintToJson(c));
    j["constraints"] = cs;
    j["seed"] = Json(a.seed);
    return j;
}

Result<TaskAssignment> assignmentFromJson(const Json& j) {
    if (!j.isObject() || !j["role"].isString() || !j["providerProfile"].isString() || !j["scope"].isObject() ||
        !j["baseRevision"].isString() || !j["constraints"].isArray() || !j["seed"].isInt() || !j["scope"]["tracks"].isArray())
        return fail("orch.assign.json", "malformed assignment");
    TaskAssignment a;
    a.role = j["role"].asString();
    a.providerProfile = j["providerProfile"].asString();
    auto region = regionFrom(j["scope"]["region"]);
    if (!region) return fail("orch.assign.json", "malformed assignment region");
    a.scope.region = *region;
    for (const auto& t : j["scope"]["tracks"].asArray()) {
        if (!t.isString()) return fail("orch.assign.json", "track names are strings");
        a.scope.tracks.push_back(t.asString());
    }
    auto base = ws::RevisionId::parse(j["baseRevision"].asString());
    if (!base.ok()) return fail("orch.assign.json", "malformed base revision");
    a.baseRevision = base.value();
    for (const auto& c : j["constraints"].asArray()) {
        auto parsed = constraintFromJson(c);
        if (!parsed) return fail("orch.assign.json", "malformed constraint");
        a.constraints.push_back(*parsed);
    }
    a.seed = j["seed"].asInt();
    if (auto s = validateAssignment(a); !s.ok()) return s.error();
    return a;
}

TaskAssignment initialAssignment(const PlannedTask& t, const ws::RevisionId& base, std::int64_t seed) {
    TaskAssignment a;
    a.role = t.role;
    a.scope.region = t.region;
    a.baseRevision = base;
    a.seed = seed;
    return a;
}

bool reassignableState(TaskState s) {
    return s == TaskState::Queued || s == TaskState::Ready || s == TaskState::Failed || s == TaskState::Interrupted || s == TaskState::Cancelled;
}

ws::EventRecord assignmentEvent(ws::IdGenerator& ids, const ws::TaskId& task, std::uint32_t version, const TaskAssignment& a,
                                const std::string& actor, const std::string& reason, ws::UtcTime at) {
    Json payload = Json::object();
    payload["version"] = Json(static_cast<std::int64_t>(version));
    payload["actor"] = Json(actor);
    payload["reason"] = Json(reason);
    payload["assignment"] = assignmentToJson(a);
    return ws::EventRecord{ids.next<ws::IdKind::Event>().value(), "task.assignment", task.str(), payload.dump(), at};
}

void mirrorAssignment(ws::TaskRecord& row, const TaskAssignment& a) {
    row.role = a.role;
    row.providerProfile = a.providerProfile;
    row.baseRevision = a.baseRevision;
    row.seed = a.seed;
    row.readSet = footprint(a, true).dump();
    row.writeSet = footprint(a, false).dump();
}

Result<std::vector<AssignmentRecord>> assignmentHistoryFrom(const ws::TaskId& task, const std::vector<ws::EventRecord>& events) {
    std::vector<AssignmentRecord> out;
    for (const auto& e : events) {
        if (e.kind != "task.assignment") continue;
        auto payload = Json::parse(e.payload);
        if (!payload.ok()) return fail("orch.session.corrupt", "unreadable assignment event");
        const Json& p = payload.value();
        auto a = assignmentFromJson(p["assignment"]);
        if (!a.ok()) return fail("orch.session.corrupt", "assignment event: " + a.error().message);
        const auto version = static_cast<std::uint32_t>(p["version"].asInt());
        if (version != out.size() + 1) return fail("orch.session.corrupt", "assignment versions are not 1, 2, ...");
        out.push_back(AssignmentRecord{task, version, a.value(), p["actor"].asString(), p["reason"].asString(), e.createdAt});
    }
    return out;
}

AssignmentService::AssignmentService(ws::WorkspaceStore& store, ws::IdGenerator& ids, Clock clock)
    : store_(&store), ids_(&ids), clock_(std::move(clock)) {}

Result<std::vector<AssignmentRecord>> AssignmentService::history(const ws::TaskId& task) {
    auto r = store_->read();
    if (!r.ok()) return r.error();
    auto row = r.value()->task(task);
    if (!row.ok()) return row.error();
    if (!row.value()) return fail("orch.session.not_found", "no task " + task.str());
    auto events = r.value()->eventsFor(task.str());
    if (!events.ok()) return events.error();
    return assignmentHistoryFrom(task, events.value());
}

Result<AssignmentRecord> AssignmentService::current(const ws::TaskId& task) {
    auto h = history(task);
    if (!h.ok()) return h.error();
    if (h.value().empty()) return fail("orch.session.corrupt", "task " + task.str() + " has no recorded assignment");
    return h.value().back();
}

Result<AssignmentRecord> AssignmentService::reassign(const ws::TaskId& task, std::uint32_t expectedVersion, TaskAssignment next,
                                                     const TaskActor& actor, std::string reason) {
    if (actor.kind == TaskActorKind::Agent) return fail("orch.assign.actor", "only the user or the system assigns tasks");
    if (auto s = checkTransitionReason(reason); !s.ok()) return s.error();
    auto tx = store_->write();
    if (!tx.ok()) return tx.error();
    auto stored = reassignIn(*tx.value(), task, expectedVersion, std::move(next), actor, std::move(reason));
    if (!stored.ok() || stored.value().version == expectedVersion) return stored;  // identical: nothing is stored
    if (auto s = tx.value()->commit(); !s.ok()) return s.error();
    return stored;
}

Result<AssignmentRecord> AssignmentService::reassignIn(ws::StoreTransaction& t, const ws::TaskId& task, std::uint32_t expectedVersion,
                                                       TaskAssignment next, const TaskActor& actor, std::string reason) {
    if (actor.kind == TaskActorKind::Agent) return fail("orch.assign.actor", "only the user or the system assigns tasks");
    if (auto s = checkTransitionReason(reason); !s.ok()) return s.error();
    auto row = t.task(task);
    if (!row.ok()) return row.error();
    if (!row.value()) return fail("orch.session.not_found", "no task " + task.str());
    auto view = loadSessionFrom(t, row.value()->session);
    if (!view.ok()) return view.error();
    const auto status = view.value().record.status;
    if (status == ws::SessionStatus::Completed || status == ws::SessionStatus::Cancelled)
        return fail("orch.session.closed", "the session is " + std::string(ws::sessionStatusName(status)));
    const SessionTaskView* tv = view.value().task(task);
    if (!reassignableState(tv->state))
        return fail("orch.assign.state", "task '" + tv->key + "' is " + std::string(taskStateName(tv->state)) + "; its outcome keeps its assignment");
    if (tv->assignmentVersion != expectedVersion)
        return fail("orch.assign.stale", "task '" + tv->key + "' is at assignment version " + std::to_string(tv->assignmentVersion) +
                                             "; the request expected " + std::to_string(expectedVersion));
    if (auto s = validateAssignment(next); !s.ok()) return s.error();
    if (actor.kind == TaskActorKind::System && !within(next.scope.region, tv->region))
        return fail("orch.assign.scope", "only the user may widen a task scope beyond its planned region");
    if (auto s = baseOnBranch(t, view.value().record.branch, next.baseRevision); !s.ok()) return s.error();
    if (next == tv->assignment) {
        auto events = t.eventsFor(task.str());
        if (!events.ok()) return events.error();
        auto h = assignmentHistoryFrom(task, events.value());
        if (!h.ok()) return h.error();
        if (h.value().empty()) return fail("orch.session.corrupt", "task " + task.str() + " has no recorded assignment");
        return h.value().back();
    }
    const ws::UtcTime at = clock_ ? clock_() : ws::utcNow();
    ws::TaskRecord updated = tv->record;
    mirrorAssignment(updated, next);
    updated.updatedAt = at;
    if (auto s = t.updateTask(updated); !s.ok()) return s.error();
    const std::uint32_t version = expectedVersion + 1;
    if (auto s = t.appendEvent(assignmentEvent(*ids_, task, version, next, actor.label(), reason, at)); !s.ok()) return s.error();
    return AssignmentRecord{task, version, std::move(next), actor.label(), std::move(reason), at};
}

}  // namespace mg::orch
