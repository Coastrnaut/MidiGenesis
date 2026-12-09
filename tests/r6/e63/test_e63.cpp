// MG-977 (Round 7 HD) research.r6_e63: the E63 parser-only route on held-out phrasings, fixture-fed. Converted from
// test_e63.py (assertion map specs/977-mg-977-convert-entry-tests-e63-e57-e52-e31-e03-e64/evidence/
// test_e63.assertion-map.md). Each simulated-studio case of the old test (support, contrary, null, sealed holdout,
// Round 1 grammar, a crash and a refusal, the E57 seed-2026 check) becomes a run folder built here with
// tests/harness/entry_run.h in the step list's call order (P-text `lab arm` then `adherence` per prompt and seed, then
// the E57 check calls) with the text-stated attribute rows the step list prepares (planted: 30 tuning prompts, 10
// committed held-out prompts, 30 synthetic stand-in sealed briefs by id only), and is fed to
// `mg_evidence entry analyze --entry E63` as a subprocess. No studio process runs. Offline only, never of record.
//   mg_core_tests r6_e63 --mg-evidence EXE --repo DIR --work DIR [--mutate e63_<group>-inv-<n>]
#include "files.h"
#include "entry_run.h"
#include "mg_test_main.h"

#include <cstdio>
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
const char* const kNames[12] = {"C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"};
const char* const kOverrides = "{\"RESAMPLES\":400}";
std::string g_mutate;

struct Unit {
    std::string set, source, id, tonic, mode;
    int pc = 2;
    bool tempo = false;  // tempo 100 stated in the text (the arm defaults to 120 and announces it)
};

std::vector<Unit> units() {
    std::vector<Unit> u;
    for (int i = 1; i <= 30; ++i) {
        char id[8];
        std::snprintf(id, sizeof id, "P%03d", i);
        u.push_back({"tuning", "tuning", id, "D", "minor"});
    }
    for (int i = 31; i <= 40; ++i) {  // committed held-out prompts; P031..P035 state a sharp tonic
        char id[8];
        std::snprintf(id, sizeof id, "P%03d", i);
        if (i <= 35) u.push_back({"heldout", "committed", id, "F#", "major", 6});
        else u.push_back({"heldout", "committed", id, "D", "minor"});
    }
    for (int n = 1; n <= 30; ++n) {
        char id[16];
        std::snprintf(id, sizeof id, "brief-%02d", n);
        Unit b{"heldout", "sealed", id, "D", "minor"};
        b.tempo = n <= 3;
        u.push_back(b);
    }
    return u;
}

std::string attrs(const Unit& u) {
    std::vector<std::pair<std::string, std::string>> a = {
        {"key_tonic", obj({{"value", q(u.tonic)}, {"pc", std::to_string(u.pc)}, {"source", q("text")}})},
        {"mode", obj({{"value", q(u.mode)}, {"source", q("text")}})}};
    if (u.tempo) a.push_back({"tempo", obj({{"value", "100"}, {"source", q("text")}})});
    return obj(a);
}

struct Case {
    std::string name;
    std::set<std::string> miss;                       // realised a semitone off
    std::set<std::pair<std::string, long long>> crash, refuse;
    std::string grammar = "current";
    std::string problem;                              // planted step-list problem (sealed holdout)
    std::string e57 = "none";                         // none | record (30 recorded) | dry (rows null)
};

