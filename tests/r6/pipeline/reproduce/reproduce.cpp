// MG-970 (Round 7 HB): governance.r6_reproduce_{rebuilds,planted_difference,timing_tolerated,wrong_build}, converted from
// tests/r6/pipeline/reproduce/test_reproduce.py. `mg_evidence reproduce` (and the setup steps `run-all`, `claims holm|table`,
// `tables render`) run as subprocesses on a planted pipeline root (tests/r6/hb): E81 and E82, the slot binaries under
// bin/release recorded as the planted evidence build, the results of one clean run committed as results of record, a
// planted inventory and table spec, and the claim table and tables rendered from those results, all committed in the
// planted root's own git; never of record. Expected values: hand-written constants only.
// Assertion ids: specs/970-mg-970-convert-bundle-cleanroom-selfcheck/evidence/map-test_reproduce.md.
//   mg_core_tests r6_reproduce <rebuilds|planted_difference|timing_tolerated|wrong_build> --mg-evidence EXE
//                 --midigenesis EXE --studio-core EXE --python EXE --source DIR
#include "files.h"
#include "hb_evidence.h"
#include "hb_pipeline_root.h"
#include "mg_test_main.h"
#include "report.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <functional>
#include <map>
#include <system_error>

namespace {

namespace fs = std::filesystem;
using hb::Bins;
using hb::EvidenceRun;
using hb::PipelineRoot;

const char* const kResults = "docs/lab/engineering/rounds/round6/results";
const char* const kRelease = "docs/lab/engineering/rounds/round6/evidence-release";
const char* const kInventory =
    "# Inventory\n\n### C01 - Planted claim\n\n| Reason | (a) | (b) | (c) | (d) | (e) Type | (f) |\n"
    "|---|---|---|---|---|---|---|\n| R1 | says | does | gap | open | both | - |\n";
const char* const kSpec = R"({
  "schema": "midigenesis.r6.table_spec.v1",
  "id": "results-summary",
  "title": "Planted summary",
  "entries": "all",
  "columns": [
    {
      "heading": "Entry",
      "field": "id"
    },
    {
      "heading": "Outcome",
      "field": "outcome"
    },
    {
      "heading": "n",
      "field": "n"
    },
    {
      "heading": "Estimate",
      "field": "estimate",
      "places": 3
    }
  ],
  "numbers": [
    "estimate"
  ]
})";

mgh::JsonValue readJson(const fs::path& p) {
    try {
        return mgh::parseJson(hb::readText(p));
    } catch (const std::exception&) {
        return mgh::JsonValue();
    }
}

void editJson(const fs::path& p, const std::function<void(mgh::JsonValue&)>& change) {
    auto doc = readJson(p);
    change(doc);
    mgh::writeBytes(p, hb::pyDumps(doc));
}

double num(const mgh::JsonValue* v, double fallback = std::nan("")) {
    if (!v || v->kind != mgh::JsonValue::Kind::Number) return fallback;
    try {
        return std::stod(v->text);
    } catch (const std::exception&) {
        return fallback;
    }
}

std::string pyFloat(double d) {  // Python repr of a float with a short form (the planted estimates are 1.0 and 3.0)
    char buf[40];
    if (d == std::floor(d) && std::fabs(d) < 1e15) std::snprintf(buf, sizeof buf, "%.1f", d);
    else std::snprintf(buf, sizeof buf, "%.17g", d);
    return buf;
}

const mgh::JsonValue* at(const mgh::JsonValue& v, const std::string& a, const std::string& b) {
    const auto* x = v.find(a);
    return x ? x->find(b) : nullptr;
}
std::string show(const mgh::JsonValue* v) { return v ? mgh::canonical(*v) : "None"; }

class Repro {
public:
    Repro(mgh::Report& rep, const Bins& bins) : rep_(rep), bins_(bins), p_(bins, {"E81", "E82"}, {}, options()) {}
    static hb::PlantOptions options() {
        hb::PlantOptions o;
        o.evidenceBuild = true;
        return o;
    }
    PipelineRoot& p() { return p_; }
    fs::path results() const { return p_.root() / kResults; }
    fs::path rel() const { return p_.root() / kRelease; }

