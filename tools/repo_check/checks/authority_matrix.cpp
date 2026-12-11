// authority-matrix (CTest governance.r8_authority_matrix; MG-1000, Round 8 R8F01-AC04).
//
// Validates the typed owner authority matrix tests/governance/repo_structure/authority.json and evaluates which rules apply before
// and after the X06 closeout. Live RC1 rules (scope rc1) govern until the actual closeout and are closed after it;
// isolated Round 8 rules (OD-R8-16) apply in both phases; after-x06 rules apply only after the closeout; all applies
// in both. Unknown historical D08 codes and unapproved proposals are `not-mapped` rows: scope `none`, empty effect,
// never listed as applying. `x06_closed: true` needs an `x06_record` source; an empty `pm_signoff` is reported as
// pending (the PM's independent sign-off is a reviewer act, not a check result).
//   mg_repo_check authority-matrix [--root DIR] [--matrix REL] [--phase before-x06|after-x06]
// Output: `<phase> <id> <applies|not yet|closed|not mapped>` per rule and phase, `PM sign-off: <pending|value>`,
// `FAIL: <id|matrix>: <field>: <reason>` per defect then `authority matrix: FAILED (N problems)` (exit 1), or
// `authority matrix: OK (R rules, M not mapped, phases <list>)` (exit 0); `error: ...` (exit 2) when the matrix cannot
// be read. Read-only, portable standard C++20; no process start, no network.
#include <iostream>
#include <regex>
#include <set>
#include <string>
#include <vector>

#include "repo_check.h"

