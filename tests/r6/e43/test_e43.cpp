// MG-976 (Round 7 HD) research.r6_e43: the E43 known-groups and graded-sensitivity analysis, fixture-fed. Converted
// from test_e43.py (assertion map specs/976-mg-976-convert-entry-tests-e02-e06-e17-e29-e59-e43/evidence/
// test_e43.assertion-map.md). Each simulated-studio case of the old test (respond, contrary, null, level-set mismatch,
// a crash, fallback, holdout problems) becomes a run folder built here with tests/harness/entry_run.h in the step
// list's call order (one `validity levels --input SONG --seed S` call per H song and seed, then the M songs) plus a
// planted root holding the MG-717 level-set manifest and its frozen hash, and is fed to
// `mg_evidence entry analyze --entry E43` as a subprocess. The H songs are synthetic stand-in names (song-NN), never
// the sealed holdout. Expected values are hand-written constants. No studio process runs. Offline only, never of record.
//   mg_core_tests r6_e43 --mg-evidence EXE --repo DIR --work DIR [--mutate e43_<group>-inv-<n>]
#include "files.h"
#include "entry_run.h"
#include "mg_test_main.h"

#include <cstdio>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace fs = std::filesystem;
using namespace mgh::entry;
using mgh::JsonValue;
using mgh::readBytes;
using mgh::writeBytes;

