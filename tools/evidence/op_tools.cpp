// Two operator pieces as their own commands (MG-963): the checks that used to import studio.py's Normalizer and
// lint_experiment in-process call these instead, so the Python copies could be removed.
//   mg_evidence op-normalize FILE [--volatile FILE] [--anchor TOKEN=PATH]...
//       the replay comparison form of FILE's bytes (op_replay.cpp normalizeForReplay): canonical JSON + LF, or
//       `null` + LF when the bytes are not JSON. --volatile defaults to scripts/experiments/studio_volatile.json.
//   mg_evidence op-lint FOLDER [--root DIR] [--listed PATH]...
//       the reproducibility findings of an experiment folder (op_lint.h lintExperiment, as `op freeze` records them)
//       as compact JSON + LF; --root defaults to the current folder, --listed are the listed fixture paths.
// Read-only; no network.
#include "canonjson.h"
#include "op.h"
#include "op_lint.h"
#include "run.h"

#include <string>
#include <utility>
#include <vector>

namespace mgevidence::op {

namespace {

Command normalizeCommand() {
    Command c;
    c.name = "op-normalize";
    c.summary = "the operator replay comparison form of a JSON file (studio.py Normalizer)";
    c.schema = "mg.evidence.op-normalize/1";
    c.usage = "FILE [--volatile FILE] [--anchor TOKEN=PATH]...";
    c.valueOptions = {"volatile"};
    c.listOptions = {"anchor"};
    c.minPositional = c.maxPositional = 1;
    c.run = [](const Args& a) {
        const fs::path volPath = a.value("volatile") ? pathFromUtf8(*a.value("volatile")) : repo() / kVolatileFile;
        const auto volText = readBytes(volPath);
        if (!volText) throw EvidenceError(kExitIo, "evidence.io.read", "cannot read " + pathToUtf8(volPath));
        const auto vol = parseJson(*volText);
        if (!vol || !vol->isObject() || !(*vol)["json_keys"].isArray() || !(*vol)["presence_only_files"].isArray())
            throw EvidenceError(kExitValidation, "evidence.validation.volatile",
                                pathToUtf8(volPath) + ": not a volatile list (json_keys, presence_only_files)");
        std::vector<std::pair<std::string, std::string>> anchors;
        const auto it = a.lists.find("anchor");
        if (it != a.lists.end())
            for (const auto& x : it->second) {
                const auto eq = x.find('=');
                if (eq == std::string::npos || eq == 0 || eq + 1 == x.size())
                    throw EvidenceError(kExitUsage, "evidence.usage.anchor", "--anchor takes TOKEN=PATH, got " + x);
                anchors.emplace_back(x.substr(eq + 1), x.substr(0, eq));
            }
        const auto data = readBytes(pathFromUtf8(a.positional[0]));
        if (!data) throw EvidenceError(kExitIo, "evidence.io.read", "cannot read " + a.positional[0]);
        const auto norm = normalizeForReplay(*vol, anchors, *data);
        mg::JsonObject r;
        r["json"] = norm.has_value();
        r["normalized"] = norm ? mg::Json(*norm) : mg::Json();
        Outcome o = Outcome::ok(mg::Json(std::move(r)));
        o.text = (norm ? *norm : std::string("null")) + "\n";
        return o;
    };
    return c;
}

Command lintCommand() {
    Command c;
    c.name = "op-lint";
    c.summary = "the reproducibility lint findings of an experiment folder (studio.py lint_experiment)";
    c.schema = "mg.evidence.op-lint/1";
    c.usage = "FOLDER [--root DIR] [--listed PATH]...";
    c.valueOptions = {"root"};
    c.listOptions = {"listed"};
    c.minPositional = c.maxPositional = 1;
    c.run = [](const Args& a) {
        const fs::path folder = run::resolvePath(pathFromUtf8(a.positional[0]));
        const fs::path root = run::resolvePath(a.value("root") ? pathFromUtf8(*a.value("root")) : fs::current_path());
        std::vector<std::string> listed;
        const auto it = a.lists.find("listed");
        if (it != a.lists.end()) listed = it->second;
        mg::Json findings;
        try {
            findings = lintExperiment(folder, root, listed);
        } catch (const std::runtime_error& e) {
            throw EvidenceError(kExitValidation, "evidence.validation.lint", e.what());
        }
        mg::JsonObject r;
        r["findings"] = findings;
        Outcome o = Outcome::ok(mg::Json(std::move(r)));
        o.text = dumps(findings, Form::Compact) + "\n";
        return o;
    };
    return c;
}

}  // namespace

std::vector<Command> opToolCommands() { return {normalizeCommand(), lintCommand()}; }

}  // namespace mgevidence::op
