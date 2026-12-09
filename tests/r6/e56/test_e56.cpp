// research.r6_e56 (MG-811, R6-198; MG-979 Round 7 HD): the E56 descriptive re-analysis of the MG-286 recorded arms,
// fixture-fed. Converted from tests/r6/e56/test_e56.py (assertion map specs/979-mg-979-convert-entry-tests-e48-e49-e39-
// e50-e56-e58/evidence/test_e56.assertion-map.md). Each case of the old simulated studio over its synthetic 30-prompt
// corpus (MG-286 cell schema, X8-shaped Claude arms, A4 cells sharing the direct plans, a local plan whose sha256 differs
// from its cell, the real attribute sidecar as recorded) is a recorded run folder built from tests/r6/e56/recorded/
// (the step list's recording in the MG-944 equivalence harness, research.r7_equiv_e56) inside its planted root, and
// analysed by `mg_evidence entry analyze --entry E56` as a subprocess. MG-944's T013 waits on the X38 corpus
// regeneration: only these planted and synthetic runs are used, never X38 data. No studio process runs, zero provider
// calls. Expected values are hand-written constants. The bounded real-binary dry run is research.r6_e56_dry_run.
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
            bytes = r7e::recordedSource(r7e::srcFile(a, s->text), r7e::text(f.find("sha256")));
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
            const bool ok = f.find("src") ? mgh::sha256Hex(r7e::recordedSource(r7e::srcFile(a, f.find("src")->text),
                                                                       r7e::text(f.find("sha256")))) == r7e::text(f.find("sha256"))
                                          : f.find("blob") && mgh::sha256File(a.recorded / "blobs" / r7e::text(f.find("blob"))) ==
                                                                  r7e::text(f.find("sha256"));
            r.check(ok, id, de.path().filename().string() + ": " + r7e::text(f.find("path")) + " source");
        }
    }
    r.check(rows > 0, id + ".count", "root rows listed: " + std::to_string(rows));
}

// One case: its planted root under the work folder and the entry seen from it (run folders built inside the root, as
// recorded, and analysed with --root <root>).
struct Case {
    fs::path root;
    r7e::Entry entry;
};
Case inCase(const r7e::Args& a, const std::string& name) {
    std::string recorded = name;  // --case-alias (mutation runs)
    for (const auto& [from, to] : a.aliases)
        if (from == name) recorded = to;
    const r7e::Entry e(a, "E56");
    const fs::path root = a.work / ("root-" + name);
    plantRoot(a, r7e::text(e.caseDoc(recorded).find("root")), root);
    r7e::Args b = a;
    b.src = root;
    b.work = root;
    return Case{root, r7e::Entry(b, "E56")};
}

double num(const mgh::JsonValue* v) { return v && v->kind == mgh::JsonValue::Kind::Number ? std::stod(v->text) : NAN; }
const mgh::JsonValue* at(const std::optional<mgh::JsonValue>& doc, const std::string& p) {
    return doc ? r7e::pointer(*doc, p) : nullptr;
}
const mgh::JsonValue* row(const std::optional<mgh::JsonValue>& cells, const std::string& id) {
    if (cells)
        for (const auto& x : cells->items)
            if (r7e::text(x.find("id")) == id) return &x;
    return nullptr;
}
std::string rr(const Envelope& e, const std::string& p) { return e.str("/result/result/" + p); }

