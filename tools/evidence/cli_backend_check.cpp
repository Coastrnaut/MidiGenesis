// MG-1222: `mg_evidence backend-check --cells CELLS.jsonl --analysis PLAN.json [--out REPORT.json]`
// (specs/1222-mg-1222-evidence-backend-check/contracts/backend-check.md). Owner Q5 (2026-12-11, strict): CLI cells are a
// separate arm and are never pooled with API cells; the plan has no pooling switch. Order: the cells pass the MG-1221
// contract (exit 7 backend_fields.*), the plan is well formed (exit 7 backend_check.plan), then every pooling rule runs
// and all defects are listed (exit 5, report written) or the check passes (exit 0). Reads only its two inputs; no
// environment, credential file, program start or network (owner Q6).
#include "cli_backend.h"

#include "canonjson.h"
#include "files.h"

#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"

#include <cstdint>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace mgevidence {

namespace {

[[noreturn]] void badPlan(const std::string& message) {
    throw EvidenceError(kExitRefused, "backend_check.plan", message);
}

struct Unit {
    std::string name, arm, backend;
    std::vector<std::string> cells;
    bool safetyIncluded = false;  // MG-4164: "safety_stop_group": "included"
};
struct Excluded {
    std::string cell, reason;
};
struct Plan {
    std::vector<Unit> units;
    std::vector<Excluded> excluded;
};

std::string nonEmptyText(const mg::Json& o, const std::string& key, const std::string& where) {
    if (!o.contains(key) || !o[key].isString() || o[key].asString().empty())
        badPlan(where + ": `" + key + "` must be non-empty text");
    return o[key].asString();
}

Plan parsePlan(const std::string& text) {
    std::string err;
    const auto parsed = parseJson(text, &err);
    if (!parsed || !parsed->isObject()) badPlan("the plan is not a JSON object");
    const mg::Json& p = *parsed;
    if (p["schema"].asString() != "mg.evidence.analysis_units/1") badPlan("schema must be mg.evidence.analysis_units/1");
    if (!p["units"].isArray() || p["units"].asArray().empty())
        badPlan("`units` must be a non-empty list: an analysis over nothing proves nothing");
    Plan plan;
    std::set<std::string> names;
    std::size_t i = 0;
    for (const auto& u : p["units"].asArray()) {
        const std::string where = "units[" + std::to_string(i++) + "]";
        if (!u.isObject()) badPlan(where + " is not an object");
        Unit unit;
        unit.name = nonEmptyText(u, "name", where);
        unit.arm = nonEmptyText(u, "arm", where);
        unit.backend = nonEmptyText(u, "backend", where);
        if (unit.backend != "api" && unit.backend != "cli") badPlan(where + ": backend must be api or cli");
        if (!names.insert(unit.name).second) badPlan(where + ": unit name " + unit.name + " repeated");
        if (u.contains("safety_stop_group")) {  // MG-4164: the unit includes answers after a safety stop on purpose
            if (!u["safety_stop_group"].isString() || u["safety_stop_group"].asString() != "included")
                badPlan(where + ": `safety_stop_group` can only be \"included\"");
            unit.safetyIncluded = true;
        }
        if (!u["cells"].isArray() || u["cells"].asArray().empty()) badPlan(where + ": `cells` must be a non-empty list");
        for (const auto& c : u["cells"].asArray()) {
            if (!c.isString() || c.asString().find('#') == std::string::npos)
                badPlan(where + ": every cell reference is text <cell_id>#<attempt>");
            unit.cells.push_back(c.asString());
        }
        plan.units.push_back(std::move(unit));
    }
    if (p.contains("excluded")) {
        if (!p["excluded"].isArray()) badPlan("`excluded` must be a list");
        std::size_t j = 0;
        for (const auto& e : p["excluded"].asArray()) {
            const std::string where = "excluded[" + std::to_string(j++) + "]";
            if (!e.isObject()) badPlan(where + " is not an object");
            plan.excluded.push_back({nonEmptyText(e, "cell", where), nonEmptyText(e, "reason", where)});
        }
    }
    return plan;
}

std::string readIn(const std::string& path) {
    const auto bytes = readBytes(pathFromUtf8(path));
    if (!bytes) throw EvidenceError(kExitIo, "evidence.io.read", "cannot read " + path);
    return *bytes;
}

std::string refOf(const clibackend::CellRecord& r) { return r.cellId + "#" + std::to_string(r.attempt); }

Outcome runCheck(const Args& a) {
    const auto cellsPath = a.value("cells");
    const auto planPath = a.value("analysis");
    if (!cellsPath || !planPath)
        throw EvidenceError(kExitUsage, "evidence.usage.argument", "--cells FILE and --analysis FILE are required");
    const auto set = clibackend::validateCellRecords(readIn(*cellsPath));
    const Plan plan = parsePlan(readIn(*planPath));

    std::map<std::string, const clibackend::CellRecord*> byRef;
    for (const auto& r : set.cells) byRef[refOf(r)] = &r;

    mg::JsonArray defects;
    auto defect = [&](const std::string& code, const std::string& unit, const std::string& cell, const std::string& msg) {
        mg::JsonObject d;
        d["code"] = "backend_check." + code;
        d["unit"] = unit;
        d["cell"] = cell;
        d["message"] = msg;
        defects.emplace_back(std::move(d));
    };

    std::map<std::string, std::string> placedIn;          // ref -> unit name or "excluded"
    std::map<std::string, std::set<std::string>> armBackends;  // arm -> declared backends
    std::map<std::string, std::map<std::string, std::int64_t>> armCounts;
    mg::Json safetyGroups = mg::Json::object();  // MG-4164: per unit, only reported when a cell record has the mark
    for (const auto& u : plan.units) {
        std::int64_t answered = 0, unknown = 0, plain = 0;
        std::set<std::string> seenBackends;
        std::vector<std::pair<std::string, std::string>> mismatched;  // ref, backend
        for (const auto& ref : u.cells) {
            const auto it = byRef.find(ref);
            if (it == byRef.end()) {
                defect("unknown_cell", u.name, ref, "unit " + u.name + " names " + ref + ", which has no cell record");
                continue;
            }
            if (const auto prev = placedIn.find(ref); prev != placedIn.end()) {
                defect("cell_twice", u.name, ref, ref + " is placed in " + prev->second + " and in unit " + u.name);
                continue;
            }
            placedIn[ref] = "unit " + u.name;
            const std::string& g = it->second->safetyStopGroup;
            ++(g == "answered_after_safety_stop" ? answered : g == "safety_stop_unknown" ? unknown : plain);
            const std::string& b = it->second->backend;
            seenBackends.insert(b);
            if (b != u.backend) mismatched.emplace_back(ref, b);
            ++armCounts[u.arm][b];
        }
        if (seenBackends.size() > 1) {  // a pooled unit is reported once as pooled (owner Q5)
            defect("pooled", u.name, "",
                   "unit " + u.name + " pools API and CLI cells; CLI cells are a separate arm, never pooled (owner Q5)");
        } else {
            for (const auto& [ref, b] : mismatched)
                defect("declared_mismatch", u.name, ref,
                       "unit " + u.name + " declares " + u.backend + " but " + ref + " ran on " + b);
        }
        if (answered + unknown > 0 && plain > 0 && !u.safetyIncluded)  // MG-4164: never pooled silently (research 2026-12-22)
            defect("safety_pooled", u.name, "",
                   "unit " + u.name + " pools " + std::to_string(answered) + " answer(s) after a safety stop and " +
                       std::to_string(unknown) + " unknown cell(s) with " + std::to_string(plain) +
                       " other cell(s); give them their own unit or say \"safety_stop_group\": \"included\"");
        mg::Json sg = mg::Json::object();
        sg["answered_after_safety_stop"] = answered;
        sg["safety_stop_unknown"] = unknown;
        sg["included"] = u.safetyIncluded;
        safetyGroups[u.name] = sg;
        armBackends[u.arm].insert(u.backend);
    }
    for (const auto& [arm, backends] : armBackends)
        if (backends.size() > 1)
            defect("arm_shared", "", "", "arm " + arm + " is used by an API unit and a CLI unit; give the CLI cells their own arm (owner Q5)");
    for (const auto& e : plan.excluded) {
        if (!byRef.count(e.cell)) {
            defect("unknown_cell", "", e.cell, "excluded entry names " + e.cell + ", which has no cell record");
            continue;
        }
        if (const auto prev = placedIn.find(e.cell); prev != placedIn.end()) {
            defect("cell_twice", "", e.cell, e.cell + " is placed in " + prev->second + " and excluded");
            continue;
        }
        placedIn[e.cell] = "excluded";
    }
    for (const auto& r : set.cells)
        if (!placedIn.count(refOf(r)))
            defect("cell_unassigned", "", refOf(r), refOf(r) + " is in no unit and not excluded with a reason");

    // Side-by-side counts (research v2 §4): a cell id with an attempt on each backend is a switched cell.
    std::map<std::string, std::set<std::string>> backendsById;
    std::int64_t mockCells = 0, answeredCells = 0, unknownCells = 0;
    for (const auto& r : set.cells) {
        backendsById[r.cellId].insert(r.backend);
        if (r.mock) ++mockCells;
        if (r.safetyStopGroup == "answered_after_safety_stop") ++answeredCells;
        if (r.safetyStopGroup == "safety_stop_unknown") ++unknownCells;
    }
    const bool anySafetyMark = answeredCells + unknownCells > 0;
    std::int64_t switched = 0;
    for (const auto& [id, b] : backendsById)
        if (b.size() > 1) ++switched;

    mg::Json arms = mg::Json::object();
    for (const auto& [arm, counts] : armCounts) {
        mg::Json c = mg::Json::object();
        c["api"] = counts.count("api") ? counts.at("api") : 0;
        c["cli"] = counts.count("cli") ? counts.at("cli") : 0;
        arms[arm] = c;
    }
    mg::Json counts = mg::Json::object();
    counts["units"] = static_cast<std::int64_t>(plan.units.size());
    counts["cells"] = static_cast<std::int64_t>(set.cells.size());
    counts["api"] = set.api;
    counts["cli"] = set.cli;
    counts["excluded"] = static_cast<std::int64_t>(plan.excluded.size());
    counts["mock_cells"] = mockCells;
    counts["switched_cells"] = switched;
    if (anySafetyMark) {  // MG-4164: without a mark the report keeps MG-1222's bytes
        counts["answered_after_safety_stop"] = answeredCells;
        counts["safety_stop_unknown"] = unknownCells;
    }
    const bool pass = defects.empty();
    const std::string firstCode = pass ? "" : defects.front()["code"].asString();
    const std::string firstMsg = pass ? "" : defects.front()["message"].asString();
    const std::size_t nDefects = defects.size();

    mg::Json report = mg::Json::object();
    report["schema"] = "mg.evidence.backend_check_report/1";
    report["result"] = pass ? "pass" : "fail";
    report["defects"] = mg::Json(std::move(defects));
    report["arms"] = arms;
    report["counts"] = counts;
    if (anySafetyMark) report["safety_stop_groups"] = safetyGroups;
    const std::string text = dumps(report, Form::Pretty);
    if (const auto out = a.value("out"))
        if (!atomicWrite(pathFromUtf8(*out), text)) throw EvidenceError(kExitIo, "evidence.io.write", "cannot write " + *out);
    if (!pass)
        throw EvidenceError(kExitValidation, firstCode,
                            std::to_string(nDefects) + " defect(s); first: " + firstMsg);
    mg::Json result = mg::Json::object();
    result["result"] = "pass";
    result["counts"] = counts;
    result["report_sha256"] = mg::sha256Hex(text);
    Outcome o = Outcome::ok(result);
    o.text = "backend-check: pass units=" + std::to_string(plan.units.size()) + " cells=" +
             std::to_string(set.cells.size()) + " api=" + std::to_string(set.api) + " cli=" + std::to_string(set.cli) +
             " switched=" + std::to_string(switched) + "\n";
    return o;
}

}  // namespace

Command backendCheckCommand() {
    Command c;
    c.name = "backend-check";
    c.summary = "refuse an analysis that pools API and CLI cells; CLI cells are a separate arm (MG-1222, owner Q5); "
                "answers after a safety stop are never pooled silently (MG-4164)";
    c.schema = "mg.evidence.backend_check_report/1";
    c.usage = "--cells CELLS.jsonl --analysis PLAN.json [--out REPORT.json] [--json]";
    c.valueOptions = {"cells", "analysis", "out"};
    c.run = runCheck;
    return c;
}

}  // namespace mgevidence
