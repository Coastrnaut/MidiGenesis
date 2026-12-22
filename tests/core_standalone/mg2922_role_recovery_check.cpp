// MG-2922 (new capability under MG-1141) Qt-free check, backlog.mg2922.ac01: the recovery view shows the optional roles that
// were skipped even when every requested role ran, names one damaged part with its code, the later requested roles that were
// never attempted, and the roles to run again. Synthetic run outcomes only: these fixtures are not evidence of any real run.
// Planted faults: a complete view that hides the skipped roles, and a recovery list that leaves a never-attempted role out.
#include "mg_test_main.h"
#include <cstdio>
#include <algorithm>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/orchestration/role_recovery.h"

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

RoleOutcome ran(const std::string& role, bool fallback = false, const std::string& code = "") {
    RoleOutcome o;
    o.role = role;
    o.source = fallback ? "offline" : "model";
    o.calls = 1;
    o.fallback = fallback;
    o.fallbackReasonCode = code;
    return o;
}
Json strings(const std::vector<std::string>& v) {
    Json a = Json::array();
    for (const auto& s : v) a.push(Json(s));
    return a;
}

struct Fixture {
    std::vector<RoleOutcome> outcomes;
    std::vector<std::string> requested;  // the default session plus the review step, in run order
    std::vector<std::string> order;      // coordinatorRoles()
};

// Independent oracle: recomputes every key from the fixture by the rules of the spec (FR-001..FR-006).
bool viewOk(const Json& v, const Fixture& f) {
    std::set<std::string> req(f.requested.begin(), f.requested.end()), known(f.order.begin(), f.order.end()), did;
    std::vector<std::string> unknown;
    for (const auto& o : f.outcomes) {
        if (!known.count(o.role)) {
            if (std::find(unknown.begin(), unknown.end(), o.role) == unknown.end()) unknown.push_back(o.role);
        } else did.insert(o.role);
    }
    std::string damagedRole, code;
    std::set<std::string> damagedRoles;
    for (const auto& r : f.order)
        for (const auto& o : f.outcomes)
            if (o.role == r && o.fallback) {
                damagedRoles.insert(r);
                if (damagedRole.empty()) {
                    damagedRole = r;
                    code = o.fallbackReasonCode.empty() ? "fallback" : o.fallbackReasonCode;
                }
            }
    std::vector<std::string> skipped, never, recover;
    if (!damagedRole.empty()) recover.push_back(damagedRole);
    bool complete = true, after = false;
    for (const auto& r : f.order) {
        if (r == damagedRole) after = true;
        if (!req.count(r) && !did.count(r)) skipped.push_back(r);
        if (req.count(r) && !did.count(r)) {
            complete = false;
            if (after) never.push_back(r);
            recover.push_back(r);
        }
    }
    Json damaged;
    if (!damagedRole.empty()) {
        damaged = Json::object();
        damaged["role"] = damagedRole;
        damaged["code"] = code;
    }
    return v["complete"].asBool(!complete) == complete && v["optional_skipped"] == strings(skipped) && v["damaged"] == damaged &&
           v["damaged_count"].asInt(-1) == static_cast<std::int64_t>(damagedRoles.size()) && v["never_attempted"] == strings(never) &&
           v["recover"] == strings(recover) && v["unknown_roles"] == strings(unknown);
}

Json view(const Fixture& f) { return roleRecoveryView({}, f.outcomes); }
}  // namespace

