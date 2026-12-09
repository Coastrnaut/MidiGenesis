// research.r6_e57 (MG-812, R6-221; MG-977 Round 7 HE): the E57 descriptive re-measurement, LLM plan vs the parser-only
// route, fixture-fed. Converted from tests/r6/e57/test_e57.py (assertion map specs/977-mg-977-convert-entry-tests-e63-
// e57-e52-e31-e03-e64/evidence/test_e57.assertion-map.md). Each simulated-studio case of the old test (a planted
// realised-key miss, no plant, a P-hint key change, a crashed stand-in, recorded sources absent) is a recorded run
// folder built from tests/r6/e57/recorded/ (the step list's recording of the old simulated studio in the MG-936
// equivalence harness, research.r7_equiv_e57) inside its planted root (recorded/roots: the synthetic 30-prompt MG-286
// cell corpus, the tuning sidecar and prompts) and analysed by `mg_evidence entry analyze --entry E57` as a subprocess.
// No studio process runs. Expected values are hand-written constants. The bounded real-binary dry run is
// research.r6_e57_dry_run (test_e57_dry_run.cpp).
#include "entry_cases.h"
#include "files.h"
#include "report.h"

#include "mg_test_main.h"

#include <cstdio>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace {

using r7e::Envelope;

// Old sites with no new assertion: the simulated studio's own asserts and the step list's derangement (Python
// step-list code, checked by research.r7_equiv_e57).
[[maybe_unused]] const char* const kRetired[] = {"E57-110", "E57-191"};

bool contains(const std::string& s, const std::string& p) { return s.find(p) != std::string::npos; }
std::string rr(const Envelope& e, const std::string& p) { return e.str("/result/result/" + p); }
double rn(const Envelope& e, const std::string& p) { return e.num("/result/result/" + p); }
long long ri(const Envelope& e, const std::string& p) { return e.integer("/result/result/" + p); }
const mgh::JsonValue* at(const std::optional<mgh::JsonValue>& doc, const std::string& p) {
    return doc ? r7e::pointer(*doc, p) : nullptr;
}
long long ai(const std::optional<mgh::JsonValue>& doc, const std::string& p) {
    const auto* v = at(doc, p);
    return v && v->kind == mgh::JsonValue::Kind::Number ? std::stoll(v->text) : -1;
}
double an(const std::optional<mgh::JsonValue>& doc, const std::string& p) {
    const auto* v = at(doc, p);
    return v && v->kind == mgh::JsonValue::Kind::Number ? std::stod(v->text) : -1.0;
}

void settingsBlock(mgh::Report& r, const r7e::Entry& e) {
    const Envelope d = e.describe();
    const std::string c = "/result/constants/";
    r.check(d.exit == 0 && d.integer(c + "RANDOM_PLANS/value") == 30 && d.str(c + "RANDOM_SEEDS/value/0") == "2026" &&
                d.str(c + "RANDOM_SEEDS/value/1") == "7" &&
                r7e::join(d.strings(c + "STAND_INS/value")) == "P-text,P-hint,A0,A1,A2,A3",
            "E57-188", "E57 sizes: 30 random plans per seed 2026 and 7; six stand-ins: " + d.brief());
    const std::string steps = mgh::readBytes(e.args().src / "scripts/experiments/e57/analysis.py");
    bool clean = !steps.empty();
    for (const char* m : {"socket", "subprocess", "urllib", "http", "requests", "asyncio", "ssl"})
        clean = clean && !contains(steps, std::string("\nimport ") + m) && !contains(steps, std::string("\nfrom ") + m);
    r.check(clean, "E57-252", "no network or process module imported by the step list");
}

