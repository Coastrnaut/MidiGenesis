// MG-763 (R6-094) core.r6_auto_fault_locator: the taxonomy locator scored on the MG-681 seeded-fault answer key and
// on the process-fault mock scripts.
//  Seeded part (US1, SC-001): every non-refused pair of tests/r6/faults-v2/answer-key.json (version 2 of the key,
//  MG-894 velocity factor) is rebuilt with the MG-681
//  planting library (output hash compared with the key), evaluated with the plan's own declarations as the brief (and
//  the key's recurrence ceiling for the recurrence class), and located: exactly one fault of the class's code, equal to
//  the key's track (null for the song-level classes), bar, bar_last and section. Every unfaulted song (the 24 inputs,
//  ceiling = their own exact recurrence) gives no fault of the five planted codes.
//  Process part (US2, SC-002/003): each script of tests/r6/autonomy/faults/process-scripts runs through AutonomyLoop
//  on a draft branch (stale_revision: the person edits the draft while the repair is checked); the classified codes
//  equal the script's expect_codes; the unknown-failure probe is `unclassified` with its raw code kept; counts sum to
//  located faults plus failure steps (plus the run error), nothing dropped.
//  Album part (T012): a constructed album report is classified to one track or one seam per failed check.
//   mg_core_tests r6_auto_fault_locator_check ROOT
// Qt-free, offline: the mock is the scripted test provider, nothing is sent anywhere, 0 USD.
#include "mg_test_main.h"

#include <algorithm>
#include <map>
#include <tuple>
#include <set>

#include "../loop/auto_loop_common.h"
#include "midigenesis/analysis/brief_adherence.h"
#include "midigenesis/analysis/fault_suite.h"
#include "midigenesis/analysis/transform_suite.h"
#include "midigenesis/core/project.h"
#include "midigenesis/evolution/campaign_guards.h"
#include "midigenesis/orchestration/autonomy_faults.h"
#include "midigenesis/orchestration/autonomy_log.h"
#include "midigenesis/orchestration/autonomy_stop.h"

using namespace autoloop;

namespace {

constexpr std::uint64_t kCompileSeed = 20261203;

const std::map<std::string, std::string> kClassCode = {
    {"wrong_chord_tone", "auto.music.chord_fit"},
    {"register_collision", "auto.music.register_collision"},
    {"broken_section_count", "auto.music.sections"},
    {"tempo_drift", "auto.music.tempo"},
    {"recurrence_over_ceiling", "auto.music.recurrence"},
};

std::optional<Composition> compileAt(const mgl::Document& doc, std::uint64_t seed) {
    mgl::CompileOptions o;
    o.seed = seed;
    auto c = mgl::compile(doc, o);
    if (!c.ok()) return std::nullopt;
    return *c.composition;
}

std::string where(const TaxonomyFault& f) { return f.code + " " + f.where.toJson().dump(); }

// The notes of `track` starting in 1-based bar `bar`, relative to the bar start (start, duration, pitch, velocity).
std::vector<std::tuple<Tick, Tick, int, int>> barNotes(const Composition& c, const std::string& track, int bar) {
    std::vector<std::tuple<Tick, Tick, int, int>> out;
    const Tick a = c.timeMap.barToTick(bar - 1), e = c.timeMap.barToTick(bar);
    for (const auto& t : c.tracks)
        if (t.name == track)
            for (const auto& n : t.notes)
                if (n.start >= a && n.start < e) out.emplace_back(n.start - a, n.duration, n.pitch, n.velocity);
    std::sort(out.begin(), out.end());
    return out;
}

std::map<std::string, int> codesOf(const std::vector<std::string>& v) {
    std::map<std::string, int> m;
    for (const auto& s : v) ++m[s];
    return m;
}

int sum(const std::map<std::string, int>& m) {
    int s = 0;
    for (const auto& [k, v] : m) s += v;
    return s;
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_auto_fault_locator_check, int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: r6_auto_fault_locator_check ROOT\n");
        return 2;
    }
    const fs::path root = argv[1];
    const std::set<std::string> planted = {"auto.music.chord_fit", "auto.music.register_collision", "auto.music.sections",
                                           "auto.music.tempo", "auto.music.recurrence"};