    // test_reproduce.committed_root: run once, commit the results and the renders as of record.
    void committed(bool withClaims = true) {
        const fs::path run = p_.tmp() / "clean" / "run";
        const auto r = p_.run({"run-all", "--bin-root", p_.binRoot().string(), "--out", run.string()});
        rep_.check(r.code() == 0 && r.str("outcome") == "complete", "RPR-001", "clean run: " + r.brief());
        std::error_code ec;
        for (auto it = fs::directory_iterator(run, ec); !ec && it != fs::directory_iterator(); it.increment(ec)) {
            const std::string name = it->path().filename().string();
            if (!it->is_directory() || name.rfind("E-", 0) != 0) continue;
            for (const char* f : {"result.json", "manifest.json", "result.md"})
                mgh::writeBytes(results() / name / f, hb::readText(it->path() / f));
        }
        mgh::writeBytes(rel() / "table-specs" / "results-summary.json", kSpec);
        if (withClaims) mgh::writeBytes(p_.root() / "docs/lab/round6/inventory.md", kInventory);
        std::vector<std::vector<std::string>> steps = {{"claims", "holm"}};
        if (withClaims) steps.push_back({"claims", "table"});
        steps.push_back({"tables", "render"});
        std::string bad;
        for (const auto& args : steps) {
            const auto x = p_.run(args);
            if (x.code() != 0) bad += args[0] + " " + args[1] + ": " + x.brief() + "; ";
        }
        rep_.check(bad.empty(), "RPR-002", bad);
        p_.commit();
    }

    EvidenceRun reproduce(std::vector<std::string> args) const {
        args.insert(args.begin(), "reproduce");
        for (const auto& s : {std::string("--python"), bins_.python.string(), std::string("--runner"),
                              (bins_.source / "scripts" / "experiments" / "run_experiment.py").string()})
            args.push_back(s);
        return p_.run(args);
    }
    EvidenceRun reproduceTo(const std::string& out, const fs::path& build = {}) const {
        return reproduce({"--build-dir", (build.empty() ? p_.binRoot() : build).string(), "--out", (p_.tmp() / out).string()});
    }

private:
    mgh::Report& rep_;
    const Bins& bins_;
    PipelineRoot p_;
};

std::map<std::string, std::string> treeHashes(const fs::path& root) {
    std::map<std::string, std::string> m;
    std::error_code ec;
    for (auto it = fs::recursive_directory_iterator(root, ec); !ec && it != fs::recursive_directory_iterator();
         it.increment(ec)) {
        if (!it->is_regular_file(ec)) continue;
        const auto rel = fs::relative(it->path(), root, ec);
        bool skip = false;
        for (const auto& part : rel) skip = skip || part == ".git" || part == "out";
        if (!skip) m[rel.generic_string()] = mgh::sha256File(it->path());
    }
    return m;
}

void rebuilds(mgh::Report& rep, Repro& x) {
    x.committed();
    auto& p = x.p();
    const auto before = treeHashes(p.root());
    const auto r = x.reproduceTo("repro");
    const auto& doc = r.doc;
    rep.check(r.code() == 0 && r.str("outcome") == "reproduced", "RPR-003",
              r.str("outcome") + " " + show(doc.find("first_difference")) + " " + r.brief());
    rep.check(num(at(doc, "compared", "entries")) == 2, "RPR-004", "compared " + show(doc.find("compared")));
    rep.check(num(at(doc, "compared", "files")) == 4 + 3, "RPR-005", "files " + show(doc.find("compared")));
    const auto* ok = at(doc, "build_check", "ok");
    rep.check(ok && ok->kind == mgh::JsonValue::Kind::Bool && ok->boolean, "RPR-006", "build check");
    const auto keys = hb::strings(at(doc, "classes", "timing_keys"));
    const auto entries = hb::strings(at(doc, "classes", "timing_entries"));
    rep.check(std::find(keys.begin(), keys.end(), "wall_ms") != keys.end() && entries == std::vector<std::string>{"E46"},
              "RPR-007", "class lists not printed");
    const auto* nc = doc.find("not_committed");
    rep.check(nc && nc->kind == mgh::JsonValue::Kind::Array && nc->items.empty(), "RPR-008", "not_committed " + show(nc));
    rep.check(treeHashes(p.root()) == before, "RPR-009", "a committed file changed");
    const fs::path report = p.tmp() / "repro" / "reproduce-report.json";
    std::error_code ec;
    rep.check(fs::is_regular_file(report, ec) && !mgh::firstDifference(readJson(report), doc), "RPR-010",
              "reproduce-report.json differs");
    const auto summary = readJson(p.tmp() / "repro" / "pipeline" / "summary.json");
    std::vector<std::string> statuses;
    if (const auto* es = summary.find("entries"))
        for (const auto& e : es->items) statuses.push_back(hb::text(e.find("status")));
    rep.check(statuses == std::vector<std::string>{"ran", "ran"}, "RPR-011", "re-run statuses " + show(summary.find("entries")));
    // a root whose claim table was never committed still reproduces and names it
    fs::remove(x.rel() / "claim-table.md", ec);
    p.commit();
    const auto r2 = x.reproduceTo("repro-2");
    rep.check(r2.code() == 0 && hb::strings(r2.doc.find("not_committed")) == std::vector<std::string>{"claim-table.md"},
              "RPR-012", "not committed: " + std::to_string(r2.code()) + " " + show(r2.doc.find("not_committed")));
}

