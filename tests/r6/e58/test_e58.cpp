// research.r6_e58 (MG-813, R6-222; MG-979 Round 7 HD): the E58 recorded-plan re-analysis, fixture-fed. Converted from
// tests/r6/e58/test_e58.py (assertion map specs/979-mg-979-convert-entry-tests-e48-e49-e39-e50-e56-e58/evidence/
// test_e58.assertion-map.md). Each case of the old simulated studio over its synthetic three-prompt corpus (MG-286 cell
// schema, one failed cell, one plan whose sha256 differs from its cell, the grammar file) is a recorded run folder built
// from tests/r6/e58/recorded/ (the step list's recording in the MG-944 equivalence harness, research.r7_equiv_e58) inside
// its planted root, and analysed by `mg_evidence entry analyze --entry E58` as a subprocess. MG-944's T013 waits on the X38
// corpus regeneration: only these planted and synthetic runs are used, never X38 data. No studio process runs. Expected
// values are hand-written constants. The bounded real-binary dry run is research.r6_e58_dry_run.
#include "entry_cases.h"
#include "files.h"
#include "report.h"

#include "mg_test_main.h"

#include <cmath>
#include <cstdio>
#include <string>
#include <system_error>
#include <vector>

namespace {

namespace fs = std::filesystem;
using r7e::Envelope;

bool contains(const std::string& s, const std::string& p) { return s.find(p) != std::string::npos; }
bool startsWith(const std::string& s, const std::string& p) { return s.compare(0, p.size(), p) == 0; }

std::string replaceAll(std::string s, const std::string& from, const std::string& to) {
    std::size_t at = 0;
    while ((at = s.find(from, at)) != std::string::npos) {
        s.replace(at, from.size(), to);
        at += to.size();
    }
    return s;
}

// The recorded roots predate later MGL revisions. Keep their exact grammar (a320a1744)
// under its original logical name in each planted project. The manifest still checks its hash.
fs::path fixtureSource(const r7e::Args& a, const std::string& path) {
    if (path == "docs/mgl/grammar/mgl-1.grammar.json") return a.src / "tests/r6/e58/grammar-v1.json";
    return r7e::srcFile(a, path);
}

// The planted root (recorded/roots/<name>.json): `src` rows (tracked, hash-checked) or `blob` rows (recorded bytes,
// @WORK@/@SRC@ replaced by the root: the harness ran the step list inside its root).
void plantRoot(const r7e::Args& a, const std::string& name, const fs::path& dir) {
    std::error_code ec;
    fs::remove_all(dir, ec);
    fs::create_directories(dir, ec);
    const auto doc = r7e::parse(mgh::readBytes(a.recorded / "roots" / (name + ".json")));
    for (const auto& f : doc.find("files")->items) {
        std::string bytes;
        if (const auto* s = f.find("src"))
            bytes = r7e::recordedSource(fixtureSource(a, s->text), r7e::text(f.find("sha256")));
        else
            bytes = replaceAll(replaceAll(mgh::readBytes(a.recorded / "blobs" / r7e::text(f.find("blob"))), "@WORK@",
                                          dir.generic_string()),
                               "@SRC@", dir.generic_string());
        mgh::writeBytes(dir / r7e::text(f.find("path")), bytes);
    }
}

void rootRows(mgh::Report& r, const r7e::Args& a, const std::string& id) {
    std::error_code ec;
    int rows = 0;
    for (const auto& de : fs::directory_iterator(a.recorded / "roots", ec)) {
        const auto doc = r7e::parse(mgh::readBytes(de.path()));
        for (const auto& f : doc.find("files")->items) {
            ++rows;
            const bool ok = f.find("src") ? mgh::sha256Hex(r7e::recordedSource(fixtureSource(a, f.find("src")->text),
                                                                       r7e::text(f.find("sha256")))) == r7e::text(f.find("sha256"))
                                          : f.find("blob") && mgh::sha256File(a.recorded / "blobs" / r7e::text(f.find("blob"))) ==
                                                                  r7e::text(f.find("sha256"));
            r.check(ok, id, de.path().filename().string() + ": " + r7e::text(f.find("path")) + " source");
        }
    }
    r.check(rows > 0, id + ".count", "root rows listed: " + std::to_string(rows));
}

struct Case {
    fs::path root;
    r7e::Entry entry;
};
// One case: its planted root under the work folder and the entry seen from it (run folders inside the root, as
// recorded, analysed with --root <root>).
Case inCase(const r7e::Args& a, const std::string& name) {
    std::string recorded = name;  // --case-alias (mutation runs)
    for (const auto& [from, to] : a.aliases)
        if (from == name) recorded = to;
    const r7e::Entry e(a, "E58");
    const fs::path root = a.work / ("root-" + name);
    plantRoot(a, r7e::text(e.caseDoc(recorded).find("root")), root);
    r7e::Args b = a;
    b.src = root;
    b.work = root;
    return Case{root, r7e::Entry(b, "E58")};
}

double num(const mgh::JsonValue* v) { return v && v->kind == mgh::JsonValue::Kind::Number ? std::stod(v->text) : NAN; }
const mgh::JsonValue* at(const std::optional<mgh::JsonValue>& doc, const std::string& p) {
    return doc ? r7e::pointer(*doc, p) : nullptr;
}
std::string dumpAt(const std::optional<mgh::JsonValue>& doc, const std::string& p) {
    const auto* v = at(doc, p);
    return v ? r7e::dump(*v) : std::string("<absent>");
}
std::string rr(const Envelope& e, const std::string& p) { return e.str("/result/result/" + p); }

void settingsBlock(mgh::Report& r, const r7e::Entry& e) {
    const Envelope d = e.describe();
    const std::string c = "/result/constants/";
    r.check(d.exit == 0 && d.integer(c + "N_SEEDS/value") == 5 && r7e::join(d.keys(c + "CAUSES/value")) == "a,b" &&
                r7e::join(d.keys(c + "NOT_TESTABLE/value")) == "c,d",
            "E58-139", "E58 sizes: five engine seeds, causes a/b tested, c/d not testable: " + d.brief());
    std::vector<std::string> over;
    for (const auto& k : d.keys("/result/constants"))
        if (d.str(c + k + "/overridable") == "true") over.push_back(k);
    r.check(over.empty(), "E58-S01", "no overridable constant: " + r7e::join(over));
}

void defaultBlock(mgh::Report& r, const r7e::Args& a) {
    const Case c = inCase(a, "default");
    const Envelope res = c.entry.run("default");  // US1-1
    if (!r.check(res.exit == 0, "E58-B00", "default: analyze exit 0: " + res.brief())) return;
    const std::string p = "/result/result/primary/";
    r.check(rr(res, "outcome") == "support" && res.integer(p + "estimate") == 0 && res.integer(p + "mismatches") == 0 &&
                res.integer(p + "n_units") == 4,
            "E58-150", "US1-1 every plan identical -> support: " + rr(res, "outcome") + " " + rr(res, "reason"));
    r.equal(r7e::join(res.keys("/result/written")), std::string("constructs.json,drift-causes.json,funnel.json,variance.json"),
            "E58-153");
    r.check(!res.has(p + "p_raw") && !res.has(p + "interval") && startsWith(res.str(p + "mde"), "not_applicable"), "E58-155",
            "census: no p, no interval");
    std::vector<std::string> ex;
    if (const auto* v = res.at("/result/result/secondary/excluded"))
        for (const auto& x : v->items) ex.push_back(r7e::text(x.find("id")));
    r.check(r7e::join(ex) == "cell:MG-286:local-llm:P003:99" && res.count("/result/exclusions") == 1, "E58-158",
            "sha256-mismatched plan excluded and listed: " + r7e::join(ex));
    const auto fun = res.file("funnel.json");  // US2-2
    r.check(num(at(fun, "/claude-tools/cells")) == 2 && dumpAt(fun, "/claude-tools/status") == "{\"failed\":1,\"ok\":1}" &&
                num(at(fun, "/claude-tools/requests")) == 3 && num(at(fun, "/claude-tools/repairs")) == 1 &&
                num(at(fun, "/claude-tools/accepted")) == 1 && num(at(fun, "/local-llm/accepted")) == 0,
            "E58-161", "US2-2 funnel over every cell, failed counted: " + dumpAt(fun, "/claude-tools"));
    const auto con = res.file("constructs.json");  // US2-1
    const auto grammar = r7e::parse(mgh::readBytes(fixtureSource(a, "docs/mgl/grammar/mgl-1.grammar.json")));
    const auto* kw = at(con, "/claude-direct-mgl/keywords");
    bool voicing = false;
    if (const auto* nu = at(con, "/claude-direct-mgl/never_used"))
        for (const auto& x : nu->items) voicing = voicing || x.text == "VOICING";
    const auto* gk = grammar.find("keywords");
    const std::size_t grammarKeywords = gk ? (gk->kind == mgh::JsonValue::Kind::Array ? gk->items.size() : gk->members.size()) : 0;
    r.check(num(at(con, "/claude-direct-mgl/plans")) == 2 && num(at(con, "/claude-direct-mgl/keywords/CADENCE")) == 1 &&
                num(at(con, "/claude-direct-mgl/keywords/SECTION")) == 2 && voicing && kw &&
                kw->members.size() == grammarKeywords && grammarKeywords > 0,
            "E58-166", "US2-1 every grammar keyword counted per arm; unused listed");
    const auto var = res.file("variance.json");  // US2-3
    r.check(num(at(var, "/claude/m.prompt/prompt_share")) == 1.0 && num(at(var, "/claude/m.prompt/seed_share")) == 0.0 &&
                num(at(var, "/claude/m.seed/seed_share")) == 1.0 && num(at(var, "/claude/m.seed/prompt_share")) == 0.0 &&
                startsWith(r7e::text(at(var, "/claude/m.prompt/llm_sample")), "not_estimable"),
            "E58-172", "US2-3 variance split per provider: " + dumpAt(var, "/claude/m.prompt"));
    r.check(r7e::text(at(var, "/local/m.prompt/status")) == "not_estimable" && at(var, "/claude/adherence.pass_share"),
            "E58-175", "US2-3 one local plan: not_estimable; adherence share scored; providers never pooled");
    r.equal(r7e::text(at(var, "/claude/m.null/status")), std::string("not_estimable"), "E58-177");
}

void varianceBlock(mgh::Report& r, const r7e::Args& a) {
    // Old: mod.variance_split on a plan whose metric is null for one seed. New: the default run with m.prompt planted null
    // for one seed of the CADENCE plan (claude-direct-mgl P001): that plan leaves the split, two plans over two prompts
    // remain, and the shares sum to 1.
    const Case c = inCase(a, "default");
    const fs::path run = c.entry.build("default", "null-seed");
    int call = 0;
    for (const auto& x : r7e::Entry::listing(run)) {
        const std::string argv = r7e::dump(*x.find("argv"));
        if (call == 0 && contains(argv, "\"metrics\"") && contains(argv, "claude-direct-mgl_P001_2026"))
            call = std::stoi(x.find("call")->text);
    }
    if (!r.check(call > 0, "E58-V00", "the default run lists the CADENCE plan's metrics calls")) return;
    auto reply = r7e::parse(r7e::Entry::callBytes(run, call));
    r7e::set(reply, "/result/values/m.prompt", r7e::jnull());
    r7e::Entry::setCall(run, call, r7e::dump(reply));
    const Envelope res = c.entry.analyzeCase("default", run);
    const auto var = res.file("variance.json");
    const double sum = num(at(var, "/claude/m.prompt/prompt_share")) + num(at(var, "/claude/m.prompt/plan_residual_share")) +
                       num(at(var, "/claude/m.prompt/seed_share"));
    r.check(res.exit == 0 && num(at(var, "/claude/m.prompt/plans")) == 2 && num(at(var, "/claude/m.prompt/prompts")) == 2 &&
                std::fabs(sum - 1.0) < 1e-6,
            "E58-179", "a metric null for one seed leaves that plan out; shares sum to 1: " + dumpAt(var, "/claude/m.prompt"));
}

void plantedBlock(mgh::Report& r, const r7e::Args& a) {
    Case c = inCase(a, "drift-cadence");  // US1-2: the CADENCE plan drifts at the cell seed
    Envelope res = c.entry.run("drift-cadence");
    const auto dc = res.file("drift-causes.json");
    const auto* d = at(dc, "/drift");
    const auto* d0 = d && d->items.size() == 1 ? &d->items[0] : nullptr;
    r.check(rr(res, "outcome") == "support" && d0 && r7e::dump(*d0->find("causes")) == "[\"a\"]" &&
                !(d0->find("unexplained") && d0->find("unexplained")->boolean) &&
                r7e::dump(*res.at("/result/result/primary/by_cause")) == "{\"a\":1,\"b\":0}" &&
                r7e::text(d0->find("label")) == "recorded claude-fixture-model 2026-12-01",
            "E58-185", "US1-2 CADENCE plan drift -> cause (a), support: " + dumpAt(dc, "/drift"));
    c = inCase(a, "drift-energy");
    res = c.entry.run("drift-energy");
    const auto* causes = res.at("/result/result/secondary/drift/0/causes");
    r.check(causes && r7e::dump(*causes) == "[\"b\"]" && rr(res, "outcome") == "support", "E58-189",
            "ENERGY drift -> cause (b)");
    c = inCase(a, "drift-unexplained");  // US1-3
    res = c.entry.run("drift-unexplained");
    r.check(rr(res, "outcome") == "contrary" && res.integer("/result/result/primary/estimate") == 1 &&
                contains(rr(res, "reason"), "cell:MG-286:claude-tools:P001:7"),
            "E58-191", "US1-3 unexplained drift -> contrary: " + rr(res, "reason"));
    c = inCase(a, "sources-absent");  // US1-4: the plan stage stops before any studio call
    res = c.entry.run("sources-absent");
    r.check(res.exit == 0 && rr(res, "stop/outcome") == "not_estimable" && res.count("/result/result/stop/coverage") == 2 &&
                r7e::Entry::listing(res.run).empty(),
            "E58-195", "US1-4 recorded sources absent -> not_estimable with the sources, no studio call: " + res.brief());
    c = inCase(a, "crash");
    res = c.entry.run("crash");
    bool p003 = false;
    if (const auto* v = res.at("/result/exclusions"))
        for (const auto& x : v->items) p003 = p003 || contains(r7e::text(x.find("unit")), "P003:2026");
    r.check(rr(res, "outcome") == "not_estimable" && p003, "E58-198", "crash excluded, listed, incomplete census");
}

void conditionBlocks(mgh::Report& r, const r7e::Args& a) {
    const Case c = inCase(a, "default");
    c.entry.o10(r, "default", "E58-O10");
    // Condition 10: a recorded cell without its required arm key (the corpus read, call 1) fails with exit 5 naming the file.
    auto reply = r7e::parse(r7e::Entry::callBytes(c.entry.build("default", "probe"), 1));
    r.check(r7e::erase(reply, "/result/records/0/arm"), "E58-K00", "call 1 is the corpus read with cell records");
    c.entry.missingKey(r, "default", 1, r7e::dump(reply), "E58-K01");
    // Condition 5: a planted raise through the test-mode hook.
    Envelope res = c.entry.analyze(c.entry.build("default", "raise"), {"--mode", "dry"},
                                   std::string("{\"__raise\":\"ZeroDivisionError\"}"));
    r.check(res.exit == 1 && res.errorCode() == "entry.analysis_error" && startsWith(res.errorMessage(), "ZeroDivisionError"),
            "E58-R01", "a planted raise is exit 1 entry.analysis_error ZeroDivisionError: " + res.brief());
    // E58 has no overridable constant: any test override (the empty set too) is refused in registered mode.
    res = c.entry.analyze(c.entry.build("default", "registered"), {"--mode", "registered"}, std::string("{}"));
    r.check(res.exit == 7 && res.errorCode() == "entry.refused.overrides_registered", "E58-R02",
            "test overrides are refused in registered mode: " + res.brief());
}

void sourceBlock(mgh::Report& r, const r7e::Args& a) {
    const std::string text = mgh::readBytes(a.src / "scripts" / "experiments" / "e58" / "analysis.py");
    std::vector<std::string> found;
    for (const char* m : {"socket", "subprocess", "urllib", "http", "requests", "asyncio", "ssl"})
        if (contains(text, std::string("import ") + m) || contains(text, std::string("from ") + m + " ")) found.push_back(m);
    r.check(!text.empty() && found.empty(), "E58-204", "no network or process module imported: " + r7e::join(found));
}

// Old sites with no new assertion: the simulated studio's own stub and call-shape lines (the fake studio is removed).
[[maybe_unused]] const char* const kRetired[] = {"E58-081", "E58-088"};

}  // namespace

MG_TEST_MAIN_ARGS(r6_e58, int argc, char** argv) {
    const r7e::Args a = r7e::parseArgs(argc, argv, "e58");
    mgh::Report r("r6_e58");
    if (!r.check(a.error.empty(), "E58-ARGS", a.error)) return r.finish();
    r7e::Work work(a.work);
    const r7e::Entry e(a, "E58");
    e.verifyFixtures(r, "E58-F");
    rootRows(r, a, "E58-F.root");
    settingsBlock(r, e);
    defaultBlock(r, a);
    varianceBlock(r, a);
    plantedBlock(r, a);
    conditionBlocks(r, a);
    sourceBlock(r, a);
    std::printf("retired old sites (fake studio removed): %zu\n", sizeof kRetired / sizeof kRetired[0]);
    // Block 8 (MG-979 T029): the experiment registration is unchanged: `mg_evidence freeze check` verifies the sha256
    // pins of scripts/experiments/frozen.json on the repository (no write; a changed pinned file fails).
    {
        const auto fz = e.evidence({"freeze", "check", "--root", a.src.string()});
        r.check(fz.exit == 0, "E58-FRZ", "freeze check: " + fz.brief());
    }
    return r.finish();
}
