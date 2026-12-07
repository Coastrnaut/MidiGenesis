// `mg_evidence run --entry docs/lab/experiments/<name>/prereg.md [--bin DIR] [--root DIR]` (MG-951 FR-013): the port of
// run_experiment.py entry_main (MG-752). The three locked sha256 in prereg.lock.json and the fixture hashes must still
// match (not_frozen, freeze_mismatch, fixture_mismatch: exit 7, nothing run); then `python -I run.py [--bin DIR]` runs
// once in the experiment folder and results/run.json (mg.r6.experiment.run/1) records the lock, the exit and the
// outcome. Declared difference: the process helper has no timeout (run_experiment.py gave run.py 3600 s).
#include "run.h"

#include "canonjson.h"
#include "experiments.h"
#include "midigenesis/core/platform.h"
#include "proc.h"
#include "pyvalue.h"

#include <cstdio>

namespace mgevidence::run {

Outcome runPreregCommand(const Args& a, const std::string& entry) {
    const fs::path root = resolvePath(pathFromUtf8(a.value("root").value_or(".")));
    const fs::path prereg = resolvePath(root / pathFromUtf8(entry));
    const fs::path folder = prereg.parent_path();
    std::error_code ec;
    if (pathToUtf8(prereg.filename()) != "prereg.md" ||
        !samePath(folder.parent_path(), resolvePath(root / "docs/lab/experiments")) || !fs::is_regular_file(prereg, ec))
        throw EvidenceError(kExitUsage, "evidence.usage.entry", "--entry names docs/lab/experiments/<name>/prereg.md");
    const std::string name = pathToUtf8(folder.filename());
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
    std::string python = "python";
    if (auto p = a.value("python")) python = *p;
    else if (auto env = mg::platform::getEnv("MG_EVIDENCE_PYTHON"); env && !env->empty()) python = *env;
    const ProcResult r = runProgram(python, args, folder);
    std::fwrite(r.out.data(), 1, r.out.size(), stdout);
    std::fwrite(r.err.data(), 1, r.err.size(), stderr);
    std::fflush(stdout);
    std::fflush(stderr);
    fs::create_directories(folder / "results", ec);
    mg::Json doc = mg::Json::object();
    doc["schema"] = mg::Json("mg.r6.experiment.run/1");
    doc["name"] = mg::Json(name);
    doc["lock"] = *lock;
    doc["exit"] = mg::Json(r.rc);
    doc["outcome"] = mg::Json(r.rc == 0 ? "completed" : "failed");
    if (!writeBytes(folder / "results" / "run.json", dumps(doc, Form::Pretty)))
        throw EvidenceError(kExitIo, "evidence.io.write", "cannot write results/run.json");
    Outcome o;
    o.exit = r.rc == 0 ? kExitOk : kExitValidation;
    o.result = doc;
    o.text = std::string();
    return o;
}

}  // namespace mgevidence::run
