// The operator's experiment verbs (MG-959; port of scripts/experiments/studio.py experiment_dir, op_new_experiment,
// prereg_fields and op_freeze). The reproducibility lint is op_lint.h/op_lint.cpp (MG-959b, studio.py lint_experiment).
// See op.h.
#include "op.h"

#include "canonjson.h"
#include "op_lint.h"
#include "run.h"

#include <cctype>
#include <regex>
#include <tuple>

namespace mgevidence::op {

namespace {

const char* const kValidatedMethodsRecord = "scripts/experiments/validated_methods.json";

const char* const kPreregFields[] = {"Research question", "Claims and reasons", "Evidence weight", "Claim family (Holm)",
                                     "Claim reasons it may move", "Features", "Design (arms, baselines, ablations)",
                                     "Build configuration per arm", "Units, sample size and power or precision",
                                     "Primary metric", "Secondary metrics", "Analysis plan", "Methods (R6-127 ids)",
                                     "Fallback method", "Support predicate", "Stopping rule", "Exclusion rules",
                                     "Seeds and pinning", "Cost class", "Falsifier", "Back to the paper if supported",
                                     "Back to the paper if null", "Back to the paper if contrary"};

// studio.py RUN_TEMPLATE after str.format(name=...), with @NAME@ standing for the name.
const char* const kRunTemplate = R"TPL("""Experiment @NAME@: `python -I run.py --bin <studio binary folder>` (offline; writes results/result.json).

Reads only the files listed in fixtures.json; every studio call goes through the recorded client."""
import json
import os
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[3]  # <repo>/docs/lab/experiments/@NAME@
sys.path.insert(0, os.environ.get("MG_EXPERIMENTS") or str(ROOT / "scripts" / "experiments"))
from studio import Client, api  # noqa: E402


def main(argv):
    bin_dir = argv[argv.index("--bin") + 1] if "--bin" in argv else None
    client = Client(session="exp-@NAME@", bin=bin_dir, root=str(ROOT))
    rows = []
    for f in json.loads((HERE / "fixtures.json").read_text(encoding="utf-8"))["fixtures"]:
        if not f["path"].endswith((".mgl", ".mid", ".midi", ".mgproj")):
            continue  # not a song (a mock provider script, a brief)
        r = api.info(client, input=str(ROOT / f["path"]))
        rows.append({"path": f["path"], "content_hash": r.content_hash})
    (HERE / "results").mkdir(exist_ok=True)
    (HERE / "results" / "result.json").write_text(json.dumps({"rows": rows}, indent=2, sort_keys=True) + "\n",
                                                  encoding="utf-8")


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
)TPL";

struct Experiment {
    fs::path root;
    std::string name;
    fs::path folder;
};

Experiment experimentDir(const std::vector<std::string>& tokens, const std::string& verb) {
    auto [opts, pos] = parseOptions(tokens, Allowed{{"root", Kind::Value}});
    static const std::regex name("^[a-z0-9][a-z0-9-]{0,63}$");
    if (pos.size() != 1 || !std::regex_match(pos[0], name))
        throw OpError("refused", "op.scaffold.name", "op " + verb + " takes one name of letters a-z, digits and '-'");
    const fs::path root = run::resolvePath(opts.get("root").empty() ? repo() : pathFromUtf8(opts.get("root")));
    return {root, pos[0], root / kExperimentsDir / pathFromUtf8(pos[0])};
}

// prereg_fields: `- **Field**: value` lines (value trimmed; a later line wins).
std::map<std::string, std::string> preregFields(const std::string& text) {
    static const std::regex line(R"(^- \*\*(.+?)\*\*:(.*)$)");
    std::map<std::string, std::string> found;
    for (const auto& l : splitLinesText(text)) {
        std::smatch m;
        if (!std::regex_match(l, m, line)) continue;
        std::string v = m[2];
        const char* ws = " \t\r\n\f\v";
        const auto b = v.find_first_not_of(ws);
        found[m[1]] = b == std::string::npos ? std::string() : v.substr(b, v.find_last_not_of(ws) - b + 1);
    }
    return found;
}


// MG-1876 (AC-3, AC-4): the optional design.json sealing guards. Without design.json none of this runs.
struct DesignVerdict {
    mg::Json methods = mg::Json::array();
    mg::Json arms = mg::Json::array();
    std::string designSha;
};

[[noreturn]] void designRefuse(const std::string& code, const std::string& message) {
    throw OpError("refused", "op.freeze." + code, message);
}

bool credentialName(std::string key) {
    for (auto& c : key) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    for (const char* bad : {"api_key", "apikey", "token", "password", "secret", "authorization"})
        if (key == bad) return true;
    return false;
}

// Refuses a credential-named key at any depth; names the path, never the value.
void refuseCredentials(const mg::Json& v, const std::string& path, const std::string& arm) {
    if (v.isObject()) {
        for (const auto& [k, child] : v.asObject()) {
            const std::string p = path.empty() ? k : path + "." + k;
            if (credentialName(k)) designRefuse("credential", "arm " + arm + ": request field " + p + " is a credential; requests never carry credentials");
            refuseCredentials(child, p, arm);
        }
    } else if (v.isArray()) {
        for (const auto& child : v.asArray()) refuseCredentials(child, path, arm);
    }
}

bool coveredByVaried(const std::string& path, const std::vector<std::string>& varied) {
    for (const auto& f : varied)
        if (path == f || (path.size() > f.size() && path.compare(0, f.size(), f) == 0 && path[f.size()] == '.')) return true;
    return false;
}

// The first dotted path where a and b differ outside the varied fields (objects compared key by key, other values whole).
std::optional<std::string> unregisteredDifference(const mg::Json& a, const mg::Json& b, const std::string& path,
                                                  const std::vector<std::string>& varied) {
    if (!path.empty() && coveredByVaried(path, varied)) return std::nullopt;
    if (a.isObject() && b.isObject()) {
        std::set<std::string> keys;
        for (const auto& kv : a.asObject()) keys.insert(kv.first);
        for (const auto& kv : b.asObject()) keys.insert(kv.first);
        for (const auto& k : keys) {
            const std::string p = path.empty() ? k : path + "." + k;
            if (!a.contains(k) || !b.contains(k)) {
                if (!coveredByVaried(p, varied)) return p;
                continue;
            }
            if (auto d = unregisteredDifference(a[k], b[k], p, varied)) return d;
        }
        return std::nullopt;
    }
    if (canonical(a) == canonical(b)) return std::nullopt;
    return path.empty() ? std::string("(request)") : path;
}

std::vector<std::string> stringList(const mg::Json& v, const std::string& field, bool required) {
    std::vector<std::string> out;
    if (v.isNull() && !required) return out;
    if (!v.isArray()) designRefuse("design", "design.json field " + field + ": not a list of strings");
    for (const auto& s : v.asArray()) {
        if (!s.isString() || s.asString().empty()) designRefuse("design", "design.json field " + field + ": not a list of non-empty strings");
        out.push_back(s.asString());
    }
    return out;
}

std::optional<std::int64_t> plannedCount(const mg::Json& design, const std::string& field) {
    const mg::Json& v = design[field];
    if (v.isNull()) return std::nullopt;
    if (!v.isInt() || v.asInt() < 0) designRefuse("design", "design.json field " + field + ": not a whole number >= 0");
    return v.asInt();
}

std::optional<DesignVerdict> checkDesign(const fs::path& folder, const fs::path& root) {
    const fs::path file = folder / "design.json";
    if (!isFile(file)) return std::nullopt;
    const auto text = readBytes(file);
    const auto doc = text ? parseJson(*text) : std::nullopt;
    if (!doc || !doc->isObject()) designRefuse("design", "design.json: not a JSON object");
    const mg::Json& design = *doc;
    const auto methods = stringList(design["methods"], "methods", true);
    if (methods.empty()) designRefuse("design", "design.json field methods: empty");
    const auto varied = stringList(design["varied_fields"], "varied_fields", false);
    const auto plannedN = plannedCount(design, "planned_n");
    const auto clusters = plannedCount(design, "clusters");
    if (!design["arms"].isNull() && !design["arms"].isArray()) designRefuse("design", "design.json field arms: not a list");

    DesignVerdict out;
    out.designSha = fileSha(file).asString();
    // AC-3: every minimum comes from the methods validation record, never from this check.
    const auto rtext = readBytes(root / pathFromUtf8(kValidatedMethodsRecord));
    const auto record = rtext ? parseJson(*rtext) : std::nullopt;
    for (const auto& m : methods) {
        const mg::Json& row = record ? (*record)["methods"][m] : mg::Json();
        if (!row.isObject() || row["status"].asString() != "validated")
            designRefuse("method_not_validated", "method " + m + ": not validated in " + kValidatedMethodsRecord);
        mg::Json verdict = mg::Json::object();
        verdict["method"] = m;
        verdict["minimum"] = mg::Json();
        verdict["planned"] = mg::Json();
        verdict["verdict"] = "no_validated_minimum";
        for (const auto& [kind, planned, label] :
             {std::tuple<const char*, std::optional<std::int64_t>, const char*>{"min_clusters", clusters, "clusters"},
              std::tuple<const char*, std::optional<std::int64_t>, const char*>{"min_n", plannedN, "planned_n"}}) {
            if (!row[kind].isNumber()) continue;
            const double minimum = row[kind].asDouble();
            if (!planned)
                designRefuse("method_minimum", "method " + m + ": " + label + " not stated; its validated " + kind + " is " + canonical(row[kind]));
            if (static_cast<double>(*planned) < minimum)
                designRefuse("method_minimum", "method " + m + ": " + label + " " + std::to_string(*planned) + " is below its validated " +
                                                   kind + " " + canonical(row[kind]));
            mg::Json mn = mg::Json::object();
            mn["kind"] = kind;
            mn["value"] = row[kind];
            verdict["minimum"] = mn;
            verdict["planned"] = mg::Json(*planned);
            verdict["verdict"] = "meets";
        }
        out.methods.push(verdict);
    }
    // AC-4: arms differ only in the registered varied fields, and no two arms are identical.
    struct Arm { std::string id; mg::Json request; };
    std::vector<Arm> arms;
    std::set<std::string> ids;
    if (design["arms"].isArray()) {
        for (const auto& a : design["arms"].asArray()) {
            if (!a.isObject() || !a["id"].isString() || a["id"].asString().empty() || !a["request"].isObject())
                designRefuse("design", "design.json field arms: each arm needs a non-empty id and a request object");
            if (!ids.insert(a["id"].asString()).second) designRefuse("design", "design.json field arms: arm id " + a["id"].asString() + " repeats");
            arms.push_back({a["id"].asString(), a["request"]});
        }
    }
    for (const auto& a : arms) refuseCredentials(a.request, "", a.id);
    for (std::size_t i = 0; i < arms.size(); ++i)
        for (std::size_t j = i + 1; j < arms.size(); ++j) {
            if (canonical(arms[i].request) == canonical(arms[j].request))
                designRefuse("identical_arms", "arms " + arms[i].id + " and " + arms[j].id + " have identical requests");
            if (const auto d = unregisteredDifference(arms[i].request, arms[j].request, "", varied))
                designRefuse("unregistered_difference", "arms " + arms[i].id + " and " + arms[j].id + " differ in " + *d +
                                                            ", which is not a registered varied field");
        }
    for (const auto& a : arms) {
        mg::Json rec = mg::Json::object();
        rec["id"] = a.id;
        rec["request_sha256"] = sha256(canonical(a.request));
        out.arms.push(rec);
    }
    return out;
}

}  // namespace

mg::Json opNewExperiment(const std::vector<std::string>& tokens) {
    const Experiment x = experimentDir(tokens, "new-experiment");
    std::error_code ec;
    if (fs::exists(x.folder, ec))
        throw OpError("refused", "op.scaffold.name", "experiment " + x.name + " exists; nothing was written");
    fs::create_directories(x.folder / "results", ec);
    std::string prereg = "# Experiment " + x.name + " (draft preregistration)\n\nFill every field, then run `op freeze`. "
                         "Cost class must be offline.\n";
    for (const char* f : kPreregFields) prereg += std::string("\n- **") + f + "**: ";
    prereg += "\n";
    std::string runPy = kRunTemplate;
    const std::string marker = "@NAME@";
    for (std::size_t pos = 0; (pos = runPy.find(marker, pos)) != std::string::npos; pos += x.name.size())
        runPy.replace(pos, marker.size(), x.name);
    if (!writeText(x.folder / "prereg.md", prereg) || !writeText(x.folder / "run.py", runPy) ||
        !writeText(x.folder / "fixtures.json", "{\n  \"fixtures\": []\n}\n"))
        throw std::runtime_error("cannot write the experiment files");
    mg::Json out = mg::Json::object();
    out["name"] = x.name;
    out["folder"] = pathToUtf8(x.folder.lexically_relative(x.root));
    mg::Json files = mg::Json::array();
    for (const char* f : {"prereg.md", "run.py", "fixtures.json", "results/"}) files.push(mg::Json(f));
    out["files"] = files;
    out["fields"] = mg::Json(static_cast<std::int64_t>(std::size(kPreregFields)));
    return out;
}

mg::Json opFreeze(const std::vector<std::string>& tokens) {
    const Experiment x = experimentDir(tokens, "freeze");
    if (!isFile(x.folder / "prereg.md")) throw OpError("io", "op.io.no_experiment", "no experiment " + x.name);
    std::error_code ec;
    if (fs::exists(x.folder / "prereg.lock.json", ec))
        throw OpError("refused", "op.freeze.frozen", "experiment " + x.name + " is frozen; a frozen entry never changes");
    const auto fields = preregFields(readBytes(x.folder / "prereg.md").value_or(""));
    for (const char* f : kPreregFields) {
        const auto it = fields.find(f);
        if (it == fields.end() || it->second.empty())
            throw OpError("refused", "op.freeze.field_missing", std::string("field ") + f + ": empty or missing");
    }
    if (fields.at("Cost class") != "offline")
        throw OpError("refused", "op.freeze.cost_not_offline", "field Cost class: " + fields.at("Cost class") + " is not offline");
    const auto text = readBytes(x.folder / "fixtures.json");
    const auto doc = text ? parseJson(*text) : std::nullopt;
    if (!doc) throw std::runtime_error("fixtures.json is not JSON");
    const mg::Json fixtures = (*doc)["fixtures"].isArray() ? (*doc)["fixtures"] : mg::Json::array();
    std::vector<std::string> listed;
    for (const auto& fx : fixtures.asArray()) {
        if (!fx.contains("path")) throw std::runtime_error("'path'");  // KeyError, as studio.py
        const std::string path = fx["path"].asString();
        if (!(fileSha(x.root / pathFromUtf8(path)) == fx["sha256"]))
            throw OpError("refused", "op.freeze.fixture_hash", "fixture " + path + ": sha256 differs or file missing");
        listed.push_back(path);
    }
    const auto design = checkDesign(x.folder, x.root);
    mg::Json lock = mg::Json::object();
    lock["schema"] = kLockSchema;
    if (design) {  // MG-1876: only with design.json, so older locks stay byte-identical
        lock["design_sha256"] = design->designSha;
        lock["methods"] = design->methods;
        lock["arms"] = design->arms;
    }
    lock["name"] = x.name;
    lock["prereg_sha256"] = fileSha(x.folder / "prereg.md");
    lock["run_sha256"] = fileSha(x.folder / "run.py");
    lock["fixtures_sha256"] = fileSha(x.folder / "fixtures.json");
    lock["lint"] = lintExperiment(x.folder, x.root, listed);
    if (!writeText(x.folder / "prereg.lock.json", dumps(lock, Form::Pretty))) throw std::runtime_error("cannot write prereg.lock.json");
    return lock;
}

}  // namespace mgevidence::op
