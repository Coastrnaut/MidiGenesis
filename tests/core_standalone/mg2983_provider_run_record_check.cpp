// MG-2983 (new capability provider-privacy: run-record) Qt-free check. Modes:
//   route  (backlog.mg2983.ac01): effective route, source and settings per role; offline fallback reported and announced.
//   repair (backlog.mg2983.ac02): repair turns carry reason, path and message; the four outcomes are counted apart.
// Synthetic routing tables, loopback profiles without keys, synthetic outcomes and attempts: no provider is called and these
// fixtures are not evidence of any real run. Each mode rejects one planted record.
#include "mg_test_main.h"
#include <cstdio>
#include <map>
#include <string>
#include <vector>

#include "midigenesis/orchestration/provider_run_record.h"
#include "midigenesis/orchestration/role.h"

namespace {
using namespace mg;
using namespace mg::orch;

int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}

const std::string kMissingId = "pp_00000000000000ff";

struct RouteFixture {
    RoutingTable table;
    ai::ProviderProfileRegistry registry;
    std::vector<std::string> roles;
    std::map<std::string, std::string> taskByRole;
    std::vector<RoleOutcome> outcomes;
};

// Independent oracle for the role rows and the announcements (spec FR-001..FR-003), using the table's maps directly.
bool routeOk(const Json& j, const RouteFixture& f) {
    if (!j["roles"].isArray() || j["roles"].size() != f.roles.size()) return false;
    std::int64_t fallbacks = 0;
    Json ann = Json::array();
    for (std::size_t i = 0; i < f.roles.size(); ++i) {
        const std::string& role = f.roles[i];
        const Json& row = j["roles"].asArray()[i];
        RouteTarget t = f.table.defaultTarget();
        std::string source = "default";
        const auto task = f.taskByRole.find(role);
        if (task != f.taskByRole.end() && f.table.tasks().count(task->second)) {
            t = f.table.tasks().find(task->second)->second;
            source = "task";
        } else if (f.table.roles().count(role)) {
            t = f.table.roles().find(role)->second;
            source = "role";
        }
        if (!findRoleProfile(role)->mayUseProvider) t = RouteTarget::off();
        std::string route = t.offline ? "offline" : t.profileId, kind, origin, model, label;
        if (!t.offline) {
            if (const auto* p = f.registry.find(t.profileId)) {
                kind = ai::providerKindName(p->kind);
                origin = p->origin;
                model = p->model;
                label = p->label;
            } else kind = origin = model = label = "missing";
        }
        bool fb = false;
        std::string code;
        for (const auto& o : f.outcomes)
            if (o.role == role && o.fallback) {
                const std::string c = o.fallbackReasonCode.empty() ? "fallback" : o.fallbackReasonCode;
                if (!fb) code = c;
                fb = true;
                ++fallbacks;
                ann.push(Json("offline fallback (announced): role " + role + ": " + c));
            }
        if (row["role"].asString() != role || row["route"].asString() != route || row["source"].asString() != source ||
            row["kind"].asString() != kind || row["origin"].asString() != origin || row["model"].asString() != model ||
            row["label"].asString() != label || row["fallback"].asBool(!fb) != fb || row["fallback_code"].asString() != code)
            return false;
    }
    return j["announcements"] == ann && j["fallback_count"].asInt(-1) == fallbacks;
}

ai::ProviderProfile loopback(const std::string& model, const std::string& label) {
    auto p = ai::makeProviderProfile(ai::ProviderKind::LocalCompatible, "http://127.0.0.1:1234/v1", model, {}, label);
    return p ? p.value() : ai::ProviderProfile{};
}