void defaultBlock(mgh::Report& r, const r7e::Args& a) {
    const Case c = inCase(a, "default");
    const Envelope res = c.entry.run("default");  // US1-1
    if (!r.check(res.exit == 0, "E56-B00", "default: analyze exit 0: " + res.brief())) return;
    const auto x8 = res.file("x8.json"), arms = res.file("arms.json"), cells = res.file("cells.json");
    bool agrees = x8 && !x8->items.empty();
    if (x8)
        for (const auto& x : x8->items) agrees = agrees && x.find("agrees") && x.find("agrees")->boolean;
    r.check(rr(res, "outcome") == "support" && agrees, "E56-200", "US1-1 X8-shaped corpus -> support: " + rr(res, "reason"));
    r.check(std::fabs(num(at(arms, "/arms/claude-direct-mgl/itt")) - 28.0 / 30) < 1e-6 &&
                num(at(arms, "/arms/claude-direct-mgl/per_protocol")) == 1.0 && num(at(arms, "/arms/claude-tools/itt")) == 1.0,
            "E56-202", "US1-2 failed cells score 0 ITT, absent per protocol");
    const std::string p = "/result/result/primary/";
    r.check(res.integer(p + "n_units") == 30 && std::fabs(res.num(p + "estimate") - 2.0 / 30) < 1e-6 &&
                res.num(p + "hodges_lehmann") == 0.0 && res.count(p + "interval") == 2 && !res.has(p + "p_raw") &&
                startsWith(res.str(p + "mde"), "not_applicable"),
            "E56-205", "US1-1 paired ITT difference over 30 prompts with HL and interval, no p: " + res.str(p + "estimate"));
    r.equal(res.integer(p + "per_protocol/pairing/prompts"), 28LL, "E56-208");
    std::vector<std::string> ex;
    if (const auto* v = res.at("/result/result/secondary/excluded"))
        for (const auto& x : v->items) ex.push_back(r7e::text(x.find("id")));
    bool realised = false;
    for (const auto& row_ : r7e::Entry::listing(res.run))
        realised = realised || contains(r7e::dump(*row_.find("argv")), "local-llm_P003_7");
    r.check(r7e::join(ex) == "cell:MG-286:local-llm:P003:7" && !realised, "E56-210",
            "US1-3 sha256 mismatch excluded, never realised: " + r7e::join(ex));
    r.equal(r7e::join(res.keys("/result/written")), std::string("arms.json,cells.json,x8.json"), "E56-212");
    std::vector<std::string> nr;
    if (const auto* v = at(arms, "/a4/not_refinable"))
        for (const auto& x : v->items) nr.push_back(r7e::text(x.find("id")));
    const auto* a4rows = at(arms, "/a4/rows");
    r.check(a4rows && a4rows->items.size() == 2 && r7e::join(nr) == "cell:MG-286:A4:P030:2026" &&
                std::fabs(num(at(arms, "/a4/final_minus_initial/mean_difference")) - 0.1) < 1e-6 &&
                contains(r7e::text(at(arms, "/a4/note")), "by construction"),
            "E56-214", "US2-1/2 A4 refined from the shared plan; P030 (direct failed) not refinable");
    const auto* loc = at(arms, "/pairings/local-llm-tools - local-llm");
    const auto* sl = res.at("/result/result/secondary/local");
    r.check(loc && r7e::text(loc->find("provider")) == "local" && num(r7e::pointer(*loc, "/itt/prompts")) == 2 && sl &&
                r7e::dump(*sl) == r7e::dump(*loc),
            "E56-218", "US2-3 local pairing in its own table");
    const auto* cen = at(arms, "/census/claude-direct-mgl");
    r.check(cen && r7e::dump(*cen) == "{\"differing\":0,\"matching\":28,\"no_plan\":2}" &&
                num(at(arms, "/census/local-llm/differing")) == 1,
            "E56-221", "US2-4 census per arm: " + (cen ? r7e::dump(*cen) : std::string()));
    const auto* key = at(arms, "/arms/claude-tools/attributes/key");
    r.check(num(at(arms, "/arms/claude-tools/attributes/metre/stated")) == 2 && key &&
                r7e::dump(*key) == "{\"met\":30,\"stated\":30}",
            "E56-223", "per-attribute counts per arm");
    // Old corpus.key_met cases (tonic, minor, church mode by pitch-class set, bare tonic): every accepted Claude plan of
    // the planted corpus declares its prompt's key (minor, church modes as their relative major, bare tonics) and is met.
    int keyed = 0, met = 0;
    if (cells)
        for (const auto& x : cells->items) {
            if (r7e::text(x.find("status")) != "accepted" || !contains(r7e::text(x.find("id")), ":claude-")) continue;
            const auto* k = r7e::pointer(x, "/verdicts/key");
            if (!k || k->kind != mgh::JsonValue::Kind::Bool) continue;
            ++keyed;
            met += k->boolean;
        }
    r.check(keyed >= 30 && met == keyed, "E56-179",
            "key_met over the planted plans (minor, church modes, bare tonics): " + std::to_string(met) + "/" +
                std::to_string(keyed));
    // Old corpus.brief_targets: the brief text the plan stage hands to adherence (P001: D minor, tempo 66 not stated in
    // the text, no metre; a bare tonic prompt P004: no key).
    const Envelope plan = c.entry.analyze(res.run, {"--mode", "dry", "--stage", "plan"}, std::nullopt);
    std::string p001, p004;
    if (const auto* v = plan.at("/result/result/cells"))
        for (const auto& x : v->items) {
            if (r7e::text(x.find("prompt")) == "P001" && p001.empty()) p001 = r7e::text(x.find("brief_text"));
            if (r7e::text(x.find("prompt")) == "P004" && p004.empty()) p004 = r7e::text(x.find("brief_text"));
        }
    bool briefOk = false;
    try {
        const auto b = r7e::parse(p001);
        briefOk = r7e::text(r7e::pointer(b, "/key/value")) == "D minor" &&
                  r7e::dump(*r7e::pointer(b, "/tempo_bpm")) == "{\"stated_in_text\":false,\"value\":66}" && !b.find("metre");
    } catch (const std::exception&) {
    }
    r.check(plan.exit == 0 && briefOk, "E56-186", "brief_targets from the sidecar (P001): " + p001.substr(0, 120));
    bool bare = false;
    try {
        bare = !p004.empty() && !r7e::parse(p004).find("key");
    } catch (const std::exception&) {
    }
    r.check(bare, "E56-189", "a bare tonic stays out of the brief (would read as major): " + p004.substr(0, 120));
    r.check(res.isNull("/result/overrides") || !res.has("/result/overrides"), "E56-OV0",
            "no test overrides (E56 has no overridable constant)");
}

