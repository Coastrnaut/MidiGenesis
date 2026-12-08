// Registrations of the MG-914 commands: freeze check|write (freeze.py --check|--write) and freeze result-p (the
// result-time p-value rules, freeze.result_p_problems, used by the runner and pinned by evidence.r7_freeze).
#include "canonjson.h"
#include "cli.h"
#include "freeze.h"

namespace mgevidence {

namespace {

fs::path rootOf(const Args& a) { return fs::absolute(pathFromUtf8(a.value("root").value_or("."))).lexically_normal(); }

mg::Json strings(const std::vector<std::string>& v) {
    mg::Json a = mg::Json::array();
    for (const auto& s : v) a.push(mg::Json(s));
    return a;
}

std::string lines(const std::vector<std::string>& v, const std::string& prefix = "") {
    std::string s;
    for (const auto& x : v) s += prefix + x + "\n";
    return s;
}

Command checkCommand() {
    Command c;
    c.name = "freeze check";
    c.summary = "check experiment entry hashes against the Index, frozen.json and the multiplicity registry (freeze.py --check)";
    c.schema = kFreezeResultSchema;
    c.usage = "[--root DIR]";
    c.valueOptions = {"root"};
    c.run = [](const Args& a) {
        std::size_t n = 0;
        const auto problems = freezeCheck(rootOf(a), &n);
        mg::Json r = mg::Json::object();
        r["schema"] = mg::Json(kFreezeResultSchema);
        r["action"] = mg::Json("check");
        r["outcome"] = mg::Json(problems.empty() ? "ok" : "refused");
        r["entries"] = mg::Json(static_cast<std::int64_t>(n));
        r["problems"] = strings(problems);
        Outcome o = Outcome::ok(r);
        o.exit = problems.empty() ? kExitOk : kExitRefused;
        o.text = problems.empty() ? std::string("frozen: OK\n") : lines(problems, "error: ");
        return o;
    };
    return c;
}

Command writeCommand() {
    Command c;
    c.name = "freeze write";
    c.summary = "add new experiment entries and the rules hash to frozen.json, regenerate the multiplicity registry (freeze.py --write)";
    c.schema = kFreezeResultSchema;
    c.usage = "[--root DIR]";
    c.valueOptions = {"root"};
    c.run = [](const Args& a) {
        std::size_t n = 0;
        const FreezeWrite w = freezeWrite(rootOf(a), &n);
        mg::Json r = mg::Json::object();
        r["schema"] = mg::Json(kFreezeResultSchema);
        r["action"] = mg::Json("write");
        r["outcome"] = mg::Json(w.exit != kExitOk ? "refused" : w.messages.empty() ? "unchanged" : "written");
        r["entries"] = mg::Json(static_cast<std::int64_t>(n));
        r["messages"] = strings(w.messages);
        Outcome o = Outcome::ok(r);
        o.exit = w.exit;
        o.text = lines(w.messages);
        return o;
    };
    return c;
}

Command resultPCommand() {
    Command c;
    c.name = "freeze result-p";
    c.summary = "the result-time p-value refusals of one result object (freeze.result_p_problems)";
    c.schema = kFreezeResultSchema;
    c.usage = "RESULT.json --entry Exx [--root DIR] [--registry FILE]";
    c.valueOptions = {"root", "entry", "registry"};
    c.minPositional = 1;
    c.maxPositional = 1;
    c.run = [](const Args& a) {
        const auto entry = a.value("entry");
        if (!entry) throw EvidenceError(kExitUsage, "evidence.usage.entry", "--entry Exx is required");
        auto load = [](const fs::path& p) {
            const auto b = readBytes(p);
            if (!b) throw EvidenceError(kExitIo, "evidence.io.read", "cannot read " + pathToUtf8(p.filename()));
            std::string why;
            auto j = parseJson(*b, &why);
            if (!j) throw EvidenceError(kExitValidation, "evidence.validation.json", pathToUtf8(p.filename()) + ": " + why);
            return *j;
        };
        const fs::path regPath = a.value("registry") ? fs::absolute(pathFromUtf8(*a.value("registry")))
                                                     : rootOf(a) / pathFromUtf8(kMultiplicityFile);
        const auto problems = resultPProblems(load(fs::absolute(pathFromUtf8(a.positional[0]))), *entry, load(regPath));
        mg::Json r = mg::Json::object();
        r["schema"] = mg::Json(kFreezeResultSchema);
        r["action"] = mg::Json("result-p");
        r["outcome"] = mg::Json(problems.empty() ? "ok" : "refused");
        r["problems"] = strings(problems);
        Outcome o = Outcome::ok(r);
        o.exit = problems.empty() ? kExitOk : kExitRefused;
        o.text = lines(problems, "error: ");
        return o;
    };
    return c;
}

}  // namespace

std::vector<Command> freezeCommands() { return {checkCommand(), writeCommand(), resultPCommand()}; }

}  // namespace mgevidence
