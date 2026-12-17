// research.r6_e31 (MG-788, R6-104; MG-977 Round 7 HE): the E31 album coherence analysis, fixture-fed. Converted from
// tests/r6/e31/test_e31.py (assertion map specs/977-mg-977-convert-entry-tests-e63-e57-e52-e31-e03-e64/evidence/
// test_e31.assertion-map.md). Each simulated-studio case of the old test (A above, equal to and below B, no `auto
// album`, no `album links`, a crash in `album add-track` and in `auto album`, the sign-test fallback) is a recorded run
// folder built from tests/r6/e31/recorded/ (the step list's recording of the old simulated studio in the MG-937
// equivalence harness, research.r7_equiv_e31) and analysed by `mg_evidence entry analyze --entry E31` as a subprocess.
// No studio process runs. Expected values are hand-written constants. The bounded real-binary dry run is
// research.r6_e31_dry_run (test_e31_dry_run.cpp).
#include "entry_cases.h"
#include "files.h"
#include "report.h"

#include "mg_test_main.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace {

using r7e::Envelope;

// The albums holding main-02 with main-03 or main-13 with main-15 (album i = songs i..i+5, wrapping), written out.
const char* const kRelated[] = {"album-01", "album-02", "album-10", "album-11", "album-12",
                                "album-13", "album-22", "album-23", "album-24"};
// Old sites with no new assertion: the simulated studio's own asserts and the step list's brief derivation (album
// briefs, track key and tempo from the songs: Python step-list code, checked by research.r7_equiv_e31).
[[maybe_unused]] const char* const kRetired[] = {"E31-030", "E31-033", "E31-064"};

bool contains(const std::string& s, const std::string& p) { return s.find(p) != std::string::npos; }
std::string rr(const Envelope& e, const std::string& p) { return e.str("/result/result/" + p); }
double rn(const Envelope& e, const std::string& p) { return e.num("/result/result/" + p); }

const char* const kSensitivityId = "E31.secondary.sensitivity_with_related";

// E31-216 research ruling (option A, 2026-12-17): the runner's result-key check (`mg_evidence freeze result-p`, the
// check behind "p-value without a registry key") against the repository's frozen multiplicity registry, read only.
// (1) the support result, whose sensitivity p is keyed E31.secondary.sensitivity_with_related, is accepted; (2) the same
// result with a planted p under an unregistered name (secondary.planted_unregistered.p_raw) is still refused (exit 7;
// the runner reports the same refusal as invalid_result, exit 5).
void resultKeyBlock(mgh::Report& r, const r7e::Entry& e, const Envelope& res) {
    const auto* result = res.at("/result/result");
    if (!r.check(result != nullptr, "E31-046.input", "support result present")) return;
    const auto registry = e.args().src / "scripts" / "experiments" / "multiplicity_registry.json";
    const auto keyed = e.args().work / "result-key" / "keyed.json";
    mgh::writeBytes(keyed, r7e::dump(*result));
    const Envelope ok = e.evidence({"freeze", "result-p", keyed.string(), "--entry", "E31", "--registry", registry.string()});
    r.check(ok.exit == 0 && ok.str("/result/outcome") == "ok", "E31-046",
            "the keyed sensitivity p is accepted by the result-key check: " + ok.brief());
    mgh::JsonValue planted = *result;
    mgh::JsonValue p;
    p.kind = mgh::JsonValue::Kind::Object;
    p.members["p_raw"] = r7e::jnum("0.04");
    planted.members["secondary"].members["planted_unregistered"] = p;
    const auto bad = e.args().work / "result-key" / "planted.json";
    mgh::writeBytes(bad, r7e::dump(planted));
    const Envelope no = e.evidence({"freeze", "result-p", bad.string(), "--entry", "E31", "--registry", registry.string()});
    bool named = false;
    if (const auto* probs = no.at("/result/problems"))
        for (const auto& x : probs->items)
            named = named || x.text == "secondary.planted_unregistered.p_raw: p-value without a registry key";
    r.check(no.exit == 7 && named && no.count("/result/problems") == 1, "E31-048",
            "a planted p under an unregistered name is still refused (exit 7, refused): " + no.brief());
}