void plantedBlock(mgh::Report& r, const r7e::Args& a) {
    Case c = inCase(a, "wrong-key");  // the notes-only realised key of claude-tools P001 is another key
    Envelope res = c.entry.run("wrong-key");
    auto arms = res.file("arms.json"), cells = res.file("cells.json");
    const auto* w = row(cells, "cell:MG-286:claude-tools:P001:2026");
    const auto* wk = w ? r7e::pointer(*w, "/verdicts/key") : nullptr;
    r.check(rr(res, "outcome") == "support" && std::fabs(num(at(arms, "/arms/claude-tools/itt")) - 29.0 / 30) < 1e-6 && wk &&
                wk->kind == mgh::JsonValue::Kind::Bool && !wk->boolean,
            "E56-228", "the notes-only realised key decides the key, never the declared one");
    c = inCase(a, "count-differs");  // US1-4: claude-tools P005 failed
    res = c.entry.run("count-differs");
    r.check(rr(res, "outcome") == "contrary" &&
                contains(rr(res, "reason"), "claude-tools accepted cells at seed 2026: X8 30, observed 29"),
            "E56-233", "US1-4 a count differing from X8 -> contrary, named: " + rr(res, "reason"));
    c = inCase(a, "refuse");
    res = c.entry.run("refuse");
    cells = res.file("cells.json");
    const auto* f = row(cells, "cell:MG-286:local-llm-tools:P002:99");
    r.check(f && r7e::text(f->find("status")) == "refused" && num(f->find("itt")) == 0.0 && num(f->find("pp")) == 0.0 &&
                rr(res, "outcome") == "support",
            "E56-237", "a refused realisation scores 0 (ITT and per protocol), listed");
    c = inCase(a, "crash");
    res = c.entry.run("crash");
    bool p010 = false;
    if (const auto* v = res.at("/result/exclusions"))
        for (const auto& x : v->items) p010 = p010 || contains(r7e::text(x.find("unit")), "P010");
    r.check(rr(res, "outcome") == "not_estimable" && p010, "E56-240",
            "a crash excludes the cell and leaves the census incomplete: " + rr(res, "reason"));
    c = inCase(a, "sources-absent");  // US1-5: the plan stage stops before any studio call
    res = c.entry.run("sources-absent");
    r.check(res.exit == 0 && rr(res, "stop/outcome") == "not_estimable" && res.count("/result/result/stop/coverage") == 2 &&
                r7e::Entry::listing(res.run).empty(),
            "E56-244", "US1-5 recorded sources absent -> not_estimable, no studio call: " + res.brief());
}

