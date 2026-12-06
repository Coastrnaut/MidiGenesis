// MG-758 (R6-091) core.r6_auto_loop: the bounded check-repair-select loop on frozen R6-004 songs. A located max_pitch
// constraint that the seed realisation fails is repaired by located repair within 8 iterations (outcome satisfied or
// max_iterations, never more than 8 repair iterations; every repair touches only the located track); a met constraint
// ends satisfied after iteration 0; a brief whose tempo differs from the plan ends plan_faults_only without a repair;
// iteration limit 1 ends max_iterations; refused sessions and options write nothing; the same seed in two fresh
// workspaces gives byte-identical staged revisions and step records; a different seed is attributable through the
// recorded seeds; the resample arm runs; locked and excluded tracks are refused; a session paused mid-run ends
// not_admitted; seam metrics (E29 held-out guards) are recorded only: a located constraint naming one is refused and
// the objective ignores them (red-team M3), and the recorded values are not all 1 (M5).
//   mg_core_tests r6_auto_loop_check ROOT [EVIDENCE_JSONL]
// mg_core only (Qt-free), offline, writes only the optional evidence file.
#include "mg_test_main.h"

#include "auto_loop_common.h"

using namespace autoloop;

MG_TEST_MAIN_ARGS(r6_auto_loop_check, int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: r6_auto_loop_check ROOT [EVIDENCE_JSONL]\n");
        return 2;
    }
    const fs::path root = argv[1];
    std::ofstream evidence;
    if (argc > 2) evidence.open(argv[2], std::ios::binary | std::ios::app);

    const auto cases = locatedCases(root, 2);
    CHECK(!cases.empty());
    int satisfiedRuns = 0;
    for (const auto& c : cases) {
        // (a) located repair against the brief
        World w;
        CHECK(w.ok);
        const std::string main0 = w.mainToken();
        auto run = w.loop->run(w.session, frozenOptions(c));
        if (!run.ok()) std::fprintf(stderr, "%s: %s %s\n", c.song.id.c_str(), run.error().code.c_str(), run.error().message.c_str());
        CHECK(run.ok());
        const LoopRun& r = run.value();
        CHECK(r.outcome == "satisfied" || r.outcome == "max_iterations");
        CHECK(r.iterations <= kDefaultLoopIterations);
        CHECK(r.providerLabel == "offline" && r.providerRequests == 0);
        const auto seq = r.sequence();
        CHECK(seq.size() >= 5 && seq[0] == "plan" && seq[1] == "realise" && seq[2] == "check" && seq[3] == "stage" && seq.back() == "stop");
        for (const auto& s : r.steps) {
            if (s.kind == "locate") CHECK(s.fault["check"].asString() == "located.00" && s.fault["track"].asString() == c.constraint.track);
            if (s.kind == "repair") CHECK(s.action == "located_repair" && s.seed == 1 + static_cast<std::uint64_t>(s.iteration));
        }
        if (r.outcome == "satisfied") {
            ++satisfiedRuns;
            CHECK(r.final.satisfiedHard == r.final.hardTotal);
        }
        CHECK(w.draftRevision() == r.finalRevision);
        CHECK(w.mainToken() == main0);
        std::printf("%s %s bars %d..%d max_pitch %d: %s after %d iterations, %zu staged\n", c.song.id.c_str(), c.constraint.track.c_str(),
                    c.constraint.fromBar, c.constraint.toBar, c.constraint.bound, r.outcome.c_str(), r.iterations, r.staged.size());
        if (evidence) evidence << Json(JsonObject{{"test", Json("core.r6_auto_loop")}, {"case", Json(c.song.id)}, {"run", r.toJson()}}).dump() << "\n";

        // (f) same seed, fresh workspace: byte-identical
        World w2;
        CHECK(w2.ok);
        auto run2 = w2.loop->run(w2.session, frozenOptions(c));
        CHECK(run2.ok());
        CHECK(run2.value().staged == r.staged);
        CHECK(run2.value().toJson().dump() == r.toJson().dump());
        // a different seed: the seeds are recorded, so a difference is attributable
        World w3;
        CHECK(w3.ok);
        auto o3 = frozenOptions(c);
        o3.seed = 7;
        auto run3 = w3.loop->run(w3.session, o3);
        CHECK(run3.ok());
        for (const auto& s : run3.value().steps)
            if (s.kind == "repair" || s.kind == "realise") CHECK(s.seed == 7 + static_cast<std::uint64_t>(s.iteration));
        // resample arm
        World w4;
        CHECK(w4.ok);
        auto o4 = frozenOptions(c);
        o4.arm = LoopArm::Resample;
        auto run4 = w4.loop->run(w4.session, o4);
        CHECK(run4.ok());
        for (const auto& s : run4.value().steps)
            if (s.kind == "repair") CHECK(s.action == "resample");
        // (d) iteration limit 1 with an unmeetable bound
        World w5;
        CHECK(w5.ok);
        auto o5 = frozenOptions(c);
        o5.located[0].bound = 0;
        o5.maxIterations = 1;
        auto run5 = w5.loop->run(w5.session, o5);
        CHECK(run5.ok());
        CHECK(run5.value().outcome == "max_iterations" && run5.value().iterations == 1);
        // (g) excluded track
        World w6;
        CHECK(w6.ok);
        auto o6 = frozenOptions(c);
        o6.excludedTracks = {c.constraint.track};
        o6.maxIterations = 2;
        auto run6 = w6.loop->run(w6.session, o6);
        CHECK(run6.ok());
        CHECK(run6.value().outcome == "max_iterations" && run6.value().staged.size() == 1);
        for (const auto& s : run6.value().steps)
            if (s.kind == "repair") CHECK(s.code == "excluded");
    }
    CHECK(satisfiedRuns >= 1);

    const LocatedCase& c = cases.front();
    {  // (b) a met constraint: satisfied after iteration 0, no repair
        World w;
        CHECK(w.ok);
        auto o = frozenOptions(c);
        o.located[0].bound = 127;
        auto run = w.loop->run(w.session, o);
        CHECK(run.ok());
        CHECK(run.value().outcome == "satisfied" && run.value().iterations == 0);
        CHECK((run.value().sequence() == std::vector<std::string>{"plan", "realise", "check", "stage", "stop"}));
    }
    {  // (c) a brief tempo the plan does not declare: a plan fault, reported, never repaired
        World w;
        CHECK(w.ok);
        auto o = frozenOptions(c);
        o.located.clear();
        analysis::AdherenceTargets b = c.song.brief;
        b.tempo = *b.tempo + 30.0;
        o.brief = b;
        auto run = w.loop->run(w.session, o);
        CHECK(run.ok());
        CHECK(run.value().outcome == "plan_faults_only");
        CHECK(!contains(run.value().sequence(), "repair"));
        CHECK(!run.value().final.check("brief.tempo")->satisfied && !run.value().final.check("brief.tempo")->repairable);
    }
    {  // (g) a lock the person sets on the draft during the run: later repairs of that track are refused
        World w;
        CHECK(w.ok);
        auto o = frozenOptions(c);
        o.located[0].bound = 0;  // never met: the loop keeps locating the same track
        o.maxIterations = 3;
        o.candidateHook = [&](mgl::Project& p, int iteration) {
            p.score.timeMap.setTempo(0, 200.0);  // every candidate breaks the satisfied tempo: nothing is staged
            if (iteration != 1) return;
            auto person = ws::DocumentBridge::attach(*w.song, "draft-auto").take();
            Composition locked = person.score();
            for (auto& t : locked.tracks)
                if (t.name == c.constraint.track) t.locked = true;
            (void)person.edit(std::move(locked), "lock the track");
        };
        auto run = w.loop->run(w.session, o);
        CHECK(run.ok());
        int lockRefusals = 0;
        for (const auto& s : run.value().steps)
            if (s.kind == "repair" && s.code == "lock") ++lockRefusals;
        CHECK(lockRefusals == 2);
        CHECK(run.value().outcome == "max_iterations");
    }
    // (g) a locked section over the located bars, and a locked note of the located track inside them
    for (const char* what : {"section", "note"}) {
        World w;
        CHECK(w.ok);
        auto o = frozenOptions(c);
        o.located[0].bound = 0;
        o.maxIterations = 3;
        const std::string mode = what;
        bool lockedOne = false;
        o.candidateHook = [&, mode](mgl::Project& p, int iteration) {
            p.score.timeMap.setTempo(0, 200.0);  // nothing is staged, so the person's lock stays on the draft head
            if (iteration != 1) return;
            auto person = ws::DocumentBridge::attach(*w.song, "draft-auto").take();
            Composition locked = person.score();
            auto tl = mgl::buildTimeline(p.plan);
            if (!tl.ok()) return;
            const Tick from = tl.timeline->barStart(c.constraint.fromBar).value(), to = tl.timeline->barStart(c.constraint.toBar + 1).value();
            bool done = false;
            if (mode == "section") {
                for (auto& s : locked.sections)
                    if (s.startBar < c.constraint.toBar && s.startBar + s.bars > c.constraint.fromBar - 1) s.locked = done = true;
            } else {
                for (auto& t : locked.tracks)
                    if (t.name == c.constraint.track)
                        for (auto& n : t.notes)
                            if (!done && n.start >= from && n.start < to) n.locked = done = true;
            }
            if (done) lockedOne = person.edit(std::move(locked), "lock a " + mode).ok();
        };
        auto run = w.loop->run(w.session, o);
        CHECK(run.ok());
        int lockRefusals = 0;
        for (const auto& s : run.value().steps)
            if (s.kind == "repair" && s.code == "lock") ++lockRefusals;
        CHECK(lockedOne);
        std::printf("locked %s: %d later repairs refused\n", what, lockRefusals);
        CHECK(lockRefusals == 2);
    }
    {  // a session paused mid-run ends not_admitted
        World w;
        CHECK(w.ok);
        auto o = frozenOptions(c);
        o.located[0].bound = 0;
        o.candidateHook = [&](mgl::Project&, int iteration) {
            if (iteration == 2) (void)w.sessions->pause(w.session, TaskActor::user());
        };
        auto run = w.loop->run(w.session, o);
        CHECK(run.ok());
        CHECK(run.value().outcome == "not_admitted" && run.value().steps.back().code == "orch.session.paused");
        CHECK(run.value().iterations == 2);
    }
    {  // (e) refused sessions and options write nothing
        World notAuto({10, 3600, 0}, ws::SessionMode::Guided, false);
        CHECK(notAuto.ok);
        const auto v0 = notAuto.song->history("draft-auto", 1000).take().size();
        auto r1 = notAuto.loop->run(notAuto.session, frozenOptions(c));
        CHECK(!r1.ok() && r1.error().code == "orch.auto.mode");
        CHECK(notAuto.song->history("draft-auto", 1000).take().size() == v0);
        World notStarted({10, 3600, 0}, ws::SessionMode::Autonomous, false);
        CHECK(notStarted.ok);
        auto r2 = notStarted.loop->run(notStarted.session, frozenOptions(c));
        CHECK(!r2.ok() && r2.error().code == "orch.auto.not_started");
        World alt({10, 3600, 0}, ws::SessionMode::Autonomous, true, "alternative");
        CHECK(alt.ok);
        auto r3 = alt.loop->run(alt.session, frozenOptions(c));
        CHECK(!r3.ok() && r3.error().code == "orch.auto.loop.not_draft");
        CHECK(alt.song->history("draft-auto", 1000).take().size() == v0);
        World w;
        CHECK(w.ok);
        for (int bad : {0, 65}) {
            auto o = frozenOptions(c);
            o.maxIterations = bad;
            auto r = w.loop->run(w.session, o);
            CHECK(!r.ok() && r.error().code == "orch.auto.loop.options");
        }
        auto o = frozenOptions(c);
        o.recurrenceCeiling = 1.5;
        CHECK(w.loop->run(w.session, o).error().code == "orch.auto.loop.options");
        LoopOptions none;
        CHECK(w.loop->run(w.session, none).error().code == "orch.auto.loop.options");
        // red-team M3: seam metrics are E29 held-out guards, never optimised; a located constraint naming one is refused
        for (const char* seam : {"seam.cadence_at_boundary", "closing_tonic", "pitch_jump"}) {
            auto so = frozenOptions(c);
            so.located[0].kind = seam;
            auto r = w.loop->run(w.session, so);
            CHECK(!r.ok() && r.error().code == "orch.auto.loop.options" && r.error().message.find("held-out") != std::string::npos);
        }
        CHECK(w.song->history("draft-auto", 1000).take().size() == v0);
    }
    {  // red-team M3/M5: recorded seam values do not move the objective, and they are not all 1 on the frozen songs
        int notOne = 0, values = 0;
        for (const auto& s : frozenSongs(root)) {
            auto parsed = mgl::parseText(s.text);
            if (!parsed.ok()) continue;
            auto r1 = mgl::compile(*parsed.document, mgl::CompileOptions{});
            if (!r1.ok()) continue;
            auto e = evaluateLoopSong(mgl::Project{*parsed.document, *r1.composition}, s.brief, {}, std::nullopt);
            CHECK(e.ok());
            for (const auto& [id, v] : e.value().seams.asObject())
                if (v.isNumber()) {
                    ++values;
                    if (v.asDouble() != 1.0) ++notOne;
                }
            LoopEvaluation other = e.value();
            other.seams = Json(JsonObject{{"pitch_jump", Json(0.0)}, {"closing_tonic", Json(1.0)}});
            CHECK(loopObjective(other) == loopObjective(e.value()) && !betterLexicographic(other, e.value()) && !betterLexicographic(e.value(), other));
            for (const auto& ch : e.value().checks) CHECK(!isHeldOutGuardMetric(ch.id));
        }
        CHECK(values > 0 && notOne > 0);
        std::printf("seam values recorded only: %d values on the frozen songs, %d not 1; objective unchanged by seams\n", values, notOne);
    }
    std::printf("r6_auto_loop_check: OK (%zu cases, %d satisfied)\n", cases.size(), satisfiedRuns);
    return 0;
}