void supportBlock(mgh::Report& r, const r7e::Args& a) {
    const r7e::Entry e = r7e::rootedEntry(a, "E57", "support");
    const Envelope res = e.run("support", "out");  // US1-1: claude-direct-mgl P001 at 2026 misses the key
    if (!r.check(res.exit == 0, "E57-B00", "support: analyze exit 0: " + res.brief())) return;
    // 27 of 30 direct plans meet the key (P001 planted, P029 and P030 failed cells); P-hint meets it on the 24 prompts
    // whose tonic has no accidental; b = 5 and c = 2 from those two sets, written out.
    r.check(rr(res, "outcome") == "support" && ri(res, "primary/n_units") == 30 && r7e::near(rn(res, "primary/estimate"), 0.9, 1e-6) &&
                r7e::near(rn(res, "primary/hint_stand_in/estimate"), 0.8, 1e-6) && res.count("/result/result/primary/interval") == 2 &&
                ri(res, "primary/b") == 5 && ri(res, "primary/c") == 2 && !res.has("/result/result/primary/p_raw") &&
                rr(res, "primary/mde").rfind("not_applicable", 0) == 0,
            "E57-205", "US1-1 primary at seed 2026 with Wilson intervals and exact b, c: " + rr(res, "primary/estimate"));
    r.check(ri(res, "primary/per_protocol/n") == 28, "E57-210", "US1-2 failed cells not satisfied ITT, absent per protocol");
    r.equal(r7e::join(res.keys("/result/written")), std::string("comparisons.json,controls.json,realisations.json,x8.json"),
            "E57-211");
    const auto x8 = res.file("x8.json");
    bool rows = x8 && x8->kind == mgh::JsonValue::Kind::Array && x8->items.size() >= 2;
    std::set<long long> values;
    if (rows) {
        const auto& first = x8->items[0];
        rows = first.find("decisive") && first.find("decisive")->boolean && first.find("agrees") && first.find("agrees")->boolean;
        for (std::size_t i = 1; i < x8->items.size(); ++i) {
            const auto& x = x8->items[i];
            rows = rows && !(x.find("decisive") && x.find("decisive")->boolean) && !r7e::text(x.find("cause")).empty();
            values.insert(std::stoll("0" + r7e::text(x.find("x8"))));
        }
    }
    r.check(rows && values == std::set<long long>{20, 10, 2}, "E57-213", "X8 rows beside, one decisive");
    const auto cmp = res.file("comparisons.json");  // US2-1
    int direct = 0;
    bool localN = true;
    std::set<std::pair<std::string, std::string>> local;
    const mgh::JsonValue* a0 = nullptr;
    if (cmp)
        for (const auto& x : cmp->items) {
            const std::string arm = r7e::text(x.find("arm"));
            direct += arm == "claude-direct-mgl";
            if (r7e::text(x.find("provider")) == "local") {
                local.insert({arm, r7e::text(x.find("seed"))});
                localN = localN && r7e::text(r7e::pointer(x, "/itt/n")) == "1";
            }
            if (arm == "claude-tools" && r7e::text(x.find("against")) == "A0") a0 = &x;
        }
    r.check(direct == 12 &&
                local == std::set<std::pair<std::string, std::string>>{{"local-llm", "2026"}, {"local-llm", "99"},
                                                                         {"local-llm", "7"}, {"local-llm-tools", "99"}} &&
                localN,
            "E57-216", "US2-1 every LLM arm vs six stand-ins per seed; local rows only at Qwen seeds, never pooled");
    r.check(a0 && r7e::text(r7e::pointer(*a0, "/itt/arm_met")) == "30" && r7e::text(r7e::pointer(*a0, "/itt/against_met")) == "30" &&
                r7e::text(r7e::pointer(*a0, "/itt/b")) == "0",
            "E57-222", "claude-tools vs A0: 30 and 30 met, b 0");
    const auto ctl = res.file("controls.json");  // US2-2/3
    const long long plans = ai(ctl, "/shuffled/arms/claude-tools/plans");
    r.check(plans == 30 && an(ctl, "/shuffled/arms/claude-tools/mean_difference") > 0 &&
                ai(ctl, "/shuffled/arms/claude-tools/positive") + ai(ctl, "/shuffled/arms/claude-tools/zero") +
                        ai(ctl, "/shuffled/arms/claude-tools/negative") == 30,
            "E57-225", "US2-2 matched minus deranged share per plan");
    const double tempo = an(ctl, "/random/2026/attributes/tempo/rate");
    r.check(ai(ctl, "/random/2026/kept") == 30 && ai(ctl, "/random/2026/attempts") > 30 &&
                ai(ctl, "/random/2026/attributes/key/judged") == 900 && tempo >= 0 && tempo < 0.2,
            "E57-228", "US2-3 random baseline, 7/8 plans dropped");
    // US2-4: the stand-ins miss the key on the six prompts whose tonic has an accidental (tuning sidecar).
    r.check(r7e::join(res.keys("/result/result/secondary/key_misses/P-text|2026")) == "hyphenated_accidental" &&
                ri(res, "secondary/key_misses/P-text|2026/hyphenated_accidental") == 6,
            "E57-231", "US2-4 stand-in misses classified");
    r.check(ri(res, "secondary/genre/P-hint|2026/stated") == 30 && ri(res, "secondary/genre/P-text|2026/met") == 0 &&
                rr(res, "secondary/genre_llm").rfind("not_estimable", 0) == 0,
            "E57-232", "genre for stand-ins only");
    r.check(ri(res, "secondary/by_construction/claude-tools/tempo/met") == 30 &&
                ri(res, "secondary/by_construction/claude-tools/tempo/stated") == 30 &&
                r7e::join(res.keys("/result/result/secondary/by_construction/claude-tools/tempo")) == "met,stated" &&
                ri(res, "secondary/by_construction/claude-tools/metre/stated") == 2,
            "E57-236", "tempo/metre by construction");
    r.check(res.count("/result/result/secondary/excluded") == 1 &&
                rr(res, "secondary/excluded/0/id") == "cell:MG-286:local-llm:P003:7",
            "E57-238", "sha256 mismatch excluded and listed: " + rr(res, "secondary/excluded/0/id"));
}