MG_TEST_MAIN(mg2922_role_recovery_check) {
    Fixture base;
    base.order = coordinatorRoles();
    const std::vector<std::string> defaults = defaultSessionRoles();
    std::set<std::string> req(defaults.begin(), defaults.end());
    req.insert(kReviewerRole);
    for (const auto& r : base.order)
        if (req.count(r)) base.requested.push_back(r);
    std::vector<std::string> optional;
    for (const auto& r : base.order)
        if (!req.count(r)) optional.push_back(r);
    check(base.requested.size() >= 5 && !optional.empty(), "the default session has at least 5 requested roles and optional ones exist");
    if (base.requested.size() < 5 || optional.empty()) return 1;

    // (a) complete: every requested role ran; the optional roles are still listed as skipped.
    Fixture a = base;
    for (const auto& r : base.requested) a.outcomes.push_back(ran(r));
    const Json va = view(a);
    check(viewOk(va, a) && va["complete"].asBool() && va["optional_skipped"] == strings(optional), "(a) complete run lists every skipped optional role");
    // (b) everything ran: the skipped list is present and empty.
    Fixture b = base;
    for (const auto& r : base.order) b.outcomes.push_back(ran(r));
    const Json vb = view(b);
    check(viewOk(vb, b) && vb["optional_skipped"].isArray() && vb["optional_skipped"].size() == 0, "(b) empty skipped list is present");
    // (c) third requested role damaged, last two never attempted.
    Fixture c = base;
    const auto& R = base.requested;
    for (std::size_t i = 0; i + 2 < R.size(); ++i) c.outcomes.push_back(ran(R[i], i == 2, i == 2 ? "truncated" : ""));
    const Json vc = view(c);
    check(viewOk(vc, c) && vc["damaged"]["role"].asString() == R[2] && vc["damaged"]["code"].asString() == "truncated" &&
              vc["never_attempted"] == strings({R[R.size() - 2], R[R.size() - 1]}) &&
              vc["recover"] == strings({R[2], R[R.size() - 2], R[R.size() - 1]}) && !vc["complete"].asBool(true),
          "(c) damaged part, 2 never-attempted roles and a 3-role recovery list");
    // (d) damage, every later role ran.
    Fixture d = base;
    for (std::size_t i = 0; i < R.size(); ++i) d.outcomes.push_back(ran(R[i], i == 2, "truncated"));
    const Json vd = view(d);
    check(viewOk(vd, d) && vd["never_attempted"].size() == 0 && vd["recover"] == strings({R[2]}), "(d) only the damaged role is recovered");
    // (e) no damage, one requested role missing.
    Fixture e = base;
    for (std::size_t i = 1; i < R.size(); ++i) e.outcomes.push_back(ran(R[i]));
    const Json ve = view(e);
    check(viewOk(ve, e) && ve["damaged"].isNull() && ve["recover"] == strings({R[0]}), "(e) no damage: recover the role that did not run");
    // (f) two damaged roles: the first is recovered, the count says 2. (g) a fallback without a code reads "fallback".
    Fixture fx = base;
    for (std::size_t i = 0; i < R.size(); ++i) fx.outcomes.push_back(ran(R[i], i == 1 || i == 3, ""));
    const Json vf = view(fx);
    check(viewOk(vf, fx) && vf["damaged"]["role"].asString() == R[1] && vf["damaged_count"].asInt() == 2 &&
              vf["damaged"]["code"].asString() == "fallback",
          "(f, g) first of two damaged parts, count 2, code fallback");
    // (h) an outcome for a role outside the run order is listed and changes nothing else.
    Fixture h = a;
    h.outcomes.push_back(ran("not_a_role", true, "truncated"));
    const Json vh = view(h);
    check(viewOk(vh, h) && vh["unknown_roles"] == strings({"not_a_role"}) && vh["damaged"].isNull() && vh["complete"].asBool(),
          "(h) unknown role listed only");

    // Planted faults: the oracle must reject a view that hides skipped roles, or that drops a never-attempted role from recover.
    Json p1 = va;
    p1["optional_skipped"] = Json::array();
    Json p2 = vc;
    p2["recover"] = strings({R[2], R[R.size() - 2]});
    const bool caught1 = !viewOk(p1, a), caught2 = !viewOk(p2, c);
    check(caught1 && caught2, "planted views are rejected");
    std::printf("planted fault (complete view hides skipped optional roles): %s\n", caught1 ? "caught" : "MISSED");
    std::printf("planted fault (recovery list leaves a never-attempted role out): %s\n", caught2 ? "caught" : "MISSED");

    if (failures) return 1;
    std::printf("mg2922_role_recovery_check: OK\n");
    return 0;
}
