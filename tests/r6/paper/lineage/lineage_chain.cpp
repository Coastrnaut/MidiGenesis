// MG-973 (Round 7 HB): governance.r6_lineage_chain, converted from tests/r6/paper/lineage/test_lineage_chain.py
// (MG-796): `lineage write` gives every table and inline number of the synthetic table list a complete chain (render,
// result files, runner activity, entry, fixture set, both executables with binary hash and version fields, seeds,
// studio CLI command lines) with the fixture's hashes; `lineage query` prints it; two writes are byte-identical and
// equal golden-lineage.json (HA canonical JSON comparison); an unknown result file or number field exits 5 and writes
// nothing. `mg_evidence lineage|bundle` run as subprocesses. Assertion ids:
// specs/973-mg-973-convert-paper-claims-lineage/evidence/map-test_lineage_chain.md.
#include "hb_claims_root.h"
#include "lineage_common.h"
#include "mg_temp_dir.h"
#include "mg_test_main.h"
#include "report.h"

#include <algorithm>
#include <functional>

namespace {

namespace fs = std::filesystem;
using mgh::JsonValue;

const std::vector<std::pair<std::string, std::vector<std::string>>>& want() {
    static const std::vector<std::pair<std::string, std::vector<std::string>>> w = {
        {"T1.prov.json", {"E-81"}}, {"T2.prov.json", {"E-81", "E-82"}}, {"E-82__primary.prov.json", {"E-82"}}};
    return w;
}

std::map<std::string, const JsonValue*> byType(const JsonValue& doc, const std::string& t) {
    std::map<std::string, const JsonValue*> out;
    if (const auto* ents = doc.find("entity"))
        for (const auto& [i, a] : ents->members)
            if (hb::text(a.find("prov:type")) == t) out[i] = &a;
    return out;
}

std::string str(const JsonValue* v) { return v && v->kind == JsonValue::Kind::String ? v->text : std::string(); }
std::string afterSlash(const std::string& s) { return s.substr(s.rfind('/') == std::string::npos ? 0 : s.rfind('/') + 1); }

// The chain from the table to every input, checked by hand (independent of `check`).
void walk(mgh::Report& rep, const std::string& name, const JsonValue& doc, const std::vector<std::string>& entries) {
    auto tables = byType(doc, "r6:Table");
    if (tables.empty()) tables = byType(doc, "r6:Number");
    if (!rep.check(tables.size() == 1, "LCH-001", name + ": " + std::to_string(tables.size()) + " table entities")) return;
    const std::string tid = tables.begin()->first;
    std::map<std::string, std::string> gen;
    if (const auto* g = doc.find("wasGeneratedBy"))
        for (const auto& kv : g->members) gen[str(kv.second.find("prov:entity"))] = str(kv.second.find("prov:activity"));
    std::map<std::string, std::vector<std::string>> used;
    if (const auto* u = doc.find("used"))
        for (const auto& kv : u->members) used[str(kv.second.find("prov:activity"))].push_back(str(kv.second.find("prov:entity")));
    const std::string render = gen.count(tid) ? gen[tid] : "";
    std::vector<std::string> results = used.count(render) ? used[render] : std::vector<std::string>{};
    std::sort(results.begin(), results.end());
    std::vector<std::string> tails;
    for (const auto& r : results) tails.push_back(afterSlash(r));
    std::string shown;
    for (const auto& r : results) shown += r + " ";
    rep.check(tails == entries, "LCH-002", name + ": render used " + shown);
    const JsonValue empty = hb::jobject();
    const auto* ents = doc.find("entity");
    auto entity = [&](const std::string& id) -> const JsonValue& {
        if (ents) {
            const auto it = ents->members.find(id);
            if (it != ents->members.end()) return it->second;
        }
        return empty;
    };
    for (const auto& res : results) {
        const std::string e = afterSlash(res);
        std::string n = e;
        const auto dash = n.find("E-");
        if (dash != std::string::npos) n.replace(dash, 2, "E");
        const std::string runid = gen.count(res) ? gen[res] : "";
        std::map<std::string, const JsonValue*> inputs;
        std::vector<const JsonValue*> exes;
        for (const auto& x : used.count(runid) ? used[runid] : std::vector<std::string>{}) {
            const JsonValue& a = entity(x);
            const std::string t = hb::text(a.find("prov:type"));
            inputs[t] = &a;
            if (t == "r6:Executable") exes.push_back(&a);
        }
        auto in = [&](const std::string& t, const std::string& k) {
            return inputs.count(t) ? str(inputs[t]->find(k)) : std::string();
        };
        rep.check(in("r6:Entry", "r6:entry_sha256") == lin::h(n + "-entry"), "LCH-003", name + ": " + e + " entry hash missing or wrong");
        rep.check(in("r6:FixtureSet", "r6:manifest_sha256") == lin::h("fixture-manifest") &&
                      in("r6:FixtureSet", "r6:set_sha256") == lin::h("fixture-set"),
                  "LCH-004", name + ": " + e + " fixture hashes missing or wrong");
        const auto* seeds = inputs.count("r6:Seeds") ? inputs["r6:Seeds"]->find("r6:values") : nullptr;
        rep.check(hb::claims::same(seeds, "[20261203, 20261204]"), "LCH-005", name + ": " + e + " seeds missing");
        std::vector<std::pair<std::string, std::string>> got, wantExe;
        for (const auto* x : exes) {
            const auto* vj = x->find("r6:version_json");
            got.emplace_back(str(x->find("binary_sha256_informational")), vj ? str(vj->find("buildType")) : std::string());
        }
        for (const char* p : {"midigenesis", "midigenesis_studio_core"}) wantExe.emplace_back(lin::h(std::string(p) + "-bin"), "Release");
        std::sort(got.begin(), got.end());
        std::sort(wantExe.begin(), wantExe.end());
        rep.check(got == wantExe, "LCH-006", name + ": " + e + " executables differ");
        bool cmd = false;
        const JsonValue* cmds = nullptr;
        if (const auto* acts = doc.find("activity")) {
            const auto it = acts->members.find(runid);
            if (it != acts->members.end()) cmds = it->second.find("r6:commands");
        }
        if (cmds)
            for (const auto& c : cmds->items)
                cmd = cmd || hb::claims::same(&c, R"(["midigenesis_studio_core", "info", "--input", "song.json", "--clock", "2026-01-01T00:00:00Z"])");
        rep.check(cmd, "LCH-007", name + ": " + e + " command lines " + hb::text(cmds));
        rep.check(!str(entity(res).find("r6:sha256")).empty(), "LCH-008", name + ": " + e + " result has no sha256");
    }
}

bool emptyOrAbsent(const fs::path& out) {
    std::error_code ec;
    if (!fs::exists(out, ec)) return true;
    return fs::is_empty(out, ec);
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_lineage_chain, int argc, char** argv) {
    mgh::Report rep("r6_lineage_chain");
    const hb::Bins bins = hb::parseBins(argc, argv);
    mgtest::ScopedTempDir dir("mg796c-");
    const fs::path tmp = dir.path();
    std::string err = !bins.error.empty() ? bins.error : !dir.ok() ? std::string("no scratch folder") : std::string();
    if (err.empty()) err = lin::makeRun(bins, tmp);
    if (!rep.check(err.empty(), "LCH-000", "usage, scratch folder or bundled fixture run: " + err)) return rep.finish();
    const fs::path d = tmp / "run";
    const fs::path tables = lin::tablesList(bins);
    auto r = lin::run(bins, {"lineage", "write", (d / "bundle.zip").string(), "--tables", tables.string()});
    rep.check(r.code() == 0 && r.str("outcome") == "written" && hb::text(r.doc.find("records")) == "3", "LCH-009",
              "write: " + r.brief());
    const auto recs = lin::records(d / "lineage");
    std::vector<std::string> names, wantNames;
    for (const auto& kv : recs) names.push_back(kv.first);
    for (const auto& w : want()) wantNames.push_back(w.first);
    std::sort(wantNames.begin(), wantNames.end());
    rep.check(names == wantNames, "LCH-010", "records differ from the three expected names");
    for (const auto& [name, entries] : want())
        if (recs.count(name)) walk(rep, name, recs.at(name), entries);
    std::string raw;
    for (const auto& kv : lin::recordBytes(d / "lineage")) raw += kv.second;
    rep.check(raw.find("C:/") == std::string::npos && raw.find("C:\\") == std::string::npos &&
                  raw.find("2026-12-05T") == std::string::npos,
              "LCH-011", "a record holds an absolute path or a run timestamp");
    const auto q = lin::run(bins, {"lineage", "query", "T2", "--lineage", (d / "lineage").string()});
    std::vector<std::string> chain;
    if (const auto* c = q.doc.find("chain"))
        for (const auto& x : c->items) chain.push_back(hb::text(x.find("id")));
    auto has = [&](const std::string& s) { return std::find(chain.begin(), chain.end(), s) != chain.end(); };
    rep.check(q.code() == 0 && chain.size() >= 2 && chain[0] == "r6:table/T2" && chain[1] == "r6:render/T2" &&
                  has("r6:run/E-82") && has("r6:entry/E82"),
              "LCH-012", "query T2: " + q.brief());
    rep.check(lin::run(bins, {"lineage", "query", "T9", "--lineage", (d / "lineage").string()}).code() == 3, "LCH-013",
              "query of an unknown id is not exit 3");
    const auto r2 = lin::run(bins, {"lineage", "write", (d / "bundle.zip").string(), "--tables", tables.string(), "--out",
                                    (tmp / "again").string()});
    const auto again = lin::recordBytes(tmp / "again");
    rep.check(r2.code() == 0 && again == lin::recordBytes(d / "lineage") && !again.empty(), "LCH-014",
              "a second write is not byte-identical");
    JsonValue golden, recsDoc = hb::jobject();
    for (const auto& [n, doc] : recs) recsDoc.members[n] = doc;
    golden = lin::readJson(bins.source / "tests/r6/paper/lineage/golden-lineage.json");
    const auto diff = mgh::firstDifference(golden, recsDoc);
    rep.check(hb::claims::same(golden, recsDoc), "LCH-015", "records differ from golden-lineage.json: " + diff.value_or(""));
    const JsonValue lst = lin::readJson(tables);
    const std::vector<std::pair<std::string, std::function<void(JsonValue&)>>> bad = {
        {"unknown result file",
         [](JsonValue& t) { t.members["tables"].items.push_back(mgh::parseJson(R"({"id": "T9", "results": ["E-99/result.json"]})")); }},
        {"unknown number field",
         [](JsonValue& t) {
             t.members["numbers"].items.push_back(
                 mgh::parseJson(R"({"id": "E-81/nope", "result": "E-81/result.json", "field": "nope"})"));
         }},
        {"duplicate id",
         [](JsonValue& t) { t.members["tables"].items.push_back(mgh::parseJson(R"({"id": "T1", "results": ["E-81/result.json"]})")); }}};
    for (const auto& [label, change] : bad) {
        JsonValue t = lst;
        change(t);
        const fs::path p = tmp / "bad-tables.json";
        mgh::writeBytes(p, mgh::canonical(t));
        const fs::path out = tmp / "bad-out";
        mgtest::removeTree(out);
        const auto b = lin::run(bins, {"lineage", "write", (d / "bundle.zip").string(), "--tables", p.string(), "--out", out.string()});
        rep.check(b.code() == 5 && emptyOrAbsent(out), "LCH-016", label + ": " + b.brief());
    }
    rep.check(lin::run(bins, {"lineage", "write", (tmp / "absent.zip").string(), "--tables", tables.string()}).code() == 3,
              "LCH-017", "write with a missing bundle is not exit 3");
    rep.check(lin::run(bins, {"lineage", "write", (d / "bundle.zip").string()}).code() == 2, "LCH-018",
              "write without --tables is not exit 2");
    // lineage_common.validate_prov's sites, applied to every written record as the old helper module offered them.
    std::vector<std::string> sections, types, endpoints;
    for (const auto& [n, doc] : recs)
        for (const auto& b : lin::validateProv(doc)) {
            if (b.rfind("section ", 0) == 0 || b.rfind("unknown section ", 0) == 0) sections.push_back(n + ": " + b);
            else if (b.find(" has no prov:type") != std::string::npos) types.push_back(n + ": " + b);
            else endpoints.push_back(n + ": " + b);
        }
    auto joined = [](const std::vector<std::string>& v) {
        std::string s;
        for (const auto& x : v) s += x + "; ";
        return s;
    };
    rep.check(sections.empty(), "LCH-019", "PROV sections: " + joined(sections));
    rep.check(types.empty(), "LCH-020", "PROV types: " + joined(types));
    rep.check(endpoints.empty(), "LCH-021", "PROV endpoints: " + joined(endpoints));
    return rep.finish();
}