void conditionBlocks(mgh::Report& r, const r7e::Args& a) {
    const Case c = inCase(a, "default");
    c.entry.o10(r, "default", "E56-O10");
    // Condition 10: an A4 reply without `refinement` (required on the a1 path) fails with exit 5 naming the file, as in
    // research.r7_equiv_e56. (A refinement without `final` is not refused on main: e56.cpp reads it as null.)
    int a4 = 0;
    for (const auto& x : r7e::Entry::listing(c.entry.build("default", "probe")))
        if (a4 == 0 && contains(r7e::dump(*x.find("argv")), "\"critique-loop\"")) a4 = std::stoi(x.find("call")->text);
    r.check(a4 > 0, "E56-K00", "the default run lists A4 refinement calls");
    c.entry.missingKey(r, "default", a4,
                       "{\"ok\": true, \"result\": {}}",
                       "E56-K01");
    // Condition 5: a planted raise (the old Hodges-Lehmann ZeroDivisionError) through the test-mode hook.
    Envelope res = c.entry.analyze(c.entry.build("default", "raise"), {"--mode", "dry"},
                                   std::string("{\"__raise\":\"ZeroDivisionError\"}"));
    r.check(res.exit == 1 && res.errorCode() == "entry.analysis_error" && startsWith(res.errorMessage(), "ZeroDivisionError"),
            "E56-R01", "a planted raise is exit 1 entry.analysis_error ZeroDivisionError: " + res.brief());
    // E56 has no overridable constant: any test override (the empty set too) is refused in registered mode.
    res = c.entry.analyze(c.entry.build("default", "registered"), {"--mode", "registered"}, std::string("{}"));
    r.check(res.exit == 7 && res.errorCode() == "entry.refused.overrides_registered", "E56-R02",
            "test overrides are refused in registered mode: " + res.brief());
}

void sourceBlock(mgh::Report& r, const r7e::Args& a) {
    const std::string text = mgh::readBytes(a.src / "scripts" / "experiments" / "e56" / "analysis.py");
    std::vector<std::string> found;
    for (const char* m : {"socket", "subprocess", "urllib", "http", "requests", "asyncio", "ssl"})
        if (contains(text, std::string("import ") + m) || contains(text, std::string("from ") + m + " ")) found.push_back(m);
    r.check(!text.empty() && found.empty(), "E56-250", "no network or process module imported: " + r7e::join(found));
}

// Old sites with no new assertion: the simulated studio's own stub and call-shape lines (the fake studio is removed).
[[maybe_unused]] const char* const kRetired[] = {"E56-107", "E56-114", "E56-139", "E56-140"};

}  // namespace

MG_TEST_MAIN_ARGS(r6_e56, int argc, char** argv) {
    const r7e::Args a = r7e::parseArgs(argc, argv, "e56");
    mgh::Report r("r6_e56");
    if (!r.check(a.error.empty(), "E56-ARGS", a.error)) return r.finish();
    r7e::Work work(a.work);
    const r7e::Entry e(a, "E56");
    e.verifyFixtures(r, "E56-F");
    rootRows(r, a, "E56-F.root");
    defaultBlock(r, a);
    plantedBlock(r, a);
    conditionBlocks(r, a);
    sourceBlock(r, a);
    std::printf("retired old sites (fake studio removed): %zu\n", sizeof kRetired / sizeof kRetired[0]);
    // Block 8 (MG-979 T029): the experiment registration is unchanged: `mg_evidence freeze check` verifies the sha256
    // pins of scripts/experiments/frozen.json on the repository (no write; a changed pinned file fails).
    {
        const auto fz = e.evidence({"freeze", "check", "--root", a.src.string()});
        r.check(fz.exit == 0, "E56-FRZ", "freeze check: " + fz.brief());
    }
    return r.finish();
}
