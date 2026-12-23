// MG-1043: `kit operations` (the registry as the mg.kit.operations/1 catalog MG-1042 reads), `kit parity` (the kit
// result's field paths and JSON types against the old runner's result, every difference approved by a person) and
// `kit overhead` (process, layer and evidence-item counts side by side). mg::Json objects keep sorted keys, so the
// field order compared is the canonical sorted order of both documents.
#include "run.h"

#include "../ops/registry.h"
#include "canonjson.h"
#include "files.h"

#include <map>

namespace mgevidence::kit {

namespace {

[[noreturn]] void usage(const std::string& why) { throw EvidenceError(kExitUsage, "evidence.usage.argument", why); }

std::string need(const Args& a, const std::string& name) {
    const auto v = a.value(name);
    if (!v || v->empty()) usage("--" + name + " is required");
    return *v;
}

std::string typeName(const mg::Json& v) {
    if (v.isNull()) return "null";
    if (v.isBool()) return "boolean";
    if (v.isInt()) return "integer";
    if (v.isNumber()) return "number";
    if (v.isString()) return "string";
    if (v.isArray()) return "array";
    return "object";
}

// field path -> type; array items share the path "<p>[]" (the union of their types joined by "|").
void shape(const mg::Json& v, const std::string& path, std::map<std::string, std::string>& out) {
    auto add = [&](const std::string& p, const std::string& t) {
        auto& cur = out[p];
        if (cur.empty()) cur = t;
        else if (("|" + cur + "|").find("|" + t + "|") == std::string::npos) cur += "|" + t;
    };
    add(path.empty() ? "$" : path, typeName(v));
    if (v.isObject())
        for (const auto& [k, x] : v.asObject()) shape(x, path.empty() ? k : path + "." + k, out);
    if (v.isArray())
        for (const auto& x : v.asArray()) shape(x, (path.empty() ? std::string("$") : path) + "[]", out);
}

}  // namespace

Command operationsCommand() {
    Command c;
    c.name = "kit operations";
    c.summary = "MG-1043: write the kit operation registry as the mg.kit.operations/1 catalog (sorted by id, version)";
    c.schema = kOperationsSchema;
    c.usage = "--out FILE";
    c.valueOptions = {"out"};
    c.run = [](const Args& a) {
        const std::string out = need(a, "out");
        mg::Json cat = mg::Json::object();
        cat["schema"] = kOperationsSchema;
        mg::Json rows = mg::Json::array(), desc = mg::Json::array();
        for (const auto& op : operations()) {
            mg::Json r = mg::Json::object();
            r["id"] = op.id;
            r["version"] = op.version;
            rows.push(r);
            desc.push(operationRow(op));
        }
        cat["operations"] = rows;
        writeNew(out, dumps(cat, Form::PrettyUnicode) + "\n");
        mg::Json r = mg::Json::object();
        r["schema"] = kOperationsSchema;
        r["operations"] = desc;
        r["tool_version"] = toolVersion();
        return Outcome::ok(r);
    };
    return c;
}

Command parityCommand() {
    Command c;
    c.name = "kit parity";
    c.summary = "MG-1043: compare a kit result's field paths and types with the old runner's result (approved differences only)";
    c.schema = "mg.kit.parity/1";
    c.usage = "--kit FILE --old FILE --approved FILE";
    c.valueOptions = {"kit", "old", "approved"};
    c.run = [](const Args& a) {
        const Input kin = readInput(need(a, "kit")), oin = readInput(need(a, "old")), ain = readInput(need(a, "approved"));
        if (ain.doc["schema"].asString() != "mg.kit.approved_differences/1" || !ain.doc["rows"].isArray())
            refuse("version_unknown", "schema", "an approved-difference file is mg.kit.approved_differences/1 with rows");
        std::map<std::string, std::string> ks, os;
        shape(kin.doc, "", ks);
        shape(oin.doc, "", os);
        std::map<std::string, std::pair<std::string, std::string>> diffs;  // field -> (old, new)
        for (const auto& [p, t] : ks)
            if (!os.count(p)) diffs[p] = {"absent", t};
            else if (os[p] != t) diffs[p] = {os[p], t};
        for (const auto& [p, t] : os)
            if (!ks.count(p)) diffs[p] = {t, "absent"};
        mg::Json approved = mg::Json::array(), unapproved = mg::Json::array();
        for (const auto& [p, d] : diffs) {
            mg::Json row = mg::Json::object();
            row["field"] = p;
            row["old"] = d.first;
            row["new"] = d.second;
            bool ok = false;
            for (const auto& x : ain.doc["rows"].asArray())
                if (x["field"].asString() == p && x["old"].asString() == d.first && x["new"].asString() == d.second) {
                    ok = true;
                    row["reason"] = x["reason"];
                }
            (ok ? approved : unapproved).push(row);
        }
        if (unapproved.size() > 0) {
            std::string list;
            for (const auto& u : unapproved.asArray())
                list += (list.empty() ? "" : "; ") + u["field"].asString() + " (" + u["old"].asString() + " -> " + u["new"].asString() + ")";
            throw EvidenceError(kExitValidation, "evidence.kit.parity", "unapproved differences: " + list);
        }
        mg::Json r = mg::Json::object();
        r["schema"] = "mg.kit.parity/1";
        r["approved"] = approved;
        r["ok"] = true;
        r["tool_version"] = toolVersion();
        return Outcome::ok(r);
    };
    return c;
}

Command overheadCommand() {
    Command c;
    c.name = "kit overhead";
    c.summary = "MG-1043: process, layer and evidence-item counts of a kit run beside the old runner's (counts only, no timing)";
    c.schema = "mg.kit.overhead/1";
    c.usage = "--kit FILE --old FILE";
    c.valueOptions = {"kit", "old"};
    c.run = [](const Args& a) {
        const Input kin = readInput(need(a, "kit")), oin = readInput(need(a, "old"));
        const mg::Json& k = kin.doc;
        const mg::Json& o = oin.doc;
        if (o["schema"].asString() != "mg.kit.old_run/1") refuse("version_unknown", "schema", "the old counts file is mg.kit.old_run/1");
        mg::Json kc = mg::Json::object(), oc = mg::Json::object();
        kc["attempts"] = k["attempts_total"];
        kc["artifacts"] = k["artifacts"];
        kc["checks"] = k["checks"];
        kc["processes_started"] = k["processes_started"];
        kc["layers"] = k["layers"];
        for (const char* f : {"attempts", "artifacts", "checks", "processes_started", "layers"}) oc[f] = o[f];
        std::string fewer;
        for (const char* f : {"attempts", "artifacts", "checks"})
            if (kc[f].asInt() < oc[f].asInt()) fewer += (fewer.empty() ? "" : ", ") + std::string(f);
        if (!fewer.empty()) throw EvidenceError(kExitValidation, "evidence.kit.evidence_fewer", "the kit run has fewer " + fewer + " than the old runner");
        mg::Json r = mg::Json::object();
        r["schema"] = "mg.kit.overhead/1";
        r["kit"] = kc;
        r["old"] = oc;
        r["tool_version"] = toolVersion();
        return Outcome::ok(r);
    };
    return c;
}

Command planCommand();  // plan.cpp
Command runCommand();   // run.cpp

std::vector<Command> runCommands() {
    return {operationsCommand(), planCommand(), runCommand(), parityCommand(), overheadCommand(), campaignCheckCommand()};
}

}  // namespace mgevidence::kit
