// research.r6_e64 (MG-818, R6-228; MG-977 Round 7 HE): the E64 null control and graded perturbations, fixture-fed.
// Converted from tests/r6/e64/test_e64.py (assertion map specs/977-*/evidence/test_e64.assertion-map.md). Each planted
// case of the old simulated studio (a clean null control, a null mover in the project crossing, a known -> unknown change
// on the SMF round trip, cards that miss a crossing input, no cards, a writer identity that moves a metric, a crashed
// cell, a build without analyze/export) is a recorded run folder built from tests/r6/e64/recorded/ and analysed by
// `mg_evidence entry analyze --entry E64` as a subprocess. The recorded replies came from the old simulated metric
// values, with the plan text, SMF dump/write and `lab perturb` replies made by the slot Release studio (the new step
// list calls those real commands; the old Sim never did). Two songs, as the old test. No studio process runs. Expected
// values are hand-written constants. The bounded real-binary dry run is research.r6_e64_dry_run (test_e64_dry_run.cpp).
#include "entry_cases.h"
#include "files.h"
#include "report.h"

#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <map>
#include <string>
#include <system_error>
#include <vector>

namespace {

using r7e::Envelope;
namespace fs = std::filesystem;

// Old sites with no new assertion: the pure-function checks of the Python helpers (smf.write round trip, rebuild with
// unchanged notes), which the C++ analysis no longer has; the SMF writer is tested by the studio smf suites (MG-919).
[[maybe_unused]] const char* const kRetired[] = {"E64-smf-round-trip", "E64-rebuild-identity"};

bool contains(const std::string& s, const std::string& p) { return s.find(p) != std::string::npos; }
std::string rr(const Envelope& e, const std::string& p) { return e.str("/result/result/" + p); }
double rn(const Envelope& e, const std::string& p) { return e.num("/result/result/" + p); }

// One moved_metrics row as "metric:song+song:crossing+crossing".
std::vector<std::string> moved(const Envelope& e) {
    std::vector<std::string> out;
    const std::string b = "/result/result/primary/moved_metrics";
    for (std::size_t i = 0; i < e.count(b); ++i) {
        const std::string p = b + "/" + std::to_string(i) + "/";
        out.push_back(e.str(p + "metric") + ":" + r7e::join(e.strings(p + "songs"), "+") + ":" +
                      r7e::join(e.strings(p + "crossings"), "+"));
    }
    return out;
}

void settingsBlock(mgh::Report& r, const r7e::Entry& e) {
    const Envelope d = e.describe();
    const std::string c = "/result/constants/";
    std::vector<std::string> kinds = d.keys(c + "KINDS/value");
    std::sort(kinds.begin(), kinds.end());
    bool three = kinds == std::vector<std::string>{"displace", "jitter", "transpose"};
    bool expected = three;
    for (const auto& k : kinds) {
        three = three && d.count(c + "KINDS/value/" + k + "/strengths") == 3;
        expected = expected && d.count(c + "KINDS/value/" + k + "/expected") > 0;
    }
    r.check(d.exit == 0 && d.count(c + "SONGS/value") == 24 && d.integer(c + "SEED/value") == 20261203 && three, "E64-001",
            "E64 sizes, kinds, strengths and seed: 24 songs, three kinds of three strengths, seed 20261203: " + d.brief());
    r.check(expected, "E64-002", "expected metrics listed per kind before the run");
    const std::string steps = mgh::readBytes(e.args().src / "scripts/experiments/e64/analysis.py");
    bool clean = !steps.empty();
    for (const char* m : {"socket", "subprocess", "urllib", "http", "requests", "asyncio", "ssl"})
        clean = clean && !contains(steps, std::string("\nimport ") + m) && !contains(steps, std::string("\nfrom ") + m);
    r.check(clean, "E64-180", "no network or process module imported by the step list");
}

void supportBlock(mgh::Report& r, const r7e::Entry& e) {
    const Envelope res = e.run("support");  // US1-1
    if (!r.check(res.exit == 0, "E64-B00", "support: analyze exit 0: " + res.brief())) return;
    r.check(rr(res, "outcome") == "support" && res.integer("/result/result/primary/estimate") == 0 &&
                res.integer("/result/result/primary/n_songs") == 2,
            "E64-010", "US1-1 support, 0 null movers over 2 songs: " + rr(res, "outcome") + " " + rr(res, "reason"));
    bool observed = res.count("/result/result/coverage") == 20;
    for (std::size_t i = 0; observed && i < 20; ++i)
        observed = rr(res, "coverage/" + std::to_string(i) + "/status") == "observed";
    r.check(observed, "E64-012", "2 songs x (1 null + 9 perturbation cells), all observed");
    const std::string fl = "/result/result/secondary/format_loss";
    r.check(res.count(fl) == 3 && res.integer(fl + "/harmony.chord_tone_ratio") == 2 &&
                res.integer(fl + "/sim.mean_pitch") == 2 && res.integer(fl + "/sim.top_mean") == 2,
            "E64-014", "plan text -> SMF format loss (unknown, or a card naming the chord map or section plan), with counts");
    // perturbations.json (written by `entry step --step perturbations` before any arm) holds the card-named inputs.
    const auto pj = res.file("perturbations.json");
    const auto* ci = pj ? r7e::pointer(*pj, "/format_loss_rule/card_inputs") : nullptr;
    const bool inputs = ci && r7e::dump(*ci) == "{\"sim.mean_pitch\":[\"unknown_when\"],\"sim.top_mean\":[\"formula\"]}";
    r.check(inputs && !pj->find("cells"), "E64-016",
            "perturbations.json with the card-named inputs is written before any arm runs: " + (ci ? r7e::dump(*ci) : "-"));
    const auto cj = res.file("cells.json");
    const std::string named = cj ? r7e::text(cj->find("perturbations_sha256")) : std::string();
    // The analysis hashes the LF text; a checkout with CRLF line ends holds the same text (the entry accepts both).
    std::string actual;
    try {
        std::string t = mgh::readBytes(res.run / "perturbations.json");
        std::string lf;
        for (std::size_t i = 0; i < t.size(); ++i)
            if (!(t[i] == 13 && i + 1 < t.size() && t[i + 1] == 10)) lf += t[i];  // drop the CR of a CR LF
        actual = mgh::sha256Hex(lf);
    } catch (const std::exception&) {
    }
    r.check(res.has("/result/written/cells.json") && named.size() == 64 &&
                named == rr(res, "secondary/format_loss_rule/perturbations_sha256") && named == actual,
            "E64-018", "cells.json names the frozen perturbations.json sha256: " + named);
    r.check(rr(res, "primary/mde").rfind("not_applicable", 0) == 0 && !res.has("/result/result/primary/interval") &&
                !res.has("/result/result/primary/p_raw"),
            "E64-020", "check: no interval, no p");
    std::map<std::string, std::string> graded;  // kind/metric -> index
    for (std::size_t i = 0; i < res.count("/result/result/secondary/graded"); ++i) {
        const std::string p = "secondary/graded/" + std::to_string(i) + "/";
        graded[rr(res, p + "kind") + "/" + rr(res, p + "metric")] = p;
    }
    const std::string top = graded.count("transpose/sim.top_mean") ? graded["transpose/sim.top_mean"] : "-/";
    r.check(rn(res, top + "monotone_share") == 1.0 && !res.isNull("/result/result/" + top + "spearman") &&
                rn(res, top + "spearman") > 0 && res.integer("/result/result/" + top + "n_songs") == 2,
            "E64-030", "US2-1 graded transposition: monotone share 1 and a positive Spearman: " + rr(res, top + "spearman"));
    const std::string flat = graded.count("jitter/sim.flat") ? graded["jitter/sim.flat"] : "-/";
    r.check(graded.count("jitter/sim.flat") && rn(res, flat + "monotone_share") == 0.0 &&
                res.isNull("/result/result/" + flat + "spearman"),
            "E64-032", "US2-3 an expected metric that never moves: monotone share 0, no Spearman");
    const auto unexpected = [&](const std::string& kind) {
        std::vector<std::string> m;
        const std::string b = "/result/result/secondary/unexpected/" + kind;
        for (std::size_t i = 0; i < res.count(b); ++i) m.push_back(res.str(b + "/" + std::to_string(i) + "/metric"));
        return std::find(m.begin(), m.end(), "sim.mean_pitch") != m.end();
    };
    r.check(unexpected("displace") && unexpected("transpose") && !unexpected("jitter"), "E64-034",
            "US2-2 unexpected movers named per kind (sim.mean_pitch under displace and transpose, not jitter)");
    std::vector<std::string> recKinds;
    if (pj && pj->find("kinds"))
        for (const auto& [k, v] : pj->find("kinds")->members) recKinds.push_back(k);
    std::sort(recKinds.begin(), recKinds.end());
    const auto* ts = pj ? r7e::pointer(*pj, "/kinds/transpose/strengths") : nullptr;
    r.check(pj && r7e::text(pj->find("seed_base")) == "20261203" &&
                recKinds == std::vector<std::string>{"displace", "jitter", "transpose"} && ts && r7e::dump(*ts) == "[1,3,6]",
            "E64-040", "perturbations.json: kinds, strengths, seeds");
    // The cells: `studio lab perturb` on the real exported SMF (the old synthetic 64-note file is gone, so the counts
    // are the real song's): displacement moves a growing share, transposition the whole top voice at every level.
    std::map<std::string, long long> changed;
    if (cj && cj->find("cells"))
        for (const auto& c : cj->find("cells")->items)
            if (r7e::text(c.find("song")) == "main-01" && c.find("notes_changed"))
                changed[r7e::text(c.find("arm"))] = c.find("notes_changed")->kind == mgh::JsonValue::Kind::Number
                                                        ? std::stoll(c.find("notes_changed")->text)
                                                        : -1;
    r.check(changed["displace-1"] == 3 && changed["displace-2"] == 10 && changed["displace-3"] == 19, "E64-042",
            "displacement moves the stated share of the pitched notes (3, 10, 19 of main-01's)");
    r.check(changed["transpose-1"] == 32 && changed["transpose-2"] == 32 && changed["transpose-3"] == 32, "E64-044",
            "transposition moves the whole top voice (32 notes) at every level");
    // Every written song is kept: per song a project, two SMF exports, the writer identity and nine cells.
    int kept = 0;
    std::error_code ec;
    for (const auto& de : fs::recursive_directory_iterator(res.run / "songs-e64", ec)) {
        const std::string x = de.path().extension().string();
        kept += de.is_regular_file() && (x == ".mid" || x == ".mgproj");
    }
    r.check(kept == 26, "E64-046", "every written song is kept: " + std::to_string(kept));
}

void contraryBlock(mgh::Report& r, const r7e::Entry& e) {
    Envelope res = e.run("null-move");  // US1-2
    r.check(rr(res, "outcome") == "contrary" && moved(res) == std::vector<std::string>{"sim.flat:main-02:project"} &&
                r7e::join(res.strings("/result/result/primary/invalid_until_fixed")) == "sim.flat",
            "E64-050", "US1-2 null mover named: " + rr(res, "reason"));
    res = e.run("null-unknown");
    r.check(rr(res, "outcome") == "contrary" &&
                r7e::join(res.strings("/result/result/primary/invalid_until_fixed")) == "sim.top_mean",
            "E64-053", "a known -> unknown change under the SMF round trip is a move: " + r7e::join(moved(res), " "));
    res = e.run("cards-partial");  // a known move on the plan -> SMF crossing the cards do not name
    r.check(rr(res, "outcome") == "contrary" &&
                moved(res) == std::vector<std::string>{"sim.mean_pitch:main-01+main-02:plan_to_smf"} &&
                !res.has("/result/result/secondary/format_loss/sim.mean_pitch"),
            "E64-056", "a crossing move that is neither unknown nor card-named is a violation: " + r7e::join(moved(res), " "));
    res = e.run("cards-absent");
    const auto pj = res.file("perturbations.json");
    const auto* ci = pj ? r7e::pointer(*pj, "/format_loss_rule/card_inputs") : nullptr;
    r.check(rr(res, "outcome") == "contrary" &&
                r7e::join(res.strings("/result/result/primary/invalid_until_fixed")) == "sim.mean_pitch,sim.top_mean" &&
                ci && ci->kind == mgh::JsonValue::Kind::Null && res.isNull("/result/result/secondary/format_loss_rule/card_inputs"),
            "E64-059", "without metric cards only unknown values are format loss: " +
                           r7e::join(res.strings("/result/result/primary/invalid_until_fixed")));
}

void notEstimableBlock(mgh::Report& r, const r7e::Entry& e) {
    Envelope res = e.run("writer-move");
    bool writer = true;
    int cells = 0;
    for (std::size_t i = 0; i < res.count("/result/result/coverage"); ++i) {
        const std::string p = "coverage/" + std::to_string(i) + "/";
        if (rr(res, p + "arm") == "null") continue;
        ++cells;
        writer = writer && rr(res, p + "status") == "writer_moved";
    }
    r.check(rr(res, "outcome") == "not_estimable" &&
                r7e::join(res.strings("/result/result/secondary/writer_moved")) == "main-01,main-02" && writer && cells == 18,
            "E64-060", "writer identity that moves a metric -> writer_moved cells, not_estimable: " + rr(res, "reason"));
    res = e.run("crash");
    int bad = 0;
    for (std::size_t i = 0; i < res.count("/result/result/coverage"); ++i)
        bad += rr(res, "coverage/" + std::to_string(i) + "/status") != "observed";
    r.check(rr(res, "outcome") == "not_estimable" && res.count("/result/exclusions") == 1 &&
                res.str("/result/exclusions/0/unit") == "main-01-displace-2" && bad == 1,
            "E64-063", "crash excluded and listed: " + rr(res, "reason"));
    res = e.run("no-catalog");  // US3-1
    r.check(rr(res, "outcome") == "not_estimable" && r7e::Entry::listing(res.run).size() == 1 &&
                res.count("/result/result/coverage") == 20,
            "E64-066", "no analyze/export -> not_estimable after the catalog, coverage for every cell: " + rr(res, "reason"));
}

void conditionBlocks(mgh::Report& r, const r7e::Entry& e) {
    // Condition 10: the metric-card reply (call 2) without its required result.cards.
    e.missingKey(r, "support", 2, "{\"ok\": true, \"result\": {}}", "E64-K01");
    Envelope res = e.analyze(e.build("support", "raise"), {"--mode", "dry"}, std::string("{\"__raise\":\"KeyError\"}"));
    r.check(res.exit == 1 && res.errorCode() == "entry.analysis_error" && res.errorMessage().rfind("KeyError", 0) == 0,
            "E64-R01", "a planted raise is exit 1 entry.analysis_error KeyError: " + res.brief());
    res = e.analyze(e.build("support", "registered"), {"--mode", "registered"},
                    std::string("{\"SONGS\":[\"main-01\",\"main-02\"]}"));
    r.check(res.exit == 7, "E64-R02", "test overrides are refused in registered mode: " + res.brief());
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_e64, int argc, char** argv) {
    const r7e::Args a = r7e::parseArgs(argc, argv, "e64");
    mgh::Report r("r6_e64");
    if (!r.check(a.error.empty(), "E64-ARGS", a.error)) return r.finish();
    r7e::Work work(a.work);
    const r7e::Entry e(a, "E64");
    e.verifyFixtures(r, "E64-F");
    settingsBlock(r, e);
    supportBlock(r, e);
    contraryBlock(r, e);
    notEstimableBlock(r, e);
    e.o10(r, "support", "E64-O10");
    conditionBlocks(r, e);
    std::printf("retired old sites (pure Python helpers removed): %zu\n", sizeof kRetired / sizeof kRetired[0]);
    // ---- block 8 (T027): the registration pin. scripts/experiments/frozen.json is byte-unchanged (sha256 of its LF
    // form, so a CRLF checkout gives the same hash); a registration change fails here before any run of record.
    try {
        std::string fz = mgh::readBytes(a.src / "scripts" / "experiments" / "frozen.json");
        for (std::size_t i = fz.find("\r\n"); i != std::string::npos; i = fz.find("\r\n", i)) fz.erase(i, 1);
        r.check(mgh::sha256Hex(fz) == "114bbf643b63d7b5922b4a37fafb8ed3c270192d780125c323ed65e300f11f77", "E64-B8",
                "frozen.json pinned by sha256 (LF form): " + mgh::sha256Hex(fz));
    } catch (const std::exception& ex) {
        r.check(false, "E64-B8", std::string("frozen.json unreadable: ") + ex.what());
    }
    return r.finish();
}
