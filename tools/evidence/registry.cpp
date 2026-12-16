// See registry.h. Python: scripts/experiments/evidence.py lines 183-344 (MG-786 registry, MG-787 reuse).
#include "registry.h"

#include "canonjson.h"
#include "cli.h"
#include "experiments.h"
#include "proc.h"

#include <algorithm>
#include <regex>
#include <set>

namespace mgevidence {

namespace {

const std::vector<std::string> kReuseKey = {"entry_sha256", "evidence_source_commit", "preset", "compiler", "seeds",
                                            "fixture_set_sha256", "driving_commit", "scripts_r6_sha256",
                                            "runner_version"};
const std::set<std::string> kDone = {"support", "null", "contrary", "not_estimable"};
const std::set<std::string> kHoldoutUsers = {"E43", "E63"};

bool byNumber(const std::string& a, const std::string& b) {
    const int na = entryNumber(a), nb = entryNumber(b);
    return na != nb ? na < nb : a < b;
}

mg::Json strings(const std::vector<std::string>& v) {
    mg::Json a = mg::Json::array();
    for (const auto& s : v) a.push(mg::Json(s));
    return a;
}

std::string zfill2(const std::string& id) {
    std::string n = id.substr(1);
    while (n.size() < 2) n = "0" + n;
    return n;
}

const mg::Json* member(const mg::Json& o, const std::string& k) {
    if (!o.isObject()) return nullptr;
    const auto& m = o.asObject();
    const auto it = m.find(k);
    return it == m.end() ? nullptr : &it->second;
}

std::string pyStr(const mg::Json& v) { return v.isString() ? v.asString() : pyRepr(v); }

}  // namespace

std::map<std::string, IndexRow> experimentsIndex(const fs::path& root) {
    const auto text = readTextLf(root / kExperimentsFile);
    if (!text)
        throw EvidenceError(kExitIo, "evidence.io.unreadable",
                            std::string("cannot read ") + kExperimentsFile + ": No such file or directory");
    const auto texts = entryTexts(*text);
    static const std::regex row(
        "^\\| \\[(E\\d+)\\]\\(#e\\d+\\) \\| (.*?) \\| (\\w+) \\|.*\\| (R6-\\d+(?:, R6-\\d+)*) \\| ([\\w-]+) \\| "
        "`([0-9a-f]{64})` \\|\\s*$");
    std::map<std::string, IndexRow> out;
    for (const auto& line : splitLf(*text)) {
        std::smatch m;
        if (!std::regex_match(line, m, row)) continue;
        IndexRow r;
        r.title = m[2].str();
        r.weight = m[3].str();
        r.cost = m[5].str();
        r.sha256 = m[6].str();
        const std::string feats = m[4].str();
        std::size_t start = 0;
        for (;;) {
            const std::size_t comma = feats.find(',', start);
            std::string f = feats.substr(start, comma == std::string::npos ? std::string::npos : comma - start);
            while (!f.empty() && f.front() == ' ') f.erase(0, 1);
            while (!f.empty() && f.back() == ' ') f.pop_back();
            r.features.push_back(f);
            if (comma == std::string::npos) break;
            start = comma + 1;
        }
        const auto t = texts.find(m[1].str());
        if (t != texts.end()) r.text = t->second;
        out[m[1].str()] = std::move(r);
    }
    return out;
}

std::vector<std::string> studioSteps(const fs::path& root, const std::string& researchId) {
    std::vector<std::string> steps;
    std::error_code ec;
    if (!fs::is_regular_file(root / kPromptsFile, ec)) return steps;
    const auto text = readTextLf(root / kPromptsFile);
    if (!text) return steps;
    std::string lower = researchId;
    for (char& c : lower)
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    const std::size_t start = text->find("<a id=\"" + lower + "\"></a>");
    if (start == std::string::npos) return steps;
    const std::size_t end = text->find("<a id=\"r6-", start + 10);
    const std::string section = text->substr(start, end == std::string::npos || end == 0 ? std::string::npos : end - start);
    static const std::regex head("Studio steps \\(owning feature\\): (.*)");
    for (const auto& line : splitLf(section)) {
        std::smatch m;
        if (!std::regex_match(line, m, head)) continue;
        static const std::regex step("`(studio [^`]+)`");
        const std::string rest = m[1].str();
        for (std::sregex_iterator it(rest.begin(), rest.end(), step), e; it != e; ++it) steps.push_back((*it)[1].str());
        break;
    }
    return steps;
}

mg::Json generateRegistry(const fs::path& root) {
    const auto idx = experimentsIndex(root);
    std::map<std::string, mg::Json> idmap;
    if (auto doc = readJson(root / kIdMapFile))
        if (const auto* feats = member(*doc, "features"); feats && feats->isArray())
            for (const auto& f : feats->asArray())
                if (const auto* researchId = member(f, "r6"); researchId && researchId->isString())
                    if (const auto* mg = member(f, "mg")) idmap[researchId->asString()] = *mg;
    std::vector<std::string> ids;
    std::vector<std::string> contrast;
    for (const auto& [id, v] : idx) {
        ids.push_back(id);
        if (v.weight == "contrast") contrast.push_back(id);
    }
    std::sort(ids.begin(), ids.end(), byNumber);
    mg::Json entries = mg::Json::array();
    for (const auto& id : ids) {
        const IndexRow& v = idx.at(id);
        const std::string researchId = v.features.front();
        std::vector<std::string> deps;
        std::string why;
        if (id == "E26") {
            why = "end-to-end rerun after every other registered entry";
            for (const auto& e : ids)
                if (e != id) deps.push_back(e);
        } else if (id == "E39") {
            why = "specification curve over the final confirmatory primaries";
            for (const auto& e : contrast)
                if (e != id) deps.push_back(e);
        } else if (id == "E63") {
            why = "comparator is the E57b tuning rate";
            deps = {"E57"};
        }
        std::sort(deps.begin(), deps.end(), byNumber);
        std::vector<std::string> inputs = {kExperimentsFile, kFixtureManifestFile};
        if (kHoldoutUsers.count(id)) inputs.push_back("tests/fixtures/r6/holdout/");
        mg::Json e = mg::Json::object();
        e["id"] = mg::Json(id);
        e["r6"] = mg::Json(researchId);
        e["feature"] = idmap.count(researchId) ? idmap.at(researchId) : mg::Json();
        e["cost"] = mg::Json(v.cost);
        e["entry_sha256"] = mg::Json(v.sha256);
        e["runner"] = strings({id});
        e["studio_steps"] = strings(studioSteps(root, researchId));
        e["inputs"] = strings(inputs);
        e["outputs"] = strings({std::string(kResultsDir) + "/E-" + zfill2(id) + "/"});
        e["depends_on"] = strings(deps);
        e["depends_reason"] = mg::Json(why);
        entries.push(std::move(e));
    }
    mg::Json reg = mg::Json::object();
    reg["schema"] = mg::Json(kRegistrySchema);
    reg["note"] = mg::Json(
        "MG-786: generated by `python -I scripts/experiments/evidence.py registry --write`; every entry of "
        "docs/lab/round6/experiments-r6.md exactly once; optional-extension arms (paid or live-local) are never "
        "registry content.");
    const auto sha = fileSha256Lf(root / kExperimentsFile);
    if (!sha)
        throw EvidenceError(kExitIo, "evidence.io.unreadable", std::string("cannot read ") + kExperimentsFile);
    reg["experiments_sha256"] = mg::Json(*sha);
    reg["entries"] = std::move(entries);
    return reg;
}

mg::Json loadRegistry(const fs::path& path) {
    const std::string name = pathToUtf8(path.filename());
    std::error_code ec;
    const auto raw = fs::is_regular_file(path, ec) ? readBytes(path) : std::nullopt;
    if (!raw)
        throw EvidenceError(kExitIo, "evidence.io.unreadable", "cannot read registry " + name + ": " +
                                                                   (fs::exists(path, ec) ? "Permission denied"
                                                                                         : "No such file or directory"));
    std::string why;
    const auto reg = parseJson(*raw, &why);
    if (!reg) throw EvidenceError(kExitValidation, "evidence.validation.registry", "registry is not JSON: " + why);
    const auto* entries = member(*reg, "entries");
    const auto* schema = member(*reg, "schema");
    if (!schema || !schema->isString() || schema->asString() != kRegistrySchema || !entries || !entries->isArray())
        throw EvidenceError(kExitValidation, "evidence.validation.registry",
                            std::string("registry schema is not ") + kRegistrySchema + " with an entries list");
    std::set<std::string> ids;
    for (const auto& e : entries->asArray()) {
        const auto* id = member(e, "id");
        const auto* deps = member(e, "depends_on");
        const std::string idText = id ? pyStr(*id) : std::string();
        if (!e.isObject() || !entryIdOk(idText) || (deps && !deps->isArray())) {
            std::string shown = dumps(e, Form::Compact);
            if (shown.size() > 120) shown.resize(120);
            throw EvidenceError(kExitValidation, "evidence.validation.registry", "registry entry malformed: " + shown);
        }
        ids.insert(idText);
    }
    for (const auto& e : entries->asArray())
        if (const auto* deps = member(e, "depends_on"))
            for (const auto& d : deps->asArray())
                if (!d.isString() || !ids.count(d.asString()))
                    throw EvidenceError(kExitValidation, "evidence.validation.registry",
                                        e["id"].asString() + " depends on unknown entry " + pyStr(d));
    registryOrder(*reg);
    return *reg;
}

mg::Json checkRegistry(const fs::path& root, const mg::Json& reg) {
    const auto idx = experimentsIndex(root);
    std::vector<std::string> problems;
    std::set<std::string> stale;
    std::map<std::string, int> seen;
    for (const auto& e : reg["entries"].asArray()) ++seen[e["id"].asString()];
    std::vector<std::string> ids;
    for (const auto& [id, v] : idx) ids.push_back(id);
    std::sort(ids.begin(), ids.end(), byNumber);
    for (const auto& id : ids)
        if (!seen.count(id)) problems.push_back(id + ": preregistered entry missing from the registry");
    for (const auto& [id, n] : seen) {
        if (n > 1) problems.push_back(id + ": listed " + std::to_string(n) + " times");
        if (!idx.count(id)) problems.push_back(id + ": not a preregistered entry");
    }
    for (const auto& e : reg["entries"].asArray()) {
        const std::string id = e["id"].asString();
        const auto it = idx.find(id);
        if (member(e, "arm") || member(e, "arms"))
            problems.push_back(id + ": carries an arm; optional-extension arms are never registry content");
        if (it == idx.end()) continue;
        const auto* cost = member(e, "cost");
        if (!cost || !cost->isString() || cost->asString() != it->second.cost)
            problems.push_back(id + ": cost " + (cost ? pyRepr(*cost) : std::string("None")) +
                               " differs from the Index (" + it->second.cost + ")");
        const auto* sha = member(e, "entry_sha256");
        if (!sha || !sha->isString() || sha->asString() != it->second.sha256 || !it->second.text ||
            sha256(*it->second.text) != it->second.sha256)
            stale.insert(id);
    }
    mg::Json out = mg::Json::object();
    out["schema"] = mg::Json(kCheckSchema);
    out["outcome"] = mg::Json(!problems.empty() ? "selfcheck_failed" : !stale.empty() ? "entry_hash_mismatch" : "complete");
    out["entries"] = mg::Json(static_cast<std::int64_t>(reg["entries"].asArray().size()));
    out["preregistered"] = mg::Json(static_cast<std::int64_t>(idx.size()));
    out["problems"] = strings(problems);
    out["entry_hash_mismatch"] = strings(std::vector<std::string>(stale.begin(), stale.end()));
    return out;
}

std::vector<std::string> registryOrder(const mg::Json& reg) {
    std::map<std::string, std::set<std::string>> deps;
    for (const auto& e : reg["entries"].asArray()) {
        std::set<std::string> d;
        if (const auto* list = member(e, "depends_on"))
            for (const auto& x : list->asArray()) d.insert(x.isString() ? x.asString() : pyRepr(x));
        deps[e["id"].asString()] = std::move(d);
    }
    std::vector<std::string> out;
    std::set<std::string> done;
    std::set<std::string> ready;
    for (const auto& [id, d] : deps)
        if (d.empty()) ready.insert(id);
    while (!ready.empty()) {
        const std::string e = *std::min_element(ready.begin(), ready.end(), byNumber);
        ready.erase(e);
        out.push_back(e);
        done.insert(e);
        for (const auto& [x, d] : deps)
            if (!done.count(x) && std::includes(done.begin(), done.end(), d.begin(), d.end())) ready.insert(x);
    }
    if (out.size() != deps.size()) {
        std::vector<std::string> left;
        for (const auto& [id, d] : deps)
            if (!done.count(id)) left.push_back(id);
        std::sort(left.begin(), left.end(), byNumber);
        std::string msg = "dependency cycle among ";
        for (std::size_t i = 0; i < left.size(); ++i) msg += (i ? ", " : "") + left[i];
        throw EvidenceError(kExitValidation, "evidence.validation.cycle", msg);
    }
    return out;
}

std::pair<std::optional<mg::Json>, std::string> currentKey(const fs::path& root, const std::string& entrySha) {
    const auto rec = readJson(root / kEvidenceBuildFile);
    const mg::Json* src = rec ? member(*rec, "source_commit") : nullptr;
    const bool truthy = src && !src->isNull() && !(src->isString() && src->asString().empty()) &&
                        !(src->isBool() && !src->asBool());
    if (!rec || !rec->isObject() || !truthy)
        return {std::nullopt, "no evidence-build record (MG-769 pending): nothing is reused"};
    mg::Json cfg = mg::Json::object();
    if (const auto* cfgs = member(*rec, "configurations"); cfgs && cfgs->isObject() && !cfgs->asObject().empty()) {
        if (const auto* rel = member(*cfgs, "release")) cfg = *rel;
        else cfg = cfgs->asObject().begin()->second;  // Python: the first configuration in file order
    }
    const auto fm = readJson(root / kFixtureManifestFile).value_or(mg::Json::object());
    auto get = [](const mg::Json& o, const char* k) {
        const auto* v = member(o, k);
        return v ? *v : mg::Json();
    };
    mg::Json key = mg::Json::object();
    key["entry_sha256"] = mg::Json(entrySha);
    key["evidence_source_commit"] = *src;
    key["preset"] = get(cfg, "preset");
    key["compiler"] = get(cfg, "compiler");
    const mg::Json seeds = get(fm, "run_seeds");
    key["seeds"] = (seeds.isNull() || (seeds.isArray() && seeds.asArray().empty())) ? mg::Json::array() : seeds;
    key["fixture_set_sha256"] = get(fm, "set_sha256");
    const auto scripts = scriptsSha256(root);
    key["scripts_r6_sha256"] = scripts ? mg::Json(*scripts) : mg::Json();
    key["runner_version"] = mg::Json(kRunnerVersion);
    return {key, ""};
}

std::pair<bool, mg::Json> reuseCheck(const fs::path& root, const std::string& id, const std::optional<mg::Json>& key) {
    const fs::path folder = root / kResultsDir / ("E-" + zfill2(id));
    const auto man = readJson(folder / "manifest.json");
    const auto res = readJson(folder / "result.json");
    auto reason = [](const std::string& r) {
        mg::Json d = mg::Json::object();
        d["reason"] = mg::Json(r);
        return d;
    };
    if (!man || !man->isObject() || !res || !res->isObject()) return {false, reason("no committed result")};
    const auto* ofRecord = member(*man, "of_record");
    const auto* outcome = member(*res, "outcome");
    const bool record = ofRecord && !ofRecord->isNull() && !(ofRecord->isBool() && !ofRecord->asBool()) &&
                        !(ofRecord->isString() && ofRecord->asString().empty());
    if (!record || !outcome || !outcome->isString() || !kDone.count(outcome->asString()))
        return {false, reason("committed result is not of record or did not complete")};
    if (!key) return {false, reason("no evidence-build record")};
    mg::Json matched = mg::Json::object();
    for (const auto& k : kReuseKey) {
        const auto* got = member(*man, k);
        const mg::Json g = got ? *got : mg::Json();
        bool ok = false;
        if (k == "driving_commit") {
            ok = g.isString() && !g.asString().empty() &&
                 runGit(root, {"merge-base", "--is-ancestor", g.asString(), "HEAD"}).rc == 0;
        } else {
            const auto* want = member(*key, k);
            ok = dumps(g, Form::Compact) == dumps(want ? *want : mg::Json(), Form::Compact);
        }
        if (!ok) {
            mg::Json d = reason("reuse key differs: " + k);
            d["field"] = mg::Json(k);
            return {false, d};
        }
        matched[k] = g;
    }
    mg::Json d = mg::Json::object();
    d["matched"] = matched;
    d["manifest_sha256"] = mg::Json(fileSha256(folder / "manifest.json").value_or(""));
    return {true, d};
}

}  // namespace mgevidence