// One P-text realisation: the lab arm call and its adherence call; returns the seed row JSON.
std::string realise(RunFolder& run, const Case& cs, const Unit& u, long long seed, bool fromCheck = false) {
    const std::string ss = std::to_string(seed);
    // A sealed stand-in brief's prompt carries the old test's marker text (`A stand-in brief text N: ...`), so E63-FR008
    // can show that no file the analysis writes copies a brief's text (FR-008: briefs by id only).
    const std::string prompt = u.source == "sealed"
                                   ? "A stand-in brief text " + std::to_string(std::stoi(u.id.substr(6))) +
                                         ": a short piece in D minor" + (u.tempo ? " at 100 BPM" : "") + "."
                                   : u.id + " text";
    const std::vector<std::string> arm = {"lab", "arm", "--arm", "P-text", "--prompt-id", u.id, "--seed", ss, "--prompt",
                                          prompt, "--out", "arms/" + u.id + "-" + ss + ".json"};
    if (!fromCheck && cs.crash.count({u.id, seed}))
        return obj({{"seed", ss}, {"arm_call", std::to_string(run.raw(arm, "3221225477", ""))}, {"adherence", "null"}});
    if (!fromCheck && cs.refuse.count({u.id, seed}))
        return obj({{"seed", ss}, {"arm_call", std::to_string(run.call({arm, "5", envErr("studio.validation")}))},
                    {"adherence", "null"}});
    std::vector<std::string> defaulted = {"genre", "tempo"};
    const int armCall = run.ok(arm, obj({{"arm", q("P-text")}, {"manifest", obj({{"grammar", q(cs.grammar)}})},
                                         {"defaulted", strs(defaulted)}}));
    const int pc = cs.miss.count(u.id) ? (u.pc + 1) % 12 : u.pc;
    const std::string key = std::string(kNames[pc]) + " " + u.mode;
    const int adh = run.ok({"adherence", "--score", "arms/" + u.id + "-" + ss + ".json"},
                           obj({{"realised_key", obj({{"key", q(key)}, {"evidence", q("notes_only")}})},
                                {"score_vs_plan", obj({{"tempo", obj({{"actual", q("120")}})}, {"metre", obj({{"actual", q("4/4")}})}})}}));
    return obj({{"seed", ss}, {"arm_call", std::to_string(armCall)}, {"adherence", std::to_string(adh)}});
}