int routeMode() {
    RouteFixture f;
    f.roles = coordinatorRoles();  // every runnable role is a session role, so offline-only roles get rows too
    std::vector<std::string> providerRoles, offlineOnly;
    for (const auto& r : f.roles) (findRoleProfile(r)->mayUseProvider ? providerRoles : offlineOnly).push_back(r);
    check(providerRoles.size() >= 4, "at least 4 roles may use a provider");
    if (providerRoles.size() < 4) return 1;
    const auto a = loopback("model-a", "local A"), b = loopback("model-b", "local B");
    check(!a.id.empty() && !b.id.empty() && f.registry.add(a) && f.registry.add(b), "loopback profiles registered");
    check(f.table.setDefault(RouteTarget::profile(a.id)).ok(), "default A");
    const std::string roleB = providerRoles[0], taskRole = providerRoles[1], missingRole = providerRoles[2], fallbackRole = providerRoles[3];
    check(f.table.setRole(roleB, RouteTarget::profile(b.id)).ok(), "role choice B");
    check(f.table.setTask("task-7", RouteTarget::off()).ok(), "task override offline");
    f.taskByRole[taskRole] = "task-7";
    f.taskByRole[roleB] = "task-unknown";  // no override with that id: the role choice still applies
    check(f.table.setRole(missingRole, RouteTarget::profile(kMissingId)).ok(), "role choice to a missing profile");
    RoleOutcome fb;
    fb.role = fallbackRole;
    fb.source = "offline";
    fb.calls = 1;
    fb.fallback = true;
    fb.fallbackReasonCode = "truncated";
    RoleOutcome ok;
    ok.role = roleB;
    ok.source = "model";
    ok.calls = 1;
    f.outcomes = {ok, fb};

    const Json j = providerRunRecord(f.table, f.registry, f.roles, f.taskByRole, f.outcomes, {});
    check(routeOk(j, f), "every role row matches the oracle");
    auto rowOf = [&](const std::string& r) -> Json {
        for (std::size_t i = 0; i < j["roles"].size(); ++i)
            if (j["roles"].asArray()[i]["role"].asString() == r) return j["roles"].asArray()[i];
        return Json();
    };
    check(rowOf(roleB)["route"].asString() == b.id && rowOf(roleB)["source"].asString() == "role" && rowOf(roleB)["model"].asString() == "model-b",
          "role choice shown with its own settings");
    check(rowOf(taskRole)["route"].asString() == "offline" && rowOf(taskRole)["source"].asString() == "task", "task override shown");
    check(rowOf(providerRoles.size() > 4 ? providerRoles[4] : fallbackRole)["source"].asString() == "default", "other roles show the default");
    check(rowOf(missingRole)["model"].asString() == "missing" && j["problems"].size() == 1, "missing profile named, nothing substituted");
    for (const auto& r : offlineOnly) check(rowOf(r)["route"].asString() == "offline", "offline-only role " + r + " offline");
    check(j["fallback_count"].asInt() == 1 && j["announcements"].size() == 1 &&
              j["announcements"].asArray()[0].asString() == "offline fallback (announced): role " + fallbackRole + ": truncated",
          "one fallback announced once");
    check(!rowOf(roleB)["fallback"].asBool(true), "a role without a fallback says so");
    // An outcome for a role outside the run order is listed and changes no row.
    RouteFixture g = f;
    RoleOutcome stray = fb;
    stray.role = "not_a_role";
    g.outcomes.push_back(stray);
    const Json jg = providerRunRecord(g.table, g.registry, g.roles, g.taskByRole, g.outcomes, {});
    check(jg["unknown_roles"].size() == 1 && jg["roles"] == j["roles"] && jg["fallback_count"].asInt() == 1, "unknown role listed only");

    // Planted record: the role-choice row shows the default route and the fallback is hidden.
    Json p = j;
    Json rows = Json::array();
    for (std::size_t i = 0; i < j["roles"].size(); ++i) {
        Json row = j["roles"].asArray()[i];
        if (row["role"].asString() == roleB) {
            row["route"] = a.id;
            row["source"] = "default";
            row["model"] = "model-a";
            row["label"] = "local A";
        }
        if (row["role"].asString() == fallbackRole) {
            row["fallback"] = false;
            row["fallback_code"] = "";
        }
        rows.push(row);
    }
    p["roles"] = rows;
    p["announcements"] = Json::array();
    p["fallback_count"] = 0;
    const bool caught = !routeOk(p, f);
    check(caught, "planted route record rejected");
    std::printf("planted fault (default route shown for a role with its own choice, fallback hidden): %s\n", caught ? "caught" : "MISSED");
    if (failures) return 1;
    std::printf("mg2983_provider_run_record_check route: OK\n");
    return 0;
}

AnswerAttempt att(const std::string& role, int n, bool accepted, std::string reason = "", std::string path = "", std::string msg = "") {
    return AnswerAttempt{role, n, accepted, std::move(reason), std::move(path), std::move(msg)};
}

