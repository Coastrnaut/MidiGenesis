// research.r6_e50 (MG-806, R6-175; MG-979 Round 7 HD): E50 diagnostic information and fix effectiveness, fixture-fed.
// Converted from tests/r6/e50/test_e50.py (assertion map specs/979-mg-979-convert-entry-tests-e48-e49-e39-e50-e56-e58/
// evidence/test_e50.assertion-map.md). Each planted case of the old simulated studio (a planted diagnostic registry,
// validate replies keyed by the item file name, repair outcomes planted per code and arm) is a recorded run folder built
// from tests/r6/e50/recorded/ (the step list's recording in the MG-943 equivalence harness, research.r7_equiv_e50) inside
// a planted root whose SONGS folder holds three development songs (tests/fixtures/mgl/genres, read in place; never the
// 24 plan item 004 songs), and analysed by `mg_evidence entry analyze --entry E50` as a subprocess (the full grade, or the
// catalog and items stages where the old run stopped there). No studio process runs, mock provider only. Expected values
// are hand-written constants for three songs (items per code: the example and three re-seeded songs). The bounded
// real-binary dry run is research.r6_e50_dry_run (test_e50_dry_run.cpp).
#include "entry_cases.h"
#include "files.h"
#include "report.h"

#include "mg_test_main.h"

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

// The planted root (recorded/roots/<name>.json): rows `src` (a tracked file, hash-checked), `copy` (a committed file read
// in place) or `blob` (recorded bytes, @WORK@/@SRC@ replaced by the root).
void plantRoot(const r7e::Args& a, const std::string& name, const fs::path& dir) {
    std::error_code ec;
    fs::create_directories(dir, ec);
    const auto doc = r7e::parse(mgh::readBytes(a.recorded / "roots" / (name + ".json")));
    for (const auto& f : doc.find("files")->items) {
        std::string bytes;
        if (const auto* s = f.find("src"))
            bytes = r7e::recordedSource(r7e::srcFile(a, s->text), r7e::text(f.find("sha256")));
        else if (const auto* c = f.find("copy")) bytes = mgh::readBytes(a.src / c->text);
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
            bool ok = false;
            if (const auto* s = f.find("src"))
                ok = mgh::sha256Hex(r7e::recordedSource(r7e::srcFile(a, s->text), r7e::text(f.find("sha256")))) ==
                     r7e::text(f.find("sha256"));
            else if (const auto* c = f.find("copy"))
                ok = (startsWith(c->text, "tests/fixtures/mgl/genres/") || c->text == "tests/r6/mgl/taxonomy/taxonomy.json" ||
                      c->text == "src/mgl/repair_turn.cpp" || c->text == "include/midigenesis/mgl/repair_turn.h") &&
                     fs::is_regular_file(a.src / c->text, ec);
            else ok = mgh::sha256File(a.recorded / "blobs" / r7e::text(f.find("blob"))) == r7e::text(f.find("sha256"));
            r.check(ok, id, de.path().filename().string() + ": " + r7e::text(f.find("path")) + " source");
        }
    }
    r.check(rows > 0, id + ".count", "root rows listed: " + std::to_string(rows));
}

// The entry seen from the planted root: run folders are built beside it (as the harness recorded them, so item paths
// stay names) and analysed with --root <root>.
r7e::Args inRoot(const r7e::Args& a, const fs::path& root) {
    r7e::Args b = a;
    b.src = root;
    return b;
}

std::string rr(const Envelope& e, const std::string& p) { return e.str("/result/result/" + p); }
double rn(const Envelope& e, const std::string& p) { return e.num("/result/result/" + p); }

void settingsBlock(mgh::Report& r, const r7e::Entry& e) {
    const Envelope d = e.describe();
    const std::string c = "/result/constants/";
    std::vector<std::string> infos;
    if (const auto* arms = d.at(c + "ARMS/value"))
        for (const auto& x : arms->items) infos.push_back(x.items.size() == 2 ? x.items[1].text : std::string());
    r.check(d.exit == 0 && d.integer(c + "MIN_CODES/value") == 25 && d.num(c + "MDE/value") == 0.51 &&
                r7e::join(infos) == "code,locator,hint,fix",
            "E50-141", "E50 frozen settings: 25 codes, MDE 0.51, arms A..D = code, locator, hint, fix: " + d.brief());
    r.equal(d.integer(c + "RESAMPLES/value"), 10000LL, "E50-151");
    r.equal(d.count("/result/deviations"), std::size_t{4}, "E50-216");
    // The taxonomy the old test read as mod.TAXONOMY (old 208); hand-written from the old analysis text (92e93de18 line 31).
    r.equal(d.str(c + "TAXONOMY/value"), std::string("tests/r6/mgl/taxonomy/taxonomy.json"), "E50-D01");
    std::vector<std::string> over;
    for (const auto& k : d.keys("/result/constants"))
        if (d.str(c + k + "/overridable") == "true") over.push_back(k);
    r.equal(r7e::join(over), std::string("MAX_CODES,RESAMPLES"), "E50-S01");
}

