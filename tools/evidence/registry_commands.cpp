// Registrations of the MG-908 commands: registry check|write|order|reuse-key, selfcheck, transcript verify.
#include "canonjson.h"
#include "cli.h"
#include "experiments.h"
#include "registry.h"
#include "selfcheck.h"
#include "transcript.h"

#include <cstdio>
#include <regex>

namespace mgevidence {

namespace {

fs::path rootOf(const Args& a) { return fs::absolute(pathFromUtf8(a.value("root").value_or("."))).lexically_normal(); }

fs::path registryOf(const Args& a, const fs::path& root) {
    if (auto r = a.value("registry")) return fs::absolute(pathFromUtf8(*r)).lexically_normal();
    return root / kRegistryFile;
}

Command base(const char* name, const char* summary, const char* schema, const char* usage) {
    Command c;
    c.name = name;
    c.summary = summary;
    c.schema = schema;
    c.usage = usage;
    c.valueOptions = {"root", "registry"};
    return c;
}

Command checkCommand() {
    Command c = base("registry check", "check the evidence registry against the preregistered entry list (evidence.py check)",
                     kCheckSchema, "[--root DIR] [--registry FILE]");
    c.run = [](const Args& a) {
        const fs::path root = rootOf(a);
        return Outcome::ok(checkRegistry(root, loadRegistry(registryOf(a, root))));
    };
    return c;
}

Command writeCommand() {
    Command c = base("registry write", "write the registry generated from the experiments Index (evidence.py registry --write)",
                     "mg.evidence.registry.write/1", "[--root DIR] [--registry FILE]");
    c.run = [](const Args& a) {
        const fs::path root = rootOf(a);
        const fs::path target = registryOf(a, root);
        const mg::Json reg = generateRegistry(root);
        const std::string bytes = dumps(reg, Form::Pretty);
        if (!atomicWrite(target, bytes))
            throw EvidenceError(kExitIo, "evidence.io.write", "cannot write registry " + pathToUtf8(target.filename()));
        mg::Json r = mg::Json::object();
        r["written"] = mg::Json(relativeUtf8(target, root));
        r["sha256"] = mg::Json(sha256(bytes));
        r["entries"] = mg::Json(static_cast<std::int64_t>(reg["entries"].asArray().size()));
        return Outcome::ok(r);
    };
    return c;
}

Command orderCommand() {
    Command c = base("registry order", "the run order of the registry (Kahn's algorithm, ready set by entry number)",
                     "mg.evidence.registry.order/1", "[--root DIR] [--registry FILE]");
    c.run = [](const Args& a) {
        const fs::path root = rootOf(a);
        mg::Json order = mg::Json::array();
        for (const auto& id : registryOrder(loadRegistry(registryOf(a, root)))) order.push(mg::Json(id));
        mg::Json r = mg::Json::object();
        r["order"] = order;
        return Outcome::ok(r);
    };
    return c;
}

Command reuseCommand() {
    Command c = base("registry reuse-key", "the reuse key of each entry now and whether its committed result is reusable",
                     "mg.evidence.registry.reuse/1", "[--root DIR] [--registry FILE] [--entry Exx]");
    c.valueOptions.insert("entry");
    c.run = [](const Args& a) {
        const fs::path root = rootOf(a);
        const mg::Json reg = loadRegistry(registryOf(a, root));
        std::string only;
        if (auto e = a.value("entry")) {
            only = *e;
            for (char& ch : only) ch = static_cast<char>(ch >= 'a' && ch <= 'z' ? ch - 'a' + 'A' : ch);
            if (only.rfind("E-", 0) == 0) only.erase(1, 1);
            bool known = false;
            for (const auto& x : reg["entries"].asArray()) known = known || x["id"].asString() == only;
            if (!known) throw EvidenceError(kExitUsage, "evidence.usage.entry", "--entry " + *e + ": not a registered entry");
        }
        mg::Json entries = mg::Json::array();
        for (const auto& x : reg["entries"].asArray()) {
            const std::string id = x["id"].asString();
            if (!only.empty() && id != only) continue;
            const auto [key, why] = currentKey(root, x["entry_sha256"].asString());
            const auto [reusable, detail] = reuseCheck(root, id, key);
            mg::Json e = mg::Json::object();
            e["id"] = mg::Json(id);
            e["key"] = key ? *key : mg::Json();
            e["why"] = mg::Json(why);
            e["reusable"] = mg::Json(reusable);
            e["detail"] = detail;
            entries.push(std::move(e));
        }
        mg::Json r = mg::Json::object();
        r["entries"] = entries;
        return Outcome::ok(r);
    };
    return c;
}

Command selfcheckCommand() {
    Command c = base("selfcheck", "the pipeline self-check of a run folder (evidence.py selfcheck; eight checks)",
                     kSelfcheckSchema,
                     "RUN [--phase pre|post|all] [--dev-bin DIR | --bin-root DIR] [--root DIR] [--registry FILE] "
                     "[--probe-cmd JSON] [--observer EXE]");
    c.valueOptions.insert({"phase", "dev-bin", "bin-root", "probe-cmd", "observer"});
    c.minPositional = c.maxPositional = 1;
    c.run = [](const Args& a) {
        SelfcheckOptions o;
        o.phase = a.value("phase").value_or("all");
        if (auto d = a.value("dev-bin")) o.devBin = pathFromUtf8(*d);
        if (auto b = a.value("bin-root")) o.binRoot = pathFromUtf8(*b);
        o.probeCmd = a.value("probe-cmd");
        if (auto ob = a.value("observer")) o.observer = fs::absolute(pathFromUtf8(*ob));
        if (o.devBin && o.binRoot)
            throw EvidenceError(kExitUsage, "evidence.usage.argument", "--bin-root and --dev-bin exclude each other");
        if (o.phase != "pre" && o.phase != "post" && o.phase != "all")
            throw EvidenceError(kExitUsage, "evidence.usage.argument", "--phase must be pre, post or all");
        if (o.phase != "post" && !o.devBin && !o.binRoot)
            throw EvidenceError(kExitUsage, "evidence.usage.argument", "selfcheck --phase pre|all needs --dev-bin or --bin-root");
        const fs::path run = fs::absolute(pathFromUtf8(a.positional[0])).lexically_normal();
        std::error_code ec;
        if (!fs::is_directory(run, ec))
            throw EvidenceError(kExitIo, "evidence.io.missing_folder",
                                "run folder " + pathToUtf8(run.filename()) + " missing or not a folder");
        const fs::path root = rootOf(a);
        const mg::Json reg = loadRegistry(registryOf(a, root));
        const SelfcheckRecord record = selfcheckRecord(run, o);
        const mg::Json result = selfcheck(root, reg, run, o, record);
        if (record != SelfcheckRecord::Written)  // owner wording (MG-5369, draft)
            std::fprintf(stderr, "mg_evidence selfcheck: note: the self-check record in this folder %s registered run, so it was kept and "
                                 "nothing in the folder was changed. This result is only shown here.\n",
                         record == SelfcheckRecord::KeptRegistered ? "belongs to a" : "doesn't say whether it belongs to a");
        return Outcome::ok(result);
    };
    return c;
}

Command transcriptCommand() {
    Command c = base("transcript verify", "verify the hash chain and schema of a recorded operator session (studio.py op verify)",
                     "mg.evidence.transcript.verify/1", "--session NAME [--sessions DIR] [--root DIR] [--chain] [--schema]");
    c.valueOptions = {"session", "sessions", "root"};
    c.flagOptions = {"chain", "schema"};
    c.run = [](const Args& a) {
        const auto name = a.value("session");
        if (!name) throw EvidenceError(kExitUsage, "evidence.usage.missing_session", "--session NAME is required");
        static const std::regex ok("[A-Za-z0-9._-]{1,64}");
        if (!std::regex_match(*name, ok))
            throw EvidenceError(kExitValidation, "evidence.validation.session",
                                "field session: 1-64 letters, digits, '.', '_' or '-'");
        const fs::path root = rootOf(a);
        const fs::path sessions = a.value("sessions") ? fs::absolute(pathFromUtf8(*a.value("sessions"))).lexically_normal()
                                                      : root / "out" / "r6-operator";
        const fs::path dir = sessions / pathFromUtf8(*name);
        std::error_code ec;
        if (!fs::is_regular_file(dir / "transcript.jsonl", ec))
            throw EvidenceError(kExitIo, "evidence.io.no_session", "session " + *name + " does not exist");
        return Outcome::ok(verifyTranscript(dir, root / kTranscriptSchemaFile, a.flag("chain") || a.flag("schema")));
    };
    return c;
}

}  // namespace

std::vector<Command> registryCommands() {
    return {checkCommand(), writeCommand(), orderCommand(), reuseCommand(), selfcheckCommand(), transcriptCommand()};
}

}  // namespace mgevidence
