// Registrations of the `equiv` commands (MG-907): compare, export, report here; run in equiv_run.cpp.
#include "equiv.h"

#include "canonjson.h"
#include "refusals.h"

namespace mgevidence {

Command equivRunCommand();  // equiv_run.cpp

namespace {

fs::path rootOf(const Args& a) {
    return fs::absolute(pathFromUtf8(a.value("root").value_or("."))).lexically_normal();
}

// FR-011: a folder as written in results: relative to the current folder when below it, else its last component.
std::string folderLabel(const std::string& given) {
    std::error_code ec;
    const fs::path abs = fs::absolute(pathFromUtf8(given), ec).lexically_normal();
    const fs::path rel = abs.lexically_relative(fs::current_path(ec));
    const std::string r = pathToUtf8(rel);
    if (!r.empty() && r.rfind("..", 0) != 0) return r;
    std::string name = pathToUtf8(abs.filename());
    return name.empty() ? std::string("<folder>") : name;
}

Command compareCommand() {
    Command c;
    c.name = "equiv compare";
    c.summary = "compare two run folders per file and per field (Track C identity, reproduction-rules tolerances)";
    c.schema = "mg.evidence.equiv.compare/1";
    c.usage = "A B [--class D|S|P|I] [--exclude NAME]... [--causes FILE] [--out FILE] [--root DIR]";
    c.valueOptions = {"class", "causes", "out", "root"};
    c.listOptions = {"exclude"};
    c.minPositional = c.maxPositional = 2;
    c.run = [](const Args& a) {
        CompareOptions opt;
        opt.inputClass = a.value("class").value_or("D");
        if (a.lists.count("exclude"))
            for (const auto& e : a.lists.at("exclude")) opt.exclude.insert(e);
        if (auto f = a.value("causes")) opt.causesFile = pathFromUtf8(*f);
        opt.root = rootOf(a);
        if (auto o = a.value("out"))
            if (auto r = refusedPath(pathFromUtf8(*o), opt.root, "--out")) throw EvidenceError(kExitRefused, r->code, r->message);
        mg::Json result = compareRunFolders(pathFromUtf8(a.positional[0]), pathFromUtf8(a.positional[1]),
                                            folderLabel(a.positional[0]), folderLabel(a.positional[1]), opt);
        if (auto o = a.value("out"))
            if (!atomicWrite(pathFromUtf8(*o), dumps(result, Form::Pretty)))
                throw EvidenceError(kExitIo, "evidence.io.write", "cannot write " + *o);
        return Outcome::ok(result);
    };
    return c;
}

Command exportCommand() {
    Command c;
    c.name = "equiv export";
    c.summary = "write scripts/experiments (or paths below it) at a revision byte for byte, with a sha256 manifest";
    c.schema = "mg.evidence.export/1";
    c.usage = "--old-rev REV --out DIR [--path P]... [--root DIR]";
    c.valueOptions = {"old-rev", "out", "root"};
    c.listOptions = {"path"};
    c.run = [](const Args& a) {
        if (!a.value("old-rev") || !a.value("out"))
            throw EvidenceError(kExitUsage, "evidence.usage.argument", "equiv export needs --old-rev REV --out DIR");
        const fs::path root = rootOf(a);
        const fs::path out = pathFromUtf8(*a.value("out"));
        if (auto r = refusedPath(out, root, "--out")) throw EvidenceError(kExitRefused, r->code, r->message);
        std::vector<std::string> paths = a.lists.count("path") ? a.lists.at("path") : std::vector<std::string>{};
        return Outcome::ok(exportTree(root, *a.value("old-rev"), paths, out));
    };
    return c;
}

Command reportCommand() {
    Command c;
    c.name = "equiv report";
    c.summary = "write the per-entry equivalence log (Markdown; statistic and outcome values withheld)";
    c.schema = "mg.evidence.equiv.report/1";
    c.usage = "COMPARISON [--out FILE]";
    c.valueOptions = {"out"};
    c.minPositional = c.maxPositional = 1;
    c.run = [](const Args& a) {
        const auto bytes = readBytes(pathFromUtf8(a.positional[0]));
        if (!bytes) throw EvidenceError(kExitIo, "evidence.io.read", "cannot read " + a.positional[0]);
        std::string why;
        const auto v = parseJson(*bytes, &why);
        if (!v || !v->isObject()) throw EvidenceError(kExitValidation, "evidence.validation.json", a.positional[0] + ": " + why);
        const std::string schema = (*v)["schema"].asString();
        if (schema != "mg.evidence.equiv.compare/1" && schema != "mg.evidence.equiv.run/1")
            throw EvidenceError(kExitValidation, "evidence.validation.schema",
                                a.positional[0] + " is not an mg.evidence.equiv.compare/1 or mg.evidence.equiv.run/1 document");
        const std::string md = reportMarkdown(*v);
        mg::JsonObject r;
        r["markdown"] = md;
        r["sha256"] = sha256(md);
        if (auto o = a.value("out")) {
            if (!atomicWrite(pathFromUtf8(*o), md)) throw EvidenceError(kExitIo, "evidence.io.write", "cannot write " + *o);
            r["out"] = *o;
        }
        Outcome out = Outcome::ok(mg::Json(std::move(r)));
        if (!a.value("out")) out.text = md;
        else out.text = "wrote " + *a.value("out") + "\n";
        return out;
    };
    return c;
}

}  // namespace

std::vector<Command> equivCommands() {
    return {compareCommand(), exportCommand(), reportCommand(), equivRunCommand()};
}

}  // namespace mgevidence