void addEstimate(const fs::path& res, double delta) {
    editJson(res, [delta](mgh::JsonValue& d) {
        auto it = d.members.find("primary");
        if (it == d.members.end()) return;
        auto e = it->second.members.find("estimate");
        if (e == it->second.members.end()) return;
        e->second.text = pyFloat(num(&e->second, 0.0) + delta);
    });
}

void plantedDifference(mgh::Report& rep, Repro& x) {
    x.committed();
    auto& p = x.p();
    const fs::path res = x.results() / "E-81" / "result.json";
    addEstimate(res, 2.0);
    p.commit();
    auto r = x.reproduceTo("repro");
    const auto* first = r.doc.find("first_difference");
    rep.check(r.code() == 5 && r.str("outcome") == "differs", "RPR-013", "outcome " + r.str("outcome") + " " + r.brief());
    rep.check(first && hb::text(first->find("where")) == "E-81/result.json" &&
                  hb::text(first->find("path")) == "primary.estimate" && num(first->find("committed")) == 3.0 &&
                  num(first->find("rebuilt")) == 1.0,
              "RPR-014", "first difference " + show(first));
    addEstimate(res, -2.0);
    const fs::path table = x.rel() / "tables" / "results-summary.md";
    std::string t = hb::readText(table);
    if (const auto at1 = t.find("| 1.000 |"); at1 != std::string::npos) t.replace(at1, 9, "| 1.001 |");
    mgh::writeBytes(table, t);
    p.commit();
    r = x.reproduceTo("repro-2");
    first = r.doc.find("first_difference");
    rep.check(r.code() == 5 && first && hb::text(first->find("where")) == "tables/results-summary.md" &&
                  hb::text(first->find("path")).rfind("line ", 0) == 0,
              "RPR-015", "table difference " + show(first) + " " + r.brief());
    std::error_code ec;
    fs::remove_all(x.results() / "E-82", ec);
    p.commit();
    r = x.reproduceTo("repro-3");
    bool named = false;
    if (const auto* ds = r.doc.find("differences"))
        for (const auto& d : ds->items) named = named || hb::text(d.find("where")).rfind("E-82/", 0) == 0;
    rep.check(r.code() == 5 && named, "RPR-016",
              "a result never committed was not reported: " + show(r.doc.find("differences")));
}

