// research.r6_e32 (MG-792, R6-105; MG-980 Round 7 HE): the E32 near-duplicate guard calibration, fixture-fed.
// Converted from tests/r6/e32/test_e32.py (assertion map specs/980-*/evidence/test_e32.assertion-map.md). Each planted
// case of the old simulated studio (support, fold isolation of the threshold, null with the limit p, both contrary
// rules, not_estimable without fold B pairs, technical exclusions, the part 2 album counts) is a recorded run folder
// built from tests/r6/e32/recorded/ and analysed by `mg_evidence entry analyze --entry E32` as a subprocess. The
// recorded replies are the old simulator's, recorded by the MG-942 harness (tests/r6/e32/test_e32_entry.py) in the step
// list's MG-909 form; each case's planted root (the simulator's songs, fixtures and reuse pairs) is a
// recorded/roots/*.json. The route refusals stop at the route stage before any planting: they are graded by
// `entry analyze --stage route` on a planted catalog or a removed fixture. No studio process runs. Expected values are
// hand-written constants (the old test's hand computations to 1e-9).
#include "entry_cases.h"
#include "files.h"
#include "report.h"

#include "mg_test_main.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <string>
#include <system_error>
#include <vector>

namespace {

using r7e::Envelope;
namespace fs = std::filesystem;

// Old sites with no new assertion: the oracle-only checks of the old test (the runner's oracle validate(), now `freeze
// result-p`; chore C35's stripped copy of the Python module, which has no module left to strip: the old-vs-new byte
// comparison with RESAMPLES 200 on both sides is research.r7_equiv_e32's, and E32-C35 checks that the declared reason
// never enters the result) and the old simulated studio's check() stub and the old file's expect() helper (no assertion
// of their own, MG-980 T037). The E32 folds equal the E04 folds is E32-003 (MG-980 T038).
[[maybe_unused]] const char* const kRetired[] = {"E32-c35-stripped-module", "E32-sim-078", "E32-sim-194"};
const char* const kTypes[] = {"exact", "transpose", "re_rhythm", "inner_voice", "section_transplant"};

bool contains(const std::string& s, const std::string& p) { return s.find(p) != std::string::npos; }
std::string rr(const Envelope& e, const std::string& p) { return e.str("/result/result/" + p); }
double rn(const Envelope& e, const std::string& p) { return e.num("/result/result/" + p); }
bool close(double a, double b, double tol = 1e-9) { return std::fabs(a - b) <= tol; }

Envelope runCase(const r7e::Args& a, const std::string& name) { return r7e::rootedEntry(a, "E32", name).run(name, "out"); }

// R-surface (old line 216, "E32 folds equal the E04 folds"): the folds of an E32 result against the folds of an E04
// result, both computed by `mg_evidence entry analyze` (E04 on its own recorded all-found case,
// the extracted tests/r6/e04/recorded.tar.gz), never a copied list.
void foldsBlock(mgh::Report& r, const r7e::Args& a, const Envelope& res) {
    r7e::Args b = a;
    b.recorded = a.recorded.parent_path() / "e04";  // the extracted E04 recorded inputs beside E32's
    b.work = a.work / "e04-folds";
    b.plants.clear();
    b.aliases.clear();
    const Envelope e04 = r7e::rootedEntry(b, "E04", "all-found").run("all-found", "out");
    const std::vector<std::string> fa = res.strings("/result/result/secondary/folds/A");
    const std::vector<std::string> fb = res.strings("/result/result/secondary/folds/B");
    const std::vector<std::string> cal = e04.strings("/result/result/secondary/folds/calibration");
    const std::vector<std::string> test = e04.strings("/result/result/secondary/folds/test");
    r.check(e04.exit == 0 && fa.size() == 12 && fb.size() == 12 && fa == cal && fb == test, "E32-003",
            "E32 folds equal the E04 folds (A = calibration, B = test): A " + r7e::join(fa) + " B " + r7e::join(fb) +
                "; E04 " + e04.brief());
}

// The old test's catalog(drop): the complete route, a command or one parameter removed, or ('enum', t) a transform.
std::string catalog(const std::string& dropCmd, const std::string& dropParam) {
    struct Cmd {
        const char* id;
        std::vector<std::string> params;
    };
    const std::vector<Cmd> cmds = {{"lab plant", {"song", "transform", "level", "seed", "out"}},
                                   {"album create", {"file"}},
                                   {"album add-track", {"song", "id", "mgl"}},
                                   {"album duplicates", {"album"}},
                                   {"auto album", {"album_brief", "seed", "guard"}}};
    std::string out = "{\"ok\": true, \"result\": {\"commands\": [";
    bool firstCmd = true;
    for (const auto& c : cmds) {
        if (dropCmd == c.id && dropParam.empty()) continue;
        out += std::string(firstCmd ? "" : ", ") + "{\"id\": \"" + c.id + "\", \"params_schema\": {\"properties\": {";
        firstCmd = false;
        bool firstParam = true;
        for (const auto& p : c.params) {
            if (dropCmd == c.id && dropParam == p) continue;
            out += std::string(firstParam ? "" : ", ") + "\"" + p + "\": {";
            firstParam = false;
            if (std::string(c.id) == "lab plant" && p == "transform") {
                out += "\"enum\": [";
                bool firstType = true;
                for (const char* t : kTypes) {
                    if (dropCmd == "enum" && dropParam == t) continue;
                    out += std::string(firstType ? "" : ", ") + "\"" + t + "\"";
                    firstType = false;
                }
                out += "]";
            }
            out += "}";
        }
        out += "}}}";
    }
    return out + "]}}";
}

void settingsBlock(mgh::Report& r, const r7e::Entry& e) {
    const Envelope d = e.describe();
    const std::string c = "/result/constants/";
    r.check(d.exit == 0 && r7e::join(d.strings(c + "TYPES/value")) == "exact,transpose,re_rhythm,inner_voice,section_transplant" &&
                r7e::join(d.strings(c + "PLANT_SEEDS/value")) == "20261203,20261204" && close(d.num(c + "MU/value"), 0.8) &&
                close(d.num(c + "D_MDE/value"), 0.52) && d.integer(c + "FOLD_SEED/value") == 20261203,
            "E32-001", "pinned types, seeds, mu, MDE and the E04 fold seed: " + d.brief());
    r.check(contains(d.str(c + "RAW_TABLE_NOT_REPRESENTABLE/value"), "not a signed paired difference"), "E32-002",
            "C35 raw-table reason declared: " + d.str(c + "RAW_TABLE_NOT_REPRESENTABLE/value"));
    const std::string steps = mgh::readBytes(e.args().src / "scripts/experiments/e32/analysis.py");
    bool clean = !steps.empty();
    for (const char* m : {"socket", "subprocess", "urllib", "http", "requests", "asyncio", "ssl"})
        clean = clean && !contains(steps, std::string("\nimport ") + m) && !contains(steps, std::string("\nfrom ") + m);
    r.check(clean, "E32-180", "no network or process module imported by the step list");
}

void routeBlock(mgh::Report& r, const r7e::Args& a) {
    // US2 (T005): every missing route item refuses the run at the route stage, naming it, before any other call.
    const r7e::Entry e = r7e::rootedEntry(a, "E32", "support");
    struct Drop {
        std::string cmd, param, name;
    };
    std::vector<Drop> drops = {{"auto album", "", "auto album"},           {"auto album", "guard", "auto album --guard"},
                               {"album add-track", "song", "album add-track --song"}, {"album create", "", "album create"},
                               {"album duplicates", "", "album duplicates"}, {"lab plant", "", "lab plant"}};
    for (const char* t : kTypes) drops.push_back({"enum", t, std::string("lab plant --transform ") + t});
    int n = 0;
    for (const auto& d : drops) {
        const auto run = e.build("support", "route-" + std::to_string(++n));
        mgh::writeBytes(run / "recorded" / "call-0001.json", catalog(d.cmd, d.param));
        r7e::Entry::relist(run);
        const Envelope res = e.analyze(run, {"--mode", "dry", "--stage", "route"}, std::string("{\"RESAMPLES\":200}"));
        r.check(res.exit == 0 && rr(res, "outcome") == "not_run" && rr(res, "reason").rfind("route_missing:", 0) == 0 &&
                    contains(rr(res, "reason"), d.name),
                "E32-010-" + std::to_string(n), "refusal names " + d.name + ": " + rr(res, "reason") + " " + res.brief());
    }
    // The complete catalog passes the route stage.
    auto run = e.build("support", "route-pass");
    Envelope res = e.analyze(run, {"--mode", "dry", "--stage", "route"}, std::string("{\"RESAMPLES\":200}"));
    r.check(res.exit == 0 && rr(res, "route") == "passed", "E32-011", "the complete route passes: " + res.brief());
    // A missing reuse fixture refuses the run.
    std::error_code ec;
    fs::remove(e.args().src / "tests/fixtures/r6/album-reuse/pairs.json", ec);
    run = e.build("support", "route-no-fixture");
    res = e.analyze(run, {"--mode", "dry", "--stage", "route"}, std::string("{\"RESAMPLES\":200}"));
    r.check(rr(res, "outcome") == "not_run" && contains(rr(res, "reason"), "fixture tests/fixtures/r6/album-reuse/pairs.json"),
            "E32-012", "missing reuse fixture refuses: " + rr(res, "reason"));
}

void supportBlock(mgh::Report& r, const r7e::Args& a) {
    const r7e::Entry e = r7e::rootedEntry(a, "E32", "support");
    const Envelope res = e.run("support", "out");  // US1 (T007-T010)
    if (!r.check(res.exit == 0, "E32-B00", "support: analyze exit 0: " + res.brief())) return;
    r.check(rr(res, "outcome") == "support", "E32-020", "support case: " + rr(res, "outcome") + " " + rr(res, "reason"));
    r.check(rn(res, "primary/thresholds/A") == 0.95 && rn(res, "primary/thresholds/B") == 0.95, "E32-021",
            "k = 0.95 on both folds (5/100 reuse at >= 0.95)");
    // Hand computation: 3 songs (the first three of fold A) at recall 0.8, 21 at 0.9.
    const double m = (3 * 0.8 + 21 * 0.9) / 24;
    const double sd = std::sqrt((3 * (0.8 - m) * (0.8 - m) + 21 * (0.9 - m) * (0.9 - m)) / 23);
    r.check(close(rn(res, "primary/estimate"), 0.8875) && close(m, 0.8875), "E32-022",
            "mean per-song recall 0.8875: " + rr(res, "primary/estimate"));
    r.check(rn(res, "primary/p_raw") > 0 && rn(res, "primary/p_raw") < 1e-10, "E32-023",
            "one-sided t p (t = " + std::to_string((m - 0.8) / (sd / std::sqrt(24.0))) + ", 23 df): " + rr(res, "primary/p_raw"));
    r.check(close(rn(res, "primary/mde"), 0.52 * sd), "E32-024", "MDE = 0.52 x per-song SD: " + rr(res, "primary/mde"));
    const double lo = rn(res, "primary/interval/0"), hi = rn(res, "primary/interval/1");
    r.check(close((lo + hi) / 2, m) && lo < 0.8875 && 0.8875 < hi, "E32-025", "t interval around the mean");
    // Wilson upper bound of 10 of 200 (z 1.959964).
    const double z = 1.959963984540054, ph = 10.0 / 200, nn = 200;
    const double upper = (ph + z * z / (2 * nn) + z * std::sqrt(ph * (1 - ph) / nn + z * z / (4 * nn * nn))) / (1 + z * z / nn);
    r.check(res.integer("/result/result/secondary/false_flag_reuse/k") == 10 &&
                res.integer("/result/result/secondary/false_flag_reuse/n") == 200 &&
                close(rn(res, "secondary/false_flag_reuse/wilson/1"), upper, 1e-6) && rn(res, "secondary/false_flag_reuse/wilson/1") <= 0.1,
            "E32-026", "false flags 10/200, Wilson upper <= 0.1: " + rr(res, "secondary/false_flag_reuse/wilson/1"));
    const std::string t = "/result/result/secondary/recall_by_type/";
    r.check(res.integer(t + "re_rhythm/k") == 24 && res.integer(t + "re_rhythm/n") == 48 && res.integer(t + "inner_voice/k") == 45 &&
                res.integer(t + "exact/k") == 48,
            "E32-027", "recall by type: re_rhythm 24/48, inner_voice 45/48, exact 48/48");
    double sign = NAN, mc = NAN;
    long long mcn = -1;
    for (std::size_t i = 0; i < res.count("/result/result/secondaries"); ++i) {
        const std::string p = "secondaries/" + std::to_string(i) + "/";
        if (rr(res, p + "id") == "E32.secondary.sign_test_recall_above_0_8") sign = rn(res, p + "p_raw");
        if (rr(res, p + "id") == "E32.secondary.mcnemar_guard_vs_reference") {
            mc = rn(res, p + "p_raw");
            mcn = res.integer("/result/result/" + p + "n");
        }
    }
    // Sign test of 21 positive differences (3 ties dropped): 2^-21.
    r.check(close(sign, std::pow(2.0, -21), 1e-12), "E32-028", "sign test reported: p 2^-21");
    r.check(mcn == 240 && close(mc, 1.0), "E32-029", "reference flags the same copies (score >= 1.5): McNemar n 240, p 1");
    r.check(rr(res, "secondary/fingerprint_detector/status") == "not_estimable", "E32-030", "fingerprint absent -> not_estimable");
    const fs::path f = a.work / "e32-result-p.json";
    const auto* result = res.at("/result/result");
    mgh::writeBytes(f, result ? mgh::canonical(*result) : std::string("{}"));
    const Envelope rp = e.evidence({"freeze", "result-p", f.string(), "--entry", "E32", "--root", a.src.string()});
    r.check(rp.exit == 0 && rp.count("/result/problems") == 0, "E32-031", "the result passes the runner's p-value rules: " + rp.brief());
    const std::string text = result ? r7e::dump(*result) : std::string();
    r.check(!text.empty() && !contains(text, e.args().src.generic_string()) && !contains(text, res.run.generic_string()),
            "E32-032", "no temporary absolute path in the result (FR-013)");
    // Chore C35: the declared raw-table reason is a describe constant for the manifest only; it never enters result.json.
    const std::string why = e.describe().str("/result/constants/RAW_TABLE_NOT_REPRESENTABLE/value");
    r.check(!why.empty() && !text.empty() && !contains(text, why), "E32-C35",
            "C35: the declared raw-table reason does not enter the result");
    foldsBlock(r, a, res);
    int plants = 0;
    bool related = false;
    for (const auto& row : r7e::Entry::listing(res.run)) {
        const auto* argv = row.find("argv");
        if (!argv) continue;
        plants += argv->items.size() >= 4 && argv->items[2].text == "lab" && argv->items[3].text == "plant";
        for (const auto& x : argv->items) related = related || contains(x.text, "reuse-related");
    }
    r.check(!related, "E32-033", "related-by-construction pair never used (FR-009)");
    const auto* up = res.at("/result/result/secondary/rt_c18_1/upheld");
    r.check(up && up->kind == mgh::JsonValue::Kind::Bool && !up->boolean &&
                rn(res, "secondary/rt_c18_1/auc_near_duplicate_vs_shared_bible") > 0.6,
            "E32-034", "RT-C18-1 AUC: " + rr(res, "secondary/rt_c18_1/auc_near_duplicate_vs_shared_bible"));
    r.check(plants == 240, "E32-035", "240 plants (24 x 5 x 2): " + std::to_string(plants));
    e.o10(r, "support", "E32-O10");
    // Condition 10: the first `album duplicates` reply without its required report would be the K01 site; the guard
    // reply sits after the 11 album steps of main-01, so the catalog reply (call 1, its required commands) is used.
    e.missingKey(r, "support", 1, "{\"ok\": true, \"result\": {}}", "E32-K01");
    Envelope rx = e.analyze(e.build("support", "raise"), {"--mode", "dry"},
                            std::string("{\"RESAMPLES\":200,\"__raise\":\"KeyError\"}"));
    r.check(rx.exit == 1 && rx.errorCode() == "entry.analysis_error" && rx.errorMessage().rfind("KeyError", 0) == 0,
            "E32-R01", "a planted raise is exit 1 entry.analysis_error KeyError: " + rx.brief());
    rx = e.analyze(e.build("support", "registered"), {"--mode", "registered"}, std::string("{\"RESAMPLES\":200}"));
    r.check(rx.exit == 7, "E32-R02", "test overrides are refused in registered mode: " + rx.brief());
}

void otherBlock(mgh::Report& r, const r7e::Args& a) {
    Envelope res = runCase(a, "fold-isolation");  // US1 scenario 4
    r.check(rn(res, "primary/thresholds/A") == 0.95 && close(rn(res, "primary/thresholds/B"), 95.0 / 200), "E32-040",
            "k_A from fold A only; k_B = 0.475 (5/100 at >= 0.475)");
    res = runCase(a, "null-limit");
    r.check(rr(res, "outcome") == "null" && rn(res, "primary/p_raw") == 1.0 && contains(rr(res, "primary/note"), "limit p"),
            "E32-042", "all recalls 0.8: null with limit p 1: " + rr(res, "outcome"));
    res = runCase(a, "contrary-type");
    r.check(rr(res, "outcome") == "contrary" && contains(rr(res, "reason"), "section_transplant"), "E32-044",
            "type missed -> contrary: " + rr(res, "reason"));
    res = runCase(a, "contrary-false-flags");
    r.check(rr(res, "outcome") == "contrary" && contains(rr(res, "reason"), "false-flag") &&
                res.integer("/result/result/secondary/false_flag_reuse/k") == 25,
            "E32-046", "false-flag 25/200 -> contrary: " + rr(res, "reason"));
    const r7e::Entry nb = r7e::rootedEntry(a, "E32", "no-fold-b");
    res = nb.run("no-fold-b", "out");
    r.check(rr(res, "outcome") == "not_estimable" && contains(rr(res, "reason"), "fold B") &&
                res.count("/result/result/coverage") > 0,
            "E32-048", "no reuse pairs in fold B -> not_estimable: " + rr(res, "reason"));
    const fs::path f = a.work / "e32-ne-result-p.json";
    const auto* result = res.at("/result/result");
    mgh::writeBytes(f, result ? mgh::canonical(*result) : std::string("{}"));
    const Envelope rp = nb.evidence({"freeze", "result-p", f.string(), "--entry", "E32", "--root", a.src.string()});
    r.check(rp.exit == 0 && rp.count("/result/problems") == 0, "E32-049", "not_estimable passes validation: " + rp.brief());

    res = runCase(a, "technical-exclusions");  // FR-008: fold A[5] transpose seed 1 crashed, B[0] refused, A[6] unmeasured
    bool timeout = false;
    for (std::size_t i = 0; i < res.count("/result/exclusions"); ++i)
        timeout = timeout || (res.str("/result/exclusions/" + std::to_string(i) + "/unit") == "main-15|transpose|20261203" &&
                              res.str("/result/exclusions/" + std::to_string(i) + "/reason") == "timeout");
    r.check(timeout, "E32-050", "a crashed plant is excluded as timeout and listed");
    r.check(res.integer("/result/result/primary/n") == 23 &&
                r7e::join(res.strings("/result/result/secondary/songs_without_positives")) == "main-02",
            "E32-052", "a song with every plant refused leaves the primary: n " + rr(res, "primary/n"));
    bool unmeasured = false;
    for (std::size_t i = 0; i < res.count("/result/result/secondary/excluded"); ++i)
        unmeasured = unmeasured || rr(res, "secondary/excluded/" + std::to_string(i) + "/reason") == "pair not measured by the guard";
    r.check(unmeasured, "E32-054", "an unmeasured pair is excluded, not scored");

    res = runCase(a, "part-2");  // US3 (T013)
    const std::string al = "secondary/album_loop/";
    r.check(res.integer("/result/result/" + al + "paired_briefs") == 4 && res.integer("/result/result/" + al + "excluded_runs") == 1,
            "E32-060", "4 paired briefs, 1 excluded run");
    double est = NAN, p = NAN;
    for (std::size_t i = 0; i < res.count("/result/result/secondaries"); ++i) {
        const std::string b = "secondaries/" + std::to_string(i) + "/";
        if (rr(res, b + "id") == "E32.secondary.album_dup_guard_on_vs_off") {
            est = rn(res, b + "estimate");
            p = rn(res, b + "p_raw");
        }
    }
    // Exact two-sided Wilcoxon of (-2, -2, -2, 0): the zero dropped, three equal ranks, p = 2 x 1/8.
    r.check(close(est, -2.0) && close(p, 0.25), "E32-062", "HL -2, Wilcoxon p 0.25");
    int autos = 0;
    bool offline = true;
    for (const auto& row : r7e::Entry::listing(res.run)) {
        const auto* argv = row.find("argv");
        if (!argv || argv->items.size() < 4 || argv->items[2].text != "auto" || argv->items[3].text != "album") continue;
        ++autos;
        bool guard = false, prov = false;
        for (std::size_t i = 0; i + 1 < argv->items.size(); ++i) {
            guard = guard || argv->items[i].text == "--guard";
            prov = prov || (argv->items[i].text == "--provider" && argv->items[i + 1].text == "offline");
        }
        offline = offline && guard && prov;
    }
    r.check(autos == 24 && offline, "E32-064", "24 album-loop runs (4 x 2 x 3), offline provider, guard named");
}


// MG-1111: the E32 step list's album step (`album check` on the run's project after a successful `auto album`, unit
// <unit>|album, step album). Planted into the built part-2 case (recorded before the step existed): one album call after
// every auto_album call that is followed by its duplicates call, as new recorded calls numbered after the last. A step
// list with the album step grades as the one without it; a refused album call is one more exclusion and nothing else;
// an album call before its auto_album is a step-list mismatch.
mgh::JsonValue jText(const std::string& t, mgh::JsonValue::Kind k = mgh::JsonValue::Kind::String) {
    mgh::JsonValue v;
    v.kind = k;
    v.text = t;
    return v;
}

// Plants the album calls; refuse: the 0-based album call answered with exit 7; early: the first album call goes before
// its auto_album. Returns the number of album calls planted.
int plantAlbumSteps(const fs::path& run, int refuse, bool early) {
    mgh::JsonValue steps = mgh::parseJson(mgh::readBytes(run / "steps.json"));
    auto& calls = steps.members["calls"].items;
    std::vector<mgh::JsonValue> rows;
    {
        const std::string t = mgh::readBytes(run / "recorded" / "index.jsonl");
        std::size_t at = 0;
        while (at < t.size()) {
            auto nl = t.find('\n', at);
            if (nl == std::string::npos) nl = t.size();
            std::string line = t.substr(at, nl - at);
            if (!line.empty() && line.back() == '\r') line.pop_back();
            if (!line.empty()) rows.push_back(mgh::parseJson(line));
            at = nl + 1;
        }
    }
    long long last = 0;
    for (const auto& c : calls) last = std::max(last, std::stoll(c.find("call")->text));
    std::vector<mgh::JsonValue> out;
    int planted = 0;
    for (std::size_t i = 0; i < calls.size(); ++i) {
        const auto& c = calls[i];
        const std::string unit = c.find("unit")->text;
        const bool album = c.find("step")->text == "auto_album" && i + 1 < calls.size() &&
                           calls[i + 1].find("unit")->text == unit + "|duplicates";
        if (!album) {
            out.push_back(c);
            continue;
        }
        const long long n = ++last;
        mgh::JsonValue a;
        a.kind = mgh::JsonValue::Kind::Object;
        a.members["call"] = jText(std::to_string(n), mgh::JsonValue::Kind::Number);
        a.members["step"] = jText("album");
        a.members["unit"] = jText(unit + "|album");
        if (early && planted == 0) {
            out.push_back(a);
            out.push_back(c);
        } else {
            out.push_back(c);
            out.push_back(a);
        }
        // the index row: the auto_album row's form with the album check argv on the same project
        mgh::JsonValue row;
        for (const auto& r : rows)
            if (r.find("call") && r.find("call")->text == c.find("call")->text) row = r;
        std::string project;
        const auto& argv = row.members["argv"].items;
        for (std::size_t k = 0; k + 1 < argv.size(); ++k)
            if (argv[k].text == "--project") project = argv[k + 1].text;
        mgh::JsonValue av;
        av.kind = mgh::JsonValue::Kind::Array;
        for (const char* x : {"midigenesis_ws", "studio", "album", "check", "--project"}) av.items.push_back(jText(x));
        av.items.push_back(jText(project));
        const std::string path = "recorded/call-" + std::to_string(n) + ".json";
        const bool refused = planted == refuse;
        const std::string bytes = refused ? R"({"ok": false, "error": {"code": "ws.album.none"}})" : R"({"ok": true, "result": {"outcome": "pass"}})";
        mgh::writeBytes(run / path, bytes);
        row.members["argv"] = av;
        row.members["call"] = jText(std::to_string(n), mgh::JsonValue::Kind::Number);
        row.members["seq"] = jText(std::to_string(n), mgh::JsonValue::Kind::Number);
        row.members["exit"] = jText(refused ? "7" : "0", mgh::JsonValue::Kind::Number);
        row.members["path"] = jText(path);
        row.members["sha256"] = jText(mgh::sha256Hex(bytes));
        rows.push_back(row);
        ++planted;
    }
    calls = out;
    mgh::writeBytes(run / "steps.json", mgh::canonical(steps));
    std::string idx;
    for (const auto& r : rows) idx += mgh::canonical(r) + "\n";
    mgh::writeBytes(run / "recorded" / "index.jsonl", idx);
    return planted;
}

std::string canonAt(const Envelope& e, const std::string& ptr) {
    const auto* v = e.at(ptr);
    return v ? mgh::canonical(*v) : std::string("(missing)");
}

void albumStepBlock(mgh::Report& r, const r7e::Args& a) {
    const r7e::Entry e = r7e::rootedEntry(a, "E32", "part-2");
    const Envelope plain = e.run("part-2", "alb-plain");
    const fs::path ok = e.build("part-2", "alb-ok");
    const int n = plantAlbumSteps(ok, -1, false);
    const Envelope withStep = e.analyzeCase("part-2", ok);
    r.check(plain.exit == 0 && withStep.exit == 0 && n == 23 && canonAt(withStep, "/result/result") == canonAt(plain, "/result/result") &&
                canonAt(withStep, "/result/exclusions") == canonAt(plain, "/result/exclusions"),
            "E32-070", "a step list with " + std::to_string(n) + " album steps grades as the one without them: " + withStep.brief());
    const fs::path ref = e.build("part-2", "alb-refused");
    (void)plantAlbumSteps(ref, 0, false);
    const Envelope refused = e.analyzeCase("part-2", ref);
    const auto* ex0 = plain.at("/result/exclusions");
    const auto* ex1 = refused.at("/result/exclusions");
    bool oneMore = ex0 && ex1 && ex1->items.size() == ex0->items.size() + 1;
    bool albumUnit = false;
    if (ex1)
        for (const auto& x : ex1->items)
            albumUnit = albumUnit || (x.find("unit") && contains(x.find("unit")->text, "|album") &&
                                      x.find("reason") && contains(x.find("reason")->text, "refused exit 7"));
    r.check(refused.exit == 0 && oneMore && albumUnit && canonAt(refused, "/result/result") == canonAt(plain, "/result/result"),
            "E32-071", "a refused album step is one more exclusion (<unit>|album) and the grade is unchanged: " + refused.brief());
    const fs::path early = e.build("part-2", "alb-early");
    (void)plantAlbumSteps(early, -1, true);
    const Envelope bad = e.analyzeCase("part-2", early);
    r.check(bad.exit != 0 && bad.errorCode() == "entry.validation.steps", "E32-072",
            "an album step before its auto_album is a step-list mismatch: " + bad.brief());
}
}  // namespace

MG_TEST_MAIN_ARGS(r6_e32, int argc, char** argv) {
    const r7e::Args a = r7e::parseArgs(argc, argv, "e32");
    mgh::Report r("r6_e32");
    if (!r.check(a.error.empty(), "E32-ARGS", a.error)) return r.finish();
    r7e::Work work(a.work);
    const r7e::Entry e(a, "E32");
    e.verifyFixtures(r, "E32-F");
    r7e::verifyRoots(r, a, "E32-F");
    settingsBlock(r, e);
    supportBlock(r, a);
    otherBlock(r, a);
    routeBlock(r, a);
    albumStepBlock(r, a);
    std::printf("retired old sites: %zu\n", sizeof kRetired / sizeof kRetired[0]);
    return r.finish();
}
