// `mg_evidence run --entry docs/lab/experiments/<name>/prereg.md [--bin DIR] [--root DIR]` (MG-951 FR-013): the port of
// run_experiment.py entry_main (MG-752). The three locked sha256 in prereg.lock.json and the fixture hashes must still
// match (not_frozen, freeze_mismatch, fixture_mismatch: exit 7, nothing run); then `python -I run.py [--bin DIR]` runs
// once in the experiment folder and results/run.json (mg.r6.experiment.run/1) records the lock, the exit and the
// outcome. run.py starts through `mg_evidence_poll exec` with run_experiment.py's 3600 s timeout (FR-013); declared
// difference: a timeout exits 5 naming it and writes no results/run.json (Python raised TimeoutExpired, a traceback).
#include "run.h"

#include "canonjson.h"
#include "experiments.h"
#include "files.h"
#include "midigenesis/core/platform.h"
#include "proc.h"
#include "pyvalue.h"
#include "status_guard.h"

#include <algorithm>
#include <chrono>
#include <cstdio>

namespace mgevidence::run {

// `python` (no folder) looked up on PATH as subprocess does; the poller's child start takes a program path (run.h;
// shared with the operator, MG-956)
std::string onPath(const std::string& program) {
    if (pathFromUtf8(program).has_parent_path()) return program;
    const auto path = mg::platform::getEnv("PATH");
    if (!path) return program;
    const char sep = mg::platform::kWindows ? ';' : ':';
    std::size_t start = 0;
    while (start <= path->size()) {
        const std::size_t end = std::min(path->find(sep, start), path->size());
        const std::string dir = path->substr(start, end - start);
        start = end + 1;
        if (dir.empty()) continue;
        for (const char* ext : {"", ".exe"}) {
            if (*ext && !mg::platform::kWindows) continue;
            std::error_code ec;
            const fs::path c = pathFromUtf8(dir) / pathFromUtf8(program + ext);
            if (fs::is_regular_file(c, ec)) return pathToUtf8(c);
        }
    }
    return program;
}

Outcome runPreregCommand(const Args& a, const std::string& entry) {
    const fs::path root = resolvePath(pathFromUtf8(a.value("root").value_or(".")));
    const fs::path prereg = resolvePath(root / pathFromUtf8(entry));
    const fs::path folder = prereg.parent_path();
    std::error_code ec;
    if (pathToUtf8(prereg.filename()) != "prereg.md" ||
        !samePath(folder.parent_path(), resolvePath(root / "docs/lab/experiments")) || !fs::is_regular_file(prereg, ec))
        throw EvidenceError(kExitUsage, "evidence.usage.entry", "--entry names docs/lab/experiments/<name>/prereg.md");
    const std::string name = pathToUtf8(folder.filename());
    // MG-3810: a prereg is no way around the sealed guard of `run --entry Exx`. It comes before the lock, so a sealed
    // prereg is never reported as merely not frozen. Nothing has started and nothing is written before this.
    {
        std::optional<fs::path> records, list;
        if (auto v = a.value("status-records")) records = resolvePath(pathFromUtf8(*v));
        if (auto v = a.value("sealed-list")) list = resolvePath(pathFromUtf8(*v));
        const std::string md = readBytes(prereg).value_or(""), py = readBytes(folder / "run.py").value_or(""),
                          fixtureList = readBytes(folder / "fixtures.json").value_or("");
        std::vector<std::string> named, pointed;
        for (const auto& id : guard::sealedIds(guard::loadGuardInputs(root, records, list))) {
            if (guard::preregNamesEntry(name, md, py, id)) named.push_back(id);
            for (const std::string* text : {&md, &py, &fixtureList})
                if (guard::pointsToEntryCode(*text, id)) {
                    pointed.push_back(id);
                    break;
                }
        }
        guard::refuseSealed(named, "prereg " + name + " names as its entry the sealed entries");
        guard::refuseSealed(pointed, "prereg " + name + " points to the analysis of the sealed entries");
    }
    const auto lock = readJson(folder / "prereg.lock.json");
    if (!lock || !lock->isObject())
        throw EvidenceError(kExitRefused, "evidence.refused.not_frozen",
                            "not_frozen: " + name + " has no prereg.lock.json (run studio.py op freeze first)");
    std::string changed;
    for (const auto& [key, file] : {std::pair<const char*, const char*>{"prereg_sha256", "prereg.md"},
                                    {"run_sha256", "run.py"}, {"fixtures_sha256", "fixtures.json"}}) {
        const fs::path p = folder / file;
        if (!fs::is_regular_file(p, ec) || !((*lock)[key] == mg::Json(sha256Path(p))))
            changed += (changed.empty() ? "" : ", ") + std::string(file);
    }
    if (lock->contains("design_sha256")) {  // MG-1876: a design sealed with the entry never changes either
        const fs::path p = folder / "design.json";
        if (!fs::is_regular_file(p, ec) || !((*lock)["design_sha256"] == mg::Json(sha256Path(p))))
            changed += (changed.empty() ? "" : ", ") + std::string("design.json");
    }
    if (!changed.empty())
        throw EvidenceError(kExitRefused, "evidence.refused.freeze_mismatch",
                            "freeze_mismatch: " + changed + " changed after freeze; a frozen entry never changes");
    const auto fixtures = readJson(folder / "fixtures.json");
    if (fixtures && fixtures->isObject() && (*fixtures)["fixtures"].isArray())
        for (const auto& fx : (*fixtures)["fixtures"].asArray()) {
            const std::string path = py::str(fx["path"]);
            const fs::path p = root / pathFromUtf8(path);
            if (!fs::is_regular_file(p, ec) || !(fx["sha256"] == mg::Json(sha256Path(p))))
                throw EvidenceError(kExitRefused, "evidence.refused.fixture_mismatch",
                                    "fixture_mismatch: " + path + " differs from its frozen sha256");
        }
    std::vector<std::string> args = {"-I", nativeString(folder / "run.py")};
    if (auto b = a.value("bin")) {
        args.push_back("--bin");
        args.push_back(nativeString(resolvePath(pathFromUtf8(*b))));
    }
    std::string python = mg::platform::kWindows ? "python" : "python3";  // PEP 394 off Windows
    if (auto p = a.value("python")) python = *p;
    else if (auto env = mg::platform::getEnv("MG_EVIDENCE_PYTHON"); env && !env->empty()) python = *env;
    const fs::path tmp = fs::temp_directory_path(ec) /
                         ("mg-prereg-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    fs::create_directories(tmp, ec);
    mg::Json argv = mg::Json::array();
    argv.push(mg::Json(onPath(python)));
    for (const auto& x : args) argv.push(mg::Json(x));
    mg::Json spec = mg::Json::object();
    spec["argv"] = argv;
    spec["cwd"] = mg::Json(pathToUtf8(folder));
    spec["stdout"] = mg::Json(pathToUtf8(tmp / "stdout.bin"));
    spec["stderr"] = mg::Json(pathToUtf8(tmp / "stderr.bin"));
    spec["timeout"] = mg::Json(3600.0);
    writeBytes(tmp / "launch.json", dumps(spec, Form::Pretty));
    const ProcResult pr = runProgram(pathToUtf8(exePath(programDir(), "mg_evidence_poll")),
                                     {"exec", "--spec", pathToUtf8(tmp / "launch.json")}, folder);
    const auto report = pr.rc == 0 ? parseJson(pr.out) : std::nullopt;
    const std::string out = readBytes(tmp / "stdout.bin").value_or(""), err = readBytes(tmp / "stderr.bin").value_or("");
    fs::remove_all(tmp, ec);
    if (!report || !report->isObject())
        throw EvidenceError(kExitIo, "evidence.io.start", "run.py could not be started: " + pr.err);
    std::fwrite(out.data(), 1, out.size(), stdout);
    std::fwrite(err.data(), 1, err.size(), stderr);
    std::fflush(stdout);
    std::fflush(stderr);
    if (!(*report)["exit_code"].isNumber())
        throw EvidenceError(kExitValidation, "evidence.technical.timeout", "run.py did not finish within 3600 s");
    const int rc = static_cast<int>((*report)["exit_code"].asInt());
    fs::create_directories(folder / "results", ec);
    mg::Json doc = mg::Json::object();
    doc["schema"] = mg::Json("mg.r6.experiment.run/1");
    doc["name"] = mg::Json(name);
    doc["lock"] = *lock;
    doc["exit"] = mg::Json(rc);
    doc["outcome"] = mg::Json(rc == 0 ? "completed" : "failed");
    if (!writeBytes(folder / "results" / "run.json", dumps(doc, Form::Pretty)))
        throw EvidenceError(kExitIo, "evidence.io.write", "cannot write results/run.json");
    Outcome o;
    o.exit = rc == 0 ? kExitOk : kExitValidation;
    o.result = doc;
    o.text = std::string();
    return o;
}

}  // namespace mgevidence::run
