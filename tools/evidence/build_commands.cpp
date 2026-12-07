// Registrations of the MG-916 commands: `build check record|after-products|configurations` (evidence.py build-check)
// and `build freeze --check-only` (the precondition verdict of evidence.py build-freeze). The text output is
// evidence.py's stdout: the verdict as indented JSON, then `evidence build <check>: OK` for ok and pre_freeze.
#include "build_record.h"
#include "canonjson.h"
#include "cli.h"

namespace mgevidence {

namespace {

fs::path rootOf(const Args& a) { return fs::absolute(pathFromUtf8(a.value("root").value_or("."))).lexically_normal(); }

Command checkCommand() {
    Command c;
    c.name = "build check";
    c.summary = "check the evidence-build record: record, after-products or configurations (evidence.py build-check)";
    c.schema = kBuildCheckSchema;
    c.usage = "record|after-products|configurations [--root DIR]";
    c.valueOptions = {"root"};
    c.minPositional = 1;
    c.maxPositional = 1;
    c.run = [](const Args& a) {
        const std::string which = a.positional[0];
        if (which != "record" && which != "after-products" && which != "configurations")
            throw EvidenceError(kExitUsage, "evidence.usage.argument", "build check: choose record, after-products or configurations");
        const mg::Json doc = buildCheck(rootOf(a), which);
        Outcome o = Outcome::ok(doc);
        const std::string outcome = doc["outcome"].asString();
        o.text = dumps(doc, Form::Pretty) +
                 (outcome == "ok" || outcome == "pre_freeze" ? "evidence build " + which + ": OK\n" : std::string());
        return o;
    };
    return c;
}

Command freezeCommand() {
    Command c;
    c.name = "build freeze";
    c.summary = "the evidence-build freeze precondition verdict, read-only (evidence.py build-freeze --check-only)";
    c.schema = kBuildFreezeSchema;
    c.usage = "--check-only [--commit REV] [--root DIR]";
    c.valueOptions = {"root", "commit"};
    c.flagOptions = {"check-only", "rebuild", "rehearse"};
    c.run = [](const Args& a) {
        const bool checkOnly = a.flag("check-only");
        if (checkOnly && (a.flag("rebuild") || a.flag("rehearse")))
            throw EvidenceError(kExitUsage, "evidence.usage.argument", "--check-only excludes --rebuild and --rehearse");
        if (!checkOnly)
            throw EvidenceError(kExitUsage, "evidence.usage.build_path",
                                "build freeze runs only with --check-only here; building, --rebuild and --rehearse stay in "
                                "python -I scripts/experiments/evidence.py build-freeze");
        const mg::Json doc = buildFreezeCheckOnly(rootOf(a), a.value("commit").value_or("main"));
        Outcome o = Outcome::ok(doc);
        o.text = dumps(doc, Form::Pretty);
        return o;
    };
    return c;
}

}  // namespace

std::vector<Command> buildCommands() { return {checkCommand(), freezeCommand()}; }

}  // namespace mgevidence
