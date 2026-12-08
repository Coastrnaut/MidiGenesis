// The operator's experiment verbs (MG-959; port of scripts/experiments/studio.py experiment_dir, op_new_experiment,
// prereg_fields and op_freeze). The reproducibility lint is op_lint.h/op_lint.cpp (MG-959b, studio.py lint_experiment).
// See op.h.
#include "op.h"

#include "canonjson.h"
#include "op_lint.h"
#include "run.h"

#include <regex>

namespace mgevidence::op {

namespace {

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
    mg::Json lock = mg::Json::object();
    lock["schema"] = kLockSchema;
    lock["name"] = x.name;
    lock["prereg_sha256"] = fileSha(x.folder / "prereg.md");
    lock["run_sha256"] = fileSha(x.folder / "run.py");
    lock["fixtures_sha256"] = fileSha(x.folder / "fixtures.json");
    lock["lint"] = lintExperiment(x.folder, x.root, listed);
    if (!writeText(x.folder / "prereg.lock.json", dumps(lock, Form::Pretty))) throw std::runtime_error("cannot write prereg.lock.json");
    return lock;
}

}  // namespace mgevidence::op