    // ---------------- seeded part ----------------
    auto key = Json::parse(readFile(root / "tests/r6/faults-v2/answer-key.json"));
    CHECK(key.ok());
    struct SongCtx {
        std::string text;
        std::optional<mgl::Document> doc;
        std::optional<Composition> input;
        analysis::AdherenceTargets brief;
    };
    std::map<std::string, SongCtx> songs;
    int scored = 0, exact = 0, adjacent = 0;
    std::vector<std::string> misses, notes;
    TaxonomyLocator locator;
    for (const auto& e : key.value()["entries"].asArray()) {
        if (e["status"].asString() == "refused") continue;
        const std::string song = e["song"].asString(), cls = e["class"].asString();
        auto& ctx = songs[song];
        if (!ctx.doc) {
            ctx.text = readFile(root / "tests/fixtures/r6/main/songs" / (song + ".mgl"));
            auto parsed = mgl::parseAny(ctx.text);
            CHECK(parsed.ok());
            ctx.doc = *parsed.document;
            ctx.input = compileAt(*ctx.doc, kCompileSeed);
            CHECK(ctx.input.has_value());
            auto ip = analysis::instrumentPlanFromMgl(ctx.text);
            CHECK(ip.ok());
            ctx.brief = ip.value().targets;
        }
        analysis::FaultRequest req{song, cls, static_cast<std::uint64_t>(e["seed"].asInt()), {}};
        if (cls == "recurrence_over_ceiling")
            req.accept = [](const Composition& in, const Composition& out) {
                const auto b = evo::exactRecurrence(in), a = evo::exactRecurrence(out);
                return b.known && a.known && a.value > b.value;
            };
        auto planted1 = analysis::plantFault(*ctx.input, req);
        CHECK(planted1.ok());
        CHECK(analysis::compositionSha256(planted1.value().output) == e["output_sha256"].asString());
        std::optional<double> ceiling;
        if (cls == "recurrence_over_ceiling") ceiling = e["recurrence"]["ceiling"].asDouble();
        LoopCriteria criteria{ctx.brief, {}, ceiling};
        auto ev = evaluateLoopSong(mgl::Project{*ctx.doc, planted1.value().output}, ctx.brief, {}, ceiling);
        CHECK(ev.ok());
        const auto faults = locator.locateAll(ev.value(), planted1.value().output, &criteria);
        const std::string code = kClassCode.at(cls);
        std::vector<const TaxonomyFault*> hits;
        for (const auto& f : faults)
            if (f.code == code) hits.push_back(&f);
        ++scored;
        const std::string wantTrack = e["track"].isNull() ? std::string() : e["track"].asString();
        const bool ok = hits.size() == 1 && hits[0]->where.track == wantTrack && hits[0]->where.fromBar == e["bar"].asInt() &&
                        hits[0]->where.toBar == e["bar_last"].asInt() && hits[0]->where.section == e["section"].asString();
        // Recurrence (SC-001 note): the three planted copies may sit next to bars that already repeated the source bar
        // exactly in the input; on the song alone those bars cannot be told apart from the copies. Such a location
        // counts when it is one fault on the key's track that contains the key's bars and every extra bar is unplanted
        // (the same in the input and the faulted song) and an exact copy of the source bar.
        bool indistinguishable = false;
        if (!ok && cls == "recurrence_over_ceiling" && hits.size() == 1 && hits[0]->where.track == wantTrack &&
            hits[0]->where.fromBar <= e["bar"].asInt() && hits[0]->where.toBar >= e["bar_last"].asInt()) {
            const int src = static_cast<int>(e["params"]["source_bar"].asInt());
            const auto source = barNotes(*ctx.input, wantTrack, src);
            indistinguishable = true;
            for (int b = hits[0]->where.fromBar; b <= hits[0]->where.toBar; ++b) {
                if (b >= e["bar"].asInt() && b <= e["bar_last"].asInt()) continue;
                const auto before = barNotes(*ctx.input, wantTrack, b);
                const auto after = barNotes(planted1.value().output, wantTrack, b);
                if (before != after || after != source) indistinguishable = false;
            }
        }
        if (ok) ++exact;
        else if (indistinguishable) {
            ++adjacent;
            notes.push_back(song + " " + cls + ": key " + std::to_string(e["bar"].asInt()) + ".." +
                            std::to_string(e["bar_last"].asInt()) + ", located " + where(*hits[0]) +
                            " (extra bars are unplanted exact repeats of the source bar)");
        } else {
            std::string got;
            for (const auto* h : hits) got += " [" + where(*h) + "]";
            misses.push_back(song + " " + cls + ": want " + wantTrack + " " + std::to_string(e["bar"].asInt()) + ".." +
                             std::to_string(e["bar_last"].asInt()) + " " + e["section"].asString() + ", got" + (got.empty() ? " none" : got));
        }
    }
    // unfaulted inputs: no fault of a planted code
    int clean = 0;
    for (auto& [song, ctx] : songs) {
        const auto rec = evo::exactRecurrence(*ctx.input);
        std::optional<double> ceiling;
        if (rec.known) ceiling = rec.value;
        LoopCriteria criteria{ctx.brief, {}, ceiling};
        auto ev = evaluateLoopSong(mgl::Project{*ctx.doc, *ctx.input}, ctx.brief, {}, ceiling);
        CHECK(ev.ok());
        bool any = false;
        for (const auto& f : locator.locateAll(ev.value(), *ctx.input, &criteria))
            if (planted.count(f.code)) {
                any = true;
                misses.push_back(song + " unfaulted: false " + where(f));
            }
        if (!any) ++clean;
    }
    for (const auto& m : misses) std::fprintf(stderr, "miss: %s\n", m.c_str());
    for (const auto& m : notes) std::printf("note: %s\n", m.c_str());
    std::printf("seeded: %d/%d located exactly, %d indistinguishable (recurrence next to unplanted exact repeats); "
                "unfaulted clean %d/%zu\n",
                exact, scored, adjacent, clean, songs.size());
    CHECK(scored > 0 && exact + adjacent == scored);
    CHECK(clean == static_cast<int>(songs.size()));