int countRepairs(const fs::path& run, bool& allMock) {
    int n = 0;
    allMock = true;
    for (const auto& row : r7e::Entry::listing(run)) {
        std::vector<std::string> argv;
        for (const auto& x : row.find("argv")->items) argv.push_back(x.text);
        if (argv.size() < 4 || argv[2] != "mgl" || argv[3] != "repair") continue;
        ++n;
        const std::string line = r7e::join(argv, " ");
        allMock = allMock && contains(line, "--provider mock");
    }
    return n;
}

void supportBlock(mgh::Report& r, const r7e::Entry& e, const fs::path& repo) {
    const Envelope res = e.run("support");  // US1-1: C always repairs, B never (RESAMPLES 400 through the overrides)
    if (!r.check(res.exit == 0, "E50-B00", "support: analyze exit 0: " + res.brief())) return;
    r.check(rr(res, "outcome") == "support" && rn(res, "primary/estimate") == 1.0 && rn(res, "primary/interval/0") == 1.0 &&
                rn(res, "primary/interval/1") == 1.0 && rn(res, "primary/p_raw") < 0.05 && rn(res, "primary/n") == 30 &&
                rr(res, "primary/test") == "sign_test",
            "E50-155", "US1-1 C always repairs, B never: support, estimate 1, raw p < 0.05: " + rr(res, "outcome"));
    // The runner's result validation (old RX.validate): the result-time p checks of `mg_evidence freeze result-p`.
    const fs::path f = e.args().work / "support-result.json";
    if (const auto* v = res.at("/result/result")) mgh::writeBytes(f, r7e::dump(*v));
    const Envelope p = e.evidence({"freeze", "result-p", f.string(), "--entry", "E50", "--registry",
                                   (repo / "scripts" / "experiments" / "multiplicity_registry.json").string()});
    r.check(p.exit == 0 && p.str("/result/outcome") == "ok", "E50-158", "result passes the runner's p validation: " + p.brief());
    // Three dev songs: items per code = the example and three re-seeded songs (old: 24 songs, 30 x 25).
    r.check(rn(res, "secondary/items") == 30 * 4 && rn(res, "secondary/reachable_codes") == 30 &&
                res.count("/result/result/secondary/not_seedable") == 1 &&
                rr(res, "secondary/not_seedable/c.json") == "jsonschema" &&
                rr(res, "secondary/item_set_sha256").size() == 64 &&
                res.count("/result/result/secondary/repairer_pin") == 2 &&
                !rr(res, "secondary/repairer_pin/src~1mgl~1repair_turn.cpp").empty() &&
                !rr(res, "secondary/repairer_pin/include~1midigenesis~1mgl~1repair_turn.h").empty(),
            "E50-159", "US3 items: example + 3 songs per code, non-plan code not seedable, pins: " + rr(res, "secondary/items"));
    bool mock = false;
    const int repairs = countRepairs(res.run, mock);
    r.check(repairs == 4 * 120 && mock, "E50-163", "one repair turn per item and arm, mock only: " + std::to_string(repairs));
    r.check(rn(res, "secondary/by_arm/A") == 0.0 && rn(res, "secondary/by_arm/B") == 0.0 && rn(res, "secondary/by_arm/C") == 1.0 &&
                rn(res, "secondary/by_arm/D") == 1.0 && res.count("/result/result/secondary/by_arm") == 4 &&
                rn(res, "secondary/collateral_proxy/D") == 1.0 && rn(res, "secondary/collateral_proxy/C") == 0.0,
            "E50-164", "US2 success by arm and the collateral proxy");
    std::vector<std::string> ids;
    if (const auto* v = res.at("/result/result/secondaries"))
        for (const auto& s : v->items) ids.push_back(r7e::text(s.find("id")));
    r.check(r7e::join(ids) == "E50.d_minus_c,E50.b_minus_a,E50.mcnemar_c_vs_b,E50.mcnemar_d_vs_c,E50.mcnemar_b_vs_a" &&
                rn(res, "secondaries/2/discordant_hi") == 120,
            "E50-167", "US2 secondaries with ids and raw p: " + r7e::join(ids));
    const auto pc = res.file("per-code.json");
    r.check(pc && pc->items.size() == 30 && r7e::text(pc->items[0].find("c_minus_b")) == "1.0", "E50-170",
            "per-code.json written");
    r.equal(res.integer("/result/result/overrides/RESAMPLES"), 400LL, "E50-OV1");
}