fs::path build(const fs::path& work, const Case& cs) {
    RunFolder run(work, "case-" + cs.name);
    std::vector<std::pair<std::string, std::string>> top = {{"schema", q("mg.entry.steps/1")}, {"run_id", q(run.runId())},
                                                            {"entry", q("E63")},
                                                            {"context", obj({{"fallback_active", "false"}, {"dry_run", "true"}})}};
    if (!cs.problem.empty()) {
        top.push_back({"problem", q(cs.problem)});
        run.steps(obj(top));
        run.finish();
        return run.dir();
    }
    std::vector<std::string> rows;
    const auto all = units();
    for (const auto& u : all) {
        std::vector<std::string> seeds;
        for (const long long s : kSeeds) seeds.push_back(realise(run, cs, u, s));
        rows.push_back(obj({{"set", q(u.set)}, {"source", q(u.source)}, {"id", q(u.id)}, {"attrs", attrs(u)}, {"seeds", list(seeds)}}));
    }
    std::string e57 = obj({{"rows", "null"}, {"recorded", "null"}});
    if (cs.e57 == "record") {
        std::vector<std::string> check;
        for (const auto& u : all) {
            if (u.set != "tuning") continue;
            std::string row = realise(run, cs, u, 2026, true);
            const std::string tonic = obj({{"key_tonic", obj({{"value", q(u.tonic)}, {"pc", std::to_string(u.pc)}})}});
            row = row.substr(0, row.size() - 1) + ",\"id\":" + q(u.id) + ",\"attrs\":" + tonic + ",\"full\":" + attrs(u) + "}";
            check.push_back(row);
        }
        e57 = obj({{"rows", list(check)}, {"recorded", g_mutate == "e63_e57-inv-1" ? "29" : "30"}});
    }
    top.push_back({"units", list(rows)});
    top.push_back({"e57", e57});
    run.steps(obj(top));
    run.finish();
    return run.dir();
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_e63, int argc, char** argv) {
    const fs::path exe = option(argc, argv, "--mg-evidence");
    const fs::path repo = option(argc, argv, "--repo");
    const fs::path work = option(argc, argv, "--work");
    g_mutate = option(argc, argv, "--mutate");
    if (exe.empty() || repo.empty() || work.empty()) {
        std::fprintf(stderr, "usage: r6_e63 --mg-evidence EXE --repo DIR --work DIR\n");
        return 2;
    }
    fs::remove_all(work);
    fs::create_directories(work);
    mgh::Report c("r6_e63");
    const std::string ov = overridesFile(work, "e63", kOverrides);
    try {
        // ---- block 1: registered constants (describe)
        const Evidence dsc = describe(exe, "E63");
        const JsonValue* k = at(dsc.doc, "result.constants");
        c.check(dsc.code() == 0 && same(at(k, "SEEDS.value"), "[20261203,20261204,20261205]") && near(at(k, "MARGIN.value"), -0.15) &&
                    same(at(k, "BOOT_SEED.value"), "20261203") && same(at(k, "CHECK_SEED.value"), "2026") &&
                    isNull(at(k, "MAX_PROMPTS.value")) && same(at(k, "E57_CHECK.value"), "true"),
                "E63-01", "E63 sizes: seeds 20261203..05, margin -0.15, bootstrap seed 20261203, E57 check at seed 2026: " + dsc.brief());

        // ---- block 2: planted cases
        Case sup{"support"};
        if (g_mutate == "e63_primary-inv-1") sup.miss = {"brief-04", "brief-05", "brief-06", "brief-07"};
        const fs::path base = build(work, sup);
        Evidence e = analyze(exe, "E63", base, ov);
        const JsonValue* res = e.result();
        c.check(str(at(res, "outcome")) == "support", "E63-02", "US1-1 support: " + e.brief());
        const double want = (10.0 + 27.0 + 3.0 * 2.0 / 3.0) / 40.0 - 1.0;  // briefs 1-3: tonic and mode met, tempo missed
        c.check(same(at(res, "primary.n_units"), "40") && same(at(res, "primary.n_tuning"), "30") &&
                    near(at(res, "primary.estimate"), want, 1e-6) && near(at(res, "primary.rates.tuning"), 1.0) &&
                    near(at(res, "primary.margin"), -0.15) && number(at(res, "primary.lower_one_sided_95")) > -0.15 &&
                    number(at(res, "primary.p_raw")) > 0 && number(at(res, "primary.p_raw")) < 0.05 &&
                    same(at(res, "primary.grammar"), "[\"current\"]") && at(res, "primary.mde"),
                "E63-03", "SC-001 hand-computed rates and difference " + num(want) + ": " + str(at(res, "primary")));
        const JsonValue prompts = runFile(base, "prompts.json");
        bool noTempo = true;
        for (const auto& r : prompts.items) {
            const std::string id = str(r.find("id"));
            const bool stated = id == "brief-01" || id == "brief-02" || id == "brief-03";
            noTempo = noTempo && (stated || !at(&r, "attrs.tempo"));
        }
        c.check(noTempo && size(&prompts) == 70, "E63-04", "SC-003 hint-only tempo never scored (only text-stated tempo rows)");
        const JsonValue* sec = at(res, "secondary");
        c.check(same(at(sec, "misses.tempo"), "{\"announced_default\":9}") && same(at(sec, "misses.key"), "{}") &&
                    same(at(sec, "per_attribute.tempo.k"), "0") && same(at(sec, "per_attribute.tempo.n"), "3") &&
                    same(at(sec, "per_attribute.key_tonic.k"), "40"),
                "E63-05", "US2-2 miss classes and per-prompt coverage: " + str(at(sec, "misses")) + " " + str(at(sec, "per_attribute")));
        const JsonValue der = runFile(base, "derangement.json");
        bool noFixed = size(at(der, "map")) == 40;
        if (const JsonValue* m = at(der, "map"))
            for (const auto& [kk, v] : m->members) noFixed = noFixed && kk != v.text;
        bool order = size(at(der, "order")) == 40 && str(at(der, "order[10]")) == "brief-01";
        for (int i = 0; i < 10 && order; ++i) {
            char id[8];
            std::snprintf(id, sizeof id, "P%03d", 31 + i);
            order = str(at(der, "order[" + std::to_string(i) + "]")) == id;
        }
        c.check(noFixed && order, "E63-06", "FR-006 derangement over the ordered held-out ids with no fixed point");
        bool ids = size(at(res, "secondaries")) == 3 && str(at(res, "secondaries[0].id")) == "E63.derangement" &&
                   str(at(res, "secondaries[1].id")) == "E63.source_committed" && str(at(res, "secondaries[2].id")) == "E63.source_sealed";
        if (const JsonValue* s = at(res, "secondaries"))
            for (const auto& x : s->items)
                ids = ids && x.find("p_raw") && x.find("p_raw")->kind == JsonValue::Kind::Number &&
                      x.find("step_down_rejected") && x.find("step_down_rejected")->kind == JsonValue::Kind::Bool;
        c.check(ids && same(at(sec, "sources.committed.n"), "10") && same(at(sec, "sources.sealed.n"), "30"), "E63-07",
                "FR-006 Holm over three members, sources apart: " + str(at(res, "secondaries")));
        c.check(str(at(sec, "e57_check.status")) == "not_estimable", "E63-08", "US2-3 no recorded E57 result");
        std::string why;
        c.check(pRulesPass(exe, repo, work, "E63", res, why), "E63-09", "the result passes the registered p rules: " + why);
        std::string written = e.r.out;  // old line 156: the result record and every file the analysis wrote (support case)
        for (const char* f : {"prompts.json", "derangement.json"}) {
            try {
                written += readBytes(base / f);
            } catch (const std::exception&) {
                written += std::string("(missing ") + f + ")";
            }
        }
        c.check(written.find("(missing") == std::string::npos && written.find("stand-in brief text") == std::string::npos &&
                    written.find("brief-01") != std::string::npos,
                "E63-FR008", "FR-008 the analysis' files name sealed briefs by id only");

        // contrary: every held-out prompt realised a semitone off
        Case con{"contrary"};
        for (const auto& u : units())
            if (u.set == "heldout") con.miss.insert(u.id);
        e = analyze(exe, "E63", build(work, con), ov);
        res = e.result();
        double keyMisses = 0;
        if (const JsonValue* km = at(res, "secondary.misses.key"))
            for (const auto& [kk, v] : km->members) keyMisses += std::stod(v.text);
        c.check(str(at(res, "outcome")) == "contrary" && number(at(res, "primary.interval[1]")) < -0.15, "E63-10",
                "US1-2 contrary: " + e.brief());
        c.check(number(at(res, "secondary.misses.key.hyphenated_accidental")) > 0 && keyMisses == 40 * 3, "E63-11",
                "US2-2 key miss classes: " + str(at(res, "secondary.misses.key")));
        // null: 8 sealed briefs missed, the interval spans the margin
        Case nul{"null"};
        for (int n = 4; n < 12; ++n) {
            char id[16];
            std::snprintf(id, sizeof id, "brief-%02d", n);
            nul.miss.insert(id);
        }
        e = analyze(exe, "E63", build(work, nul), ov);
        res = e.result();
        c.check(str(at(res, "outcome")) == "null" && number(at(res, "primary.interval[0]")) < -0.15 &&
                    number(at(res, "primary.interval[1]")) > -0.15,
                "E63-12", "US1-3 null: " + e.brief());
        // sealed holdout: the step list's problem, no realisation recorded
        Case sealed{"sealed"};
        sealed.problem = "holdout not verified: sealed";
        e = analyze(exe, "E63", build(work, sealed), ov);
        c.check(str(at(e.result(), "outcome")) == "not_estimable" && contains(str(at(e.result(), "reason")), "holdout not verified"),
                "E63-13", "US1-4 / SC-002 sealed: " + e.brief());
        // Round 1 grammar
        Case r1{"round1"};
        r1.grammar = "round1";
        e = analyze(exe, "E63", build(work, r1), ov);
        c.check(str(at(e.result(), "outcome")) == "not_estimable" && str(at(e.result(), "reason")).rfind("round1_grammar", 0) == 0,
                "E63-14", "US1-5 Round 1 grammar: " + e.brief());
        // crash and refusal
        Case cr{"crash"};
        cr.crash = {{"P001", 20261204}};
        cr.refuse = {{"P031", 20261203}};
        const fs::path crRun = build(work, cr);
        e = analyze(exe, "E63", crRun, ov);
        res = e.result();
        const JsonValue crPrompts = runFile(crRun, "prompts.json");
        const JsonValue* p001 = nullptr;
        const JsonValue* p031 = nullptr;
        for (const auto& r : crPrompts.items) {
            if (str(r.find("id")) == "P001") p001 = &r;
            if (str(r.find("id")) == "P031") p031 = &r;
        }
        int okSeeds = 0;
        if (const JsonValue* s = at(p001, "seeds"))
            for (const auto& x : s->items) okSeeds += str(x.find("status")) == "ok";
        c.check(same(at(e.record(), "exclusions"), "[{\"reason\":\"crash exit 3221225477\",\"unit\":\"tuning:P001:20261204\"}]") &&
                    okSeeds == 2 && near(at(p001, "value"), 1.0),
                "E63-15", "edge: a crash is excluded and listed, the prompt keeps its other seeds: " + e.brief());
        c.check(same(at(res, "secondary.refused"), "[{\"exit\":5,\"id\":\"heldout:P031:20261203\"}]") && near(at(p031, "value"), 2.0 / 3.0, 1e-12),
                "E63-16", "edge: a refusal scores 0 on every stated attribute: " + str(at(res, "secondary.refused")));
        // the E57 equality check against a recorded result; a dry E57 result is never used (rows null)
        Case rec{"e57"};
        rec.e57 = "record";
        const fs::path recRun = build(work, rec);
        e = analyze(exe, "E63", recRun, ov);
        int checkCalls = 0;
        {
            const std::string idx = mgh::readBytes(recRun / "recorded/index.jsonl");
            std::size_t p = 0;
            while ((p = idx.find("\"--seed\",\"2026\"", p)) != std::string::npos) {
                ++p;
                ++checkCalls;
            }
        }
        c.check(str(at(e.result(), "secondary.e57_check.status")) == "equal" && same(at(e.result(), "secondary.e57_check.ours"), "30") &&
                    checkCalls == 30,
                "E63-17", "US2-3 E57 seed-2026 check: " + str(at(e.result(), "secondary.e57_check")));
        Case dry{"e57-dry"};
        dry.e57 = "dry";
        e = analyze(exe, "E63", build(work, dry), ov);
        c.check(str(at(e.result(), "secondary.e57_check.status")) == "not_estimable", "E63-18", "US2-3 a dry E57 result is never used");

        // ---- blocks 4-8
        o10Block(c, exe, "E63", [&](const std::string& n) { return build(work, {n}); }, ov, "E63");
        {
            const fs::path d = build(work, {"cond10"});
            const std::string bad = envOk(obj({{"realised_key", obj({{"key", q("D minor")}})}, {"score_vs_plan", "{}"}}));
            const std::string good = mgh::readBytes(d / RunFolder::callPath(2));
            writeBytes(d / RunFolder::callPath(2), bad);
            std::string idx = mgh::readBytes(d / "recorded/index.jsonl");
            const std::size_t p = idx.find(mgh::sha256Hex(good));
            if (p != std::string::npos) idx.replace(p, 64, mgh::sha256Hex(bad));
            writeBytes(d / "recorded/index.jsonl", idx);
            e = analyze(exe, "E63", d, ov);
            c.check(e.code() == 5 && e.errorCode() == "entry.validation.missing_key" && contains(e.errorMessage(), "tempo") &&
                        contains(e.errorMessage(), "recorded/call-0002.json"),
                    "E63-C10", "an adherence reply without score_vs_plan.tempo fails with exit 5 naming the key and file: " + e.brief());
        }
        raiseBlock(c, exe, "E63", base, work, "E63", "ValueError");
        offlineBlock(c, repo, "scripts/experiments/e63/analysis.py", "E63-OFFLINE", g_mutate == "e63_offline-inv-1");
        freezeBlock(c, exe, repo, "E63");
    } catch (const std::exception& ex) {
        c.check(false, "E63-EXC", std::string("exception: ") + ex.what());
    }
    // ---- block 8 (T027): the registration pin. scripts/experiments/frozen.json is byte-unchanged (sha256 of its LF
    // form, so a CRLF checkout gives the same hash); a registration change fails here before any run of record.
    try {
        std::string fz = mgh::readBytes(repo / "scripts" / "experiments" / "frozen.json");
        for (std::size_t i = fz.find("\r\n"); i != std::string::npos; i = fz.find("\r\n", i)) fz.erase(i, 1);
        c.check(mgh::sha256Hex(fz) == "114bbf643b63d7b5922b4a37fafb8ed3c270192d780125c323ed65e300f11f77", "E63-B8",
                "frozen.json pinned by sha256 (LF form): " + mgh::sha256Hex(fz));
    } catch (const std::exception& ex) {
        c.check(false, "E63-B8", std::string("frozen.json unreadable: ") + ex.what());
    }
    return c.finish();
}
