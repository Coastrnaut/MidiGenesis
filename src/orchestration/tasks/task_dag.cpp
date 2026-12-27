// Task DAG (MG-358). See include/midigenesis/orchestration/task_dag.h and specs/358-mg-358-task-dag/contracts/task-dag.md.
#include "midigenesis/orchestration/task_dag.h"

#include <algorithm>
#include <cstdio>
#include <set>

#include "midigenesis/orchestration/role.h"

namespace mg::orch {

namespace {
using K = TaskKind;

Error fail(const char* code, std::string message) { return Error{code, std::move(message)}; }

bool hasControl(std::string_view s) {
    for (unsigned char c : s)
        if (c < 0x20 || c == 0x7f) return true;
    return false;
}

Json regionToJson(const TaskRegion& r) {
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

Result<TaskRegion> regionFromJson(const Json& j) {
    if (!j.isObject()) return fail("orch.dag.json", "region must be an object");
    if (j["song"].isBool() && j["song"].asBool()) return TaskRegion::wholeSong();
    if (!j["label"].isString() || !j["from"].isNumber() || !j["to"].isNumber())
        return fail("orch.dag.json", "a section region needs label, from and to");
    TaskRegion r = TaskRegion::section(j["label"].asString(), static_cast<int>(j["from"].asInt()), static_cast<int>(j["to"].asInt()));
    if (auto s = validateRegion(r); !s.ok()) return s.error();
    return r;
}
}  // namespace

const std::array<TaskKind, kTaskKindCount>& allTaskKinds() {
    static const std::array<TaskKind, kTaskKindCount> all = {K::Form, K::Harmony, K::Motif, K::Bass, K::Rhythm, K::Orchestration, K::Expression, K::Review};
    return all;
}

std::string_view taskKindName(TaskKind k) {
    switch (k) {
        case K::Form: return "form";
        case K::Harmony: return "harmony";
        case K::Motif: return "motif";
        case K::Bass: return "bass";
        case K::Rhythm: return "rhythm";
        case K::Orchestration: return "orchestration";
        case K::Expression: return "expression";
        case K::Review: return "review";
    }
    return "form";
}

std::optional<TaskKind> taskKindFromName(std::string_view name) {
    for (auto k : allTaskKinds())
        if (taskKindName(k) == name) return k;
    return std::nullopt;
}

std::string_view roleForTaskKind(TaskKind k) {
    switch (k) {
        case K::Form: return "form_specialist";
        case K::Harmony: return "harmony_specialist";
        case K::Motif: return "melody_specialist";
        case K::Bass: return "bass_specialist";
        case K::Rhythm: return "rhythm_specialist";
        case K::Orchestration: return "orchestrator";
        case K::Expression: return "expression_specialist";
        case K::Review: return "reviewer";
    }
    return "reviewer";
}

const std::vector<TaskKind>& prerequisiteKinds(TaskKind k) {
    static const std::vector<TaskKind> none, form{K::Form}, formHarmony{K::Form, K::Harmony}, harmonyMotif{K::Harmony, K::Motif},
        orchestration{K::Harmony, K::Motif, K::Bass, K::Rhythm}, expression{K::Orchestration}, review{K::Expression};
    switch (k) {
        case K::Form: return none;
        case K::Harmony: return form;
        case K::Motif: return formHarmony;
        case K::Bass: return harmonyMotif;
        case K::Rhythm: return form;
        case K::Orchestration: return orchestration;
        case K::Expression: return expression;
        case K::Review: return review;
    }
    return none;
}

bool TaskRegion::overlaps(const TaskRegion& o) const {
    if (song || o.song) return true;
    return fromBar <= o.toBar && o.fromBar <= toBar;
}

Status validateRegion(const TaskRegion& r) {
    if (r.song) {
        if (!r.label.empty() || r.fromBar != 0 || r.toBar != 0) return fail("orch.dag.region", "a whole-song region has no label or bars");
        return okStatus();
    }
    if (r.label.empty() || r.label.size() > kMaxRegionLabelBytes || hasControl(r.label))
        return fail("orch.dag.region", "a section label is 1..64 bytes without control characters");
    if (r.fromBar < 1 || r.toBar > kMaxPlanBar || r.fromBar > r.toBar)
        return fail("orch.dag.region", "section bars must satisfy 1 <= from <= to <= 100000");
    return okStatus();
}

bool isValidPlanKey(std::string_view key) {
    if (key.empty() || key.size() > 96) return false;
    auto lowerDigit = [](char c) { return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9'); };
    if (!lowerDigit(key.front())) return false;
    for (char c : key)
        if (!lowerDigit(c) && c != '_' && c != '.' && c != ':' && c != '@' && c != '-') return false;
    return true;
}

// ---------------- graph ----------------

std::optional<std::size_t> TaskGraph::indexOf(std::string_view key) const {
    auto it = index_.find(key);
    if (it == index_.end()) return std::nullopt;
    return it->second;
}

const PlannedTask* TaskGraph::find(std::string_view key) const {
    auto i = indexOf(key);
    return i ? &tasks_[*i] : nullptr;
}

std::size_t TaskGraph::edgeCount() const {
    std::size_t n = 0;
    for (const auto& t : tasks_) n += t.prerequisites.size();
    return n;
}

Status TaskGraph::addTask(PlannedTask task) {
    if (!isValidPlanKey(task.key)) return fail("orch.dag.key", "plan key '" + task.key + "' does not match [a-z0-9][a-z0-9_.:@-]{0,95}");
    if (index_.count(task.key)) return fail("orch.dag.duplicate", "plan key '" + task.key + "' is already used");
    if (tasks_.size() >= kMaxPlannedTasks) return fail("orch.dag.limit", "a plan holds at most 512 tasks");
    if (auto s = validateRegion(task.region); !s.ok()) return s;
    if (!findRoleProfile(task.role)) return fail("orch.dag.role", "role '" + task.role + "' is not a built-in role profile");
    if (task.optional && (task.fallback.empty() || task.fallback.size() > kMaxFallbackBytes))
        return fail("orch.dag.fallback", "optional task '" + task.key + "' needs a planned fallback of 1..200 bytes");
    if (!task.optional && !task.fallback.empty())
        return fail("orch.dag.fallback", "task '" + task.key + "' is required, so it has no fallback");
    std::vector<std::string> prereqs;
    for (auto& p : task.prerequisites) {
        if (p == task.key) return fail("orch.dag.self", "task '" + task.key + "' cannot depend on itself");
        if (!index_.count(p)) return fail("orch.dag.unknown", "unknown prerequisite '" + p + "'");
        if (std::find(prereqs.begin(), prereqs.end(), p) == prereqs.end()) prereqs.push_back(p);
    }
    if (prereqs.size() > kMaxPrerequisites) return fail("orch.dag.limit", "a task has at most 64 prerequisites");
    task.prerequisites = std::move(prereqs);
    index_.emplace(task.key, tasks_.size());
    tasks_.push_back(std::move(task));
    return okStatus();
}

std::vector<std::size_t> TaskGraph::path(std::size_t from, std::size_t to) const {
    // Depth-first over prerequisite links, deterministic (prerequisite order).
    std::vector<int> parent(tasks_.size(), -1);
    std::vector<bool> seen(tasks_.size(), false);
    std::vector<std::size_t> stack{from};
    seen[from] = true;
    while (!stack.empty()) {
        const std::size_t cur = stack.back();
        stack.pop_back();
        if (cur == to) {
            std::vector<std::size_t> out;
            for (std::size_t x = to;; x = static_cast<std::size_t>(parent[x])) {
                out.push_back(x);
                if (x == from) break;
            }
            std::reverse(out.begin(), out.end());
            return out;
        }
        const auto& pre = tasks_[cur].prerequisites;
        for (auto it = pre.rbegin(); it != pre.rend(); ++it) {
            const std::size_t n = index_.find(*it)->second;
            if (!seen[n]) {
                seen[n] = true;
                parent[n] = static_cast<int>(cur);
                stack.push_back(n);
            }
        }
    }
    return {};
}

Status TaskGraph::addDependency(std::string_view task, std::string_view dependsOn) {
    const auto t = indexOf(task), d = indexOf(dependsOn);
    if (!t) return fail("orch.dag.unknown", "unknown task '" + std::string(task) + "'");
    if (!d) return fail("orch.dag.unknown", "unknown prerequisite '" + std::string(dependsOn) + "'");
    if (*t == *d) return fail("orch.dag.self", "task '" + std::string(task) + "' cannot depend on itself");
    auto& pre = tasks_[*t].prerequisites;
    if (std::find(pre.begin(), pre.end(), dependsOn) != pre.end()) return okStatus();  // idempotent
    if (pre.size() >= kMaxPrerequisites) return fail("orch.dag.limit", "a task has at most 64 prerequisites");
    // task -> dependsOn closes a cycle iff task is already reachable from dependsOn.
    const auto loop = path(*d, *t);
    if (!loop.empty()) {
        std::string text = std::string(task);
        for (auto i : loop) text += " -> " + tasks_[i].key;
        return fail("orch.dag.cycle", "dependency would create a cycle: " + text);
    }
    pre.emplace_back(dependsOn);
    return okStatus();
}

std::vector<std::string> TaskGraph::topologicalOrder() const {
    const std::size_t n = tasks_.size();
    std::vector<std::size_t> pending(n);
    std::vector<std::vector<std::size_t>> dependents(n);
    for (std::size_t i = 0; i < n; ++i) {
        pending[i] = tasks_[i].prerequisites.size();
        for (const auto& p : tasks_[i].prerequisites) dependents[index_.find(p)->second].push_back(i);
    }
    std::set<std::size_t> available;  // ordered by insertion index
    for (std::size_t i = 0; i < n; ++i)
        if (pending[i] == 0) available.insert(i);
    std::vector<std::string> out;
    while (!available.empty()) {
        const std::size_t cur = *available.begin();
        available.erase(available.begin());
        out.push_back(tasks_[cur].key);
        for (auto d : dependents[cur])
            if (--pending[d] == 0) available.insert(d);
    }
    return out;  // complete: the graph is acyclic by construction
}

bool TaskGraph::dependsOn(std::string_view task, std::string_view ancestor) const {
    const auto t = indexOf(task), a = indexOf(ancestor);
    if (!t || !a || *t == *a) return false;
    return !path(*t, *a).empty();
}

bool TaskGraph::independent(std::string_view a, std::string_view b) const {
    const auto x = indexOf(a), y = indexOf(b);
    if (!x || !y || *x == *y) return false;
    return path(*x, *y).empty() && path(*y, *x).empty();
}

Json TaskGraph::toJson() const {
    Json j = Json::object();
    j["schema"] = Json(kTaskDagSchema);
    Json arr = Json::array();
    for (const auto& t : tasks_) {
        Json o = Json::object();
        o["key"] = Json(t.key);
        o["kind"] = Json(taskKindName(t.kind));
        o["role"] = Json(t.role);
        o["region"] = regionToJson(t.region);
        Json pre = Json::array();
        for (const auto& p : t.prerequisites) pre.push(Json(p));
        o["prerequisites"] = pre;
        if (t.optional) {  // MG-1591: written only when set, so plans without optional tasks save as before
            o["optional"] = Json(true);
            o["fallback"] = Json(t.fallback);
        }
        arr.push(o);
    }
    j["tasks"] = arr;
    return j;
}

Result<TaskGraph> TaskGraph::fromJson(const Json& j) {
    if (!j.isObject() || !j["schema"].isString() || j["schema"].asString() != kTaskDagSchema || !j["tasks"].isArray())
        return fail("orch.dag.json", "expected {\"schema\":\"mg.task.dag/1\",\"tasks\":[...]}");
    TaskGraph g;
    std::vector<std::pair<std::string, std::string>> edges;
    for (const auto& t : j["tasks"].asArray()) {
        if (!t.isObject() || !t["key"].isString() || !t["kind"].isString() || !t["role"].isString() || !t["prerequisites"].isArray())
            return fail("orch.dag.json", "a task needs key, kind, role, region and prerequisites");
        auto kind = taskKindFromName(t["kind"].asString());
        if (!kind) return fail("orch.dag.json", "unknown task kind '" + t["kind"].asString() + "'");
        auto region = regionFromJson(t["region"]);
        if (!region.ok()) return region.error();
        PlannedTask p{t["key"].asString(), *kind, region.value(), t["role"].asString(), {}};
        if (t.contains("optional")) {
            if (!t["optional"].isBool()) return fail("orch.dag.json", "optional is true or false");
            p.optional = t["optional"].asBool();
        }
        if (t.contains("fallback")) {
            if (!t["fallback"].isString()) return fail("orch.dag.json", "fallback is text");
            p.fallback = t["fallback"].asString();
        }
        if (auto s = g.addTask(p); !s.ok()) return s.error();
        for (const auto& pre : t["prerequisites"].asArray()) {
            if (!pre.isString()) return fail("orch.dag.json", "prerequisites are plan keys");
            edges.emplace_back(p.key, pre.asString());
        }
    }
    for (const auto& [task, pre] : edges)
        if (auto s = g.addDependency(task, pre); !s.ok()) return s.error();
    return g;
}

bool isAnswerTask(std::string_view key) { return key.starts_with(kAnswerTaskPrefix); }

ReadyReport readyTasks(const TaskGraph& graph, const std::map<std::string, TaskState, std::less<>>& states) {
    auto stateOf = [&](const std::string& key) {
        auto it = states.find(key);
        return it == states.end() ? TaskState::Queued : it->second;
    };
    ReadyReport r;
    for (const auto& key : graph.topologicalOrder()) {
        if (stateOf(key) != TaskState::Queued || isAnswerTask(key)) continue;
        BlockedTask b{key, {}, {}};
        std::vector<FallbackUse> uses;
        for (const auto& p : graph.find(key)->prerequisites) {
            const TaskState st = stateOf(p);
            if (st == TaskState::Succeeded) continue;
            const PlannedTask* pre = graph.find(p);
            if (st == TaskState::Cancelled && pre->optional) {  // MG-1591: skipped optional -> planned fallback
                uses.push_back(FallbackUse{key, p, pre->fallback});
                continue;
            }
            b.blockedBy.push_back(p);
            if (!b.reason.empty()) b.reason += "; ";
            b.reason += st == TaskState::Cancelled ? p + " was skipped but is required"
                                                   : "waits for " + p + " (" + std::string(taskStateName(st)) + ")";
        }
        if (b.blockedBy.empty()) {
            r.ready.push_back(key);
            for (auto& u : uses) r.fallbacks.push_back(std::move(u));
        } else {
            r.blocked.push_back(std::move(b));
        }
    }
    return r;
}

Status checkCanStart(const TaskGraph& graph, const std::map<std::string, TaskState, std::less<>>& states, std::string_view key) {
    const PlannedTask* t = graph.find(key);
    if (!t) return fail("orch.dag.unknown", "unknown task '" + std::string(key) + "'");
    // Readiness of this task alone, whatever its own state: a start needs every prerequisite satisfied.
    auto copy = states;
    copy[std::string(key)] = TaskState::Queued;
    const auto r = readyTasks(graph, copy);
    for (const auto& b : r.blocked)
        if (b.key == key) return fail("orch.dag.blocked", std::string(key) + " cannot start: " + b.reason);
    return okStatus();
}

Result<TaskGraph> planSongDag(const std::vector<SongSection>& sections) {
    if (sections.size() > kMaxPlanSections) return fail("orch.dag.limit", "a plan has at most 64 sections");
    std::vector<TaskRegion> regions;
    for (const auto& s : sections) {
        TaskRegion r = TaskRegion::section(s.label, s.fromBar, s.toBar);
        if (auto st = validateRegion(r); !st.ok()) return st.error();
        for (const auto& o : regions)
            if (o.overlaps(r)) return fail("orch.dag.region", "sections '" + o.label + "' and '" + r.label + "' overlap");
        regions.push_back(std::move(r));
    }
    TaskGraph g;
    auto add = [&](TaskKind kind, std::string key, TaskRegion region) -> Status {
        PlannedTask t{std::move(key), kind, std::move(region), std::string(roleForTaskKind(kind)), {}};
        const auto& want = prerequisiteKinds(kind);
        for (const auto& u : g.tasks())
            if (std::find(want.begin(), want.end(), u.kind) != want.end() && u.region.overlaps(t.region)) t.prerequisites.push_back(u.key);
        return g.addTask(std::move(t));
    };
    for (auto k : {K::Form, K::Harmony, K::Motif})
        if (auto s = add(k, std::string(taskKindName(k)) + "@song", TaskRegion::wholeSong()); !s.ok()) return s.error();
    for (auto k : {K::Bass, K::Rhythm, K::Orchestration, K::Expression})
        for (std::size_t i = 0; i < regions.size(); ++i) {
            char suffix[8];
            std::snprintf(suffix, sizeof(suffix), "@s%02u", static_cast<unsigned>(i + 1));
            if (auto s = add(k, std::string(taskKindName(k)) + suffix, regions[i]); !s.ok()) return s.error();
        }
    if (auto s = add(K::Review, "review@song", TaskRegion::wholeSong()); !s.ok()) return s.error();
    return g;
}

}  // namespace mg::orch
