// `mg_evidence entry step --entry Exx --step NAME --run DIR --run-id ID [--call N]... [--test-overrides FILE]`
// (Round 7 M3, MG-938 research J4): a decision of an entry analysis that picks the step list's next studio call, run
// over the recorded calls named by --call (each must belong to the run id). E64 has two: `perturbations` writes
// perturbations.json from the recorded `metrics card --all` before any arm runs, `writer` gives the writer-identity
// status (observed, writer_moved or the failure status) that decides whether the nine perturbation cells run. E44
// (MG-939) has one: `gate` tells whether the old script went on to the recorded-plan stratum.
#include "entry.h"
#include "m3common.h"

#include "canonjson.h"

namespace mgevidence::entries {

namespace m3 {
mg::Json e64Step(const std::string& step, const EntryInput& in, const std::vector<std::int64_t>& calls);  // e64.cpp
mg::Json e44Step(const std::string& step, const EntryInput& in, const std::vector<std::int64_t>& calls);  // e44.cpp
}

namespace {

using StepFn = mg::Json (*)(const std::string&, const EntryInput&, const std::vector<std::int64_t>&);

StepFn stepsOf(const std::string& id) {
    if (id == "E64") return &m3::e64Step;
    if (id == "E44") return &m3::e44Step;
    return nullptr;
}

std::string required(const Args& a, const char* name) {
    const auto v = a.value(name);
    if (!v) throw EvidenceError(kExitUsage, "entry.usage.argument", std::string("--") + name + " is required");
    return *v;
}

}  // namespace

Command entryStepCommand() {
    Command c;
    c.name = "entry step";
    c.summary = "one decision of an entry analysis that picks the step list's next call, over recorded calls (E64, E44)";
    c.schema = "mg.entry.step/1";
    c.usage = "--entry Exx --step NAME --run DIR --run-id ID [--call N]... [--test-overrides FILE]";
    c.valueOptions = {"entry", "step", "run", "run-id", "test-overrides"};
    c.listOptions = {"call"};
    c.run = [](const Args& a) {
        const EntryDef& e = findEntry(required(a, "entry"));
        const StepFn fn = stepsOf(e.id);
        if (!fn) throw EvidenceError(kExitUsage, "entry.usage.step", "entry " + e.id + " has no steps");
        const std::string step = required(a, "step");
        const fs::path run = fs::absolute(pathFromUtf8(required(a, "run"))).lexically_normal();
        std::error_code ec;
        if (!fs::is_directory(run, ec))
            throw EvidenceError(kExitIo, "entry.io.missing_folder", "run folder " + pathToUtf8(run.filename()) + " missing");
        EntryInput in;
        in.runDir = run;
        for (const auto& k : e.constants) in.constants[k.name] = k.value;
        if (const auto file = a.value("test-overrides")) {
            const auto bytes = readBytes(pathFromUtf8(*file));
            const auto doc = bytes ? parseJson(*bytes) : std::nullopt;
            if (!doc || !doc->isObject())
                throw EvidenceError(kExitValidation, "entry.validation.overrides", "test overrides: not a JSON object");
            for (const auto& [name, v] : doc->asObject()) {
                bool ok = false;
                for (const auto& k : e.constants) ok = ok || (k.name == name && k.overridable);
                if (!ok)
                    throw EvidenceError(kExitValidation, "entry.validation.override_fixed",
                                        "test overrides: " + name + " of " + e.id + " is not an overridable constant");
                in.constants[name] = v;
            }
            in.overrides = *doc;
        }
        if (fs::is_regular_file(run / "steps.json", ec)) {  // E44's gate reads the steps written so far (MG-939)
            const auto bytes = readBytes(run / "steps.json");
            const auto doc = bytes ? parseJson(*bytes) : std::nullopt;
            if (!doc || !doc->isObject())
                throw EvidenceError(kExitValidation, "entry.validation.steps", "steps.json: not a JSON object");
            if (!(*doc)["run_id"].isString() || (*doc)["run_id"].asString() != required(a, "run-id"))
                throw EvidenceError(kExitRefused, "entry.refused.recorded.other_run", "steps.json belongs to another run");
            in.steps = *doc;
        }
        RecordedInputs recorded(run, required(a, "run-id"));
        in.recorded = &recorded;
        std::vector<std::int64_t> calls;
        const auto it = a.lists.find("call");
        if (it != a.lists.end())
            for (const auto& s : it->second) {
                try {
                    calls.push_back(std::stoll(s));
                } catch (...) {
                    throw EvidenceError(kExitUsage, "entry.usage.argument", "--call " + s + " is not a call number");
                }
            }
        for (auto n : calls) {
            const mg::Json* ln = recorded.lineOfCall(n);
            if (ln && (!(*ln)["run_id"].isString() || (*ln)["run_id"].asString() != required(a, "run-id")))
                throw EvidenceError(kExitRefused, "entry.refused.recorded.other_run", "call " + std::to_string(n) +
                                                                                         " belongs to another run");
        }
        mg::Json r = fn(step, in, calls);
        r["schema"] = mg::Json("mg.entry.step/1");
        r["entry"] = mg::Json(e.id);
        r["step"] = mg::Json(step);
        return Outcome::ok(r);
    };
    return c;
}

}  // namespace mgevidence::entries
