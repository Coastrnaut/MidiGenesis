// See results.h. Problem wording, order and repr() of values follow evidence.py (MG-679) exactly.
#include "results.h"

#include "canonjson.h"
#include "cli.h"
#include "entries.h"
#include "experiments.h"
#include "pyfmt.h"

#include <algorithm>
#include <set>
#include <utility>

namespace mgevidence {

namespace {

const mg::Json kNull;

const mg::Json& get(const mg::Json& o, const char* key) { return o.isObject() ? o[key] : kNull; }

// STATUS: None/not_run -> not_run, not_estimable, support/null/contrary -> run; nullopt when unknown.
std::optional<std::string> statusOf(const mg::Json& outcome) {
    if (outcome.isNull()) return std::string("not_run");
    if (!outcome.isString()) return std::nullopt;
    const std::string o = outcome.asString();
    if (o == "not_run") return o;
    if (o == "not_estimable") return o;
    if (o == "support" || o == "null" || o == "contrary") return std::string("run");
    return std::nullopt;
}

mg::Json strList(const std::vector<std::string>& v) {
    mg::Json a = mg::Json::array();
    for (const auto& s : v) a.push(mg::Json(s));
    return a;
}

mg::Json optStr(const std::optional<std::string>& s) { return s ? mg::Json(*s) : mg::Json(); }

// Python sorted(Path.iterdir()) for one folder: Windows compares case-folded names.
std::string sortKey(std::string name) {
#if defined(_WIN32)
    return asciiLower(std::move(name));
#else
    return name;
#endif
}

}  // namespace

std::optional<std::string> fileSha256(const fs::path& p) {
    std::error_code ec;
    if (!fs::is_regular_file(p, ec)) return std::nullopt;
    const auto b = readBytes(p);
    if (!b) return std::nullopt;
    return sha256(*b);
}

mg::Json resultsBuild(const fs::path& root) {
    const Entries entries = loadEntries(root);
    const fs::path results = root / kResultsDir;
    mg::Json rows = mg::Json::array();
    std::vector<std::string> problems;
    std::error_code ec;
    for (const auto& e : entries.list) {
        const std::string eid = e.id;
        const fs::path folder = results / ("E-" + e.number);
        const bool isDir = fs::is_directory(folder, ec);
        std::optional<mg::Json> res = isDir ? readJson(folder / "result.json") : std::nullopt;
        std::optional<mg::Json> man = isDir ? readJson(folder / "manifest.json") : std::nullopt;
        if (isDir) {
            if (!res) problems.push_back(eid + ": result folder without a readable result.json");
            else if (!man) problems.push_back(eid + ": result.json without its manifest.json");
        }
        // res = res or {}: an empty or falsy document counts as no result
        const mg::Json r = (res && res->isObject()) ? *res : mg::Json::object();
        const mg::Json outcome = r["outcome"];
        if (r.size() > 0) {
            if (!pyEqual(r["entry"], mg::Json(eid)) || !pyEqual(r["entry_sha256"], mg::Json(e.sha256)))
                problems.push_back(eid + ": result.json names entry " + pyStr(r["entry"]) + " with hash " +
                                   pyStr(r["entry_sha256"]) + ", not the frozen entry");
            if (!pyEqual(r["weight"], mg::Json(e.weight)) || !pyEqual(r["family"], optStr(e.family)))
                problems.push_back(eid + ": result.json weight/family " + pyStr(r["weight"]) + "/" + pyStr(r["family"]) +
                                   " differ from the entry (" + e.weight + "/" + e.family.value_or("None") + ")");
            if (!statusOf(outcome)) problems.push_back(eid + ": unknown outcome " + pyReprAll(outcome));
            if (man && !pyEqual(get(*man, "outcome"), outcome))
                problems.push_back(eid + ": manifest outcome " + pyStr(get(*man, "outcome")) +
                                   " differs from result outcome " + pyStr(outcome));
        }
        const mg::Json primary = r["primary"].isObject() ? r["primary"] : mg::Json::object();
        mg::Json row = mg::Json::object();
        row["id"] = mg::Json(eid);
        row["title"] = mg::Json(titleOf(e));
        row["weight"] = mg::Json(e.weight);
        row["family"] = optStr(e.family);
        row["claims"] = strList(pyList(e.field("Claims and reasons")));
        row["moves"] = strList(e.moves);
        row["status"] = mg::Json(statusOf(outcome).value_or("not_run"));
        row["outcome"] = outcome;
        row["estimate"] = primary["estimate"];
        row["interval"] = primary["interval"];
        row["p_raw"] = primary["p_raw"];
        row["mde"] = primary["mde"];
        row["reason"] = r["reason"];
        row["of_record"] = r["of_record"];
        row["result_sha256"] = optStr(fileSha256(folder / "result.json"));
        row["manifest_sha256"] = optStr(fileSha256(folder / "manifest.json"));
        rows.push(row);
    }
    std::set<std::string> known;
    for (const auto& e : entries.list) known.insert("E-" + e.number);
    if (fs::is_directory(results, ec)) {
        std::vector<std::pair<std::string, std::string>> names;
        for (fs::directory_iterator it(results, ec), end; !ec && it != end; it.increment(ec)) {
            const std::string name = pathToUtf8(it->path().filename());
            std::error_code e2;
            if (it->is_directory(e2) && startsWith(name, "E-") && !known.count(name)) names.emplace_back(sortKey(name), name);
        }
        std::sort(names.begin(), names.end());
        for (const auto& n : names) problems.push_back(n.second + ": result folder for an entry that is not in the experiments file");
    }
    mg::Json reg = mg::Json::object();
    reg["schema"] = mg::Json(kResultsSchema);
    reg["experiments"] = mg::Json(kExperimentsFile);
    reg["entries"] = rows;
    reg["problems"] = strList(problems);
    return reg;
}

std::string resultsMd(const mg::Json& reg) {
    static const char* cols[] = {"id", "title", "weight", "family", "claims", "status", "outcome", "estimate", "interval",
                                 "p_raw", "mde", "reason"};
    std::string out = "# Round 6 results registry\n\nRendered by `python -I scripts/experiments/evidence.py results write` "
                      "from the result files only (" +
                      std::to_string(reg["entries"].asArray().size()) + " entries of " + reg["experiments"].asString() +
                      "; raw p only, Holm runs in R6-090). Do not edit.\n\n|";
    for (const char* c : cols) out += std::string(" ") + c + " |";
    out += "\n|";
    for (std::size_t i = 0; i < std::size(cols); ++i) out += "---|";
    for (const auto& r : reg["entries"].asArray()) {
        out += "\n|";
        for (const char* c : cols) out += " " + cell(r[c]) + " |";
    }
    const auto& problems = reg["problems"].asArray();
    if (!problems.empty()) {
        out += "\n\n## Problems\n";
        for (const auto& p : problems) out += "\n- " + p.asString();
    }
    return out + "\n";
}

std::string resultsDump(const mg::Json& reg) { return dumps(reg, Form::PrettyUnicode) + "\n"; }

mg::Json resultsWrite(const fs::path& root) {
    const mg::Json reg = resultsBuild(root);
    const fs::path out = root / kResultsDir;
    std::error_code ec;
    fs::create_directories(out, ec);
    if (!atomicWrite(out / "registry.json", resultsDump(reg)) || !atomicWrite(out / "registry.md", resultsMd(reg)))
        throw EvidenceError(kExitIo, "evidence.io.write", std::string("cannot write ") + kResultsDir + "/registry.*");
    mg::Json r = mg::Json::object();
    r["outcome"] = mg::Json(reg["problems"].asArray().empty() ? "written" : "written_with_problems");
    r["problems"] = reg["problems"];
    mg::Json written = mg::Json::array();
    written.push(mg::Json(std::string(kResultsDir) + "/registry.json"));
    written.push(mg::Json(std::string(kResultsDir) + "/registry.md"));
    r["written"] = written;
    r["entries"] = mg::Json(static_cast<std::int64_t>(reg["entries"].asArray().size()));
    return r;
}

std::vector<std::string> resultsCheck(const fs::path& root) {
    const mg::Json fresh = resultsBuild(root);
    const fs::path out = root / kResultsDir;
    std::vector<std::string> fails;
    for (const auto& p : fresh["problems"].asArray()) fails.push_back(p.asString());
    const Entries entries = loadEntries(root);
    const std::size_t n = fresh["entries"].asArray().size();
    if (n != entries.list.size())
        fails.push_back("registry lists " + std::to_string(n) + " entries, the experiments file has " +
                        std::to_string(entries.list.size()));
    const auto committed = readJson(out / "registry.json");
    if (!committed) {
        fails.push_back(std::string(kResultsDir) + "/registry.json is missing; run evidence.py results write");
        return fails;
    }
    std::map<std::string, mg::Json> have;  // keyed by str(id); later rows win as in a dict
    const mg::Json& rows = get(*committed, "entries");
    if (rows.isArray())
        for (const auto& c : rows.asArray())
            if (c.isObject() && c["id"].isString()) have[c["id"].asString()] = c;
    for (const auto& r : fresh["entries"].asArray()) {
        const std::string id = r["id"].asString();
        const auto it = have.find(id);
        if (it == have.end())
            fails.push_back(id + ": missing from the committed registry (status " + r["status"].asString() + ", outcome " +
                            pyStr(r["outcome"]) + ")");
        else if (!pyEqual(std::as_const(it->second)["outcome"], r["outcome"]))
            fails.push_back(id + ": committed outcome " + pyStr(std::as_const(it->second)["outcome"]) + " differs from the result file (" +
                            pyStr(r["outcome"]) + ")");
    }
    if (fails.empty()) {
        if (readBytes(out / "registry.json").value_or("") != resultsDump(fresh))
            fails.push_back(std::string(kResultsDir) + "/registry.json differs from a fresh build; run evidence.py results write");
        std::error_code ec;
        const fs::path md = out / "registry.md";
        if (!fs::is_regular_file(md, ec) || readBytes(md).value_or("") != resultsMd(fresh))
            fails.push_back(std::string(kResultsDir) + "/registry.md differs from a fresh build; run evidence.py results write");
    }
    return fails;
}

}  // namespace mgevidence