namespace mg::repo_check {
namespace {

constexpr const char* kDefaultMatrix = "tests/governance/repo_structure/authority.json";

std::string outcome(const std::string& scope, bool afterX06) {
    if (scope == "none") return "not mapped";
    if (scope == "rc1") return afterX06 ? "closed" : "applies";
    if (scope == "after-x06") return afterX06 ? "applies" : "not yet";
    return "applies";  // isolated-round8, all
}

int run(const Context& ctx) {
    std::string matrixRel = kDefaultMatrix;
    std::vector<std::string> phases = {"before-x06", "after-x06"};
    for (std::size_t i = 0; i + 1 < ctx.args.size(); ++i) {
        if (ctx.args[i] == "--matrix") matrixRel = ctx.args[i + 1];
        if (ctx.args[i] == "--phase") {
            if (ctx.args[i + 1] != "before-x06" && ctx.args[i + 1] != "after-x06") {
                std::cout << "error: --phase must be before-x06 or after-x06\n";
                return kExitError;
            }
            phases = {ctx.args[i + 1]};
        }
    }
    std::string err;
    const auto m = readJson(ctx.root / pathFromUtf8(matrixRel), &err);
    if (!m || !m->isObject()) {
        std::cout << "error: " << (m ? matrixRel + " is not a JSON object" : err) << "\n";
        return kExitError;
    }
    std::vector<std::string> fails;
    auto fail = [&](const std::string& id, const std::string& field, const std::string& why) {
        fails.push_back("FAIL: " + id + ": " + field + ": " + why);
    };
    if ((*m)["schema"].asString() != "mg.r8.authority/1") fail("matrix", "schema", "must be mg.r8.authority/1");
    if (!(*m)["x06_closed"].isBool()) fail("matrix", "x06_closed", "must be a boolean");
    if ((*m)["x06_closed"].asBool() && (*m)["x06_record"].asString().empty())
        fail("matrix", "x06_record", "x06_closed is true without an X06 closeout record");
    for (const char* key : {"x06_record", "pm_signoff", "mg769_successor"})
        if (!(*m)[key].isString()) fail("matrix", key, "must be a string");
    if (!(*m)["rules"].isArray() || (*m)["rules"].size() == 0) fail("matrix", "rules", "must be a non-empty array");

    static const std::regex date(R"(^\d{4}-(0[1-9]|1[0-2])-(0[1-9]|[12]\d|3[01])$)");
    static const std::set<std::string> scopes = {"rc1", "isolated-round8", "after-x06", "all"};
    std::set<std::string> seen;
    std::vector<std::pair<std::string, std::string>> rows;  // id, scope
    int notMapped = 0;
    if ((*m)["rules"].isArray()) {
        for (const auto& r : (*m)["rules"].asArray()) {
            const std::string id = r["id"].asString();
            const std::string label = id.empty() ? "rule #" + std::to_string(rows.size() + 1) : id;
            if (id.empty()) fail(label, "id", "missing");
            else if (!seen.insert(id).second) fail(label, "id", "duplicate");
            if (r["source"].asString().empty()) fail(label, "source", "missing");
            if (!std::regex_match(r["date"].asString(), date)) fail(label, "date", "must be YYYY-MM-DD");
            const std::string status = r["status"].asString();
            const std::string scope = r["scope"].asString();
            const std::string effect = r["effect"].asString();
            if (status == "approved") {
                if (!scopes.count(scope)) fail(label, "scope", "'" + scope + "' is not rc1, isolated-round8, after-x06 or all");
                if (effect.empty()) fail(label, "effect", "an approved rule needs its effect");
            } else if (status == "not-mapped") {
                ++notMapped;
                if (scope != "none") fail(label, "scope", "a not-mapped row has scope none, never an invented scope");
                if (!effect.empty()) fail(label, "effect", "a not-mapped row has no effect, never an invented one");
            } else {
                fail(label, "status", "'" + status + "' is not approved or not-mapped");
            }
            rows.emplace_back(label, status == "not-mapped" ? std::string("none") : scope);
        }
    }
    for (const auto& phase : phases)
        for (const auto& [id, scope] : rows) std::cout << phase << " " << id << " " << outcome(scope, phase == "after-x06") << "\n";
    const std::string signoff = (*m)["pm_signoff"].asString();
    std::cout << "PM sign-off: " << (signoff.empty() ? "pending" : signoff) << "\n";
    for (const auto& f : fails) std::cout << f << "\n";
    if (!fails.empty()) {
        std::cout << "authority matrix: FAILED (" << fails.size() << " problems)\n";
        return kExitDefects;
    }
    std::string list;
    for (const auto& p : phases) list += (list.empty() ? "" : ", ") + p;
    std::cout << "authority matrix: OK (" << rows.size() << " rules, " << notMapped << " not mapped, phases " << list
              << ")\n";
    return kExitOk;
}

std::string rule(const std::string& id, const std::string& scope, const std::string& status, const std::string& effect,
                 const std::string& source = "plan@abc", const std::string& date = "2026-12-09") {
    return "{\"id\":\"" + id + "\",\"source\":\"" + source + "\",\"date\":\"" + date + "\",\"scope\":\"" + scope +
           "\",\"status\":\"" + status + "\",\"effect\":\"" + effect + "\"}";
}

std::string matrix(const std::string& extraRule, bool closed = false, const std::string& record = "",
                   const std::string& signoff = "") {
    return std::string("{\"schema\":\"mg.r8.authority/1\",\"x06_closed\":") + (closed ? "true" : "false") +
           ",\"x06_record\":\"" + record + "\",\"pm_signoff\":\"" + signoff + "\",\"mg769_successor\":\"\",\"rules\":[" +
           rule("RC", "rc1", "approved", "freeze rule") + "," + rule("ISO", "isolated-round8", "approved", "branches") +
           "," + rule("POST", "after-x06", "approved", "new policy") + "," + rule("ALL", "all", "approved", "always") +
           "," + rule("D08", "none", "not-mapped", "") + (extraRule.empty() ? "" : "," + extraRule) + "]}";
}

void selfTest(Cases& c, const Context& ctx) {
    TempTree t("authority_matrix");
    auto runOn = [&](std::vector<std::string> args = {}) {
        Context sub;
        sub.root = t.root();
        sub.args = std::move(args);
        return runCaptured(&run, sub);
    };
    // The committed matrix itself.
    const auto committed = readText(ctx.root / pathFromUtf8(kDefaultMatrix));
    if (committed) t.write(kDefaultMatrix, *committed);
    const auto real = runOn();
    c.expect("committed matrix ok for both phases",
             committed && real.exit == kExitOk && real.contains("phases before-x06, after-x06)") &&
                 real.contains("before-x06 OD-R8-4 applies") && real.contains("after-x06 OD-R8-14 applies") &&
                 real.contains("before-x06 OD-R8-14 not yet") && real.contains("before-x06 D08 not mapped"));

    t.write(kDefaultMatrix, matrix(""));
    const auto before = runOn({"--phase", "before-x06"});
    c.expect("before X06: rc1 applies, after-x06 not yet, isolated applies",
             before.exit == kExitOk && before.contains("before-x06 RC applies") &&
                 before.contains("before-x06 POST not yet") && before.contains("before-x06 ISO applies") &&
                 before.contains("before-x06 D08 not mapped") && !before.contains("after-x06 RC"));
    const auto after = runOn({"--phase", "after-x06"});
    c.expect("after X06: rc1 closed, after-x06 applies, all applies",
             after.exit == kExitOk && after.contains("after-x06 RC closed") && after.contains("after-x06 POST applies") &&
                 after.contains("after-x06 ALL applies") && after.contains("after-x06 ISO applies"));
    c.expect("empty pm_signoff reported pending with exit 0", after.contains("PM sign-off: pending"));
    c.expect("bad phase is a usage error", runOn({"--phase", "x06"}).exit == kExitError);

    auto refused = [&](const std::string& name, const std::string& text, const std::string& needle) {
        t.write(kDefaultMatrix, text);
        const auto o = runOn();
        c.expect(name, o.exit == kExitDefects && o.contains(needle), needle);
    };
    refused("not-mapped row with an effect", matrix(rule("I-R", "none", "not-mapped", "invented")),
            "FAIL: I-R: effect: a not-mapped row has no effect, never an invented one");
    refused("not-mapped row with a scope", matrix(rule("S-Z", "rc1", "not-mapped", "")),
            "FAIL: S-Z: scope: a not-mapped row has scope none, never an invented scope");
    refused("missing source", matrix(rule("X1", "all", "approved", "e", "")), "FAIL: X1: source: missing");
    refused("bad date", matrix(rule("X2", "all", "approved", "e", "s", "2026-13-01")),
            "FAIL: X2: date: must be YYYY-MM-DD");
    refused("unknown scope", matrix(rule("X3", "later", "approved", "e")),
            "FAIL: X3: scope: 'later' is not rc1, isolated-round8, after-x06 or all");
    refused("unknown status", matrix(rule("X4", "all", "maybe", "e")),
            "FAIL: X4: status: 'maybe' is not approved or not-mapped");
    refused("duplicate id", matrix(rule("RC", "all", "approved", "e")), "FAIL: RC: id: duplicate");
    refused("approved rule without effect", matrix(rule("X5", "all", "approved", "")),
            "FAIL: X5: effect: an approved rule needs its effect");
    refused("x06_closed without record", matrix("", true),
            "FAIL: matrix: x06_record: x06_closed is true without an X06 closeout record");
    t.write(kDefaultMatrix, matrix("", true, "x06 closeout record", "PM 2026-12-13"));
    const auto closed = runOn();
    c.expect("x06_closed with record and sign-off accepted",
             closed.exit == kExitOk && closed.contains("PM sign-off: PM 2026-12-13"));
    t.write(kDefaultMatrix, "{not json");
    c.expect("malformed matrix is an input error", runOn().exit == kExitError);
    t.remove(kDefaultMatrix);
    c.expect("missing matrix is an input error", runOn().exit == kExitError);
}

}  // namespace

MG_REPO_CHECK(authority_matrix, "authority-matrix",
              "MG-1000: typed owner authority matrix, scopes evaluated before and after X06, no invented mappings", run,
              selfTest);

}  // namespace mg::repo_check
