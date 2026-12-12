// MG-1045 `kit paired --plan FILE --results FILE --arm-a ID --arm-b ID [--outcome FIELD] --out FILE` (mg.kit.paired/1).
//
// The paired table of two arms over every pairing unit of a kit plan (MG-1043 `pair_key`): the denominator is every
// planned unit. An attempt that is not `ok` (failed, refused, not run, ...) or has no result row at all (`missing`)
// stays in the table under its no-output values: outcome false, E and D_lock from the results file's `no_output`
// entry of its brief (E = E_max, D_lock = |L|), and it is listed in `non_ok` by unit, arm and status (S9-14).
// Counts on the outcome (`acceptable` by default; `--outcome` may name another boolean field of mg.kit.check/1),
// the exact two-sided McNemar p-value (mg::xstats::mcnemarExact) and exact sign tests on the paired A - B differences
// of E and D_lock (mg::xstats::signTest, zero differences dropped and counted).
//
// Results file (mg.kit.check_results/1): {results: [{attempt_id, status, check: <mg.kit.check/1>}],
// no_output: {<brief id>: {E, D_lock}}}.
#include "verify.h"

#include "canonjson.h"
#include "midigenesis/analysis/experiment_stats.h"

#include <map>
#include <set>

namespace mgevidence::kit::ver {

namespace {

const std::set<std::string> kBooleanOutcomes = {"acceptable", "round_trip_ok", "p_defined", "output_present"};

struct Side {
    std::string attemptId, status;
    bool outcome = false;
    std::int64_t E = 0, dLock = 0;
};

}  // namespace

Command pairedCommand() {
    Command c;
    c.name = "kit paired";
    c.summary = "MG-1045: exact paired report of two arms over every planned unit (all-attempt denominator)";
    c.schema = "mg.kit.paired/1";
    c.usage = "--plan FILE --results FILE --arm-a ID --arm-b ID [--outcome FIELD] --out FILE";
    c.valueOptions = {"plan", "results", "arm-a", "arm-b", "outcome", "out"};
    c.run = [](const Args& a) {
        const mg::Json plan = loadJson(pathFromUtf8(need(a, "plan")), "plan");
        const mg::Json res = loadJson(pathFromUtf8(need(a, "results")), "results file");
        const std::string armA = need(a, "arm-a"), armB = need(a, "arm-b"), out = need(a, "out");
        const std::string outcome = a.value("outcome").value_or("acceptable");
        if (!kBooleanOutcomes.count(outcome)) refuse7("outcome_invalid", "--outcome " + outcome + " is not a boolean field of mg.kit.check/1");
        if (armA == armB) refuse7("arm_unknown", "--arm-a and --arm-b name the same arm");
        if (plan["schema"].asString() != "mg.kit.plan/1" || !plan["attempts"].isArray()) fail5("json_invalid", "--plan is not an mg.kit.plan/1 file");
        if (res["schema"].asString() != "mg.kit.check_results/1" || !res["results"].isArray())
            fail5("json_invalid", "--results is not an mg.kit.check_results/1 file");

        std::map<std::string, mg::Json> rows;
        for (const auto& r : res["results"].asArray()) rows[r["attempt_id"].asString()] = r;

        struct Unit {
            std::string key, brief;
            std::int64_t seed = 0;
            std::string a, b;  // attempt ids
        };
        std::vector<Unit> units;
        std::map<std::string, std::size_t> byKey;
        std::set<std::string> arms;
        for (const auto& at : plan["attempts"].asArray()) {
            const std::string arm = at["arm"].asString();
            arms.insert(arm);
            if (arm != armA && arm != armB) continue;
            const std::string key = at["pair_key"].asString();
            auto it = byKey.find(key);
            if (it == byKey.end()) {
                Unit u;
                u.key = key;
                const auto bi = static_cast<std::size_t>(at["brief_index"].asInt());
                u.brief = bi < plan["briefs"].size() ? plan["briefs"].asArray()[bi]["id"].asString() : std::to_string(bi);
                u.seed = at["seed"].asInt();
                it = byKey.emplace(key, units.size()).first;
                units.push_back(u);
            }
            (arm == armA ? units[it->second].a : units[it->second].b) = at["attempt_id"].asString();
        }
        for (const auto& arm : {armA, armB})
            if (!arms.count(arm)) refuse7("arm_unknown", "the plan has no arm " + arm);

        mg::Json nonOk = mg::Json::array(), unitRows = mg::Json::array();
        std::int64_t both = 0, aOnly = 0, bOnly = 0, neither = 0;
        std::vector<double> dE, dD;
        auto sideOf = [&](const Unit& u, const std::string& id, const std::string& arm) {
            Side s;
            s.attemptId = id;
            const auto it = id.empty() ? rows.end() : rows.find(id);
            s.status = it == rows.end() ? "missing" : it->second["status"].asString();
            if (s.status == "ok") {
                const mg::Json& ck = it->second["check"];
                if (!ck.isObject() || !ck[outcome].isBool() || !ck["E"].isInt() || !ck["D_lock"].isInt())
                    refuse7("check_missing", "the ok attempt " + id + " has no mg.kit.check/1 values (" + outcome + ", E, D_lock)");
                s.outcome = ck[outcome].asBool();
                s.E = ck["E"].asInt();
                s.dLock = ck["D_lock"].asInt();
                return s;
            }
            const mg::Json& no = res["no_output"][u.brief];
            if (!no["E"].isInt() || !no["D_lock"].isInt())
                refuse7("no_output_missing", "the results file gives no no-output values (E, D_lock) for brief " + u.brief);
            s.E = no["E"].asInt();
            s.dLock = no["D_lock"].asInt();
            mg::Json n = mg::Json::object();
            n["unit"] = u.key;
            n["arm"] = arm;
            n["attempt_id"] = id;
            n["status"] = s.status;
            nonOk.push(n);
            return s;
        };
        auto sideJson = [](const Side& s) {
            mg::Json j = mg::Json::object();
            j["attempt_id"] = s.attemptId;
            j["status"] = s.status;
            j["outcome"] = s.outcome;
            j["E"] = s.E;
            j["D_lock"] = s.dLock;
            return j;
        };
        for (const auto& u : units) {
            const Side sa = sideOf(u, u.a, armA), sb = sideOf(u, u.b, armB);
            if (sa.outcome && sb.outcome) ++both;
            else if (sa.outcome) ++aOnly;
            else if (sb.outcome) ++bOnly;
            else ++neither;
            dE.push_back(static_cast<double>(sa.E - sb.E));
            dD.push_back(static_cast<double>(sa.dLock - sb.dLock));
            mg::Json row = mg::Json::object();
            row["unit"] = u.key;
            row["brief_id"] = u.brief;
            row["seed"] = u.seed;
            row["a"] = sideJson(sa);
            row["b"] = sideJson(sb);
            unitRows.push(row);
        }
        mg::Json r = mg::Json::object();
        r["schema"] = "mg.kit.paired/1";
        r["plan_sha256"] = plan["plan_sha256"];
        r["arm_a"] = armA;
        r["arm_b"] = armB;
        r["outcome"] = outcome;
        r["units_total"] = static_cast<std::int64_t>(units.size());
        r["non_ok"] = nonOk;
        r["both"] = both;
        r["a_only"] = aOnly;
        r["b_only"] = bOnly;
        r["neither"] = neither;
        r["mcnemar_p_two_sided"] = mg::xstats::mcnemarExact(aOnly, bOnly);
        r["sign_E"] = mg::xstats::signTest(dE, "drop");
        r["sign_D_lock"] = mg::xstats::signTest(dD, "drop");
        r["methods"] = "mcnemar_exact (binomial, two-sided); sign_test zero_method drop; differences are arm A minus arm B";
        r["units"] = unitRows;
        if (!writeBytes(pathFromUtf8(out), dumps(r, Form::PrettyUnicode) + "\n"))
            throw EvidenceError(kExitIo, "evidence.io.write", "cannot write " + out);
        return Outcome::ok(r);
    };
    return c;
}

}  // namespace mgevidence::kit::ver
