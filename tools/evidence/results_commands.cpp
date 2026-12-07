// Registrations of the MG-912 commands: results write|check and cards fold|check.
#include "cards.h"
#include "cli.h"
#include "results.h"

namespace mgevidence {

namespace {

fs::path rootOf(const Args& a) { return fs::absolute(pathFromUtf8(a.value("root").value_or("."))).lexically_normal(); }

mg::Json strings(const std::vector<std::string>& v) {
    mg::Json a = mg::Json::array();
    for (const auto& s : v) a.push(mg::Json(s));
    return a;
}

Command resultsWriteCommand() {
    Command c;
    c.name = "results write";
    c.summary = "write the results registry (registry.json, registry.md) from the result files (evidence.py results write)";
    c.schema = "mg.evidence.results.write/1";
    c.usage = "[--root DIR]";
    c.valueOptions = {"root"};
    c.run = [](const Args& a) { return Outcome::ok(resultsWrite(rootOf(a))); };
    return c;
}

Command resultsCheckCommand() {
    Command c;
    c.name = "results check";
    c.summary = "check the committed results registry against a fresh build (evidence.py results check)";
    c.schema = "mg.evidence.results.check/1";
    c.usage = "[--root DIR]";
    c.valueOptions = {"root"};
    c.run = [](const Args& a) {
        const auto fails = resultsCheck(rootOf(a));
        mg::Json r = mg::Json::object();
        r["outcome"] = mg::Json(fails.empty() ? "ok" : "failed");
        r["failures"] = strings(fails);
        return Outcome::ok(r);
    };
    return c;
}

fs::path studioOf(const Args& a, const char* action) {
    const auto s = a.value("studio");
    if (!s) throw EvidenceError(kExitUsage, "evidence.usage.studio", std::string("validity ") + action + " needs --studio <midigenesis_ws>");
    const fs::path p = fs::absolute(pathFromUtf8(*s)).lexically_normal();
    std::error_code ec;
    if (!fs::is_regular_file(p, ec))
        throw EvidenceError(kExitIo, "evidence.io.studio", "studio program " + pathToUtf8(p.filename()) + " missing");
    return p;
}

Command cardsFoldCommand() {
    Command c;
    c.name = "cards fold";
    c.summary = "fold E41/E43/E44 into card-results files, render the metric cards and the validity summary (evidence.py validity write)";
    c.schema = "mg.evidence.cards.fold/1";
    c.usage = "--studio EXE [--root DIR]";
    c.valueOptions = {"root", "studio"};
    c.run = [](const Args& a) {
        const fs::path studio = studioOf(a, "write");
        return Outcome::ok(validityFold(rootOf(a), studio));
    };
    return c;
}

Command cardsCheckCommand() {
    Command c;
    c.name = "cards check";
    c.summary = "check the card citation chain and a fresh rendering; --summary-only checks the summary counts (evidence.py validity check|summary-check)";
    c.schema = "mg.evidence.cards.check/1";
    c.usage = "(--studio EXE | --summary-only) [--root DIR]";
    c.valueOptions = {"root", "studio"};
    c.flagOptions = {"summary-only"};
    c.run = [](const Args& a) {
        const fs::path root = rootOf(a);
        if (a.flag("summary-only")) {
            if (a.value("studio")) studioOf(a, "summary-check");
            return Outcome::ok(validitySummaryCheck(root));
        }
        const fs::path studio = studioOf(a, "check");
        return Outcome::ok(validityCheck(root, studio));
    };
    return c;
}

}  // namespace

std::vector<Command> resultsCommands() {
    return {resultsWriteCommand(), resultsCheckCommand(), cardsFoldCommand(), cardsCheckCommand()};
}

}  // namespace mgevidence