    // ---------------- process part ----------------
    std::vector<fs::path> scripts;
    for (const auto& e : fs::directory_iterator(root / "tests/r6/autonomy/faults/process-scripts"))
        if (e.path().extension() == ".json") scripts.push_back(e.path());
    std::sort(scripts.begin(), scripts.end());
    CHECK(scripts.size() == 10);
    std::set<std::string> processCodes;
    int loggedFaults = 0;  // FR-006: located faults read back from the decision log with their code
    for (const auto& p : scripts) {
        auto j = Json::parse(readFile(p));
        CHECK(j.ok());
        std::vector<std::string> expect;
        for (const auto& c : j.value()["expect_codes"].asArray()) expect.push_back(c.asString());
        if (j.value()["schema"].asString() == "mg.auto.fault_probe/1") {  // the unknown-failure probe
            LoopStep s;
            s.index = static_cast<int>(j.value()["step"]["index"].asInt());
            s.iteration = static_cast<int>(j.value()["step"]["iteration"].asInt());
            s.kind = j.value()["step"]["kind"].asString();
            s.code = j.value()["step"]["code"].asString();
            auto f = classifyStep(s);
            CHECK(f.has_value() && f->code == kUnclassifiedCode && f->rawCode == s.code);
            LoopRun run;
            run.steps.push_back(s);
            const auto counts = countFaults(run, {});
            CHECK(counts == codesOf(expect) && sum(counts) == 1);
            std::printf("%s: %s (raw %s)\n", j.value()["id"].asString().c_str(), f->code.c_str(), f->rawCode.c_str());
            continue;
        }
        auto parsed = mockScriptFromJson(j.value());
        if (!parsed.ok()) std::fprintf(stderr, "%s: %s\n", p.string().c_str(), parsed.error().message.c_str());
        CHECK(parsed.ok());
        const MockScript& s = parsed.value();
        World w(s.limits);
        CHECK(w.ok);
        const std::string main0 = w.mainToken();
        auto mock = s.provider();
        LoopOptions o = s.options(mock.get());
        std::optional<RuleStopPolicy> rules;
        if (s.stopRules.isObject()) {
            StopRules r;
            r.patience = static_cast<int>(s.stopRules["patience"].asInt(2));
            r.margin = s.stopRules["margin"].asDouble(0.01);
            r.maxIterations = static_cast<int>(s.stopRules["max_iterations"].asInt(8));
            if (s.stopRules["evaluation_budget"].isNumber()) r.evaluationBudget = static_cast<int>(s.stopRules["evaluation_budget"].asInt());
            rules.emplace(r);
            o.stop = &*rules;
        }
        if (j.value()["plant"].asString() == "concurrent_draft_edit")
            o.candidateHook = [&w](mgl::Project&, int iteration) {
                if (iteration != 1) return;
                auto snap = w.song->snapshot("draft-auto").take();
                ws::ChangeRequest req;
                req.branch = "draft-auto";
                req.baseToken = snap.token.str();
                req.proposed = snap.envelope;
                req.proposed.score.title += " (person edit)";
                req.kind = ws::ChangeKind::ManualEdit;
                req.reason = "the person edits the draft during the run";
                (void)w.song->commit(req, ws::Actor::user());
            };
        DecisionLog log(w.store, w.ids, mgtest::StepClock{});
        o.log = &log;
        auto run = w.loop->run(w.session, o);
        std::vector<std::string> got;
        std::map<std::string, int> counts;
        int failures = 0;
        if (run.ok()) {
            for (const auto& st : run.value().steps)
                if (auto f = classifyStep(st)) {
                    got.push_back(f->code);
                    ++failures;
                }
            counts = countFaults(run.value(), {});
            // FR-006: every logged fault carries its taxonomy code, and the per-code counts (located faults plus
            // classified failure steps) rebuilt from the log records alone equal countFaults over the run.
            auto records = log.read(w.session);
            CHECK(records.ok());
            std::map<std::string, int> fromLog;
            std::vector<TaxonomyFault> located;
            for (const auto& st : run.value().steps)
                if (st.fault.isObject()) {
                    TaxonomyFault f;
                    f.code = st.fault["code"].asString();
                    located.push_back(f);
                }
            int stepsLogged = 0;
            for (const auto& r : records.value()) {
                if (r.run != run.value().logRun) continue;
                ++stepsLogged;
                if (r.step["fault"].isObject()) {
                    const std::string code = r.step["fault"]["code"].asString();
                    CHECK(failureCode(code) != nullptr && code != kUnclassifiedCode);
                    ++fromLog[code];
                    ++loggedFaults;
                }
                LoopStep st;
                st.kind = r.step["kind"].asString();
                st.code = r.step["code"].asString();
                st.reason = r.step["reason"].asString();
                if (auto f = classifyStep(st)) ++fromLog[f->code];
            }
            CHECK(stepsLogged == static_cast<int>(run.value().steps.size()));
            CHECK(fromLog == countFaults(run.value(), located));
        } else {
            const TaxonomyFault f = classifyError(run.error());
            got.push_back(f.code);
            ++failures;
            LoopRun empty;
            counts = countFaults(empty, {}, &run.error());
            std::printf("%s: run error %s\n", s.id.c_str(), run.error().code.c_str());
        }
        std::string text;
        for (const auto& g : got) text += " " + g;
        std::printf("%s: %s ->%s\n", s.id.c_str(), run.ok() ? run.value().outcome.c_str() : "error", text.c_str());
        CHECK(codesOf(got) == codesOf(expect));
        CHECK(counts == codesOf(expect));
        CHECK(sum(counts) == failures);  // SC-003: nothing dropped
        CHECK(w.mainToken() == main0);
        for (const auto& g : got) processCodes.insert(g);
    }
    CHECK(processCodes.size() == 9);  // SC-002: every process code planted once
    CHECK(loggedFaults > 0);
    std::printf("decision log: %d located faults read back with their code\n", loggedFaults);

