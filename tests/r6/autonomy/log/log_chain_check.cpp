// MG-762 (R6-093) core.r6_auto_log_chain: the decision log is hash-chained and replayable. Every scripted run's log
// verifies intact; an edited, a removed and a swapped record are each detected at the right position (3/3); two runs in
// one session continue one chain (runs 1 and 2); the staged revisions named in the log equal the run's staged list, the
// draft branch's stored songs (checkReplay) and the staged list of a fresh run with the same inputs; a planted wrong
// draft revision in a record is detected; a draft write without its record is detected; an empty log is intact.
//   mg_core_tests r6_auto_log_chain_check ROOT
// mg_core only (Qt-free), offline, 0 USD.
#include "mg_test_main.h"

#include "log_common.h"

using namespace autolog;

MG_TEST_MAIN_ARGS(r6_auto_log_chain_check, int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: r6_auto_log_chain_check ROOT\n");
        return 2;
    }
    const fs::path root = argv[1];
    const auto cases = locatedCases(root, 1);
    CHECK(!cases.empty());
    const LocatedCase& c = cases.front();

    {  // empty log
        const ChainCheck e = verifyDecisionChain({});
        CHECK(e.intact && e.checked == 0 && e.firstBad == -1);
    }
    int runs = 0;
    auto replayOk = [&](World& w, DecisionLog& log, const LoopRun& r, const LoopOptions& o) -> int {
        auto recs = log.read(w.session).take();
        const ChainCheck cc = verifyDecisionChain(recs);
        CHECK(cc.intact && cc.checked == static_cast<int>(recs.size()));
        const auto staged = replayStaged(recs, r.logRun);
        CHECK(staged == r.staged);
        auto rp = checkReplay(*w.song, "draft-auto", recs, r.logRun);
        CHECK(rp.ok());
        if (!rp.value().intact) std::fprintf(stderr, "replay: %s at %d\n", rp.value().reason.c_str(), rp.value().firstBad);
        CHECK(rp.value().intact && rp.value().checked == static_cast<int>(staged.size()));
        World fresh;  // a fresh run with the same inputs and seed
        CHECK(fresh.ok);
        LoopOptions o2 = o;
        o2.log = nullptr;
        auto again = fresh.loop->run(fresh.session, o2);
        CHECK(again.ok() && again.value().staged == staged);
        ++runs;
        return 0;
    };

    {  // frozen-song run: chain, tampering, replay
        World w;
        CHECK(w.ok);
        DecisionLog log(w.store, w.ids, mgtest::StepClock{});
        auto o = frozenOptions(c);
        o.log = &log;
        auto run = w.loop->run(w.session, o);
        CHECK(run.ok());
        CHECK(replayOk(w, log, run.value(), o) == 0);
        auto recs = log.read(w.session).take();
        CHECK(recs.size() >= 5);
        auto edited = recs;
        edited[2].step["reason"] = Json("edited afterwards");
        const ChainCheck e1 = verifyDecisionChain(edited);
        CHECK(!e1.intact && e1.firstBad == 2);
        auto removed = recs;
        removed.erase(removed.begin() + 3);
        const ChainCheck e2 = verifyDecisionChain(removed);
        CHECK(!e2.intact && e2.firstBad == 3);
        auto swapped = recs;
        std::swap(swapped[1], swapped[2]);
        const ChainCheck e3 = verifyDecisionChain(swapped);
        CHECK(!e3.intact && e3.firstBad == 1);
        std::printf("planted changes: edit at %d, removal at %d, swap at %d (%s; %s; %s)\n", e1.firstBad, e2.firstBad, e3.firstBad, e1.reason.c_str(),
                    e2.reason.c_str(), e3.reason.c_str());
        // a record naming another draft revision is detected by the replay check
        auto wrong = recs;
        for (auto& r : wrong)
            if (r.step["kind"].asString() == "stage") {
                r.step["revision_out"] = Json("r1-0000000000000000000000000000000000000000000000000000000000000000");
                break;
            }
        auto rp = checkReplay(*w.song, "draft-auto", wrong, run.value().logRun);
        CHECK(rp.ok() && !rp.value().intact);
        // a second run in the same session continues the chain
        auto run2 = w.loop->run(w.session, o);
        CHECK(run2.ok() && run2.value().logRun == 2);
        auto all = log.read(w.session).take();
        CHECK(verifyDecisionChain(all).intact);
        CHECK(runRecords(all, 1).size() == run.value().steps.size() && runRecords(all, 2).size() == run2.value().steps.size());
        CHECK(runRecords(all, 2).front().prev == runRecords(all, 1).back().hash);
        auto rp2 = checkReplay(*w.song, "draft-auto", all, 2);
        CHECK(rp2.ok() && rp2.value().intact);
        std::printf("two runs in one session: %zu records, chain intact\n", all.size());
        // a draft write without its record (as if killed between the write and the record) is reported by replay
        auto snap = w.song->snapshot("draft-auto").take();
        ws::ChangeRequest req;
        req.branch = "draft-auto";
        req.baseToken = snap.token.str();
        req.proposed = snap.envelope;
        for (auto& t : req.proposed.score.tracks)
            if (!t.notes.empty()) {
                t.notes.front().velocity = t.notes.front().velocity > 60 ? t.notes.front().velocity - 1 : t.notes.front().velocity + 1;
                break;
            }
        req.kind = ws::ChangeKind::AgentPatch;
        req.reason = "planted unrecorded stage";
        CHECK(w.song->commit(req, ws::Actor::agent("auto_loop")).ok());
        auto rp3 = checkReplay(*w.song, "draft-auto", all, 2);
        CHECK(rp3.ok() && !rp3.value().intact && rp3.value().reason == "the draft head has no stage record");
        std::printf("planted unrecorded draft write: detected (%s)\n", rp3.value().reason.c_str());
    }
    for (const auto& s : mockScripts(root)) {
        World w(s.limits);
        CHECK(w.ok);
        DecisionLog log(w.store, w.ids, mgtest::StepClock{});
        auto mock = s.provider();
        auto o = s.options(mock.get());
        o.log = &log;
        auto run = w.loop->run(w.session, o);
        CHECK(run.ok());
        // the fresh run needs its own mock
        auto recs = log.read(w.session).take();
        CHECK(verifyDecisionChain(recs).intact);
        CHECK(replayStaged(recs, run.value().logRun) == run.value().staged);
        auto rp = checkReplay(*w.song, "draft-auto", recs, run.value().logRun);
        CHECK(rp.ok() && rp.value().intact);
        World fresh(s.limits);
        CHECK(fresh.ok);
        auto mock2 = s.provider();
        auto again = fresh.loop->run(fresh.session, s.options(mock2.get()));
        CHECK(again.ok() && again.value().staged == replayStaged(recs, run.value().logRun));
        std::printf("%s: %zu records, %zu staged replayed\n", s.id.c_str(), recs.size(), run.value().staged.size());
        ++runs;
    }
    std::printf("r6_auto_log_chain_check: OK (%d runs)\n", runs);
    return 0;
}
