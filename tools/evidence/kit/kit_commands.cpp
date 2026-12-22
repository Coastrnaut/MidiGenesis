// MG-1042: `mg_evidence kit validate | migrate | map | scaffold` (contract: specs/1042-mg-1042-kit-definitions/
// contracts/cli.md). Order: usage, each input in argument order, cross-file rules, then the one output. Every command
// accepts --trace-opens FILE: after a successful run it writes the canonical path of each file the command opened, one
// per line (off by default; never written on a refusal). No kit command grants, checks or records authorization.
#include "kit.h"
#include "records/record.h"
#include "promote/promote.h"
#include "verify/verify.h"
#include "recipes/recipes.h"
#include "controls/controls.h"
#include "run/run.h"
#include "ops/scoped/scoped.h"

#include "canonjson.h"
#include "commands.h"
#include "files.h"
#include "midigenesis/core/platform.h"

#include <map>

namespace mgevidence {
namespace kit {

namespace {

[[noreturn]] void usage(const std::string& why) { throw EvidenceError(kExitUsage, "evidence.usage.argument", why); }

std::string need(const Args& a, const std::string& name) {
    const auto v = a.value(name);
    if (!v || v->empty()) usage("--" + name + " is required");
    return *v;
}

}  // namespace

// Runs a handler with a fresh open trace and writes the trace on success when --trace-opens is given.
Command traced(Command c) {
    c.valueOptions.insert("trace-opens");
    auto inner = c.run;
    c.run = [inner](const Args& a) {
        openTrace().clear();
        Outcome o = inner(a);
        if (const auto t = a.value("trace-opens")) {
            std::string text;
            for (const auto& p : openTrace()) text += p + "\n";
            const auto st = mg::platform::saveAtomic(pathFromUtf8(*t), text);
            if (!st.ok()) throw EvidenceError(kExitIo, "evidence.io.write", "cannot write the open trace " + *t);
        }
        return o;
    };
    return c;
}

namespace {

Command validateCommand() {
    Command c;
    c.name = "kit validate";
    c.summary = "MG-1042: validate kit definitions (mg.kit.definition/1) against the operation and brief-set catalogs";
    c.schema = "mg.kit.validate/1";
    c.usage = "--definition FILE... --operations FILE --brief-sets FILE | --describe";
    c.valueOptions = {"operations", "brief-sets"};
    c.listOptions = {"definition"};
    c.flagOptions = {"describe"};
    c.run = [](const Args& a) {
        if (a.flag("describe")) {
            if (a.lists.count("definition") || a.value("operations") || a.value("brief-sets")) usage("--describe reads no input");
            return Outcome::ok(describe());
        }
        const auto it = a.lists.find("definition");
        if (it == a.lists.end() || it->second.empty()) usage("--definition is required");
        const std::string ops = need(a, "operations"), briefs = need(a, "brief-sets");
        std::vector<Input> inputs;
        for (const auto& f : it->second) inputs.push_back(readInput(f));
        const Catalogs cat = loadCatalogs(ops, briefs);
        std::map<std::string, std::string> seen;  // id -> file
        mg::Json defs = mg::Json::array();
        for (const auto& in : inputs) {
            const Definition d = validateDefinition(in, cat);
            if (const auto s = seen.find(d.id); s != seen.end())
                refuse("duplicate_id", "id", "definition id " + d.id + " is in both " + s->second + " and " + d.file);
            seen[d.id] = d.file;
            mg::Json row = mg::Json::object();
            row["id"] = d.id;
            row["definition_sha256"] = d.sha256;
            row["canonical"] = d.canonical;
            defs.push(row);
        }
        mg::Json r = mg::Json::object();
        r["schema"] = "mg.kit.validate/1";
        r["definitions"] = defs;
        r["operations_sha256"] = cat.operationsSha256;
        r["brief_sets_sha256"] = cat.briefSetsSha256;
        r["tool_version"] = toolVersion();
        return Outcome::ok(r);
    };
    return traced(c);
}

Command migrateCommand() {
    Command c;
    c.name = "kit migrate";
    c.summary = "MG-1042: turn one legacy registry entry into a version-1 draft definition with per-field dispositions";
    c.schema = "mg.kit.migrate/1";
    c.usage = "--registry FILE --entry ID --out FILE";
    c.valueOptions = {"registry", "entry", "out"};
    c.run = [](const Args& a) {
        const std::string reg = need(a, "registry"), entry = need(a, "entry"), out = need(a, "out");
        refuseExisting(out);
        const Legacy l = readLegacy(reg, entry);
        const mg::Json draft = migrationDraft(l);
        const std::string bytes = dumps(draft, Form::PrettyUnicode) + "\n";
        writeNew(out, bytes);
        mg::Json fields = mg::Json::array();
        for (const auto& row : draft["migration"]["fields"].asArray()) {
            mg::Json f = mg::Json::object();
            f["field"] = row["field"];
            f["disposition"] = row["disposition"];
            fields.push(f);
        }
        mg::Json r = mg::Json::object();
        r["schema"] = "mg.kit.migrate/1";
        r["draft_sha256"] = sha256(bytes);
        r["legacy_entry"] = l.id;
        r["fields"] = fields;
        r["tool_version"] = toolVersion();
        return Outcome::ok(r);
    };
    return traced(c);
}

Command mapCommand() {
    Command c;
    c.name = "kit map";
    c.summary = "MG-1042: record a legacy entry's successor definition with explicit differences (equivalence not claimed)";
    c.schema = "mg.kit.successor/1";
    c.usage = "--registry FILE --entry ID --successor FILE --operations FILE --brief-sets FILE --differences FILE --out FILE "
              "[--equivalence not_claimed|equivalent] [--signoff REF]";
    c.valueOptions = {"registry", "entry", "successor", "operations", "brief-sets", "differences", "out", "equivalence", "signoff"};
    c.run = [](const Args& a) {
        const std::string reg = need(a, "registry"), entry = need(a, "entry"), succ = need(a, "successor"),
                          ops = need(a, "operations"), briefs = need(a, "brief-sets"), diff = need(a, "differences"),
                          out = need(a, "out");
        const std::string eq = a.value("equivalence").value_or("not_claimed");
        if (eq != "not_claimed" && eq != "equivalent") usage("--equivalence is not_claimed or equivalent");
        const std::string signoff = a.value("signoff").value_or("");
        if (eq == "equivalent" && signoff.empty())
            refuse("equivalence_unsigned", "--equivalence", "an equivalence claim needs a research --signoff reference");
        if (eq != "equivalent" && !signoff.empty()) usage("--signoff is given only with --equivalence equivalent");
        if (signoff.size() > 256) refuse("range", "--signoff", "at most 256 characters");
        refuseExisting(out);
        const Legacy l = readLegacy(reg, entry);
        const Input sin = readInput(succ);
        const Catalogs cat = loadCatalogs(ops, briefs);
        const Definition d = validateDefinition(sin, cat);
        const mg::Json differences = readDifferences(diff);
        mg::Json rec = mg::Json::object();
        rec["schema"] = kSuccessorSchema;
        mg::Json legacy = mg::Json::object();
        legacy["entry"] = l.id;
        legacy["entry_sha256"] = l.entrySha256;
        legacy["registry_sha256"] = l.registrySha256;
        rec["legacy"] = legacy;
        mg::Json s = mg::Json::object();
        s["id"] = d.id;
        s["definition_sha256"] = d.sha256;
        rec["successor"] = s;
        rec["dispositions"] = dispositionRows(l);
        rec["differences"] = differences;
        rec["equivalence"] = eq;
        rec["signoff"] = signoff;
        rec["tool_version"] = toolVersion();
        const std::string bytes = dumps(rec, Form::PrettyUnicode) + "\n";
        writeNew(out, bytes);
        mg::Json r = mg::Json::object();
        r["schema"] = kSuccessorSchema;
        r["record_sha256"] = sha256(bytes);
        r["equivalence"] = eq;
        r["tool_version"] = toolVersion();
        return Outcome::ok(r);
    };
    return traced(c);
}

Command scaffoldCommand() {
    Command c;
    c.name = "kit scaffold";
    c.summary = "MG-1042: write a minimal offline definition (two catalog operations, budget 0); never plans or runs";
    c.schema = "mg.kit.scaffold/1";
    c.usage = "--id ID --operations FILE --brief-sets FILE --out FILE";
    c.valueOptions = {"id", "operations", "brief-sets", "out"};
    c.run = [](const Args& a) {
        const std::string id = need(a, "id"), ops = need(a, "operations"), briefs = need(a, "brief-sets"), out = need(a, "out");
        requireSimpleId(mg::Json(id), "--id");
        refuseExisting(out);
        const Catalogs cat = loadCatalogs(ops, briefs);
        if (cat.operations.size() < 2) refuse("range", "operations", "the operation catalog " + ops + " lists fewer than two operations");
        if (cat.briefSets.empty()) refuse("range", "brief_sets", "the brief-set catalog " + briefs + " is empty");
        mg::Json d = mg::Json::object();
        d["schema"] = kDefinitionSchema;
        d["id"] = id;
        d["question"] = "State the question this comparison answers.";
        mg::Json bs = mg::Json::object();
        bs["id"] = cat.briefSets[0].first;
        bs["version"] = cat.briefSets[0].second;
        d["brief_set"] = bs;
        mg::Json seeds = mg::Json::array();
        seeds.push(mg::Json(std::int64_t{1}));
        d["seeds"] = seeds;
        mg::Json design = mg::Json::object();
        design["unit"] = "brief_seed";
        design["pairing"] = "brief_seed";
        d["design"] = design;
        mg::Json arms = mg::Json::array();
        const char* names[] = {"a", "b"};
        for (int i = 0; i < 2; ++i) {
            mg::Json arm = mg::Json::object();
            arm["id"] = names[i];
            arm["operation"] = cat.operations[static_cast<std::size_t>(i)].first;
            arm["version"] = cat.operations[static_cast<std::size_t>(i)].second;
            arm["params"] = mg::Json::object();
            arms.push(arm);
        }
        d["arms"] = arms;
        mg::Json checks = mg::Json::array();
        checks.push("primary-check");
        d["checks"] = checks;
        mg::Json analysis = mg::Json::object();
        analysis["primary"] = "primary-check";
        analysis["method"] = "paired-difference";
        d["analysis"] = analysis;
        mg::Json outputs = mg::Json::object();
        outputs["midi"] = false;
        outputs["blind_packet"] = false;
        d["outputs"] = outputs;
        d["requested_mode"] = "offline_development";
        d["requested_budget_usd"] = "0";
        const std::string bytes = dumps(d, Form::PrettyUnicode) + "\n";
        writeNew(out, bytes);
        mg::Json r = mg::Json::object();
        r["schema"] = "mg.kit.scaffold/1";
        r["id"] = id;
        r["definition_sha256"] = sha256(dumps(d, Form::Compact) + "\n");
        r["tool_version"] = toolVersion();
        return Outcome::ok(r);
    };
    return traced(c);
}

}  // namespace

}  // namespace kit

std::vector<Command> kitCommands() {
    std::vector<Command> all = {kit::validateCommand(), kit::migrateCommand(), kit::mapCommand(), kit::scaffoldCommand()};
    for (auto& c : kit::runCommands()) all.push_back(kit::traced(std::move(c)));  // MG-1043
    for (auto& c : kit::rec::recordCommands()) all.push_back(kit::traced(std::move(c)));  // MG-1044
    for (auto& c : kit::ver::verifyCommands()) all.push_back(kit::traced(std::move(c)));  // MG-1045
    for (auto& c : kit::prom::promoteCommands()) all.push_back(kit::traced(std::move(c)));  // MG-1046
    for (auto& c : kit::recipes::recipeCommands()) all.push_back(kit::traced(std::move(c)));  // MG-1069
    for (auto& c : kit::ctl::controlCommands()) all.push_back(kit::traced(std::move(c)));  // MG-1103
    all.push_back(kit::traced(kit::scoped::baseCheckCommand()));  // MG-1873
    return all;
}

}  // namespace mgevidence