void plantedBlock(mgh::Report& r, const r7e::Entry& e) {
    Envelope res = e.run("varying");  // (k + len(origin)) % 3 picks hint+fix or fix only
    r.check(rr(res, "primary/test") == "cluster_mean_t" && rn(res, "primary/estimate") > 0 && rn(res, "primary/estimate") < 1 &&
                rn(res, "primary/p_raw") < 0.05 && rr(res, "outcome") == "support",
            "E50-173", "varying code means: validated cluster_mean_t, support: " + rr(res, "primary/estimate"));
    res = e.run("null");  // US1-2
    r.check(rr(res, "outcome") == "null" && rn(res, "primary/estimate") == 0.0 && rn(res, "primary/p_raw") == 1.0, "E50-177",
            "US1-2 identical B and C: null: " + rr(res, "primary/estimate"));
    res = e.run("contrary");  // US1-3
    r.check(rr(res, "outcome") == "contrary" && res.count("/result/result/secondary/negative_codes") == 30, "E50-180",
            "US1-3 C below B: contrary, codes named");
    res = e.run("too-few-codes");  // US1-4: 24 codes, the items stage stops
    r.check(res.exit == 0 && rr(res, "stop/outcome") == "not_estimable" && contains(rr(res, "stop/reason"), "24 reachable codes"),
            "E50-183", "US1-4: " + rr(res, "stop/reason") + " " + res.brief());
    res = e.run("missing-command");  // the catalog stage names the missing command
    r.check(res.exit == 0 && rr(res, "stop/outcome") == "not_estimable" && contains(rr(res, "stop/reason"), "mgl repair"),
            "E50-185", "missing command named: " + rr(res, "stop/reason") + " " + res.brief());
    res = e.run("drops");  // US3-1: (c.k03, pop) dropped, c.k07's example unreachable
    r.check(res.count("/result/result/secondary/dropped") == 1 && rn(res, "secondary/dropped/c.k03") == 1 &&
                r7e::join(res.strings("/result/result/secondary/unreachable")) == "c.k07" &&
                rn(res, "secondary/reachable_codes") == 29 && rn(res, "secondary/items") == 29 * 4 - 1,
            "E50-189", "US3-1 drops counted, a code without its example unreachable: " + rr(res, "secondary/items"));
    res = e.run("crash-worse");  // a crashed attempt (c.k05, rock, hint) and a worse outcome (c.k01, code)
    r.check(rr(res, "outcome") == "support" && res.count("/result/result/secondary/excluded") == 1 &&
                res.count("/result/exclusions") == 1 && rn(res, "primary/n_items") == 119 &&
                r7e::near(rn(res, "secondary/new_error_rate/A"), 4.0 / 120.0, 1e-12),
            "E50-192", "excluded attempt leaves the pairing; planted worse is a new error: " + rr(res, "primary/n_items"));
    res = e.run("raw-table");  // C13 raw table: varying means with the crashed attempt (old EP.raw_table_checks)
    const auto raw = res.file("raw.json");
    bool failed = false, okRows = false;
    if (raw && raw->find("rows"))
        for (const auto& row : raw->find("rows")->items) {
            const std::string unit = r7e::text(row.find("unit")), status = r7e::text(row.find("status"));
            failed = failed || (unit == "c.k05" && status == "technical_failure");
            okRows = okRows || status == "ok";
        }
    r.check(raw && r7e::text(raw->find("schema")) == "mg.multiverse.raw/1" && failed && okRows, "E50-RT1",
            "C13 raw table written with the failed unit as a technical failure");
    res = e.run("fallback");  // the runner's fallback switches the primary to the sign test
    r.check(rr(res, "primary/test") == "sign_test" && rr(res, "secondary/fallback_reason") == "method gate", "E50-206",
            "the runner's fallback switches the primary to the sign test");
}

