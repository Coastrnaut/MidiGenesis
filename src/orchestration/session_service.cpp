// Orchestration sessions (MG-359). See include/midigenesis/orchestration/session_service.h and
// specs/359-mg-359-session-lifecycle/contracts/session-service.md.
#include "midigenesis/orchestration/session_service.h"

#include <algorithm>
#include <map>

#include "midigenesis/core/json.h"

namespace mg::orch {

namespace {
using ws::SessionMode;
using ws::SessionStatus;

// The MG-319 tasks.status value of a lifecycle state (the MG-357 projection is total over TaskState).
ws::TaskStatus storeStatusOf(TaskState s) { return ws::taskStatusFromName(workspaceStatusOf(s)).value_or(ws::TaskStatus::Failed); }

Error fail(const char* code, std::string message) { return Error{code, std::move(message)}; }

constexpr DurableSessionStage kStages[] = {DurableSessionStage::Plan,   DurableSessionStage::Foundation, DurableSessionStage::Sections, DurableSessionStage::Arrangement,
                                    DurableSessionStage::Review, DurableSessionStage::Approval,   DurableSessionStage::Done};

int stageIndex(DurableSessionStage s) {
    for (int i = 0; i < 7; ++i)
        if (kStages[i] == s) return i;
    return 0;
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
    TaskRegion r = (j["song"].isBool() && j["song"].asBool())
                       ? TaskRegion::wholeSong()
                       : TaskRegion::section(j["label"].asString(), static_cast<int>(j["from"].asInt()), static_cast<int>(j["to"].asInt()));
    if (!validateRegion(r).ok()) return std::nullopt;
    return r;
}

std::string policyJson(DurableSessionStage stage, int checkpointSeconds, int maxRevisionRounds, std::uint64_t seed) {
    Json j = Json::object();
    j["schema"] = Json(kSessionPolicySchema);
    j["stage"] = Json(durableSessionStageName(stage));
    j["checkpointSeconds"] = Json(checkpointSeconds);
    j["maxRevisionRounds"] = Json(maxRevisionRounds);
    j["seed"] = Json(static_cast<std::int64_t>(seed));
    return j.dump();
}

std::string scopeJson(const PlannedTask& t, int queue) {
    Json j = Json::object();
    j["schema"] = Json(kTaskPlanSchema);
    j["key"] = Json(t.key);
    j["kind"] = Json(taskKindName(t.kind));
    j["region"] = regionJson(t.region);
    j["queue"] = Json(queue);
    return j.dump();
}

std::optional<TaskTransition> transitionFrom(const Json& j) {
    auto task = ws::TaskId::parse(j["task"].asString());
    auto from = taskStateFromName(j["from"].asString());
    auto to = taskStateFromName(j["to"].asString());
    if (!task.ok() || !from || !to || !j["sequence"].isInt() || !j["actor"].isString() || !j["reason"].isString()) return std::nullopt;
    return TaskTransition{task.value(), static_cast<std::uint32_t>(j["sequence"].asInt()), *from, *to, j["actor"].asString(), j["reason"].asString()};
}

bool sessionActorOk(const TaskActor& a) { return a.kind != TaskActorKind::Agent; }

Status validateConfig(const DurableSessionConfig& c) {
    if (c.brief.size() > kMaxBriefBytes) return fail("orch.session.config", "the brief is limited to 16 KiB");
    if (c.checkpointSeconds < 1 || c.checkpointSeconds > 3600) return fail("orch.session.config", "checkpoint seconds must be 1..3600");
    if (c.maxRevisionRounds < 0 || c.maxRevisionRounds > 10) return fail("orch.session.config", "revision rounds must be 0..10");
    if (c.branch.empty()) return fail("orch.session.config", "a session needs a target branch");
    return okStatus();
}

Result<ws::BranchRecord> findBranch(ws::StoreReader& r, std::string_view nameOrId) {
    auto bs = r.branches();
    if (!bs.ok()) return bs.error();
    for (const auto& b : bs.value())
        if (b.name == nameOrId || b.id.str() == nameOrId) return b;
    return fail("orch.session.branch", "unknown branch '" + std::string(nameOrId) + "'");
}

Result<ws::BranchRecord> branchById(ws::StoreReader& r, const ws::BranchId& id) {
    auto bs = r.branches();
    if (!bs.ok()) return bs.error();
    for (const auto& b : bs.value())
        if (b.id == id) return b;
    return fail("orch.session.corrupt", "session branch is missing");
}

Status modeAllowedOn(const ws::BranchRecord& b, SessionMode mode) {
    if (b.kind == ws::BranchKind::Main && mode != SessionMode::Guided)
        return fail("orch.session.branch", "collaborative and autonomous sessions work on a draft branch, never on main");
    return okStatus();
}

ws::EventRecord event(ws::IdGenerator& ids, std::string kind, std::string subject, const Json& payload, ws::UtcTime at) {
    return ws::EventRecord{ids.next<ws::IdKind::Event>().value(), std::move(kind), std::move(subject), payload.dump(), at};
}

}  // namespace

std::string_view durableSessionStageName(DurableSessionStage s) {
    switch (s) {
        case DurableSessionStage::Plan: return "plan";
        case DurableSessionStage::Foundation: return "foundation";
        case DurableSessionStage::Sections: return "sections";
        case DurableSessionStage::Arrangement: return "arrangement";
        case DurableSessionStage::Review: return "review";
        case DurableSessionStage::Approval: return "approval";
        case DurableSessionStage::Done: return "done";
    }
    return "plan";
}

std::optional<DurableSessionStage> durableSessionStageFromName(std::string_view name) {
    for (auto s : kStages)
        if (durableSessionStageName(s) == name) return s;
    return std::nullopt;
}

const SessionTaskView* SessionView::task(std::string_view key) const {
    for (const auto& t : tasks)
        if (t.key == key) return &t;
    return nullptr;
}
const SessionTaskView* SessionView::task(const ws::TaskId& id) const {
    for (const auto& t : tasks)
        if (t.record.id == id) return &t;
    return nullptr;
}

Result<SessionView> loadSessionFrom(ws::StoreReader& reader, const ws::SessionId& id) {
    auto rec = reader.session(id);
    if (!rec.ok()) return rec.error();
    if (!rec.value()) return fail("orch.session.not_found", "no session " + id.str());
    SessionView v;
    v.record = *rec.value();
    auto policy = Json::parse(v.record.policy);
    if (!policy.ok() || policy.value()["schema"].asString() != kSessionPolicySchema) return fail("orch.session.corrupt", "session policy is unreadable");
    auto stage = durableSessionStageFromName(policy.value()["stage"].asString());
    if (!stage) return fail("orch.session.corrupt", "unknown session stage");
    v.stage = *stage;
    v.checkpointSeconds = static_cast<int>(policy.value()["checkpointSeconds"].asInt());
    v.maxRevisionRounds = static_cast<int>(policy.value()["maxRevisionRounds"].asInt());
    v.seed = static_cast<std::uint64_t>(policy.value()["seed"].asInt());
    if (v.record.briefHash) {
        auto brief = reader.blobs().get(*v.record.briefHash, ws::BlobKind::Brief);
        if (!brief.ok()) return fail("orch.session.corrupt", "session brief: " + brief.error().message);
        v.brief = brief.value();
    }

    auto tasks = reader.tasks(id);
    if (!tasks.ok()) return tasks.error();
    auto deps = reader.taskDependencies(id);
    if (!deps.ok()) return deps.error();
    std::map<ws::TaskId, std::string> keyOf;
    for (const auto& t : tasks.value()) {
        auto scope = Json::parse(t.scope);
        if (!scope.ok() || scope.value()["schema"].asString() != kTaskPlanSchema) return fail("orch.session.corrupt", "task scope is unreadable");
        const Json& s = scope.value();
        auto kind = taskKindFromName(s["kind"].asString());
        auto region = regionFrom(s["region"]);
        if (!kind || !region || !s["queue"].isInt()) return fail("orch.session.corrupt", "task plan data is invalid");
        SessionTaskView tv;
        tv.record = t;
        tv.key = s["key"].asString();
        tv.kind = *kind;
        tv.region = *region;
        tv.queue = static_cast<int>(s["queue"].asInt());
        keyOf[t.id] = tv.key;
        v.tasks.push_back(std::move(tv));
    }
    std::stable_sort(v.tasks.begin(), v.tasks.end(), [](const SessionTaskView& a, const SessionTaskView& b) { return a.queue < b.queue; });
    for (const auto& d : deps.value()) {
        auto kt = keyOf.find(d.task), kd = keyOf.find(d.dependsOn);
        if (kt == keyOf.end() || kd == keyOf.end()) return fail("orch.session.corrupt", "dependency outside the session");
        for (auto& tv : v.tasks)
            if (tv.record.id == d.task) tv.prerequisites.push_back(kd->second);
    }
    for (auto& tv : v.tasks) {
        PlannedTask p{tv.key, tv.kind, tv.region, tv.record.role, tv.prerequisites};
        if (auto s = v.graph.addTask(p); !s.ok()) return fail("orch.session.corrupt", "stored plan is invalid: " + s.error().message);

        auto evs = reader.eventsFor(tv.record.id.str());
        if (!evs.ok()) return evs.error();
        std::optional<std::int64_t> intentAfter;
        for (const auto& e : evs.value()) {
            auto payload = Json::parse(e.payload);
            if (!payload.ok()) return fail("orch.session.corrupt", "unreadable task event");
            if (e.kind == "task.transition") {
                auto tr = transitionFrom(payload.value());
                if (!tr) return fail("orch.session.corrupt", "malformed transition event");
                tv.history.push_back(*tr);
            } else if (e.kind == "task.dispatch_intent") {
                intentAfter = payload.value()["afterSequence"].asInt();
            }
        }
        auto assignments = assignmentHistoryFrom(tv.record.id, evs.value());
        if (!assignments.ok()) return assignments.error();
        if (!assignments.value().empty()) {
            const auto& cur = assignments.value().back();
            const TaskAssignment& a = cur.assignment;
            if (a.role != tv.record.role || a.providerProfile != tv.record.providerProfile || a.baseRevision != tv.record.baseRevision ||
                a.seed != tv.record.seed)
                return fail("orch.session.corrupt", "task '" + tv.key + "' row does not match its assignment version " + std::to_string(cur.version));
            tv.assignment = a;
            tv.assignmentVersion = cur.version;
        }
        auto state = replayTaskHistory(tv.record.id, tv.history);
        if (!state.ok()) return fail("orch.session.corrupt", "task '" + tv.key + "': " + state.error().message);
        tv.state = state.value();
        if (storeStatusOf(tv.state) != tv.record.status)
            return fail("orch.session.corrupt", "task '" + tv.key + "' status '" + std::string(ws::taskStatusName(tv.record.status)) + "' does not match its history (" +
                                                    std::string(taskStateName(tv.state)) + ")");
        tv.dispatchIntent = tv.state == TaskState::Running && intentAfter && *intentAfter == static_cast<std::int64_t>(tv.history.size());
    }
    return v;
}

SessionService::SessionService(ws::WorkspaceStore& store, ws::IdGenerator& ids, Clock clock) : store_(&store), ids_(&ids), clock_(std::move(clock)) {}

ws::UtcTime SessionService::now() const { return clock_ ? clock_() : ws::utcNow(); }

namespace {
// One planned task: queued, offline, on `head`, with assignment version 1 (MG-360: default role, planned region, no
// constraints).
Result<ws::TaskId> insertPlannedTask(ws::StoreTransaction& t, ws::IdGenerator& ids, const ws::SessionId& session, const PlannedTask& p, std::size_t queue,
                                     const ws::RevisionId& head, std::int64_t seed, const TaskActor& actor, ws::UtcTime at) {
    auto tid = ids.next<ws::IdKind::Task>();
    if (!tid.ok()) return tid.error();
    ws::TaskRecord tr;
    tr.id = tid.value();
    tr.session = session;
    tr.role = p.role;
    tr.scope = scopeJson(p, static_cast<int>(queue));
    tr.baseRevision = head;
    tr.providerProfile = "offline";
    tr.seed = seed;
    tr.status = storeStatusOf(TaskState::Queued);
    tr.createdAt = tr.updatedAt = at;
    const TaskAssignment initial = initialAssignment(p, tr.baseRevision, tr.seed);
    mirrorAssignment(tr, initial);
    if (auto s = t.insertTask(tr); !s.ok()) return s.error();
    if (auto s = t.appendEvent(assignmentEvent(ids, tr.id, 1, initial, actor.label(), "initial plan", at)); !s.ok()) return s.error();
    return tid;
}
}  // namespace

Result<SessionView> SessionService::create(const DurableSessionConfig& config, const TaskGraph& plan, const TaskActor& actor) {
    if (!sessionActorOk(actor)) return fail("orch.session.actor", "only the user or the system may start a session");
    if (auto s = validateConfig(config); !s.ok()) return s.error();
    auto tx = store_->write();
    if (!tx.ok()) return tx.error();
    auto id = createIn(*tx.value(), config, plan, actor);
    if (!id.ok()) return id.error();
    if (auto s = tx.value()->commit(); !s.ok()) return s.error();
    tx.value().reset();  // a store has one transaction at a time: release it before reading
    return load(id.value());
}

Result<ws::SessionId> SessionService::createIn(ws::StoreTransaction& t, const DurableSessionConfig& config, const TaskGraph& plan,
                                               const TaskActor& actor) {
    if (!sessionActorOk(actor)) return fail("orch.session.actor", "only the user or the system may start a session");
    if (auto s = validateConfig(config); !s.ok()) return s.error();
    auto branch = findBranch(t, config.branch);
    if (!branch.ok()) return branch.error();
    if (auto s = modeAllowedOn(branch.value(), config.mode); !s.ok()) return s.error();
    if (!branch.value().head) return fail("orch.session.branch", "the target branch has no head revision");
    const ws::UtcTime at = now();
    auto sid = ids_->next<ws::IdKind::Session>();
    if (!sid.ok()) return sid.error();

    ws::WorkspaceSessionRecord rec;
    rec.id = sid.value();
    rec.branch = branch.value().id;
    rec.mode = config.mode;
    rec.policy = policyJson(config.stage, config.checkpointSeconds, config.maxRevisionRounds, config.seed);
    rec.status = SessionStatus::Active;
    rec.createdAt = rec.updatedAt = at;
    if (!config.brief.empty()) {
        auto put = t.writeBlobs().put(ws::BlobKind::Brief, config.brief);
        if (!put.ok()) return put.error();
        rec.briefHash = put.value().ref.hash;
    }
    if (auto s = t.insertSession(rec); !s.ok()) return s.error();

    std::map<std::string, ws::TaskId, std::less<>> idOf;
    const auto order = plan.topologicalOrder();
    for (std::size_t q = 0; q < order.size(); ++q) {
        const PlannedTask* p = plan.find(order[q]);
        auto tid = insertPlannedTask(t, *ids_, rec.id, *p, q, *branch.value().head, static_cast<std::int64_t>(config.seed) + static_cast<std::int64_t>(q), actor, at);
        if (!tid.ok()) return tid.error();
        idOf.emplace(p->key, tid.value());
        for (const auto& pre : p->prerequisites)
            if (auto s = t.insertTaskDependency({tid.value(), idOf.at(pre)}); !s.ok()) return s.error();
    }
    Json payload = Json::object();
    payload["mode"] = Json(ws::sessionModeName(config.mode));
    payload["branch"] = Json(rec.branch.str());
    payload["tasks"] = Json(static_cast<std::int64_t>(order.size()));
    payload["actor"] = Json(actor.label());
    if (auto s = t.appendEvent(event(*ids_, "session.created", rec.id.str(), payload, at)); !s.ok()) return s.error();
    return rec.id;
}

Result<ws::TaskId> SessionService::addTask(const ws::SessionId& session, const PlannedTask& task, std::uint64_t seed, const TaskActor& actor) {
    if (!sessionActorOk(actor)) return fail("orch.session.actor", "only the user or the system may extend a session");
    auto tx = store_->write();
    if (!tx.ok()) return tx.error();
    auto& t = *tx.value();
    auto view = loadSessionFrom(t, session);
    if (!view.ok()) return view.error();
    if (view.value().record.status != SessionStatus::Active) return fail("orch.session.closed", "only an active session takes a new task");
    if (auto s = view.value().graph.addTask(task); !s.ok()) return s.error();  // key, region and prerequisites
    auto branch = findBranch(t, view.value().record.branch.str());
    if (!branch.ok()) return branch.error();
    if (!branch.value().head) return fail("orch.session.branch", "the target branch has no head revision");
    const ws::UtcTime at = now();
    int last = -1;
    for (const auto& existing : view.value().tasks) last = std::max(last, existing.queue);
    auto tid = insertPlannedTask(t, *ids_, session, task, static_cast<std::size_t>(last + 1), *branch.value().head, static_cast<std::int64_t>(seed), actor, at);
    if (!tid.ok()) return tid.error();
    for (const auto& pre : task.prerequisites)
        if (auto s = t.insertTaskDependency({tid.value(), view.value().task(pre)->record.id}); !s.ok()) return s.error();
    Json payload = Json::object();
    payload["key"] = Json(task.key);
    payload["task"] = Json(tid.value().str());
    payload["actor"] = Json(actor.label());
    if (auto s = t.appendEvent(event(*ids_, "session.task_added", session.str(), payload, at)); !s.ok()) return s.error();
    if (auto s = t.commit(); !s.ok()) return s.error();
    return tid;
}

Result<SessionView> SessionService::load(const ws::SessionId& id) {
    auto r = store_->read();
    if (!r.ok()) return r.error();
    return loadSessionFrom(*r.value(), id);
}

Result<std::vector<ws::WorkspaceSessionRecord>> SessionService::list() {
    auto r = store_->read();
    if (!r.ok()) return r.error();
    return r.value()->sessions();
}

namespace {
// Applies one validated move inside an open transaction (task record + event).
Result<TaskTransition> applyMove(ws::StoreTransaction& t, ws::IdGenerator& ids, const SessionTaskView& task, TaskState to, const TaskActor& actor,
                                 std::string reason, ws::UtcTime at) {
    auto tr = makeTaskTransition(task.record.id, task.transitionCount() + 1, task.state, to, actor, std::move(reason));
    if (!tr.ok()) return tr.error();
    ws::TaskRecord rec = task.record;
    rec.status = storeStatusOf(to);
    rec.reason = tr.value().reason;
    rec.updatedAt = at;
    if (auto s = t.updateTask(rec); !s.ok()) return s.error();
    if (auto s = t.appendEvent(event(ids, "task.transition", rec.id.str(), taskTransitionToJson(tr.value()), at)); !s.ok()) return s.error();
    return tr;
}

bool closed(SessionStatus s) { return s == SessionStatus::Completed || s == SessionStatus::Cancelled; }
}  // namespace

Result<TaskTransition> SessionService::transition(const ws::TaskId& task, TaskState expectedFrom, std::uint32_t expectedCount, TaskState to,
                                                  const TaskActor& actor, std::string reason,
                                                  const std::function<Status(ws::StoreTransaction&)>& alsoInTransaction) {
    auto tx = store_->write();
    if (!tx.ok()) return tx.error();
    auto& t = *tx.value();
    auto moved = transitionIn(t, task, expectedFrom, expectedCount, to, actor, std::move(reason));
    if (!moved.ok()) return moved.error();
    if (alsoInTransaction)
        if (auto s = alsoInTransaction(t); !s.ok()) return s.error();
    if (auto s = t.commit(); !s.ok()) return s.error();
    return moved;
}

Result<TaskTransition> SessionService::transitionIn(ws::StoreTransaction& t, const ws::TaskId& task, TaskState expectedFrom,
                                                    std::uint32_t expectedCount, TaskState to, const TaskActor& actor, std::string reason) {
    auto rec = t.task(task);
    if (!rec.ok()) return rec.error();
    if (!rec.value()) return fail("orch.session.not_found", "no task " + task.str());
    auto view = loadSessionFrom(t, rec.value()->session);
    if (!view.ok()) return view.error();
    const SessionStatus st = view.value().record.status;
    if (closed(st)) return fail("orch.session.closed", "the session is " + std::string(ws::sessionStatusName(st)));
    if ((st == SessionStatus::Paused || st == SessionStatus::Interrupted) && actor.kind != TaskActorKind::User &&
        !(actor.kind == TaskActorKind::System && to == TaskState::Cancelled))
        return fail("orch.session.paused", "the session is " + std::string(ws::sessionStatusName(st)) + "; only the user may change tasks");
    const SessionTaskView* tv = view.value().task(task);
    if (tv->state != expectedFrom || tv->transitionCount() != expectedCount)
        return fail("orch.session.stale", "task '" + tv->key + "' is " + std::string(taskStateName(tv->state)) + " after " +
                                              std::to_string(tv->transitionCount()) + " moves; the request expected " +
                                              std::string(taskStateName(expectedFrom)) + " after " + std::to_string(expectedCount));
    return applyMove(t, *ids_, *tv, to, actor, std::move(reason), now());
}

Status SessionService::markDispatchIntent(const ws::TaskId& task, std::uint32_t expectedCount) {
    auto tx = store_->write();
    if (!tx.ok()) return tx.error();
    auto& t = *tx.value();
    auto rec = t.task(task);
    if (!rec.ok()) return rec.error();
    if (!rec.value()) return fail("orch.session.not_found", "no task " + task.str());
    auto view = loadSessionFrom(t, rec.value()->session);
    if (!view.ok()) return view.error();
    if (closed(view.value().record.status)) return fail("orch.session.closed", "the session is closed");
    const SessionTaskView* tv = view.value().task(task);
    if (tv->transitionCount() != expectedCount) return fail("orch.session.stale", "task '" + tv->key + "' changed since it was read");
    if (tv->state != TaskState::Running) return fail("orch.session.dispatch", "a dispatch intent needs a running task");
    Json payload = Json::object();
    payload["afterSequence"] = Json(static_cast<std::int64_t>(expectedCount));
    if (auto s = t.appendEvent(event(*ids_, "task.dispatch_intent", task.str(), payload, now())); !s.ok()) return s;
    return t.commit();
}

namespace {
Status writeSession(ws::StoreTransaction& t, ws::IdGenerator& ids, SessionView& v, const std::string& kind, const std::string& from,
                    const std::string& to, const TaskActor& actor, const std::string& reason, ws::UtcTime at) {
    v.record.updatedAt = at;
    if (auto s = t.updateSession(v.record); !s.ok()) return s;
    Json payload = Json::object();
    payload["from"] = Json(from);
    payload["to"] = Json(to);
    payload["actor"] = Json(actor.label());
    if (!reason.empty()) payload["reason"] = Json(reason);
    return t.appendEvent(event(ids, kind, v.record.id.str(), payload, at));
}
}  // namespace

Status SessionService::setStage(const ws::SessionId& id, DurableSessionStage stage, const TaskActor& actor) {
    if (!sessionActorOk(actor)) return fail("orch.session.actor", "agents cannot change the session stage");
    auto tx = store_->write();
    if (!tx.ok()) return tx.error();
    auto& t = *tx.value();
    auto view = loadSessionFrom(t, id);
    if (!view.ok()) return view.error();
    auto& v = view.value();
    if (closed(v.record.status)) return fail("orch.session.closed", "the session is closed");
    if (stage == v.stage) return okStatus();
    if (actor.kind == TaskActorKind::System && stageIndex(stage) != stageIndex(v.stage) + 1)
        return fail("orch.session.stage", "the system advances the stage one step at a time");
    const std::string from(durableSessionStageName(v.stage));
    v.record.policy = policyJson(stage, v.checkpointSeconds, v.maxRevisionRounds, v.seed);
    if (auto s = writeSession(t, *ids_, v, "session.stage", from, std::string(durableSessionStageName(stage)), actor, {}, now()); !s.ok()) return s;
    return t.commit();
}

Status SessionService::setMode(const ws::SessionId& id, SessionMode mode, const TaskActor& actor) {
    auto tx = store_->write();
    if (!tx.ok()) return tx.error();
    if (auto s = setModeIn(*tx.value(), id, mode, actor); !s.ok()) return s;
    return tx.value()->commit();
}

Status SessionService::setModeIn(ws::StoreTransaction& t, const ws::SessionId& id, SessionMode mode, const TaskActor& actor) {
    if (actor.kind != TaskActorKind::User) return fail("orch.session.actor", "only the user changes the session mode");
    auto view = loadSessionFrom(t, id);
    if (!view.ok()) return view.error();
    auto& v = view.value();
    if (closed(v.record.status)) return fail("orch.session.closed", "the session is closed");
    auto branch = branchById(t, v.record.branch);
    if (!branch.ok()) return branch.error();
    if (auto s = modeAllowedOn(branch.value(), mode); !s.ok()) return s;
    if (mode == v.record.mode) return okStatus();
    const std::string from(ws::sessionModeName(v.record.mode));
    v.record.mode = mode;
    return writeSession(t, *ids_, v, "session.mode", from, std::string(ws::sessionModeName(mode)), actor, {}, now());
}

Status commitDecision(std::unique_ptr<ws::StoreTransaction> tx, ws::WorkspaceStore& store, const ws::EventId& event, const std::string& subject) {
    const Status committed = tx->commit();
    if (committed.ok()) return committed;
    tx.reset();
    auto reader = store.read();
    if (!reader.ok()) return committed;
    auto events = reader.value()->eventsFor(subject);
    if (!events.ok()) return committed;
    for (const auto& e : events.value())
        if (e.id == event) return okStatus();
    return committed;
}

namespace {
Status statusChange(ws::StoreTransaction& t, ws::IdGenerator& ids, SessionView& v, SessionStatus to, const TaskActor& actor,
                    const std::string& reason, ws::UtcTime at) {
    const std::string from(ws::sessionStatusName(v.record.status));
    v.record.status = to;
    return writeSession(t, ids, v, "session.status", from, std::string(ws::sessionStatusName(to)), actor, reason, at);
}
}  // namespace

Status SessionService::pause(const ws::SessionId& id, const TaskActor& actor) {
    if (actor.kind != TaskActorKind::User) return fail("orch.session.actor", "only the user pauses a session");
    auto tx = store_->write();
    if (!tx.ok()) return tx.error();
    auto view = loadSessionFrom(*tx.value(), id);
    if (!view.ok()) return view.error();
    if (closed(view.value().record.status)) return fail("orch.session.closed", "the session is closed");
    if (view.value().record.status != SessionStatus::Active) return fail("orch.session.status", "only an active session can be paused");
    if (auto s = statusChange(*tx.value(), *ids_, view.value(), SessionStatus::Paused, actor, {}, now()); !s.ok()) return s;
    return tx.value()->commit();
}

Status SessionService::resume(const ws::SessionId& id, const TaskActor& actor) {
    if (actor.kind != TaskActorKind::User) return fail("orch.session.actor", "only the user resumes a session");
    auto tx = store_->write();
    if (!tx.ok()) return tx.error();
    auto view = loadSessionFrom(*tx.value(), id);
    if (!view.ok()) return view.error();
    const SessionStatus st = view.value().record.status;
    if (closed(st)) return fail("orch.session.closed", "the session is closed");
    if (st != SessionStatus::Paused && st != SessionStatus::Interrupted)
        return fail("orch.session.status", "only a paused or interrupted session can be resumed");
    if (auto s = statusChange(*tx.value(), *ids_, view.value(), SessionStatus::Active, actor, {}, now()); !s.ok()) return s;
    return tx.value()->commit();
}

Status SessionService::cancel(const ws::SessionId& id, const TaskActor& actor, std::string reason) {
    if (!sessionActorOk(actor)) return fail("orch.session.actor", "agents cannot cancel a session");
    if (auto s = checkTransitionReason(reason); !s.ok()) return s;
    auto tx = store_->write();
    if (!tx.ok()) return tx.error();
    auto& t = *tx.value();
    auto view = loadSessionFrom(t, id);
    if (!view.ok()) return view.error();
    auto& v = view.value();
    if (closed(v.record.status)) return fail("orch.session.closed", "the session is already closed");
    const ws::UtcTime at = now();
    for (const auto& tv : v.tasks)
        if (!isFinalTaskState(tv.state))
            if (auto m = applyMove(t, *ids_, tv, TaskState::Cancelled, actor, "session cancelled: " + reason, at); !m.ok()) return m.error();
    if (auto s = statusChange(t, *ids_, v, SessionStatus::Cancelled, actor, reason, at); !s.ok()) return s;
    return t.commit();
}

Status SessionService::complete(const ws::SessionId& id, const TaskActor& actor) {
    if (!sessionActorOk(actor)) return fail("orch.session.actor", "agents cannot complete a session");
    auto tx = store_->write();
    if (!tx.ok()) return tx.error();
    auto view = loadSessionFrom(*tx.value(), id);
    if (!view.ok()) return view.error();
    auto& v = view.value();
    if (closed(v.record.status)) return fail("orch.session.closed", "the session is closed");
    if (v.record.status == SessionStatus::Interrupted) return fail("orch.session.status", "resume the interrupted session first");
    for (const auto& tv : v.tasks)
        if (!isFinalTaskState(tv.state) && !isAnswerTask(tv.key)) return fail("orch.session.incomplete", "task '" + tv.key + "' is " + std::string(taskStateName(tv.state)));
    if (auto s = statusChange(*tx.value(), *ids_, v, SessionStatus::Completed, actor, {}, now()); !s.ok()) return s;
    return tx.value()->commit();
}

Result<RecoveryReport> SessionService::recoverAfterRestart(const ws::SessionId& id) {
    if (store_->readOnly()) {
        // Report what recovery would record; a read-only workspace is never written.
        auto view = load(id);
        if (!view.ok()) return view.error();
        RecoveryReport report;
        report.stored = false;
        for (const auto& tv : view.value().tasks)
            if (auto target = restartTarget(tv.state, tv.dispatchIntent)) report.moved.emplace_back(tv.record.id, *target);
        const auto st = view.value().record.status;
        report.sessionInterrupted = !report.moved.empty() && (st == SessionStatus::Active || st == SessionStatus::Paused);
        return report;
    }
    {   // MG-5402: with nothing to record it takes no write lock, so another program that holds the song can't make it fail
        auto view = load(id);
        if (!view.ok()) return view.error();
        const auto& tasks = view.value().tasks;
        if (std::none_of(tasks.begin(), tasks.end(), [](const auto& tv) { return restartTarget(tv.state, tv.dispatchIntent).has_value(); }))
            return RecoveryReport{};
    }
    auto tx = store_->write();
    if (!tx.ok()) return tx.error();
    auto& t = *tx.value();
    auto view = loadSessionFrom(t, id);
    if (!view.ok()) return view.error();
    auto& v = view.value();
    RecoveryReport report;
    const ws::UtcTime at = now();
    for (const auto& tv : v.tasks) {
        auto target = restartTarget(tv.state, tv.dispatchIntent);
        if (!target) continue;
        const std::string reason = tv.dispatchIntent ? "restart: a provider request may have been sent before the app stopped"
                                                     : "restart: the app stopped while this task was running";
        if (auto m = applyMove(t, *ids_, tv, *target, TaskActor::systemActor(), reason, at); !m.ok()) return m.error();
        report.moved.emplace_back(tv.record.id, *target);
    }
    if (report.moved.empty()) return report;  // nothing to record; the transaction rolls back
    if (v.record.status == SessionStatus::Active || v.record.status == SessionStatus::Paused) {
        if (auto s = statusChange(t, *ids_, v, SessionStatus::Interrupted, TaskActor::systemActor(), "restart recovery", at); !s.ok()) return s.error();
        report.sessionInterrupted = true;
    }
    if (auto s = t.commit(); !s.ok()) return s.error();
    return report;
}

}  // namespace mg::orch