namespace {

const std::vector<long long> kSeeds = {20261203, 20261204, 20261205};
constexpr int kLevels = 6;
// CONSTRUCT_MAP of the registered analysis (declaration order): construct -> (metric, direction).
const std::vector<std::pair<std::string, std::vector<std::pair<std::string, int>>>> kMap = {
    {"repetition", {{"form.self_similarity_mean", 1}, {"form.repeated_block_coverage", 1}, {"development.novelty_ratio", -1},
                    {"interval.longest_repeat", 1}}},
    {"loop_form", {{"form.section_contrast", -1}, {"song.section_contrast", -1}, {"form.self_similarity_mean", 1}}},
    {"motif_recurrence", {{"melody.motif_recurrence", 1}, {"form.motif_recurrence", 1}, {"song.hook_recurrence", 1}}},
    {"pitch_order", {{"melody.stepwise_ratio", -1}, {"interval.mean_abs", 1}, {"interval.leap_ratio", 1},
                     {"harmony.voice_leading_smoothness", -1}}},
    {"onset_regularity", {{"rhythm.meter_coherence", -1}, {"rhythm.metric_accent_alignment", -1},
                          {"rhythm.groove_consistency", -1}, {"expression.microtiming", 1}}},
    {"chord_fit", {{"harmony.chord_tone_ratio", -1}, {"harmony.chord_tone_duration", -1}, {"song.melody_chord_tone_time", -1}}},
    {"register_separation", {{"arrangement.register_collisions", 1}, {"arrangement.role_separation", -1}, {"voice.crossing_rate", 1}}},
    {"dynamics", {{"expression.velocity_range", -1}, {"expressive.dynamic_range", -1}}},
    {"density", {{"rhythm.onset_entropy", 1}, {"pitch.repeated_ratio", 1}, {"rhythm.ioi_median", -1}}},
};
const int kNullPerm[kLevels] = {3, 1, 2, 0, 5, 4};  // rho 3/7 against the levels
const char* const kOverrides = "{\"RESAMPLES\":200}";
std::string g_mutate;

std::string pieceSha(const std::string& stem, const std::string& c, int lvl, long long seed) {
    return mgh::sha256Hex(stem + "|" + c + "|" + std::to_string(lvl) + "|" + std::to_string(seed));
}

struct Case {
    std::string name;
    std::string mode = "respond";               // respond | contrary | null
    std::set<std::pair<std::string, long long>> crash;
    bool mismatch = false;
    bool fallback = false;
    std::string runMode = "dry";
    std::string holdoutProblem;                 // planted context.holdout_problem (no call recorded)
    std::vector<std::string> hNames;            // planted H song names (default song-01..song-12)
    std::string config = "release";             // the recorded config of every levels call
};

// Old line 163 (US1-4 void): the old test patched control_value so a control responded. The new analysis draws
// control.random per (song, construct, seed, level) from the string seed `E43-control-<song>-<construct>-<seed>-<level>`
// (src/analysis/level_summary.cpp controlValue), so the song names are the only plantable input. These twelve names
// were chosen offline (a search over vc-0001..vc-2999 with Python's random.Random on the same seed strings) because the
// loop_form control.random series of each has a signed Spearman rho of at least 0.8 against the levels, so the control
// meets the monotonicity rule in H: a planted responding control, as in the old case. A hand-written list, never computed
// from the product at test time.
const std::vector<std::string> kVoidNames = {"vc-0015", "vc-0023", "vc-0053", "vc-0057", "vc-0059", "vc-0066",
                                             "vc-0141", "vc-0155", "vc-0169", "vc-0190", "vc-0201", "vc-0240"};

double value(const Case& cs, const std::string& stem, const std::string& c, const std::string& metric, int level) {
    for (const auto& [construct, rows] : kMap) {
        if (construct != c) continue;
        for (const auto& [m, d] : rows) {
            if (m != metric) continue;
            if (cs.mode == "contrary") return -d * level;
            if (cs.mode == "null" && stem.rfind("song-", 0) == 0 && std::stoi(stem.substr(5)) > 6) return d * kNullPerm[level];
            return d * level;
        }
    }
    return 0.5;  // undeclared metric: constant (undefined rho)
}

std::string levelsResult(const Case& cs, const std::string& stem, long long seed) {
    std::set<std::string> metrics = {"other.metric"};
    for (const auto& [c, rows] : kMap)
        for (const auto& [m, d] : rows) metrics.insert(m);
    std::vector<std::string> pieces;
    std::vector<std::pair<std::string, std::string>> song;
    for (const auto& [c, rows] : kMap) {
        for (int l = 0; l < kLevels; ++l)
            pieces.push_back(obj({{"construct", q(c)}, {"level", std::to_string(l)}, {"status", q("ok")}, {"piece_sha256", q("x")},
                                  {"label", obj({{"output_sha256", q(pieceSha(stem, c, l, seed))}, {"eligible", "5"},
                                                 {"planted", std::to_string(l)}})}}));
        std::vector<std::pair<std::string, std::string>> byMetric;
        for (const auto& m : metrics) {
            std::vector<std::string> v;
            for (int l = 0; l < kLevels; ++l) v.push_back(num(value(cs, stem, c, m, l)));
            byMetric.push_back({m, list(v)});
        }
        song.push_back({c, obj(byMetric)});
    }
    return obj({{"levels", "[0,1,2,3,4,5]"}, {"pieces", list(pieces)}, {"song", obj(song)}, {"outcome", q("pass")},
                {"seed", q(std::to_string(seed))}});
}

// The planted root (relative "root" of steps.json context): the MG-717 level-set manifest of the 24 M songs and its
// frozen hash.
void plantRoot(RunFolder& run, const Case& cs) {
    std::vector<std::string> entries;
    for (int n = 1; n <= 24; ++n) {
        char stem[16];
        std::snprintf(stem, sizeof stem, "main-%02d", n);
        for (const auto& [c, rows] : kMap) {
            std::string outs;
            for (int l = 0; l < kLevels; ++l)
                for (const long long s : kSeeds) outs += pieceSha(stem, c, l, s) + "\n";
            std::string sha = mgh::sha256Hex(outs);
            if (cs.mismatch && entries.size() == 5) sha = std::string(64, '0');
            entries.push_back(obj({{"song_id", q(stem)}, {"construct", q(c)}, {"outputs_sha256", q(sha)}}));
        }
    }
    const std::string raw = obj({{"schema", q("midigenesis.r6.construct_levels.v1")}, {"entries", list(entries)}});
    run.file("root/tests/r6/metamorphic/levels/manifest.json", raw);
    run.file("root/tests/r6/metamorphic/levels/frozen.json", obj({{"manifest_sha256", q(mgh::sha256Hex(raw))}}));
}

fs::path build(const fs::path& work, const Case& cs) {
    RunFolder run(work, "case-" + cs.name);
    plantRoot(run, cs);
    std::vector<std::pair<std::string, std::string>> ctx = {{"root", q("root")}, {"fallback_active", cs.fallback ? "true" : "false"},
                                                            {"mode", q(cs.runMode)}};
    if (!cs.holdoutProblem.empty()) ctx.push_back({"holdout_problem", q(cs.holdoutProblem)});
    std::vector<std::string> h, m;
    if (cs.holdoutProblem.empty()) {
        auto stratum = [&](const std::string& prefix, int count, const std::string& dir, std::vector<std::string>& out) {
            for (int n = 1; n <= count; ++n) {
                char stem[16];
                std::snprintf(stem, sizeof stem, "%s-%02d", prefix.c_str(), n);
                if (prefix == "song" && !cs.hNames.empty()) std::snprintf(stem, sizeof stem, "%s", cs.hNames[n - 1].c_str());
                std::vector<std::string> calls;
                for (const long long seed : kSeeds) {
                    const std::vector<std::string> argv = {"validity", "levels", "--input", dir + "/" + stem + ".mgl", "--seed",
                                                           std::to_string(seed)};
                    if (cs.crash.count({stem, seed})) {
                        const int k = run.raw(argv, "3221225477", "");
                        calls.push_back(obj({{"seed", std::to_string(seed)}, {"status", q("crash exit 3221225477")}, {"call", std::to_string(k)}}));
                        break;  // a song stops at its first failed seed
                    }
                    const int k = run.call({argv, "0", envOk(levelsResult(cs, stem, seed)), "midigenesis_ws", cs.config});
                    calls.push_back(obj({{"seed", std::to_string(seed)}, {"status", q("ok")}, {"call", std::to_string(k)}}));
                }
                out.push_back(obj({{"song", q(stem)}, {"calls", list(calls)}}));
            }
        };
        stratum("song", 12, "standin-holdout", h);
        stratum("main", 24, "tests/fixtures/r6/main/songs", m);
    }
    run.steps(obj({{"schema", q("mg.entry.steps/1")}, {"run_id", q(run.runId())}, {"entry", q("E43")}, {"context", obj(ctx)},
                   {"strata", obj({{"H", list(h)}, {"M", list(m)}})}}));
    run.finish();
    return run.dir();
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_e43, int argc, char** argv) {
    const fs::path exe = option(argc, argv, "--mg-evidence");
    const fs::path repo = option(argc, argv, "--repo");
    const fs::path work = option(argc, argv, "--work");
    g_mutate = option(argc, argv, "--mutate");
    if (exe.empty() || repo.empty() || work.empty()) {
        std::fprintf(stderr, "usage: r6_e43 --mg-evidence EXE --repo DIR --work DIR\n");
        return 2;
    }
    fs::remove_all(work);
    fs::create_directories(work);
    mgh::Report c("r6_e43");
    const std::string ov = overridesFile(work, "e43", kOverrides);
    try {
        // ---- block 1: registered constants through the single source (describe)
        // Mutation `e43_sizes-inv-1`: two seeds through the test overrides, as the old side's mutated oracle SEEDS line.
        const Evidence dsc = g_mutate == "e43_sizes-inv-1"
                                 ? runEvidence(exe, {"entry", "describe", "--entry", "E43", "--test-overrides",
                                                     overridesFile(work, "e43-sizes", "{\"SEEDS\":[20261203,20261204]}")})
                                 : describe(exe, "E43");
        const JsonValue* k = at(dsc.doc, "result.constants");
        bool sizes = size(at(k, "CONSTRUCT_MAP.value")) == 9;
        if (const JsonValue* cm = at(k, "CONSTRUCT_MAP.value"))
            for (const auto& [name, rows] : cm->members) sizes = sizes && rows.items.size() >= 2 && rows.items.size() <= 4;
        c.check(dsc.code() == 0 && same(at(k, "SEEDS.value"), "[20261203,20261204,20261205]") &&
                    same(at(k, "LEVELS.value"), "[0,1,2,3,4,5]") && near(at(k, "THRESHOLD.value"), 0.8) && sizes,
                "E43-01", "E43 sizes: seeds 20261203..05, levels 0..5, threshold 0.8, 9 constructs with 2-4 declared metrics: " +
                              dsc.brief());

        // ---- block 2: the simulated cases as planted run folders
        // Probe `e43_calls-inv-1` (not a mutation case: specs/976-.../amendments/002.md): the levels calls recorded under the
        // debug config, as the old side's mutated oracle call. The analysis does not check a recorded call's config, so this
        // probe passes; it stays so the reported gap can be rerun.
        Case primary{"respond", g_mutate == "e43_primary-inv-1" ? "contrary" : "respond"};
        if (g_mutate == "e43_calls-inv-1") primary.config = "debug";
        const fs::path base = build(work, primary);
        Evidence e = analyze(exe, "E43", base, ov);
        const JsonValue* res = e.result();
        bool songValues = size(at(res, "primary.song_values")) == 12;
        if (const JsonValue* sv = at(res, "primary.song_values"))
            for (const auto& v : sv->items) songValues = songValues && near(&v, 0.2);
        c.check(str(at(res, "outcome")) == "support" && same(at(res, "primary.n_units"), "12") &&
                    near(at(res, "primary.p_raw"), 1.0 / 4096.0, 1e-12) && near(at(res, "primary.estimate"), 0.2) && songValues &&
                    str(at(res, "primary.method")) == "wilcoxon_signed_rank_exact" && size(at(res, "primary.interval")) == 2 &&
                    number(at(res, "primary.mde")) > 0,
                "E43-02", "US1-1 song values 0.2, exact p 1/4096, shift 0.2: " + e.brief());
        std::set<std::string> written;
        if (const JsonValue* w = at(e.record(), "written"))
            for (const auto& [name, v] : w->members) written.insert(name);
        c.check(written == std::set<std::string>{"levels-manifest-h.json", "metrics.json", "songs.json"}, "E43-04",
                "evidence files written: levels-manifest-h.json, metrics.json, songs.json");
        const JsonValue* sec = at(res, "secondary");
        c.check(str(at(sec, "strata.M.status")) == "ok" && truthy(at(sec, "level_set.regenerated_matches")) &&
                    same(at(sec, "level_set.compared"), "216"),
                "E43-05", "US2-1 M level set equals the planted frozen manifest: " + str(at(sec, "level_set")));
        const JsonValue rows = runFile(base, "metrics.json");
        int decl = 0, declHold = 0, ctl = 0, ctlHold = 0;
        for (const auto& r : rows.items) {
            if (truthy(r.find("control"))) {
                ++ctl;
                ctlHold += str(r.find("verdict")) == "holds";
                continue;
            }
            ++decl;
            declHold += str(r.find("verdict")) == "holds" && near(at(&r, "auc.estimate"), 1.0) && same(r.find("violations"), "0") &&
                        !isNull(r.find("bh_p")) && r.find("bh_p");
        }
        c.check(decl == 2 * 29 && declHold == decl, "E43-06",
                "US2-1 every declared metric holds in both strata with AUC 1, no isotonic violation and a BH p: " +
                    std::to_string(declHold) + " of " + std::to_string(decl));
        c.check(ctl == 2 * 9 * 2 && ctlHold == 0, "E43-07", "controls fail in both strata: " + std::to_string(ctl));
        c.check(same(at(sec, "agreement.pairs"), "29") && near(at(sec, "agreement.share"), 1.0), "E43-08",
                "US2-3 agreement: " + str(at(sec, "agreement")));
        bool rt = size(at(sec, "redteam")) == 2;
        if (const JsonValue* r = at(sec, "redteam"))
            for (const auto& [name, v] : r->members) rt = rt && v.text.rfind("not_estimable", 0) == 0;
        c.check(rt, "E43-09", "RT-C15-2 and RT-C16-1 not estimable");
        const JsonValue man = runFile(base, "levels-manifest-h.json");
        c.check(size(at(man, "entries")) == 12 * 9 && str(at(sec, "h_manifest_sha256")).size() == 64, "E43-10",
                "H level-set manifest written and hashed");

        e = analyze(exe, "E43", build(work, {"contrary", g_mutate == "e43_outcomes-inv-1" ? "respond" : "contrary"}), ov);
        c.check(str(at(e.result(), "outcome")) == "contrary" && number(at(e.result(), "primary.estimate")) < 0, "E43-11",
                "US1-2 contrary: " + e.brief());
        e = analyze(exe, "E43", build(work, {"null", "null"}), ov);
        // d = [0.2]*6 + [3/7 - 0.8]*6: W+ = 21 of tied ranks 3.5 and 9.5; exact P(W+ >= 21) = 3766/4096.
        c.check(str(at(e.result(), "outcome")) == "null" && near(at(e.result(), "primary.p_raw"), 3766.0 / 4096.0, 1e-9), "E43-12",
                "US1-2 mixed songs -> null: " + e.brief());

        // US1-3: the holdout state is judged by the step list before any call; the analysis carries the problem.
        Case nh{"no-holdout"};
        if (g_mutate != "e43_holdout-inv-1") nh.holdoutProblem = "holdout not verified: no sealed list";
        const fs::path nhRun = build(work, nh);
        e = analyze(exe, "E43", nhRun, ov);
        c.check(str(at(e.result(), "outcome")) == "not_estimable" && contains(str(at(e.result(), "reason")), "holdout not verified") &&
                    size(at(e.record(), "inputs_read")) == 0,
                "E43-13", "US1-3 no verified holdout -> not_estimable, no studio call read: " + e.brief());
        Case sealed{"sealed"};
        sealed.holdoutProblem = "holdout not verified: sealed";
        e = analyze(exe, "E43", build(work, sealed), ov);
        c.check(str(at(e.result(), "outcome")) == "not_estimable" && str(at(e.result(), "reason")).size() >= 6 &&
                    str(at(e.result(), "reason")).compare(str(at(e.result(), "reason")).size() - 6, 6, "sealed") == 0,
                "E43-14", "US1-3 sealed holdout -> not_estimable naming the state: " + e.brief());
        Case vd{"void"};  // US1-4 (old line 163)
        vd.hNames = kVoidNames;
        if (g_mutate == "e43_void-inv-1") vd.hNames[0] = "song-01", vd.hNames[1] = "song-02", vd.hNames[2] = "song-03",
                                          vd.hNames[3] = "song-04", vd.hNames[4] = "song-05", vd.hNames[5] = "song-06";
        e = analyze(exe, "E43", build(work, vd), ov);
        c.check(str(at(e.result(), "outcome")) == "not_estimable" && str(at(e.result(), "reason")).rfind("void: control", 0) == 0 &&
                    contains(str(at(e.result(), "reason")), "H loop_form/control.random"),
                "E43-VOID", "US1-4 void: " + e.brief());

        Case mm{"mismatch"};
        mm.mismatch = g_mutate != "e43_levelset-inv-1";
        const fs::path mmRun = build(work, mm);
        e = analyze(exe, "E43", mmRun, ov);
        bool noM = true;
        for (const auto& r : runFile(mmRun, "metrics.json").items) noM = noM && str(r.find("stratum")) != "M";
        c.check(str(at(e.result(), "outcome")) == "support" &&
                    str(at(e.result(), "secondary.strata.M.status")) == "not_estimable: level_set_mismatch" &&
                    same(at(e.result(), "secondary.level_set.differing"), "1") && noM,
                "E43-15", "US2-2 a differing level-set entry refuses M, the primary unchanged: " + e.brief());

        Case cr{"crash"};
        cr.crash = {{"song-03", kSeeds[1]}};
        e = analyze(exe, "E43", build(work, cr), ov);
        bool listed = false;
        if (const JsonValue* x = at(e.result(), "secondary.excluded"))
            for (const auto& r : x->items) listed = listed || (str(r.find("id")) == "H:song-03" && same(r.find("seed"), "20261204"));
        c.check(str(at(e.result(), "outcome")) == "support" && same(at(e.result(), "primary.n_units"), "11") && listed, "E43-16",
                "a crashed song is excluded and listed (n 11): " + e.brief());
        const Evidence dryE = e;  // E43-17 below: the dry run's result
        // C13: the run of record writes the raw table (registered mode refuses test overrides: registered RESAMPLES).
        Case reg{"registered"};
        reg.crash = {{"song-03", kSeeds[1]}};
        reg.runMode = "registered";
        const fs::path regRun = build(work, reg);
        const Evidence er = runEvidence(exe, {"entry", "analyze", "--entry", "E43", "--run", regRun.string(), "--mode", "registered"}, 900);
        const JsonValue raw = runFile(regRun, "raw.json");
        int ok = 0, tf = 0;
        bool song03 = false;
        for (const auto& r : at(raw, "rows") ? at(raw, "rows")->items : std::vector<JsonValue>{}) {
            ok += str(r.find("status")) == "ok";
            tf += str(r.find("status")) == "technical_failure";
            song03 = song03 || (str(r.find("unit")) == "song-03" && str(r.find("status")) == "technical_failure");
        }
        c.check(er.code() == 0 && str(at(raw, "schema")) == "mg.multiverse.raw/1" && str(at(raw, "reference")) == "threshold_0.8" &&
                    ok == 11 && tf == 1 && song03 && at(er.record(), "written") && at(er.record(), "written")->find("raw.json"),
                "E43-18", "C13: the run of record writes raw.json (12 rows, the crashed song a technical failure): " + er.brief());
        // Mutation `e43_raw-inv-1`: the check reads the run of record instead of the dry run, as the old side's mutated
        // dry run made of record writes its table.
        const bool rawMut = g_mutate == "e43_raw-inv-1";
        c.check(!fs::exists((rawMut ? regRun : base) / "raw.json") && !at((rawMut ? er : dryE).result(), "raw_tables"), "E43-17",
                "chore C20: dry mode writes no raw.json and no raw_tables");

        Case fb{"fallback"};
        fb.fallback = true;
        e = analyze(exe, "E43", build(work, fb), ov);
        c.check(str(at(e.result(), "primary.method")) == "sign_test" && near(at(e.result(), "primary.p_raw"), 1.0 / 4096.0, 1e-12),
                "E43-19", "fallback: exact sign test: " + e.brief());

        // ---- block 4 (row O10), block 6 (condition 5), block 7 (offline), block 8 (freeze)
        o10Block(c, exe, "E43", [&](const std::string& n) { return build(work, {n}); }, ov, "E43");
        // condition 10: a recorded levels reply without `song` names the key and the file
        {
            const fs::path d = build(work, {"cond10"});
            writeBytes(d / RunFolder::callPath(1), envOk("{\"levels\":[0,1,2,3,4,5],\"pieces\":[]}"));
            std::string idx = readBytes(d / "recorded/index.jsonl");
            const std::string oldSha = mgh::sha256Hex(envOk(levelsResult({"x"}, "song-01", kSeeds[0])));
            const std::size_t p = idx.find(oldSha);
            if (p != std::string::npos) idx.replace(p, 64, mgh::sha256Hex(envOk("{\"levels\":[0,1,2,3,4,5],\"pieces\":[]}")));
            writeBytes(d / "recorded/index.jsonl", idx);
            e = analyze(exe, "E43", d, ov);
            c.check(e.code() == 5 && e.errorCode() == "entry.validation.missing_key" && contains(e.errorMessage(), "song") &&
                        contains(e.errorMessage(), "recorded/call-0001.json"),
                    "E43-C10", "a levels reply without `song` fails with exit 5 naming the key and the file: " + e.brief());
        }
        raiseBlock(c, exe, "E43", base, work, "E43", "AttributeError");
        offlineBlock(c, repo, "scripts/experiments/e43/analysis.py", "E43-OFFLINE", g_mutate == "e43_offline-inv-1");
        freezeBlock(c, exe, repo, "E43");
    } catch (const std::exception& ex) {
        c.check(false, "E43-EXC", std::string("exception: ") + ex.what());
    }
    // ---- block 8 (T027): the registration pin. scripts/experiments/frozen.json is byte-unchanged (sha256 of its LF
    // form, so a CRLF checkout gives the same hash); a registration change fails here before any run of record.
    try {
        std::string fz = mgh::readBytes(repo / "scripts" / "experiments" / "frozen.json");
        for (std::size_t i = fz.find("\r\n"); i != std::string::npos; i = fz.find("\r\n", i)) fz.erase(i, 1);
        c.check(mgh::sha256Hex(fz) == "114bbf643b63d7b5922b4a37fafb8ed3c270192d780125c323ed65e300f11f77", "E43-B8",
                "frozen.json pinned by sha256 (LF form): " + mgh::sha256Hex(fz));
    } catch (const std::exception& ex) {
        c.check(false, "E43-B8", std::string("frozen.json unreadable: ") + ex.what());
    }
    return c.finish();
}