void timingTolerated(mgh::Report& rep, Repro& x) {
    x.committed();
    auto& p = x.p();
    const fs::path man = x.results() / "E-81" / "manifest.json";
    editJson(man, [](mgh::JsonValue& d) {
        d.members["started_utc"] = hb::jstring("2020-01-01T00:00:00Z");
        d.members["wall_ms"] = hb::jnumber("12345");
    });
    editJson(x.results() / "E-82" / "manifest.json", [](mgh::JsonValue& d) {
        d.members["host"] = hb::jstring("planted-host");
        d.members["cwd"] = hb::jstring("C:/planted/path");
    });
    p.commit();
    auto r = x.reproduceTo("repro");
    rep.check(r.code() == 0 && r.str("outcome") == "reproduced", "RPR-017",
              show(r.doc.find("first_difference")) + " " + r.brief());
    const mgh::JsonValue* started = nullptr;
    bool wall = false;
    if (const auto* ts = r.doc.find("timing"))
        for (const auto& t : ts->items) {
            if (hb::text(t.find("where")) != "E-81/manifest.json") continue;
            if (hb::text(t.find("path")) == "started_utc") started = &t;
            if (hb::text(t.find("path")) == "wall_ms") wall = true;
        }
    rep.check(started && hb::text(started->find("committed")) == "2020-01-01T00:00:00Z" &&
                  !hb::text(started->find("rebuilt")).empty(),
              "RPR-018", "started_utc not listed " + show(r.doc.find("timing")));
    rep.check(wall, "RPR-019", "wall_ms not listed");
    rep.check(num(r.doc.find("volatile_ignored"), 0.0) >= 2, "RPR-020", "volatile count " + show(r.doc.find("volatile_ignored")));
    editJson(man, [](mgh::JsonValue& d) { d.members["exclusions"] = hb::jnumber("1"); });
    p.commit();
    r = x.reproduceTo("repro-2");
    const auto* first = r.doc.find("first_difference");
    rep.check(r.code() == 5 && first && hb::text(first->find("path")) == "exclusions", "RPR-021",
              "a non-timing manifest change passed: " + show(first));
}

void wrongBuild(mgh::Report& rep, Repro& x) {
    x.committed(false);
    auto& p = x.p();
    const fs::path rec = p.root() / "docs/lab/engineering/rounds/round6/evidence-build.json";
    const std::string saved = hb::readText(rec);
    editJson(rec, [](mgh::JsonValue& d) { d.members["source_commit"] = hb::jstring(std::string(40, '0')); });
    p.commit();
    auto r = x.reproduceTo("repro");
    rep.check(r.code() == 5 && r.str("outcome") == "wrong_build", "RPR-022", "outcome " + r.str("outcome") + " " + r.brief());
    rep.check(hb::text(at(r.doc, "build_check", "reason")).find("source_commit") != std::string::npos, "RPR-023",
              "reason " + show(r.doc.find("build_check")));
    std::error_code ec;
    rep.check(!fs::exists(p.tmp() / "repro" / "pipeline", ec), "RPR-024", "entries ran on the wrong build");
    fs::remove(rec, ec);
    p.commit();
    r = x.reproduceTo("repro-2");
    rep.check(r.code() == 3, "RPR-025", "no record: " + r.brief());
    mgh::writeBytes(rec, saved);
    p.commit();
    r = x.reproduce({});
    rep.check(r.code() == 2, "RPR-026", "no --build-dir: " + r.brief());
    r = x.reproduceTo("repro-3", p.tmp() / "no-such-build");
    rep.check(r.code() == 3, "RPR-027", "missing build folder: " + r.brief());
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_reproduce, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    mgh::Report rep("r6_reproduce_" + mode);
    const Bins bins = hb::parseBins(argc, argv);
    if (!rep.check(bins.error.empty() && !bins.midigenesis.empty() && !bins.studioCore.empty() && !bins.python.empty(),
                   "RPR-029",
                   "the slot binaries are required: r6_reproduce <rebuilds|planted_difference|timing_tolerated|wrong_build> "
                   "--mg-evidence --midigenesis --studio-core --python --source (" + bins.error + ")"))
        return rep.finish();
    try {
        Repro x(rep, bins);
        std::error_code ec;
        if (!rep.check(x.p().ok(), "RPR-031", "planted root: " + x.p().error())) return rep.finish();
        if (!rep.check(!fs::equivalent(x.p().root(), bins.source, ec), "RPR-030", "the planted root is the repository checkout"))
            return rep.finish();
        if (mode == "rebuilds") rebuilds(rep, x);
        else if (mode == "planted_difference") plantedDifference(rep, x);
        else if (mode == "timing_tolerated") timingTolerated(rep, x);
        else if (mode == "wrong_build") wrongBuild(rep, x);
        else rep.check(false, "RPR-032", "unknown mode " + mode);
    } catch (const std::exception& e) {  // a crash is a failure, never an OK
        rep.check(false, "RPR-028", std::string("crash: ") + e.what());
    }
    return rep.finish();
}
