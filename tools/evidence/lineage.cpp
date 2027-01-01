// See lineage.h. Messages, the order of checks and the record bytes follow evidence.py (MG-796). Where evidence.py
// iterates a dict in insertion order (the generated-by map, the executables of a run, the expected values of a run's
// inputs), the same order is kept here; records are read in their written (sorted-key) order. A defect evidence.py
// does not catch (a Python exception outside its handlers) is an internal error (exit 1) here.
#include "lineage.h"

#include "bundle.h"
#include "canonjson.h"
#include "cli.h"
#include "experiments.h"
#include "pyfmt.h"

#include <algorithm>
#include <map>
#include <optional>
#include <set>
#include <utility>
#include <vector>

namespace mgevidence {

namespace {

using mg::Json;
using Entries = std::map<std::string, std::string>;

[[maybe_unused]] const Json kNull;

[[noreturn]] void internal(const std::string& what) { throw EvidenceError(kExitInternal, "evidence.internal.lineage", what); }

// A Python dict keyed by JSON values: insertion order of first keys, last value wins.
struct ODict {
    std::vector<std::pair<Json, Json>> items;
    static std::string key(const Json& k) { return dumps(k, Form::Compact); }
    Json* find(const Json& k) {
        const std::string want = key(k);
        for (auto& [kk, v] : items)
            if (key(kk) == want) return &v;
        return nullptr;
    }
    void set(const Json& k, const Json& v) {
        if (Json* p = find(k)) *p = v;
        else items.emplace_back(k, v);
    }
};

const Json& orEmpty(const Json& v, const Json& empty) { return pyTruthy(v) ? v : empty; }

std::optional<Json> bundleJson(const Entries& e, const std::string& rel, bool raw) {
    const std::string* data = nullptr;
    if (raw) {
        auto it = e.find("environment/raw/" + rel);
        if (it != e.end()) data = &it->second;
    }
    if (!data) {
        auto it = e.find("content/" + rel);
        if (it != e.end()) data = &it->second;
    }
    if (!data) return std::nullopt;
    auto v = loadsBytes(*data);
    if (!v) internal("JSONDecodeError in " + rel);
    return v;
}

struct Facts {
    std::string manifestSha;
    Json entry, entrySha, fixtureManifestSha, fixtureSetSha, seeds;
    std::vector<std::pair<std::string, std::vector<std::pair<std::string, Json>>>> exes;  // "cfg/prog" -> attrs
    Json commands;
};

// run_facts: the facts of one entry folder, or the missing bundle path.
std::pair<std::optional<Facts>, std::string> runFacts(const Entries& e, const std::string& folder) {
    for (const std::string& rel : {folder + "/result.json", folder + "/manifest.json"})
        if (!e.count("content/" + rel)) return {std::nullopt, rel};
    try {
        const Json man = *bundleJson(e, folder + "/manifest.json", false);
        const Json raw = *bundleJson(e, folder + "/manifest.json", true);
        Facts x;
        const Json emptyObj = Json::object();
        const Json& src = pyTruthy(raw) ? raw : man;
        const Json& cfgs = orEmpty(pyGet(src, "configurations"), emptyObj);
        if (!cfgs.isObject()) raise("AttributeError", "'" + pyTypeName(cfgs) + "' object has no attribute 'items'");
        for (const auto& [cfg, c] : cfgs.asObject()) {
            const Json& clis = orEmpty(pyGet(c, "clis"), emptyObj);
            if (!clis.isObject()) raise("AttributeError", "'" + pyTypeName(clis) + "' object has no attribute 'items'");
            for (const auto& [prog, info] : clis.asObject()) {
                const Json& vj = pyGet(info, "version_json");
                x.exes.push_back({cfg + "/" + prog,
                                  {{"binary_sha256_informational", pyGet(info, "binary_sha256_informational")},
                                   {"r6:version_json", pyTruthy(vj) ? vj : emptyObj}}});
            }
        }
        std::string att;
        for (const std::string& k : {"environment/raw/" + folder + "/attempts.jsonl", "content/" + folder + "/attempts.jsonl"}) {
            auto it = e.find(k);
            if (it != e.end() && !it->second.empty()) {
                att = it->second;
                break;
            }
        }
        if (!validUtf8(att)) internal("UnicodeDecodeError in " + folder + "/attempts.jsonl");
        x.commands = Json::array();
        for (const auto& ln : pySplitlines(att)) {
            if (pyStrip(ln).empty()) continue;
            const auto a = parseJson(ln);
            if (!a) internal("JSONDecodeError in " + folder + "/attempts.jsonl");
            if (!pyEqual(pyGet(*a, "kind"), Json("call"))) continue;
            Json cmd = Json::array();
            cmd.push(pyGet(*a, "program"));
            if (a->contains("args"))
                for (const auto& v : pyIter((*a)["args"])) cmd.push(v);
            x.commands.push(cmd);
        }
        x.manifestSha = sha256(e.at("content/" + folder + "/manifest.json"));
        const Json& ent = pyGet(man, "entry");
        x.entry = pyTruthy(ent) ? ent : Json(replaceAll(folder, "E-", "E"));
        x.entrySha = pyGet(man, "entry_sha256");
        x.fixtureManifestSha = pyGet(man, "fixture_manifest_sha256");
        x.fixtureSetSha = pyGet(man, "fixture_set_sha256");
        x.seeds = pyGet(man, "seeds");
        return {x, ""};
    } catch (const PyError& err) {
        internal(err.type + ": " + err.text);
    }
}

std::string firstFolder(const std::string& path) { return path.substr(0, path.find('/')); }

struct Item {
    std::string kind;
    Json id;
    std::vector<Json> results;
    Json field;
};

Json lineageRecord(const Item& item, const std::map<std::string, Facts>& facts, const Entries& entries) {
    const std::string id = item.id.asString();
    const std::string tid = "r6:" + item.kind + "/" + id, rid = "r6:render/" + id;
    Json doc = Json::object();
    Json prefix = Json::object();
    prefix["r6"] = Json("urn:midigenesis:r6:");
    prefix["prov"] = Json("http://www.w3.org/ns/prov#");
    doc["prefix"] = prefix;
    for (const char* s : {"entity", "activity", "used", "wasGeneratedBy", "wasDerivedFrom"}) doc[s] = Json::object();
    Json rec = Json::object();
    rec["id"] = item.id;
    rec["kind"] = Json(item.kind);
    rec["schema"] = Json(kLineageSchema);
    doc["bundle"] = Json::object();
    doc["bundle"]["r6:record"] = rec;
    int ng = 0, nu = 0, nd = 0;
    auto rel = [&](const char* section, char key, const std::string& a, const std::string& b) {
        int& n = key == 'g' ? ng : key == 'u' ? nu : nd;
        ++n;
        const char* n0 = key == 'g' ? "prov:entity" : key == 'u' ? "prov:activity" : "prov:generatedEntity";
        const char* n1 = key == 'g' ? "prov:activity" : key == 'u' ? "prov:entity" : "prov:usedEntity";
        Json r = Json::object();
        r[n0] = Json(a);
        r[n1] = Json(b);
        doc[section][std::string("_:") + key + std::to_string(n)] = r;
    };
    Json te = Json::object();
    te["prov:type"] = Json(item.kind == "table" ? "r6:Table" : "r6:Number");
    if (pyTruthy(item.field)) te["r6:field"] = item.field;
    doc["entity"][tid] = te;
    doc["activity"][rid] = Json::object();
    doc["activity"][rid]["prov:type"] = Json("r6:Render");
    rel("wasGeneratedBy", 'g', tid, rid);
    std::set<std::string> runs;  // MG-5004: a run is recorded once, also when several of its files are named
    for (const auto& pj : item.results) {
        const std::string path = pj.asString();
        const std::string folder = firstFolder(path);
        const Facts& x = facts.at(folder);
        const std::string res = "r6:result/" + (path == folder + "/result.json" ? folder : path), man = "r6:manifest/" + folder, run = "r6:run/" + folder;
        const std::string ent = "r6:entry/" + pyStr(x.entry), fix = "r6:fixture/" + folder, seeds = "r6:seeds/" + folder;
        Json o = Json::object();
        o["prov:type"] = Json("r6:Result");
        o["r6:path"] = Json(path);
        o["r6:sha256"] = Json(sha256(entries.at("content/" + path)));  // MG-5004: the named file, not always result.json
        doc["entity"][res] = o;
        o = Json::object();
        o["prov:type"] = Json("r6:RunManifest");
        o["r6:path"] = Json(folder + "/manifest.json");
        o["r6:sha256"] = Json(x.manifestSha);
        doc["entity"][man] = o;
        o = Json::object();
        o["prov:type"] = Json("r6:Entry");
        o["r6:entry_sha256"] = x.entrySha;
        doc["entity"][ent] = o;
        o = Json::object();
        o["prov:type"] = Json("r6:FixtureSet");
        o["r6:manifest_sha256"] = x.fixtureManifestSha;
        o["r6:set_sha256"] = x.fixtureSetSha;
        doc["entity"][fix] = o;
        o = Json::object();
        o["prov:type"] = Json("r6:Seeds");
        o["r6:values"] = x.seeds;
        doc["entity"][seeds] = o;
        o = Json::object();
        o["prov:type"] = Json("r6:Run");
        o["r6:commands"] = x.commands;
        doc["activity"][run] = o;
        rel("used", 'u', rid, res);
        rel("wasDerivedFrom", 'd', tid, res);
        rel("wasGeneratedBy", 'g', res, run);
        if (runs.count(folder)) {
            rel("wasDerivedFrom", 'd', res, ent);
            continue;
        }
        runs.insert(folder);
        rel("wasGeneratedBy", 'g', man, run);
        rel("wasDerivedFrom", 'd', res, ent);
        for (const auto* e : {&ent, &fix, &seeds}) rel("used", 'u', run, *e);
        for (const auto& [key, attrs] : x.exes) {
            const std::string exe = "r6:exe/" + key;
            Json a = Json::object();
            for (const auto& [k, v] : attrs) a[k] = v;
            a["prov:type"] = Json("r6:Executable");
            doc["entity"][exe] = a;
            rel("used", 'u', run, exe);
        }
    }
    return doc;
}

[[noreturn]] void refuse(int code, const std::string& msg) {
    throw EvidenceError(code, code == kExitIo ? "evidence.io.tables" : "evidence.validation.tables", msg);
}

// `x in container` for the number-field check.
bool contains(const Json& container, const Json& x) {
    if (container.isObject()) return x.isString() && container.contains(x.asString());
    if (container.isArray()) {
        for (const auto& v : container.asArray())
            if (pyEqual(v, x)) return true;
        return false;
    }
    if (container.isString()) {
        if (!x.isString()) internal("TypeError: 'in <string>' requires string as left operand");
        return container.asString().find(x.asString()) != std::string::npos;
    }
    internal("TypeError: argument of type '" + pyTypeName(container) + "' is not iterable");
}

std::vector<Item> tableItems(const fs::path& path, const Entries& entries) {
    const std::string name = pathToUtf8(path.filename());
    std::error_code ec;
    if (!fs::is_regular_file(path, ec))
        refuse(kExitIo, "table list " + name + ": [Errno 2] No such file or directory: " + pyReprStr(pathToUtf8(path)));
    const auto bytes = readBytes(path);
    if (!bytes) refuse(kExitIo, "table list " + name + ": cannot read it");
    if (!validUtf8(*bytes)) refuse(kExitValidation, "table list " + name + ": 'utf-8' codec can't decode the file");
    std::string why;
    const auto lst = parseJson(replaceAll(replaceAll(*bytes, "\r\n", "\n"), "\r", "\n"), &why);
    if (!lst) refuse(kExitValidation, "table list " + name + ": " + why);
    if (!lst->isObject() || !pyEqual((*lst)["schema"], Json(kTableListSchema)))
        refuse(kExitValidation, "table list " + name + ": schema is not " + kTableListSchema);
    std::vector<Item> items;
    try {
        const Json emptyList = Json::array();
        for (const auto& t : pyIter(lst->contains("tables") ? (*lst)["tables"] : emptyList)) {
            Item i;
            i.kind = "table";
            i.id = pyGet(t, "id");
            const Json& r = pyGet(t, "results");
            if (pyTruthy(r)) i.results = pyIter(r);
            items.push_back(i);
        }
        for (const auto& x : pyIter(lst->contains("numbers") ? (*lst)["numbers"] : emptyList)) {
            Item i;
            i.kind = "number";
            i.id = pyGet(x, "id");
            i.results = {pyGet(x, "result")};
            i.field = pyGet(x, "field");
            items.push_back(i);
        }
    } catch (const PyError& e) {
        internal(e.type + ": " + e.text);
    }
    for (const auto& i : items) {
        std::size_t same = 0;
        for (const auto& o : items) same += pyEqual(o.id, i.id) ? 1 : 0;
        if (!i.id.isString() || i.id.asString().empty() || same > 1 || i.results.empty())
            refuse(kExitValidation, "table list: id " + pyReprAll(i.id) + " missing, repeated or without result files");
        const std::string id = i.id.asString();
        for (const auto& r : i.results)
            if (!r.isString() || !entries.count("content/" + r.asString()))
                refuse(kExitValidation, id + ": result file " + pyStr(r) + " not in the bundle");
        if (i.kind == "number") {
            const auto doc = loadsBytes(entries.at("content/" + i.results[0].asString()));
            if (!doc) internal("JSONDecodeError in " + i.results[0].asString());
            const Json container = pyTruthy(*doc) ? *doc : Json::object();
            if (container.isObject() && (i.field.isArray() || i.field.isObject()))
                internal("TypeError: unhashable type: '" + pyTypeName(i.field) + "'");
            if (!contains(container, i.field))
                refuse(kExitValidation, id + ": field " + pyStr(i.field) + " not in " + i.results[0].asString());
        }
    }
    return items;
}

}  // namespace

std::string recordName(const std::string& id) { return replaceAll(id, "/", "__") + ".prov.json"; }

Json lineageWrite(const fs::path& bundleZip, const fs::path& tables, const fs::path& out) {
    const Entries entries = openBundle(bundleZip);
    const auto items = tableItems(tables, entries);
    std::map<std::string, Facts> facts;
    for (const auto& i : items)
        for (const auto& r : i.results) {
            const std::string folder = firstFolder(r.asString());
            if (facts.count(folder)) continue;
            auto [f, missing] = runFacts(entries, folder);
            if (!f)
                throw EvidenceError(kExitValidation, "evidence.validation.lineage",
                                    i.id.asString() + ": " + missing + " not in the bundle");
            facts.emplace(folder, std::move(*f));
        }
    std::map<std::string, Json> docs;
    for (const auto& i : items) docs[recordName(i.id.asString())] = lineageRecord(i, facts, entries);
    std::error_code ec;
    fs::create_directories(out, ec);
    for (const auto& [name, doc] : docs)
        if (!atomicWrite(out / pathFromUtf8(name), dumps(doc, Form::PrettyUnicode) + "\n"))
            throw EvidenceError(kExitIo, "evidence.io.write", "cannot write lineage record " + name);
    Json r = Json::object();
    r["schema"] = Json("midigenesis.r6.lineage_write.v1");
    r["outcome"] = Json("written");
    r["records"] = Json(static_cast<std::int64_t>(docs.size()));
    return r;
}

namespace {

const Json& dictOr(const Json& doc, const char* key, const Json& empty) {
    const Json& v = pyGet(doc, key);
    return pyTruthy(v) ? v : empty;
}

const Json& getOr(const Json& d, const Json& key, const Json& def) {
    if (d.isObject() && key.isString() && d.contains(key.asString())) return d[key.asString()];
    return def;
}

bool inDict(const Json& d, const Json& key) {
    hashable(key);
    return d.isObject() && key.isString() && d.contains(key.asString());
}

std::vector<std::string> provStructure(const Json& doc) {
    static const std::set<std::string> sections = {"prefix", "entity", "activity", "agent", "used", "wasGeneratedBy",
                                                   "wasDerivedFrom", "wasAssociatedWith", "wasAttributedTo",
                                                   "wasInformedBy", "bundle"};
    std::vector<std::string> bad;
    for (const auto& kv : doc.asObject())
        if (!sections.count(kv.first)) bad.push_back("unknown section " + kv.first);
    const Json empty = Json::object();
    const Json& ents = dictOr(doc, "entity", empty);
    const Json& acts = dictOr(doc, "activity", empty);
    const std::pair<const char*, std::pair<const char*, const char*>> endpoints[] = {
        {"used", {"prov:activity", "prov:entity"}},
        {"wasGeneratedBy", {"prov:entity", "prov:activity"}},
        {"wasDerivedFrom", {"prov:generatedEntity", "prov:usedEntity"}}};
    for (const auto& [rel, keys] : endpoints) {
        const Json& sec = dictOr(doc, rel, empty);
        if (!sec.isObject()) internal(std::string("AttributeError: '") + pyTypeName(sec) + "' object has no attribute 'items'");
        for (const auto& [rid, r] : sec.asObject())
            for (const char* key : {keys.first, keys.second}) {
                const Json ref = r.isObject() ? r[key] : Json();
                if (!inDict(std::string(key) == "prov:activity" ? acts : ents, ref))
                    bad.push_back(std::string(rel) + " " + rid + ": " + key + " " + pyStr(ref) + " not defined");
            }
    }
    return bad;
}

struct Chain {
    std::vector<Json> ids;
    std::optional<std::string> missing;
};

const Json& typeOf(const Json& ents, const Json& id) {
    static const Json empty = Json::object();
    return pyGet(getOr(ents, id, empty), "prov:type");
}

Chain lineageChain(const Json& doc) {
    const Json empty = Json::object();
    const Json& ents = dictOr(doc, "entity", empty);
    const Json& acts = dictOr(doc, "activity", empty);
    ODict gen;
    for (const auto& kv : dictOr(doc, "wasGeneratedBy", empty).asObject())
        gen.set(pyGet(kv.second, "prov:entity"), pyGet(kv.second, "prov:activity"));
    ODict used;
    for (const auto& kv : dictOr(doc, "used", empty).asObject()) {
        const Json act = pyGet(kv.second, "prov:activity");
        Json* list = used.find(act);
        if (!list) {
            used.set(act, Json::array());
            list = used.find(act);
        }
        list->push(pyGet(kv.second, "prov:entity"));
    }
    auto usedOf = [&](const Json& act) {
        Json* l = used.find(act);
        return l ? l->asArray() : std::vector<Json>{};
    };
    auto sortedStrings = [](std::vector<Json> v) {
        std::sort(v.begin(), v.end(), [](const Json& a, const Json& b) {
            if (!a.isString() || !b.isString()) internal("TypeError: '<' not supported between these entity ids");
            return a.asString() < b.asString();
        });
        return v;
    };
    std::vector<std::string> tables;
    for (const auto& [i, a] : ents.asObject()) {
        const Json& t = pyGet(a, "prov:type");
        if (t.isString() && (t.asString() == "r6:Table" || t.asString() == "r6:Number")) tables.push_back(i);
    }
    Chain c;
    if (tables.size() != 1) {
        c.missing = "no single table or number entity";
        return c;
    }
    const Json tid(tables[0]);
    c.ids.push_back(tid);
    const Json* renderP = gen.find(tid);
    const Json render = renderP ? *renderP : Json();
    if (!inDict(acts, render)) {
        c.missing = "table not generated by a render activity";
        return c;
    }
    c.ids.push_back(render);
    std::vector<Json> results;
    for (const auto& e : usedOf(render))
        if (pyEqual(typeOf(ents, e), Json("r6:Result"))) results.push_back(e);
    results = sortedStrings(results);
    if (results.empty()) {
        c.missing = "render used no result file";
        return c;
    }
    for (const auto& res : results) {
        c.ids.push_back(res);
        const Json* runP = gen.find(res);
        const Json run = runP ? *runP : Json();
        if (!pyEqual(typeOf(acts, run), Json("r6:Run"))) {
            c.missing = pyStr(res) + " not generated by a run";
            return c;
        }
        c.ids.push_back(run);
        const auto inputs = sortedStrings(usedOf(run));
        std::vector<Json> types;
        for (const auto& e : inputs) types.push_back(typeOf(ents, e));
        for (const char* need : {"r6:Entry", "r6:FixtureSet", "r6:Executable", "r6:Seeds"}) {
            bool found = false;
            for (const auto& t : types) found = found || pyEqual(t, Json(need));
            if (!found) {
                c.missing = pyStr(run) + " used no " + std::string(need + 3);
                return c;
            }
        }
        if (!pyTruthy(pyGet(acts[run.asString()], "r6:commands"))) {
            c.missing = pyStr(run) + " has no command lines";
            return c;
        }
        c.ids.insert(c.ids.end(), inputs.begin(), inputs.end());
        std::optional<Json> man;
        for (const auto& [e, a] : gen.items)
            if (pyEqual(a, run) && pyEqual(typeOf(ents, e), Json("r6:RunManifest"))) {
                man = e;
                break;
            }
        if (!man) {
            c.missing = pyStr(run) + " generated no run manifest";
            return c;
        }
        c.ids.push_back(*man);
    }
    return c;
}

std::optional<std::string> lineageHashes(const Json& doc, const Entries& entries) {
    const Json empty = Json::object();
    const Json& ents = dictOr(doc, "entity", empty);
    const Json& acts = dictOr(doc, "activity", empty);
    for (const auto& [eid, a] : ents.asObject()) {
        const Json& t = pyGet(a, "prov:type");
        if (!(pyEqual(t, Json("r6:Result")) || pyEqual(t, Json("r6:RunManifest")))) continue;
        const auto it = entries.find("content/" + pyStr(pyGet(a, "r6:path")));
        if (it == entries.end()) return "missing " + pyStr(pyGet(a, "r6:path"));
        if (!pyEqual(Json(sha256(it->second)), pyGet(a, "r6:sha256"))) return "hash: " + eid + " r6:sha256";
    }
    std::map<std::string, Facts> cache;
    for (const auto& [run, ra] : acts.asObject()) {
        if (!pyEqual(pyGet(ra, "prov:type"), Json("r6:Run"))) continue;
        const std::string folder = run.substr(run.rfind('/') == std::string::npos ? 0 : run.rfind('/') + 1);
        if (!cache.count(folder)) {
            auto [f, missing] = runFacts(entries, folder);
            if (!f) return "missing " + missing;
            cache.emplace(folder, std::move(*f));
        }
        const Facts& x = cache.at(folder);
        std::vector<std::pair<std::string, std::vector<std::pair<std::string, Json>>>> want = {
            {"r6:entry/" + pyStr(x.entry), {{"r6:entry_sha256", x.entrySha}}},
            {"r6:fixture/" + folder, {{"r6:manifest_sha256", x.fixtureManifestSha}, {"r6:set_sha256", x.fixtureSetSha}}},
            {"r6:seeds/" + folder, {{"r6:values", x.seeds}}}};
        for (const auto& [k, v] : x.exes) {
            bool replaced = false;
            for (auto& w : want)
                if (w.first == "r6:exe/" + k) {
                    w.second = v;
                    replaced = true;
                }
            if (!replaced) want.emplace_back("r6:exe/" + k, v);
        }
        std::set<std::string> usedSet;
        for (const auto& kv : dictOr(doc, "used", empty).asObject())
            if (pyEqual(pyGet(kv.second, "prov:activity"), Json(run))) {
                const Json& e = pyGet(kv.second, "prov:entity");
                if (!e.isString()) internal("TypeError: '<' not supported between the used entity ids");
                usedSet.insert(e.asString());
            }
        for (const auto& eid : usedSet) {
            const Json& a = getOr(ents, Json(eid), empty);
            const Json& t = pyGet(a, "prov:type");
            if (!(t.isString() && (t.asString() == "r6:Entry" || t.asString() == "r6:FixtureSet" ||
                                   t.asString() == "r6:Seeds" || t.asString() == "r6:Executable")))
                continue;
            const auto w = std::find_if(want.begin(), want.end(), [&](const auto& p) { return p.first == eid; });
            if (w == want.end()) return "missing " + eid + " in the bundle";
            for (const auto& [k, v] : w->second)
                if (!pyEqual(pyGet(a, k.c_str()), v)) return "hash: " + eid + " " + k;
        }
        if (!pyEqual(pyGet(ra, "r6:commands"), x.commands)) return "hash: " + run + " r6:commands";
    }
    return std::nullopt;
}

std::string nameKey(const std::string& n) {
#if defined(_WIN32)
    return asciiLower(n);
#else
    return n;
#endif
}

}  // namespace

Json lineageCheck(const fs::path& bundleZip, const fs::path& folder) {
    const Entries entries = openBundle(bundleZip);
    std::error_code ec;
    if (!fs::is_directory(folder, ec))
        throw EvidenceError(kExitIo, "evidence.io.lineage", "lineage folder " + pathToUtf8(folder.filename()) + " missing");
    std::vector<std::pair<std::string, std::string>> files;
    for (const auto& f : listFolder(folder)) {  // MG-4089: a part of the records gives no outcome
        const std::string name = pathToUtf8(f.path.filename());
        if (endsWith(name, ".prov.json")) files.emplace_back(nameKey(name), name);
    }
    std::sort(files.begin(), files.end());
    std::vector<std::pair<Json, std::string>> broken;  // id, reason
    for (const auto& [key, name] : files) {
        (void)key;
        const auto bytes = readBytes(folder / pathFromUtf8(name)).value_or("");
        std::string why;
        std::optional<Json> doc;
        if (validUtf8(bytes)) doc = parseJson(replaceAll(replaceAll(bytes, "\r\n", "\n"), "\r", "\n"), &why);
        else why = "'utf-8' codec can't decode the file";
        if (!doc) {
            broken.emplace_back(Json(name), "structure: not JSON (" + why + ")");
            continue;
        }
        try {
            const Json empty = Json::object();
            const Json& b = dictOr(*doc, "bundle", empty);
            const Json& rec = dictOr(b, "r6:record", empty);
            const Json& idv = pyGet(rec, "id");
            const Json rid = pyTruthy(idv) ? idv : Json(name);
            const auto bad = provStructure(*doc);
            if (!bad.empty()) {
                broken.emplace_back(rid, "structure: " + bad[0]);
                continue;
            }
            const Chain c = lineageChain(*doc);
            if (c.missing) {
                broken.emplace_back(rid, "incomplete: " + *c.missing);
                continue;
            }
            if (auto diff = lineageHashes(*doc, entries)) broken.emplace_back(rid, *diff);
        } catch (const PyError& e) {
            internal(e.type + ": " + e.text);
        }
    }
    std::stable_sort(broken.begin(), broken.end(), [](const auto& a, const auto& b) {
        if (!a.first.isString() || !b.first.isString()) internal("TypeError: '<' not supported between record ids");
        return a.first.asString() < b.first.asString();
    });
    Json list = Json::array();
    for (const auto& [id, reason] : broken) {
        Json o = Json::object();
        o["id"] = id;
        o["reason"] = Json(reason);
        list.push(o);
    }
    Json r = Json::object();
    r["schema"] = Json(kLineageCheckSchema);
    r["outcome"] = Json(!broken.empty() || files.empty() ? "lineage_broken" : "lineage_ok");
    r["records"] = Json(static_cast<std::int64_t>(files.size()));
    r["broken"] = list;
    return r;
}

Json lineageQuery(const fs::path& folder, const std::string& id) {
    const fs::path p = folder / pathFromUtf8(recordName(id));
    std::error_code ec;
    if (!fs::is_regular_file(p, ec)) throw EvidenceError(kExitIo, "evidence.io.lineage", "no lineage record for " + id);
    const auto doc = parseJson(readBytes(p).value_or(""));
    if (!doc) internal("JSONDecodeError in " + recordName(id));
    try {
        const Chain c = lineageChain(*doc);
        const Json empty = Json::object();
        Json pool = Json::object();
        for (const char* s : {"entity", "activity"})
            for (const auto& [k, v] : dictOr(*doc, s, empty).asObject()) pool[k] = v;
        Json chain = Json::array();
        for (const auto& i : c.ids) {
            const Json& base = getOr(pool, i, empty);
            if (!base.isObject()) internal("TypeError: chain member is not an object");
            Json o = base;
            o["id"] = i;
            chain.push(o);
        }
        Json r = Json::object();
        r["id"] = Json(id);
        r["complete"] = Json(!c.missing.has_value());
        r["missing"] = c.missing ? Json(*c.missing) : Json();
        r["chain"] = chain;
        return r;
    } catch (const PyError& e) {
        internal(e.type + ": " + e.text);
    }
}

}  // namespace mgevidence
