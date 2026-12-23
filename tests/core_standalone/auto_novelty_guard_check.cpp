// MG-1256 core.auto_novelty_guard: the optional novelty guard breaks a tie between equally satisfying candidates.
// Planted pool from the frozen main songs: the current song is a looping copy of songs[0] (every bar repeats its first
// two bars, so development.novelty_ratio is low) and a pool candidate realised from songs[1] has the same hand-set hard
// checks (5/6, equal distances) and a higher novelty.
//   guard on : the pool candidate is staged with reason better_novelty; both novelty values are reported and the staged
//              entry has novelty_decided true.
//   guard off: the current song is kept (not_better) and the archive JSON has no novelty keys. This is the planted
//              failure: the assertion "the novel candidate was staged with a novelty value" must be false here.
//   checks first: a pool candidate with one more satisfied check but lower novelty wins with reason better.
//   MG-4124 kept song: a selector told the kept song before any selection lists it as one row (planted: none); after a
//              selection the selection's rows stay (planted: replaced by one row). A kept song above the recurrence
//              ceiling is rejected, not listed (T011).
//   mg_core_tests auto_novelty_guard_check ROOT
// mg_core only (Qt-free), offline, 0 USD.
#include "mg_test_main.h"

#include "select_common.h"

using namespace autoselect;

namespace {

bool stagedWithNovelty(int pick, const std::string& reason, const ArchiveReport& r) {
    return pick == 0 && reason == kSelectBetterNovelty && !r.entries.empty() && r.entries.front().novelty.has_value();
}

bool hasNoveltyKeys(const ArchiveReport& r) {
    for (const auto& e : r.entries) {
        const Json j = e.toJson();
        if (j.isObject() && (j.asObject().count("novelty") || j.asObject().count("novelty_decided"))) return true;
    }
    const Json s = r.settings.toJson();
    return s.isObject() && s.asObject().count("novelty_guard") > 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(auto_novelty_guard_check, int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: auto_novelty_guard_check ROOT\n");
        return 2;
    }
    const fs::path root = argv[1];
    const auto songs = frozenSongs(root);
    CHECK(songs.size() >= 3);
    CHECK(!ArchiveSettings{}.noveltyGuard);

    auto base = realise(songs[0], 1, 5, 6);
    CHECK(base);
    auto looping = loopingExploit(*base, 6);
    CHECK(looping);
    LoopCandidate current = *looping;
    setChecks(current.evaluation, 5, 6);
    auto novel = realise(songs[1], 1, 5, 6);
    CHECK(novel);
    const auto nc = songNovelty(current), nn = songNovelty(*novel);
    std::printf("novelty current=%s novel=%s\n", nc ? std::to_string(*nc).c_str() : "unknown", nn ? std::to_string(*nn).c_str() : "unknown");
    CHECK(nn && (!nc || *nn > *nc));
    CHECK(loopObjective(current.evaluation).chebyshev == loopObjective(novel->evaluation).chebyshev);

    // guard on
    ArchiveSettings on;
    on.noveltyGuard = true;
    ArchiveSelector withGuard(on);
    std::string reason;
    const int pickOn = withGuard.select(current, {*novel}, reason);
    const ArchiveReport& ron = withGuard.lastReport();
    std::printf("guard on: pick=%d reason=%s\n", pickOn, reason.c_str());
    CHECK(stagedWithNovelty(pickOn, reason, ron));
    CHECK(ron.entries.front().revision == novel->evaluation.revision && ron.entries.front().noveltyDecided);
    CHECK(hasNoveltyKeys(ron));
    std::printf("%s\n", ron.toJson().dump().c_str());

    // guard off (planted failure: the band-centred / MG-764 selection keeps the current song)
    ArchiveSelector withoutGuard;
    std::string reasonOff;
    const int pickOff = withoutGuard.select(current, {*novel}, reasonOff);
    const ArchiveReport& roff = withoutGuard.lastReport();
    std::printf("guard off: pick=%d reason=%s\n", pickOff, reasonOff.c_str());
    CHECK(pickOff == -1 && reasonOff == "not_better");
    const bool plantedDetected = !stagedWithNovelty(pickOff, reasonOff, roff) && !hasNoveltyKeys(roff);
    CHECK(plantedDetected);
    std::printf("planted failure detected: guard-off run has no novelty-decided selection\n");

    // MG-4124: a run that ends before any selection tells the selector the song it kept; the archive of that one song is
    // listed (PF-1: today nothing is listed). After a selection the selection's archive stays (PF-3).
    {
        ArchiveSelector fresh(on);
        CHECK(fresh.lastReport().entries.empty());
        fresh.finished(*novel);
        const ArchiveReport& k = fresh.lastReport();
        std::printf("kept, no selection: %s\n", k.toJson().dump().c_str());
        CHECK(k.entries.size() == 1);  // PF-1: 0
        CHECK(k.entries.front().revision == novel->evaluation.revision);
        CHECK(k.entries.front().novelty.has_value() && *k.entries.front().novelty == *nn);
        CHECK(!k.entries.front().noveltyDecided);
        CHECK(fresh.archive().empty());
        ArchiveSelector freshOff;
        freshOff.finished(*novel);
        CHECK(freshOff.lastReport().entries.size() == 1 && !freshOff.lastReport().entries.front().novelty);
        CHECK(!hasNoveltyKeys(freshOff.lastReport()));
        const std::string before = withGuard.lastReport().toJson().dump();
        withGuard.finished(current);  // a selection ran: nothing changes (PF-3: one row of `current`)
        CHECK(withGuard.lastReport().toJson().dump() == before);
        CHECK(withGuard.lastReport().entries.size() >= 2 && withGuard.lastReport().entries.front().noveltyDecided);
    }

    // MG-4124 T011: a kept song above the recurrence ceiling is never listed as kept: it stands among the rejected, with
    // the guard's code. The twin at the ceiling is listed (planted: a finished() that lists the kept song unchecked).
    {
        ArchiveSettings strict = on;
        strict.recurrenceCeiling = 0.5;
        LoopCandidate repeating = *novel;
        repeating.evaluation.recurrenceKnown = true;
        repeating.evaluation.recurrence = 0.9;
        ArchiveSelector guarded(strict);
        guarded.finished(repeating);
        const ArchiveReport& g = guarded.lastReport();
        std::printf("kept above the ceiling: %s\n", g.toJson().dump().c_str());
        CHECK(g.entries.empty());
        CHECK(g.rejected.size() == 1 && g.rejected.front().code == "orch.auto.select.recurrence" &&
              g.rejected.front().revision == repeating.evaluation.revision && g.rejectedByGuard(0));
        repeating.evaluation.recurrence = 0.5;
        ArchiveSelector atCeiling(strict);
        atCeiling.finished(repeating);
        CHECK(atCeiling.lastReport().entries.size() == 1 && atCeiling.lastReport().rejected.empty());
    }

    // checks first: one more satisfied check beats a higher novelty
    auto third = realise(songs[2], 1, 6, 6);
    CHECK(third);
    auto better = loopingExploit(*third, 6);
    CHECK(better);
    setChecks(better->evaluation, 6, 6);
    ArchiveSelector checksFirst(on);
    std::string reasonBetter;
    const int pickBetter = checksFirst.select(current, {*novel, *better}, reasonBetter);
    std::printf("checks first: pick=%d reason=%s\n", pickBetter, reasonBetter.c_str());
    CHECK(pickBetter == 1 && reasonBetter == "better");

    std::printf("auto_novelty_guard_check: OK\n");
    return 0;
}
