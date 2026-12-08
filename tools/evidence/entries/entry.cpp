// `mg_evidence entry describe|analyze|check-result` (entry.h; MG-930 T004-T006, shared by MG-930..934 and M2/M3).
#include "entry.h"

#include "canonjson.h"
#include "pyjson.h"

#include "midigenesis/analysis/experiment_stats.h"

#include <algorithm>
#include <cmath>
#include <optional>
#include <stdexcept>

namespace mgevidence::entries {

using mg::Json;

namespace {

mg::Json constantsJson(const EntryDef& e, const std::map<std::string, mg::Json>& values) {
    mg::Json out = mg::Json::object();
    for (const auto& k : e.constants) {
        mg::Json row = mg::Json::object();
        row["value"] = values.at(k.name);
        row["overridable"] = mg::Json(k.overridable);
        out[k.name] = row;
    }
    return out;
}

mg::Json strings(const std::vector<std::string>& v) {
    mg::Json a = mg::Json::array();
    for (const auto& s : v) a.push(mg::Json(s));
    return a;
}

// The constants after the test overrides of FILE (validated against the table); `applied` gets the overrides object.
std::map<std::string, mg::Json> constantsWith(const EntryDef& e, const Args& a, mg::Json& applied) {
    std::map<std::string, mg::Json> values;
    for (const auto& k : e.constants) values[k.name] = k.value;
    applied = mg::Json();
    const auto file = a.value("test-overrides");
    if (!file) return values;
    const auto bytes = readBytes(pathFromUtf8(*file));
    if (!bytes) throw EvidenceError(kExitIo, "entry.io.overrides", "cannot read the test overrides file");
    std::string why;
    const auto doc = parseJson(*bytes, &why);
    if (!doc || !doc->isObject())
        throw EvidenceError(kExitValidation, "entry.validation.overrides", "test overrides: not a JSON object " + why);
    for (const auto& [name, v] : doc->asObject()) {
        if (name == kPlantedRaise) {  // the R8 test-mode throw hook (entry.h): a type name, never a constant
            if (!v.isString() || v.asString().empty())
                throw EvidenceError(kExitValidation, "entry.validation.override_fixed",
                                    std::string("test overrides: ") + kPlantedRaise + " must name a Python exception type");
            continue;
        }
        const Constant* k = nullptr;
        for (const auto& c : e.constants)
            if (c.name == name) k = &c;
        if (!k)
            throw EvidenceError(kExitValidation, "entry.validation.override_name",
                                "test overrides: " + name + " is not a constant of " + e.id);
        if (!k->overridable)
            throw EvidenceError(kExitValidation, "entry.validation.override_fixed",
                                "test overrides: " + name + " of " + e.id + " is not overridable");
        values[name] = v;
    }
    applied = *doc;
    return values;
}

std::string requireValue(const Args& a, const char* name) {
    const auto v = a.value(name);
    if (!v) throw EvidenceError(kExitUsage, "entry.usage.argument", std::string("--") + name + " is required");
    return *v;
}

Command describeCommand() {
    Command c;
    c.name = "entry describe";
    c.summary = "the registered constants, methods and deviations of an entry analysis (B1 single source)";
    c.schema = kDescribeSchema;
    c.usage = "--entry Exx [--test-overrides FILE]";
    c.valueOptions = {"entry", "test-overrides"};
    c.run = [](const Args& a) {
        const EntryDef& e = findEntry(requireValue(a, "entry"));
        mg::Json applied;
        const auto values = constantsWith(e, a, applied);
        mg::Json r = mg::Json::object();
        r["schema"] = mg::Json(kDescribeSchema);
        r["entry"] = mg::Json(e.id);
        r["summary"] = mg::Json(e.summary);
        r["constants"] = constantsJson(e, values);
        r["methods"] = strings(e.methods);
        r["deviations"] = strings(e.deviations);
        r["overrides"] = applied;
        return Outcome::ok(r);
    };
    return c;
}

// The input of `entry analyze` and `entry step`: mode, run folder, overrides (refused in registered mode), steps.json
// (schema, run id, entry) and the MG-909 listing of the same run.
const EntryDef& loadInput(const Args& a, EntryInput& in, std::optional<RecordedInputs>& recorded) {
    const EntryDef& e = findEntry(requireValue(a, "entry"));
    const std::string mode = requireValue(a, "mode");
    if (mode != "dry" && mode != "registered")
        throw EvidenceError(kExitUsage, "entry.usage.argument", "--mode must be dry or registered");
    const fs::path run = fs::absolute(pathFromUtf8(requireValue(a, "run"))).lexically_normal();
    std::error_code ec;
    if (!fs::is_directory(run, ec))
        throw EvidenceError(kExitIo, "entry.io.missing_folder", "run folder " + pathToUtf8(run.filename()) + " missing");
    if (a.value("test-overrides") && mode == "registered")
        throw EvidenceError(kExitRefused, "entry.refused.overrides_registered",
                            "test overrides are refused in registered mode");
    in.runDir = run;
    in.constants = constantsWith(e, a, in.overrides);
    const auto bytes = readBytes(run / "steps.json");
    if (!bytes) throw EvidenceError(kExitRefused, "entry.refused.recorded.missing", "steps.json missing in the run folder");
    std::string why;
    const auto steps = parseJson(*bytes, &why);
    if (!steps || !steps->isObject() || !(*steps)["schema"].isString() ||
        (*steps)["schema"].asString() != kStepsSchema || !(*steps)["run_id"].isString() ||
        !(*steps)["entry"].isString() || (*steps)["entry"].asString() != e.id)
        throw EvidenceError(kExitValidation, "entry.validation.steps",
                            std::string("steps.json is not an ") + kStepsSchema + " document of " + e.id);
    in.steps = *steps;
    const std::string runId = (*steps)["run_id"].asString();
    recorded.emplace(run, runId);
    for (const auto& ln : recorded->lines())
        if (!ln.isObject() || !ln["run_id"].isString() || ln["run_id"].asString() != runId)
            throw EvidenceError(kExitRefused, "entry.refused.recorded.other_run",
                                "the recorded listing belongs to another run than steps.json");
    in.recorded = &*recorded;
    return e;
}

Command analyzeCommand() {
    Command c;
    c.name = "entry analyze";
    c.summary = "run an entry analysis over the recorded inputs of one run folder (steps.json, MG-909 listing)";
    c.schema = kAnalyzeSchema;
    c.usage = "--entry Exx --run DIR --mode dry|registered [--root DIR] [--stage NAME] [--code C] [--test-overrides FILE]";
    c.valueOptions = {"entry", "run", "mode", "test-overrides", "root", "stage", "code"};
    c.run = [](const Args& a) {
        EntryInput in;
        std::optional<RecordedInputs> recorded;
        const EntryDef& e = loadInput(a, in, recorded);
        if (const auto root = a.value("root")) in.root = fs::absolute(pathFromUtf8(*root)).lexically_normal();
        else if (e.needsRoot)
            throw EvidenceError(kExitUsage, "entry.usage.root_required", "--root is required for " + e.id);
        if (const auto stage = a.value("stage")) in.stage = *stage;
        if (in.stage != "full" && std::find(e.stages.begin(), e.stages.end(), in.stage) == e.stages.end())
            throw EvidenceError(kExitUsage, "entry.usage.stage", "--stage " + in.stage + ": no stage of that name for " + e.id);
        if (const auto code = a.value("code")) in.code = *code;
        EntryOutput out;
        if (in.overrides.isObject() && in.overrides.contains(kPlantedRaise))  // R8 test-mode throw hook (dry only)
            throw EvidenceError(kExitInternal, "entry.analysis_error",
                                in.overrides[kPlantedRaise].asString() + ": planted raise (test overrides)");
        try {
            out = e.analyze(in);
        } catch (const EvidenceError&) {
            throw;
        } catch (const AnalysisError& ex) {
            throw EvidenceError(kExitInternal, "entry.analysis_error", ex.type + ": " + ex.what());
        } catch (const std::overflow_error& ex) {  // R8: Python's names for the C++ exceptions of the stats port
            throw EvidenceError(kExitInternal, "entry.analysis_error", std::string("OverflowError: ") + ex.what());
        } catch (const std::domain_error& ex) {
            throw EvidenceError(kExitInternal, "entry.analysis_error", std::string("ValueError: ") + ex.what());
        } catch (const std::invalid_argument& ex) {
            throw EvidenceError(kExitInternal, "entry.analysis_error", std::string("ValueError: ") + ex.what());
        }
        if (!in.overrides.isNull()) out.result["overrides"] = in.overrides;
        mg::Json r = mg::Json::object();
        r["schema"] = mg::Json(kAnalyzeSchema);
        r["entry"] = mg::Json(e.id);
        r["result"] = out.result;
        r["exclusions"] = out.exclusions;
        r["technical_failures"] = out.technicalFailures;
        r["cluster_bootstraps"] = out.clusterBootstraps;
        r["written"] = out.written;
        r["stats_calls"] = out.statsCalls;
        r["inputs_read"] = out.inputsRead;
        r["overrides"] = in.overrides;
        return Outcome::ok(r);
    };
    return c;
}

// MG-931 T002/T003 (shared step mode): a question the step list's call plan depends on (E17 route and scored, E06 the
// next MCP step), answered from the recorded inputs so far. A step is a pure read: it writes no run file and reports no
// exclusion; `entry analyze` recomputes what it needs and is the only source of the result.
Command stepCommand() {
    Command c;
    c.name = "entry step";
    c.summary = "answer one call-plan question of an entry from the recorded inputs so far (no run file, no result)";
    c.schema = kStepSchema;
    c.usage = "--entry Exx --step NAME --run DIR --mode dry|registered [--test-overrides FILE]"
              " | --entry E64|E44 --step NAME --run DIR --run-id ID [--call N]... [--test-overrides FILE]";
    c.valueOptions = {"entry", "step", "run", "mode", "run-id", "test-overrides"};
    c.listOptions = {"call"};  // M3 (MG-938, MG-939): E64 and E44 steps over the recorded calls named by --call
    c.run = [](const Args& a) {
        if (const auto id = a.value("entry"); id && m3HasSteps(findEntry(*id).id)) return runM3Step(a);  // m3step.cpp
        EntryInput in;
        std::optional<RecordedInputs> recorded;
        const EntryDef& e = loadInput(a, in, recorded);
        const std::string name = requireValue(a, "step");
        const auto it = e.steps.find(name);
        if (it == e.steps.end())
            throw EvidenceError(kExitUsage, "entry.usage.step", "--step " + name + ": no step of that name for " + e.id);
        mg::Json r = mg::Json::object();
        r["schema"] = mg::Json(kStepSchema);
        r["entry"] = mg::Json(e.id);
        r["step"] = mg::Json(name);
        r["result"] = it->second(in);
        r["overrides"] = in.overrides;
        return Outcome::ok(r);
    };
    return c;
}

// Divergence note (MG-930 T006): `mg_evidence result check` (MG-915, G6) is not on main at implementation, so the
// rejection of a registered result with test overrides lives here; MG-915 takes it over when it lands.
Command checkResultCommand() {
    Command c;
    c.name = "entry check-result";
    c.summary = "refuse a registered (or of-record) result that carries test overrides";
    c.schema = "mg.entry.check_result/1";
    c.usage = "RESULT.json";
    c.minPositional = c.maxPositional = 1;
    c.run = [](const Args& a) {
        const auto bytes = readBytes(pathFromUtf8(a.positional[0]));
        if (!bytes) throw EvidenceError(kExitIo, "entry.io.result", "cannot read the result file");
        const auto res = parseJson(*bytes);
        if (!res || !res->isObject()) throw EvidenceError(kExitValidation, "entry.validation.result", "result is not an object");
        const bool registered = ((*res)["mode"].isString() && (*res)["mode"].asString() == "registered") ||
                                ((*res)["of_record"].isBool() && (*res)["of_record"].asBool());
        const bool overridden = res->asObject().count("overrides") > 0;
        if (registered && overridden)
            throw EvidenceError(kExitValidation, "entry.validation.overrides_registered",
                                "a registered result carries test overrides");
        mg::Json r = mg::Json::object();
        r["ok"] = mg::Json(true);
        r["registered"] = mg::Json(registered);
        r["overrides"] = mg::Json(overridden);
        return Outcome::ok(r);
    };
    return c;
}

}  // namespace

const mg::Json& EntryInput::c(const std::string& name) const {
    const auto it = constants.find(name);
    if (it == constants.end()) throw EvidenceError(kExitInternal, "entry.internal.constant", "unknown constant " + name);
    return it->second;
}

const std::vector<EntryDef>& allEntries() {
    static const std::vector<EntryDef> all = {
        e02Entry(),
        e17Entry(),
        e29Entry(),
        e59Entry(),
        e43Entry(), e63Entry(), e57Entry(), e52Entry(), e31Entry(),  // M2 (MG-935..937)
        e51Entry(),
        e48Entry(),
        e49Entry(),
        e42Entry(),
        e47Entry(),
        e03Entry(),  // M3
        e64Entry(),  // M3
        e01Entry(),  // M3
        e07Entry(),  // M3
        e44Entry(),  // M3
        e05Entry(), e08Entry(), e09Entry(), e11Entry(), e10Entry(),  // M6 (MG-945, MG-946)
        e39Entry(), e32Entry(), e50Entry(), e04Entry(), e58Entry(), e56Entry(),  // M5 (MG-942..944)
        e13Entry(), e60Entry(), e14Entry(), e15Entry(), e26Entry(),  // M7 (MG-947/948)
        e34Entry(),  // M8 (MG-949)
        e35Entry(),  // M8 (MG-949)
        e36Entry(),  // M8 (MG-949)
        e41Entry(),  // M8 (MG-949)
        e65Entry(),  // M8 (MG-949)
        e46Entry(),  // M8 (MG-949)
        e06Entry(),  // M9 (MG-931)
    };
    return all;
}

const EntryDef& findEntry(const std::string& id) {
    std::string up = id;
    for (char& ch : up) ch = static_cast<char>(ch >= 'a' && ch <= 'z' ? ch - 'a' + 'A' : ch);
    if (up.rfind("E-", 0) == 0) up.erase(1, 1);
    for (const auto& e : allEntries())
        if (e.id == up) return e;
    throw EvidenceError(kExitUsage, "entry.usage.entry", "--entry " + id + ": no entry analysis of that id");
}

const mg::Json& need(const mg::Json& obj, const std::string& key, const std::string& where, const std::string& file) {
    if (!obj.isObject() || !obj.contains(key))
        throw EvidenceError(kExitValidation, "entry.validation.missing_key",
                            "required key " + (where.empty() ? key : where + "." + key) + " missing in " + file);
    return obj[key];
}

namespace {
const mg::Json& typed(const mg::Json& v, bool ok, const char* type, const std::string& key, const std::string& where,
                      const std::string& file) {
    if (!ok)
        throw EvidenceError(kExitValidation, "entry.validation.key_type",
                            "key " + (where.empty() ? key : where + "." + key) + " in " + file + " is not " + type);
    return v;
}
}  // namespace

const mg::Json& needObject(const mg::Json& obj, const std::string& key, const std::string& where, const std::string& file) {
    const mg::Json& v = need(obj, key, where, file);
    return typed(v, v.isObject(), "an object", key, where, file);
}
const mg::Json& needArray(const mg::Json& obj, const std::string& key, const std::string& where, const std::string& file) {
    const mg::Json& v = need(obj, key, where, file);
    return typed(v, v.isArray(), "an array", key, where, file);
}
const mg::Json& needString(const mg::Json& obj, const std::string& key, const std::string& where, const std::string& file) {
    const mg::Json& v = need(obj, key, where, file);
    return typed(v, v.isString(), "a string", key, where, file);
}

std::optional<std::string> readRunInput(const EntryInput& in, EntryOutput& out, const std::string& rel) {
    const fs::path given = pathFromUtf8(rel);
    const fs::path full = (in.runDir / given).lexically_normal();
    const fs::path inside = full.lexically_relative(in.runDir);
    const std::string first = inside.empty() ? std::string() : pathToUtf8(*inside.begin());
    if (rel.empty() || given.is_absolute() || given.has_root_name() || given.has_root_directory() || inside.empty() ||
        first == ".." || first == ".")
        throw EvidenceError(kExitRefused, "entry.refused.outside_run",
                            "the studio-written input " + rel + " is outside the run folder");
    auto bytes = readBytes(full);
    if (!bytes) return std::nullopt;
    mg::Json row = mg::Json::object();
    row["path"] = mg::Json(pathToUtf8(inside));
    row["sha256"] = mg::Json(sha256(*bytes));
    out.inputsRead.push(row);
    return bytes;
}

void writeRunJson(const EntryInput& in, EntryOutput& out, const std::string& name, const mg::Json& doc) {
    const std::string text = pyDumps(doc, 1);
    if (!writeText(in.runDir / pathFromUtf8(name), text))
        throw EvidenceError(kExitIo, "entry.io.write", "cannot write " + name);
    out.written[name] = mg::Json(*fileSha256(in.runDir / pathFromUtf8(name)));
}

Json rawRow(const std::string& unit, const std::string& reference, std::optional<double> value, const Json& seed, bool ok) {
    Json row = Json::object();
    row["unit"] = Json(unit);
    row["status"] = Json(ok ? "ok" : "technical_failure");
    Json vals = Json::object();
    vals[reference] = ok && value && std::isfinite(*value) ? Json(*value) : Json();
    row["values"] = vals;
    if (!seed.isNull()) row["seed"] = seed;
    return row;
}

std::vector<Json> rawArmRows(const std::string& unit, const std::string& reference, const std::vector<std::int64_t>& seeds,
                             const SeedValues& a, const SeedValues& b) {
    auto has = [](const SeedValues& s, std::int64_t k) {
        return std::any_of(s.begin(), s.end(), [&](const auto& x) { return x.first == k; });
    };
    std::map<std::int64_t, double> va, vb;
    std::vector<double> la, lb;  // dict values in insertion order (the seeds in run order)
    for (const auto& [s, v] : a)
        if (v) {
            if (!va.count(s)) la.push_back(*v);
            va[s] = *v;
        }
    for (const auto& [s, v] : b)
        if (v) {
            if (!vb.count(s)) lb.push_back(*v);
            vb[s] = *v;
        }
    std::optional<double> unitValue;
    if (!va.empty() && !vb.empty()) unitValue = mg::xstats::mean(la) - mg::xstats::mean(lb);
    std::vector<std::int64_t> carry;
    for (auto s : seeds)
        if (va.count(s) && vb.count(s) && std::find(carry.begin(), carry.end(), s) == carry.end()) carry.push_back(s);
    if (carry.empty() && unitValue)
        for (auto s : seeds)
            if (va.count(s) || vb.count(s)) {
                carry.push_back(s);
                break;
            }
    bool same = va.size() == vb.size();
    for (const auto& kv : va) same = same && vb.count(kv.first);
    std::vector<Json> rows;
    for (auto s : seeds) {
        if (std::find(carry.begin(), carry.end(), s) != carry.end())
            rows.push_back(rawRow(unit, reference, same ? std::optional<double>(va[s] - vb[s]) : unitValue, Json(s), true));
        else
            rows.push_back(rawRow(unit, reference, std::nullopt, Json(s), has(a, s) && has(b, s)));
    }
    return rows;
}

void writeRawTable(const EntryInput& in, EntryOutput& out, const std::vector<Json>& rows, const std::string& reference) {
    Json doc = Json::object();
    doc["schema"] = Json("mg.multiverse.raw/1");
    Json pre = Json::object();  // stats.RAW_LEVELS_HL
    for (const auto& [k, v] : std::vector<std::pair<const char*, const char*>>{
             {"aggregation", "seed_mean"}, {"zeros", "pratt"}, {"exclusions", "as_registered"}, {"unknown", "exclude"},
             {"test", "wilcoxon"}, {"interval", "percentile"}})
        pre[k] = Json(v);
    doc["preregistered"] = pre;
    doc["skipped"] = Json::array();
    doc["reference"] = Json(reference);
    Json rr = Json::array();
    for (const auto& r : rows) rr.push(r);
    doc["rows"] = rr;
    if (!writeBytes(in.runDir / "raw.json", pyDumps(doc, 1) + "\n"))  // write_bytes: LF kept on every platform
        throw EvidenceError(kExitIo, "entry.io.write", "cannot write raw.json");
    out.written["raw.json"] = Json(*fileSha256(in.runDir / "raw.json"));
}

std::vector<Command> entryCommands() { return {describeCommand(), analyzeCommand(), stepCommand(), checkResultCommand()}; }

}  // namespace mgevidence::entries