void settingsBlock(mgh::Report& r, const r7e::Entry& e) {
    const Envelope d = e.describe();
    const std::string c = "/result/constants/";
    r.check(d.exit == 0 && d.integer(c + "ALBUMS/value") == 24 && d.integer(c + "TRACKS/value") == 6 &&
                d.integer(c + "SEEDS_USED/value") == 3,
            "E31-010", "registered design: 24 album briefs x 6 tracks x 3 seeds: " + d.brief());
    const std::string steps = mgh::readBytes(e.args().src / "scripts/experiments/e31/analysis.py");
    bool clean = !steps.empty();
    for (const char* m : {"socket", "subprocess", "urllib", "http", "requests", "asyncio", "ssl"})
        clean = clean && !contains(steps, std::string("\nimport ") + m) && !contains(steps, std::string("\nfrom ") + m);
    r.check(clean, "E31-200", "SC-003 no network or process module in the step list");
}

void supportBlock(mgh::Report& r, const r7e::Entry& e) {
    const Envelope res = e.run("support");  // US1 AS1
    if (!r.check(res.exit == 0, "E31-B00", "support: analyze exit 0: " + res.brief())) return;
    // The step list's album briefs (album i = songs i..i+5, wrapping at 24; related pairs) as steps.json holds them.
    const auto steps = res.file("steps.json");
    std::vector<std::string> first, last, related;
    if (steps && steps->find("briefs"))
        for (const auto& b : steps->find("briefs")->items) {
            const std::string id = r7e::text(b.find("id"));
            std::vector<std::string> songs;
            for (const auto& s : b.find("songs")->items) songs.push_back(s.text);
            if (id == "album-01") first = songs;
            if (id == "album-24") last = songs;
            if (b.find("related") && !b.find("related")->items.empty()) related.push_back(id);
        }
    r.check(r7e::join(first) == "main-01,main-02,main-03,main-04,main-05,main-06" && last.size() == 6 && last[1] == "main-01",
            "E31-031", "album i holds songs i..i+5, wrapping at 24: " + r7e::join(last));
    r.check(related == std::vector<std::string>(std::begin(kRelated), std::end(kRelated)), "E31-032",
            "albums with main-02+03 or main-13+15 are related_by_construction: " + r7e::join(related));
    r.check(rr(res, "outcome") == "support" && rn(res, "primary/estimate") > 0 && rn(res, "primary/p_raw") < 0.05,
            "E31-040", "US1-1 A above B: support: " + rr(res, "outcome") + " " + rr(res, "primary/estimate"));
    auto excluded = res.strings("/result/result/primary/excluded_related");
    std::sort(excluded.begin(), excluded.end());
    r.check(res.integer("/result/result/primary/n_units") == 15 &&
                excluded == std::vector<std::string>(std::begin(kRelated), std::end(kRelated)),
            "E31-043", "US2-2 related albums out of the primary (15 of 24): " + rr(res, "primary/n_units"));
    // E31-216 research ruling (option A): the sensitivity analysis is the keyed exploratory secondary
    // E31.secondary.sensitivity_with_related (a secondaries row), no longer an unkeyed p under `secondary`.
    long long sensN = -1;
    for (std::size_t i = 0; i < res.count("/result/result/secondaries"); ++i) {
        const std::string at = "/result/result/secondaries/" + std::to_string(i) + "/";
        if (res.str(at + "id") == kSensitivityId) sensN = res.integer(at + "n_units");
    }
    r.check(sensN == 24 && !res.has("/result/result/secondary/sensitivity_with_related"), "E31-045",
            "US2-2 sensitivity analysis with the related albums (24), keyed " + std::string(kSensitivityId) + ": " +
                std::to_string(sensN));
    resultKeyBlock(r, e, res);
    std::set<std::string> ids;
    bool allP = res.count("/result/result/secondaries") == 4;
    for (std::size_t i = 0; i < res.count("/result/result/secondaries"); ++i) {
        ids.insert(rr(res, "secondaries/" + std::to_string(i) + "/id"));
        allP = allP && res.has("/result/result/secondaries/" + std::to_string(i) + "/p_raw");
    }
    std::string lower = res.out;
    std::transform(lower.begin(), lower.end(), lower.begin(), [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
    r.check(ids == std::set<std::string>{"B-C", "A-C", "A-B.contour", kSensitivityId} && allP && !contains(lower, "holm"),
            "E31-047", "US2-1 B-C, A-C, A-B.contour and the sensitivity each with one raw p under an id; no adjusted value");
    r.check(rn(res, "secondary/order_percentile/B_classic_v1") == 40.0 && rn(res, "secondary/order_percentile/A_chosen") == 10.0,
            "E31-050", "order percentiles of B (classic-v1) and A");
    r.check(rn(res, "secondary/conformance/C/relations_pass") == 0.5 && rn(res, "secondary/conformance/B/relations_pass") == 1.0,
            "E31-052", "conformance per arm");
    const auto* bc = res.at("/result/result/secondary/b_c_by_construction");
    r.check(bc && bc->kind == mgh::JsonValue::Kind::Bool && bc->boolean, "E31-054",
            "B vs C labelled by_construction on these fixtures");
    r.check(contains(rr(res, "limitation"), "not an independent detector"), "E31-055", "FR-007 limitation stated");
    r.equal(r7e::join(res.keys("/result/written")), std::string("albums.json,conformance.json,orders.json,raw.json"), "E31-056");
    const auto raw = res.file("raw.json");
    std::set<std::string> units;
    if (raw && raw->find("rows"))
        for (const auto& row : raw->find("rows")->items) units.insert(r7e::text(row.find("unit")));
    bool noRelated = true;
    for (const char* k : kRelated) noRelated = noRelated && !units.count(k);
    r.check(units.size() == 15 && noRelated, "E31-058",
            "chore C20: raw.json holds the 15 unrelated albums, no related pair: " + std::to_string(units.size()));
    // FR-008: every realised song kept; the step list exports one song per track and arm (24 x 3 seeds x 3 arms x 6).
    int exports = 0;
    for (const auto& row : r7e::Entry::listing(res.run)) {
        const auto* argv = row.find("argv");
        exports += argv && argv->items.size() > 2 && argv->items[2].text == "export";
    }
    r.check(exports == 24 * 3 * 3 * 6, "E31-060", "FR-008 every realised song exported and kept: " + std::to_string(exports));
}

void outcomeBlock(mgh::Report& r, const r7e::Entry& e) {
    Envelope res = e.run("tie");  // US1 AS2
    r.check(rr(res, "outcome") == "null" && res.has("/result/result/primary/mde"), "E31-070",
            "US1-2 equal: null with MDE: " + rr(res, "outcome"));
    res = e.run("contrary");  // US1 AS3
    r.check(rr(res, "outcome") == "contrary", "E31-072", "US1-3 A below B: contrary: " + rr(res, "outcome"));
    res = e.run("no-auto");  // US1 AS4
    r.check(rr(res, "outcome") == "not_estimable" && contains(rr(res, "reason"), "auto album") &&
                res.count("/result/result/coverage") > 0,
            "E31-074", "US1-4 no studio auto album: not_estimable: " + rr(res, "reason"));
    res = e.run("no-links");  // plan blocker
    r.check(rr(res, "outcome") == "not_estimable" && contains(rr(res, "reason"), "cross-track link command") &&
                rn(res, "secondary/order_percentile/B_classic_v1") == 40.0 && !res.has("/result/result/primary"),
            "E31-077", "blocker: no link command -> not_estimable, secondaries still measured: " + rr(res, "reason"));
    res = e.run("crash-add");  // US2 AS4
    bool excluded = false, covered = false;
    if (const auto* x = res.at("/result/exclusions"))
        for (const auto& row : x->items) excluded = excluded || r7e::text(row.find("unit")).rfind("album-05|12|B|add", 0) == 0;
    if (const auto* x = res.at("/result/result/coverage"))
        for (const auto& row : x->items) covered = covered || r7e::text(row.find("status")) == "excluded";
    r.check(excluded && covered, "E31-081", "US2-4 crash excluded and listed: " + res.brief());
    // C13 (old EP.raw_table_checks): the raw table on the crash case keeps album-05 (its arm B failed).
    const auto raw = res.file("raw.json");
    bool schema = raw && r7e::text(raw->find("schema")) == "mg.multiverse.raw/1";
    r.check(schema && res.has("/result/written/raw.json"), "E31-085", "C13 raw.json written on the crash case");
    res = e.run("crash-auto");
    excluded = false;
    if (const auto* x = res.at("/result/exclusions"))
        for (const auto& row : x->items) excluded = excluded || r7e::text(row.find("unit")) == "album-03|11|A";
    r.check(excluded && rr(res, "outcome") == "support", "E31-087", "a crash of `auto album` excludes that arm cell: " + res.brief());
    res = e.run("fallback");
    r.check(rr(res, "primary/method") == "sign_test" && rr(res, "secondaries/0/method") == "sign_test", "E31-089",
            "the runner's fallback switches the tests to the sign test: " + rr(res, "primary/method"));
}

void conditionBlocks(mgh::Report& r, const r7e::Entry& e) {
    // Condition 10: the first `auto album` reply (call 1) without its required checks.
    e.missingKey(r, "support", 1, "{\"ok\": true, \"result\": {\"outcome\": \"satisfied\", \"evaluations\": 66}}", "E31-K01");
    // Condition 5: a planted raise through the test-mode hook.
    Envelope res = e.analyze(e.build("support", "raise"), {"--mode", "dry"}, std::string("{\"__raise\":\"ZeroDivisionError\"}"));
    r.check(res.exit == 1 && res.errorCode() == "entry.analysis_error" && res.errorMessage().rfind("ZeroDivisionError", 0) == 0,
            "E31-R01", "a planted raise is exit 1 entry.analysis_error ZeroDivisionError: " + res.brief());
    res = e.analyze(e.build("support", "registered"), {"--mode", "registered"}, std::string("{\"ALBUMS\":1}"));
    r.check(res.exit == 7, "E31-R02", "test overrides are refused in registered mode: " + res.brief());
}

// T023 (MG-977 clarification): "arms B and C identical give not_estimable" has no old assertion. The merged MG-937
// contract (tools/evidence/entries/e31.cpp) defines no not_estimable record for B = C: the B-C secondary is an ordinary
// paired row and the record carries `b_c_by_construction`. This check asserts that contract as merged on a support run
// whose arm-C `album links` replies are made byte-equal to the arm-B reply of the same album and seed; the gap is
// reported in specs/977-.../evidence/equivalence-notes.md. Expected values are hand-written: every B-C difference is 0,
// so the Hodges-Lehmann estimate is 0 over the 15 unrelated albums, and the primary A-B result is unchanged (support).
void bEqualsCBlock(mgh::Report& r, const r7e::Entry& e) {
    const auto run = e.build("support", "b-equals-c");
    std::map<std::string, std::string> bReply;  // "<album>-<seed>" -> the arm-B links reply bytes
    std::vector<std::pair<int, std::string>> cCalls;
    for (const auto& row : r7e::Entry::listing(run)) {
        const auto* argv = row.find("argv");
        if (!argv || argv->items.size() < 6 || argv->items[2].text != "album" || argv->items[3].text != "links") continue;
        const std::string project = argv->items[5].text;  // ws-<album>-<seed>-<arm>
        const int call = std::stoi(r7e::text(row.find("call")));
        const std::string key = project.substr(0, project.size() - 2);
        if (project.size() > 2 && project.compare(project.size() - 2, 2, "-B") == 0)
            bReply[key] = r7e::Entry::callBytes(run, call);
        else if (project.size() > 2 && project.compare(project.size() - 2, 2, "-C") == 0)
            cCalls.emplace_back(call, key);
    }
    bool paired = !cCalls.empty() && cCalls.size() == bReply.size();
    for (const auto& [call, key] : cCalls) {
        paired = paired && bReply.count(key);
        if (bReply.count(key)) r7e::Entry::setCall(run, call, bReply[key], 0);
    }
    if (!r.check(paired, "E31-BC.plant", "every arm-C links call has an arm-B twin: " + std::to_string(cCalls.size())))
        return;
    const Envelope res = e.analyzeCase("support", run);
    long long n = -1;
    double est = 1.0;
    bool hasP = false;
    for (std::size_t i = 0; i < res.count("/result/result/secondaries"); ++i) {
        const std::string at = "/result/result/secondaries/" + std::to_string(i) + "/";
        if (res.str(at + "id") != "B-C") continue;
        n = res.integer(at + "n_units");
        est = res.num(at + "estimate");
        hasP = res.has(at + "p_raw");
    }
    const auto* bc = res.at("/result/result/secondary/b_c_by_construction");
    r.check(res.exit == 0 && rr(res, "outcome") == "support" && n == 15 && est == 0.0 && hasP && bc &&
                bc->kind == mgh::JsonValue::Kind::Bool && bc->boolean,
            "E31-BC",
            "B = C as merged (MG-937): a B-C row with estimate 0 over 15 albums and a raw p, b_c_by_construction true, "
            "no not_estimable record: " + rr(res, "outcome") + " n=" + std::to_string(n));
}

// MG-1136 (research rulings section 46, b63 C1): the support run with every arm-A `auto log` reply refused (exit 5, as
// RC1 recorded) leaves no A order percentile; the summary writes A_chosen null and lists it in secondary.no_source with
// n 0, never 0. The unplanted support run has every field measured, so it carries no no_source key (byte identity).
void emptyArmBlock(mgh::Report& r, const r7e::Entry& e) {
    Envelope res = e.run("support", "support-mg1136");
    r.check(res.exit == 0 && !res.has("/result/result/secondary/no_source") &&
                rn(res, "secondary/order_percentile/A_chosen") == rn(res, "secondary/order_percentile/A_chosen"),
            "E31-M1136-1", "support: every summary field measured, no no_source key: " + res.brief());
    const r7e::fs::path run = e.build("support", "no-a-log");
    int refused = 0;
    for (const auto& row : r7e::Entry::listing(run)) {
        const auto* argv = row.find("argv");
        if (!(argv && argv->items.size() > 3 && argv->items[2].text == "auto" && argv->items[3].text == "log")) continue;
        const int call = static_cast<int>(std::stoll(r7e::text(row.find("call"))));
        r7e::Entry::setCall(run, call,
                            "{\"ok\": false, \"error\": {\"code\": \"orch.auto.run_unknown\", \"message\": "
                            "\"no autonomous run 1 in this workspace\"}}",
                            5);
        ++refused;
    }
    res = e.analyzeCase("support", run);
    bool listed = false;
    if (const auto* ns = res.at("/result/result/secondary/no_source"))
        for (const auto& x : ns->items)
            listed = listed || (r7e::text(x.find("field")) == "order_percentile.A_chosen" && r7e::text(x.find("n")) == "0" &&
                                r7e::text(x.find("reason")) == "no values for this arm");
    r.check(refused > 0 && res.exit == 0 && res.isNull("/result/result/secondary/order_percentile/A_chosen") && listed &&
                rn(res, "secondary/order_percentile/B_classic_v1") == 40.0,
            "E31-M1136-2",
            "b63 C1: every A auto log refused -> A_chosen null, listed as no source (n 0), B unchanged: " + res.brief());
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_e31, int argc, char** argv) {
    const r7e::Args a = r7e::parseArgs(argc, argv, "e31");
    mgh::Report r("r6_e31");
    if (!r.check(a.error.empty(), "E31-ARGS", a.error)) return r.finish();
    r7e::Work work(a.work);
    const r7e::Entry e(a, "E31");
    e.verifyFixtures(r, "E31-F");
    settingsBlock(r, e);
    supportBlock(r, e);
    outcomeBlock(r, e);
    e.o10(r, "support", "E31-O10", 9);  // call 9: an `album links` reply the analysis reads (the last calls are exports)
    conditionBlocks(r, e);
    bEqualsCBlock(r, e);
    emptyArmBlock(r, e);
    std::printf("retired old sites (fake studio removed): %zu\n", sizeof kRetired / sizeof kRetired[0]);
    // ---- block 8 (T027): the registration pin. scripts/experiments/frozen.json is byte-unchanged (sha256 of its LF
    // form, so a CRLF checkout gives the same hash); a registration change fails here before any run of record.
    try {
        std::string fz = mgh::readBytes(a.src / "scripts" / "experiments" / "frozen.json");
        for (std::size_t i = fz.find("\r\n"); i != std::string::npos; i = fz.find("\r\n", i)) fz.erase(i, 1);
        r.check(mgh::sha256Hex(fz) == "114bbf643b63d7b5922b4a37fafb8ed3c270192d780125c323ed65e300f11f77", "E31-B8",
                "frozen.json pinned by sha256 (LF form): " + mgh::sha256Hex(fz));
    } catch (const std::exception& ex) {
        r.check(false, "E31-B8", std::string("frozen.json unreadable: ") + ex.what());
    }
    return r.finish();
}