    // counts include located faults: one constructed run with two located faults and one failure step
    {
        LoopRun run;
        LoopStep s;
        s.kind = "recheck";
        s.code = kRecheckBrokenCode;
        run.steps.push_back(s);
        TaxonomyFault a, b;
        a.code = "auto.music.chord_fit";
        b.code = "auto.music.tempo";
        const auto counts = countFaults(run, {a, b});
        CHECK(sum(counts) == 3 && counts.at("auto.process.recheck_refusal") == 1);
        CHECK(faultCountsJson(counts)["total"].asInt() == 3);
    }

    // ---------------- album part ----------------
    {
        const char* report = R"({
          "constraints": {"palette": {"outcome": "fail", "tracks": [{"track": "t1", "outcome": "pass"}, {"track": "t2", "outcome": "fail"}]},
                          "signature": {"outcome": "pass", "tracks": []}},
          "duplicates": {"verdict": "flagged", "pairs": [{"a": "t1", "b": "t2", "verdict": "clear"}, {"a": "t2", "b": "t3", "verdict": "flagged"}]},
          "motif_map": {"motifs": [{"name": "m1", "status": "searched", "coverage": {"verdict": "within_chance"},
                                    "cells": [{"song": "t1", "status": "searched", "found": true}, {"song": "t4", "status": "searched", "found": false},
                                              {"song": "t3", "status": "not_measured"}]}]},
          "relations": {"pairs": [{"tracks": ["t1", "t2"], "key": {"outcome": "fail"}, "tempo": {"outcome": "pass"}}],
                        "seams": [{"tracks": ["t3", "t4"], "metrics": {"seam.energy_jump": {"outcome": "fail"}, "seam.cadence": {"outcome": "pass"}}}]}
        })";
        auto j = Json::parse(report);
        CHECK(j.ok());
        const auto faults = classifyAlbum(j.value());
        std::vector<std::string> got;
        for (const auto& f : faults) got.push_back(where(f));
        for (const auto& g : got) std::printf("album: %s\n", g.c_str());
        CHECK(faults.size() == 5);
        CHECK(faults[0].code == "auto.album.palette" && faults[0].where.kind == "album_track" && faults[0].where.track == "t2");
        CHECK(faults[1].code == "auto.album.duplicate" && faults[1].where.track == "t3");
        CHECK(faults[2].code == "auto.album.motif_coverage" && faults[2].where.track == "t4");
        CHECK(faults[3].code == "auto.album.relation" && faults[3].where.kind == "album_seam" && faults[3].where.seamA == "t1" && faults[3].where.seamB == "t2");
        CHECK(faults[4].code == "auto.album.relation" && faults[4].where.seamA == "t3" && faults[4].where.seamB == "t4");
        CHECK(classifyAlbum(Json::parse("{}").take()).empty());
    }
    std::printf("r6_auto_fault_locator_check: OK seeded=%d/%d (exact %d, indistinguishable %d) unfaulted=%d process=%zu\n",
                exact + adjacent, scored, exact, adjacent, clean, scripts.size());
    return 0;
}
