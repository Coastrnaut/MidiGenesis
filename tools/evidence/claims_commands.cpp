// Registrations of the MG-911 commands: claims holm|table and tables render|drift.
#include "canonjson.h"
#include "claims.h"
#include "cli.h"
#include "experiments.h"
#include "tables.h"

namespace mgevidence {

namespace {

fs::path absPath(const std::string& s) { return fs::absolute(pathFromUtf8(s)).lexically_normal(); }
fs::path rootOf(const Args& a) { return absPath(a.value("root").value_or(".")); }
fs::path outOf(const Args& a, const fs::path& def) { return a.value("out") ? absPath(*a.value("out")) : def; }

void write(const fs::path& p, const std::string& data) {
    if (!atomicWrite(p, data)) throw EvidenceError(kExitIo, "evidence.io.write", "cannot write " + pathToUtf8(p.filename()));
}

// json.dumps(doc, sort_keys=True) with the default ", " and ": " separators, as claims and tables print.
std::string pyDefault(const mg::Json& v) {
    if (v.isObject()) {
        std::string s = "{";
        bool first = true;
        for (const auto& [k, x] : v.asObject()) {
            s += (first ? "" : ", ") + dumps(mg::Json(k), Form::CompactAscii) + ": " + pyDefault(x);
            first = false;
        }
        return s + "}";
    }
    return dumps(v, Form::CompactAscii);
}

Outcome printed(mg::Json r) {
    Outcome o = Outcome::ok(r);
    o.text = pyDefault(r) + "\n";
    return o;
}

Command make(const char* name, const char* summary, const char* schema, const char* usage) {
    Command c;
    c.name = name;
    c.summary = summary;
    c.schema = schema;
    c.usage = usage;
    c.valueOptions = {"root", "out"};
    return c;
}

Command holmCommand() {
    Command c = make("claims holm", "adjust every claim family and the round level with Holm (evidence.py claims holm)",
                     "mg.evidence.claims.holm/1", "[--root DIR] [--out DIR]");
    c.run = [](const Args& a) {
        const fs::path root = rootOf(a), out = outOf(a, root / kEvidenceRelease);
        const mg::Json ft = familyTable(root);
        std::error_code ec;
        fs::create_directories(out, ec);
        write(out / "family-table.json", dumps(ft, Form::Pretty));
        mg::Json r = mg::Json::object();
        r["outcome"] = mg::Json("family_table_written");
        r["families"] = mg::Json(static_cast<std::int64_t>(ft["families"].asArray().size()));
        r["round_level_m"] = ft["round_level"]["m"];
        return printed(r);
    };
    return c;
}

Command tableCommand() {
    Command c = make("claims table", "the claim table of every inventory reason (evidence.py claims table)",
                     "mg.evidence.claims.table/1", "[--root DIR] [--out DIR]");
    c.run = [](const Args& a) {
        const fs::path root = rootOf(a), out = outOf(a, root / kEvidenceRelease);
        const auto ft = readJson(out / "family-table.json");
        if (!ft) throw EvidenceError(kExitIo, "evidence.io.family_table", "family-table.json missing; run claims holm first");
        const mg::Json t = claimTable(root, *ft);
        const std::string md = claimTableMd(t);
        write(out / "claim-table.json", dumps(t, Form::Pretty));
        write(out / "claim-table.md", md);
        mg::Json rl = mg::Json::object();
        for (const char* k : {"count", "threshold", "met"}) rl[k] = t["round_level"][k];
        mg::Json r = mg::Json::object();
        r["outcome"] = mg::Json("claim_table_written");
        r["reasons"] = mg::Json(static_cast<std::int64_t>(t["reasons"].asArray().size()));
        r["round_level"] = rl;
        return printed(r);
    };
    return c;
}

bool under(const fs::path& p, const fs::path& base) {
    auto pi = p.begin();
    for (auto bi = base.begin(); bi != base.end(); ++bi, ++pi)
        if (pi == p.end() || *pi != *bi) return false;
    return true;
}

Command renderCommand() {
    Command c = make("tables render", "render the Results v2 tables and numbers.md from the result files (evidence.py tables)",
                     "mg.evidence.tables.render/1", "[--root DIR] [--out DIR] [--family-table FILE]");
    c.valueOptions.insert("family-table");
    c.run = [](const Args& a) {
        const fs::path root = rootOf(a);
        const fs::path out = outOf(a, root / kEvidenceRelease / "tables");
        const fs::path ftPath = a.value("family-table") ? absPath(*a.value("family-table")) : root / kEvidenceRelease / "family-table.json";
        if (under(out, (root / "docs" / "lab" / "paper").lexically_normal()))
            throw EvidenceError(kExitUsage, "evidence.usage.paper",
                                "tables never writes under docs/lab/paper/ (the research lead pastes the fragments)");
        std::error_code ec;
        if (!fs::is_regular_file(root / kExperimentsFile, ec))
            throw EvidenceError(kExitIo, "evidence.io.experiments", std::string(kExperimentsFile) + " missing");
        if (!fs::is_regular_file(ftPath, ec))
            throw EvidenceError(kExitIo, "evidence.io.family_table",
                                pathToUtf8(ftPath.filename()) + " missing; run `evidence.py claims holm` first");
        const auto ft = readJson(ftPath);
        const Rendered r = tablesRender(root, ft ? *ft : mg::Json());
        fs::create_directories(out, ec);
        for (const auto& [name, text] : r.files)
            if (!atomicWrite(out / pathFromUtf8(name), text))
                throw EvidenceError(kExitIo, "evidence.io.write", "cannot write " + pathToUtf8(out.filename()));
        mg::Json doc = mg::Json::object();
        doc["numbers"] = mg::Json(static_cast<std::int64_t>(r.numbers));
        doc["outcome"] = mg::Json("tables_written");
        doc["tables"] = mg::Json(static_cast<std::int64_t>(r.tables));
        return printed(doc);
    };
    return c;
}

Command driftCommand() {
    Command c = make("tables drift", "compare a manuscript with the rendered tables and numbers (evidence.py drift-check)",
                     "mg.evidence.tables.drift/1", "[--root DIR] [--manuscript FILE] [--tables DIR]");
    c.valueOptions = {"root", "manuscript", "tables"};
    c.run = [](const Args& a) {
        const fs::path root = rootOf(a);
        const fs::path ms = a.value("manuscript") ? absPath(*a.value("manuscript")) : root / kManuscriptFile;
        const fs::path tables = a.value("tables") ? absPath(*a.value("tables")) : root / kEvidenceRelease / "tables";
        std::error_code ec;
        if (!fs::is_regular_file(ms, ec))
            throw EvidenceError(kExitIo, "evidence.io.manuscript", "manuscript " + pathToUtf8(ms.filename()) + " missing");
        if (!fs::is_directory(tables, ec))
            throw EvidenceError(kExitIo, "evidence.io.tables",
                                "tables folder " + pathToUtf8(tables.filename()) + " missing; run `evidence.py tables` first");
        return Outcome::ok(driftCheck(readBytes(ms).value_or(""), tables));
    };
    return c;
}

}  // namespace

std::vector<Command> claimsCommands() { return {holmCommand(), tableCommand(), renderCommand(), driftCommand()}; }

}  // namespace mgevidence