// Independent oracle for the counts (spec FR-005 and the clarification).
bool countsOk(const Json& c, const std::vector<AnswerAttempt>& atts) {
    std::map<std::string, std::vector<AnswerAttempt>> by;
    for (const auto& a : atts) by[a.role].push_back(a);
    std::int64_t first = 0, rep = 0, rej = 0, not_ = 0;
    for (auto& [role, v] : by) {
        bool complete = true;
        for (const auto& a : v)
            if (!a.accepted && (a.reason.empty() || a.path.empty() || a.message.empty())) complete = false;
        if (!complete) continue;
        int maxN = 0;
        bool last = false;
        for (const auto& a : v)
            if (a.attempt > maxN) { maxN = a.attempt; last = a.accepted; }
        if (v.size() == 1) (last ? first : not_) += 1;
        else (last ? rep : rej) += 1;
    }
    return c["first_answer_accepted"].asInt(-1) == first && c["repaired_accepted"].asInt(-1) == rep &&
           c["repair_rejected"].asInt(-1) == rej && c["not_repaired"].asInt(-1) == not_;
}

int repairMode() {
    const std::vector<std::string> r = defaultSessionRoles();
    check(r.size() >= 5, "default session has at least 5 roles");
    if (r.size() < 5) return 1;
    RoutingTable table;
    ai::ProviderProfileRegistry registry;
    const std::string longMsg(300, 'm');
    std::vector<AnswerAttempt> atts = {
        att(r[0], 1, true),
        att(r[1], 1, false, "plan.bad_json", "/", "unexpected end of input"), att(r[1], 2, true),
        att(r[2], 1, false, "plan.engine", "/tracks/1/engine", "unknown engine 'x'"),
        att(r[2], 2, false, "plan.engine", "/tracks/1/engine", longMsg),
        att(r[3], 1, false, "plan.no_json", "/", "response contains no JSON object"),
        att(r[4], 1, false, "plan.bad_json", "", "no path given"), att(r[4], 2, true),
    };
    const Json j = providerRunRecord(table, registry, {}, {}, {}, atts);
    const Json& c = j["counts"];
    check(countsOk(c, atts), "counts match the oracle");
    check(c["first_answer_accepted"].asInt() == 1 && c["repaired_accepted"].asInt() == 1 && c["repair_rejected"].asInt() == 1 &&
              c["not_repaired"].asInt() == 1,
          "each outcome counted exactly once, apart");
    const Json& t = j["repair_turns"];
    check(t.size() == 3, "three repair turns (attempt 2 of three roles)");
    bool found1 = false, found2 = false;
    for (std::size_t i = 0; i < t.size(); ++i) {
        if (t.asArray()[i]["role"].asString() == r[1])
            found1 = t.asArray()[i]["attempt"].asInt() == 2 && t.asArray()[i]["reason"].asString() == "plan.bad_json" && t.asArray()[i]["path"].asString() == "/" &&
                     t.asArray()[i]["message"].asString() == "unexpected end of input" && t.asArray()[i]["outcome"].asString() == "accepted";
        if (t.asArray()[i]["role"].asString() == r[2])
            found2 = t.asArray()[i]["reason"].asString() == "plan.engine" && t.asArray()[i]["path"].asString() == "/tracks/1/engine" &&
                     t.asArray()[i]["message"].asString() == "unknown engine 'x'" && t.asArray()[i]["outcome"].asString() == "rejected";
    }
    check(found1 && found2, "repair turns carry the previous rejection's reason, path and message");
    bool named = false;
    for (std::size_t i = 0; i < j["problems"].size(); ++i)
        if (j["problems"].asArray()[i].asString() == "repair turn incomplete: " + r[4] + " attempt 1: path") named = true;
    check(named && j["problems"].size() == 1, "incomplete rejection refused and named");
    // A long message is clipped in a repair turn (the third attempt of a role).
    std::vector<AnswerAttempt> more = {att(r[0], 1, false, "plan.engine", "/", longMsg), att(r[0], 2, true)};
    const Json jm = providerRunRecord(table, registry, {}, {}, {}, more);
    check(jm["repair_turns"].asArray()[0]["message"].asString().size() == kRepairMessageMaxBytes, "message clipped to 200 bytes");

    // Planted record: the repaired answer counted as a first-try answer.
    Json p = c;
    p["first_answer_accepted"] = 2;
    p["repaired_accepted"] = 0;
    const bool caught = !countsOk(p, atts);
    check(caught, "planted counts rejected");
    std::printf("planted fault (repaired answer counted as first-try): %s\n", caught ? "caught" : "MISSED");
    if (failures) return 1;
    std::printf("mg2983_provider_run_record_check repair: OK\n");
    return 0;
}
}  // namespace

MG_TEST_MAIN_ARGS(mg2983_provider_run_record_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    if (mode == "route") return routeMode();
    if (mode == "repair") return repairMode();
    std::printf("usage: mg2983_provider_run_record_check route|repair\n");
    return 2;
}