void otherBlock(mgh::Report& r, const r7e::Args& a) {
    Envelope res = r7e::rootedEntry(a, "E57", "hint-key").run("hint-key", "out");  // US1-3
    r.check(rr(res, "outcome") == "contrary" && contains(rr(res, "reason"), "P004@2026"), "E57-241",
            "P-hint key change -> contrary: " + rr(res, "reason"));
    res = r7e::rootedEntry(a, "E57", "crash").run("crash", "out");
    bool excluded = false;
    if (const auto* x = res.at("/result/exclusions"))
        for (const auto& row : x->items) excluded = excluded || contains(r7e::text(row.find("unit")), "A2:P010");
    r.check(rr(res, "outcome") == "not_estimable" && excluded, "E57-243",
            "a crashed stand-in is excluded and leaves the census incomplete: " + rr(res, "reason"));
    res = r7e::rootedEntry(a, "E57", "sources-absent").run("sources-absent", "out");  // US1-4
    r.check(rr(res, "outcome") == "not_estimable" && r7e::Entry::listing(res.run).empty(), "E57-247",
            "US1-4 sources absent -> not_estimable, no studio call: " + rr(res, "reason"));
    res = r7e::rootedEntry(a, "E57", "plain").run("plain", "out");
    r.check(rr(res, "outcome") == "support" && r7e::near(rn(res, "primary/estimate"), 28.0 / 30.0, 1e-6), "E57-249",
            "no planted miss: 28 of 30 direct plans meet the key: " + rr(res, "primary/estimate"));
}

void conditionBlocks(mgh::Report& r, const r7e::Args& a) {
    const r7e::Entry e = r7e::rootedEntry(a, "E57", "support");
    e.o10(r, "support", "E57-O10");
    // Condition 10: the first adherence reply (call 2, after the cell's snapshot) without its required result keys.
    e.missingKey(r, "support", 2, "{\"ok\": true, \"result\": {}}", "E57-K01");
    // Condition 5: a planted raise through the test-mode hook.
    Envelope res = e.analyze(e.build("support", "raise"), {"--mode", "dry"}, std::string("{\"__raise\":\"KeyError\"}"));
    r.check(res.exit == 1 && res.errorCode() == "entry.analysis_error" && res.errorMessage().rfind("KeyError", 0) == 0,
            "E57-R01", "a planted raise is exit 1 entry.analysis_error KeyError: " + res.brief());
    res = e.analyze(e.build("support", "registered"), {"--mode", "registered"}, std::string("{\"RANDOM_PLANS\":2}"));
    r.check(res.exit == 7, "E57-R02", "test overrides are refused in registered mode: " + res.brief());
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_e57, int argc, char** argv) {
    const r7e::Args a = r7e::parseArgs(argc, argv, "e57");
    mgh::Report r("r6_e57");
    if (!r.check(a.error.empty(), "E57-ARGS", a.error)) return r.finish();
    r7e::Work work(a.work);
    const r7e::Entry e(a, "E57");
    e.verifyFixtures(r, "E57-F");
    r7e::verifyRoots(r, a, "E57-F");
    settingsBlock(r, e);
    supportBlock(r, a);
    otherBlock(r, a);
    conditionBlocks(r, a);
    std::printf("retired old sites (fake studio removed): %zu\n", sizeof kRetired / sizeof kRetired[0]);
    // ---- block 8 (T027): the registration pin. scripts/experiments/frozen.json is byte-unchanged (sha256 of its LF
    // form, so a CRLF checkout gives the same hash); a registration change fails here before any run of record.
    try {
        std::string fz = mgh::readBytes(a.src / "scripts" / "experiments" / "frozen.json");
        for (std::size_t i = fz.find("\r\n"); i != std::string::npos; i = fz.find("\r\n", i)) fz.erase(i, 1);
        r.check(mgh::sha256Hex(fz) == "114bbf643b63d7b5922b4a37fafb8ed3c270192d780125c323ed65e300f11f77", "E57-B8",
                "frozen.json pinned by sha256 (LF form): " + mgh::sha256Hex(fz));
    } catch (const std::exception& ex) {
        r.check(false, "E57-B8", std::string("frozen.json unreadable: ") + ex.what());
    }
    return r.finish();
}