void conditionBlocks(mgh::Report& r, const r7e::Entry& e) {
    // Condition 10: a repair reply without errors_after (required) fails with exit 5 naming the file.
    const fs::path base = e.build("support", "probe");
    int firstRepair = 0;
    for (const auto& row : r7e::Entry::listing(base)) {
        std::vector<std::string> argv;
        for (const auto& x : row.find("argv")->items) argv.push_back(x.text);
        if (argv.size() > 3 && argv[2] == "mgl" && argv[3] == "repair") {
            firstRepair = std::stoi(row.find("call")->text);
            break;
        }
    }
    r.check(firstRepair > 0, "E50-K00", "the support run lists repair calls");
    e.missingKey(r, "support", firstRepair,
                 "{\"ok\": true, \"result\": {\"info\": \"code\", \"provider_class\": \"mock\", \"cost_usd\": 0.0, "
                 "\"errors_before\": 1, \"outcome\": \"unchanged\"}}",
                 "E50-K01");
    // Condition 5 (ruling): a planted raising statistic gives the old not_run analysis_error record.
    Envelope res = e.analyze(e.build("support", "raise"), {"--mode", "dry"},
                             std::string("{\"RESAMPLES\":400,\"__raise\":\"ZeroDivisionError\"}"));
    r.check(res.exit == 1 && res.errorCode() == "entry.analysis_error" && startsWith(res.errorMessage(), "ZeroDivisionError"),
            "E50-R01", "a planted raise is exit 1 entry.analysis_error ZeroDivisionError: " + res.brief());
    res = e.analyze(e.build("support", "registered"), {"--mode", "registered"}, std::string("{\"RESAMPLES\":400}"));
    r.check(res.exit == 7 && res.errorCode() == "entry.refused.overrides_registered", "E50-R02",
            "test overrides are refused in registered mode: " + res.brief());
    res = e.analyze(e.build("support", "registered-codes"), {"--mode", "registered"}, std::string("{\"MAX_CODES\":3}"));
    r.check(res.exit == 7 && res.errorCode() == "entry.refused.overrides_registered", "E50-R03",
            "a bound on the inputs (MAX_CODES) is refused in registered mode too: " + res.brief());
}

void sourceBlock(mgh::Report& r, const r7e::Args& a, const fs::path& root) {
    // Old: mined codes read from the taxonomy; new: the planted root's taxonomy (read in place) lists codes.
    const auto tax = r7e::parse(mgh::readBytes(root / "tests" / "r6" / "mgl" / "taxonomy" / "taxonomy.json"));
    r.check(tax.find("codes") && !tax.find("codes")->items.empty(), "E50-209", "mined codes read from the taxonomy");
    const std::string text = mgh::readBytes(a.src / "scripts" / "experiments" / "e50" / "analysis.py");
    std::vector<std::string> found;
    for (const char* m : {"socket", "subprocess", "urllib", "http", "requests", "asyncio", "ssl"})
        if (contains(text, std::string("import ") + m) || contains(text, std::string("from ") + m + " ")) found.push_back(m);
    r.check(!text.empty() && found.empty(), "E50-214", "no network or process module imported: " + r7e::join(found));
}

// Old sites with no new assertion: the simulated studio's own stub and call-shape lines (the fake studio is removed).
[[maybe_unused]] const char* const kRetired[] = {"E50-052", "E50-062", "E50-079", "E50-085"};

}  // namespace

MG_TEST_MAIN_ARGS(r6_e50, int argc, char** argv) {
    const r7e::Args a = r7e::parseArgs(argc, argv, "e50");
    mgh::Report r("r6_e50");
    if (!r.check(a.error.empty(), "E50-ARGS", a.error)) return r.finish();
    r7e::Work work(a.work);
    const r7e::Entry e(a, "E50");
    e.verifyFixtures(r, "E50-F");
    rootRows(r, a, "E50-F.root");
    settingsBlock(r, e);
    const fs::path root = a.work / "root";
    plantRoot(a, "support", root);
    const r7e::Entry inside(inRoot(a, root), "E50");
    supportBlock(r, inside, a.src);
    plantedBlock(r, inside);
    inside.o10(r, "support", "E50-O10");
    conditionBlocks(r, inside);
    sourceBlock(r, a, root);
    std::printf("retired old sites (fake studio removed): %zu\n", sizeof kRetired / sizeof kRetired[0]);
    // Block 8 (MG-979 T029): the experiment registration is unchanged: `mg_evidence freeze check` verifies the sha256
    // pins of scripts/experiments/frozen.json on the repository (no write; a changed pinned file fails).
    {
        const auto fz = e.evidence({"freeze", "check", "--root", a.src.string()});
        r.check(fz.exit == 0, "E50-FRZ", "freeze check: " + fz.brief());
    }
    return r.finish();
}
