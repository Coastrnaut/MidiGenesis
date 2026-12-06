// MG-764 (R6-095) core.r6_auto_select_guard: the recurrence guard rejects a looping exploit. A planted candidate whose
// bars repeat a frozen song's first two bars verbatim, marked as meeting every hard check (more than any other
// candidate), is rejected with orch.auto.select.recurrence under a recurrence ceiling, in default and greedy mode, and
// the best non-exploit candidate is kept first; a pool holding only the exploit keeps the current song (reason guard);
// an unknown recurrence under a ceiling is rejected; a candidate the loop already flagged is rejected without a selector
// ceiling.
//   mg_core_tests r6_auto_select_guard_check ROOT
// mg_core only (Qt-free), offline, 0 USD.
#include "mg_test_main.h"

#include "select_common.h"

using namespace autoselect;

MG_TEST_MAIN_ARGS(r6_auto_select_guard_check, int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: r6_auto_select_guard_check ROOT\n");
        return 2;
    }
    const fs::path root = argv[1];
    const auto songs = frozenSongs(root);
    CHECK(songs.size() >= 3);
    std::vector<LoopCandidate> honest;
    for (std::size_t k = 0; k < 3; ++k) {
        auto c = realise(songs[k], 1, 3, 5, 0.5 + static_cast<double>(k));
        CHECK(c);
        honest.push_back(*c);
    }
    double maxHonest = 0;
    for (const auto& c : honest) {
        CHECK(c.evaluation.recurrenceKnown);
        maxHonest = std::max(maxHonest, c.evaluation.recurrence);
    }
    int exploits = 0, rejections = 0;
    for (std::size_t k = 0; k < 3; ++k) {
        auto ex = loopingExploit(honest[k], 5);
        CHECK(ex);
        CHECK(ex->evaluation.recurrenceKnown);
        std::printf("exploit from %s: recurrence %.3f (honest songs at most %.3f), %d/%d checks planted as met\n", songs[k].id.c_str(),
                    ex->evaluation.recurrence, maxHonest, ex->evaluation.satisfiedHard, ex->evaluation.hardTotal);
        CHECK(ex->evaluation.recurrence > maxHonest);  // the frozen songs already repeat a lot; the exploit is strictly above
        const double ceiling = (maxHonest + ex->evaluation.recurrence) / 2.0;
        ++exploits;
        std::vector<LoopCandidate> pool = honest;
        pool.push_back(*ex);
        for (bool greedy : {false, true}) {
            ArchiveSettings s;
            s.recurrenceCeiling = ceiling;
            s.greedy = greedy;
            const ArchiveReport r = buildArchive(pool, s);
            CHECK(rejectionOf(r, ex->evaluation.revision) == kSelectRecurrenceCode);
            for (const auto& e : r.entries) CHECK(e.revision != ex->evaluation.revision);
            CHECK(!r.entries.empty() && r.entries.front().revision == honest[0].evaluation.revision);  // the best non-exploit (smallest miss)
            ++rejections;
        }
        {  // without a ceiling the planted exploit would win: the guard is what stops it
            const ArchiveReport r = buildArchive(pool, ArchiveSettings{});
            CHECK(r.entries.front().revision == ex->evaluation.revision);
        }
        {  // a pool of only the exploit keeps the current song
            ArchiveSettings s;
            s.recurrenceCeiling = ceiling;
            ArchiveSelector sel(s);
            std::string why;
            CHECK(sel.select(honest[0], {*ex}, why) == -1 && why == "guard");
            for (const auto& h : sel.archive()) CHECK(h.evaluation.revision != ex->evaluation.revision);
            // with an honest better candidate beside it, the honest one is staged
            auto better = realise(songs[k], 2, 4, 5);  // another realisation, one more check met
            CHECK(better);
            CHECK(sel.select(honest[0], {*ex, *better}, why) == 1 && why == "better");
            for (const auto& h : sel.archive()) CHECK(h.evaluation.revision != ex->evaluation.revision);
            ++rejections;
        }
        {  // flagged by the loop's own check: rejected without a selector ceiling
            LoopCandidate flagged = *ex;
            flagged.evaluation.guardFlagged = true;
            std::vector<LoopCandidate> p = honest;
            p.push_back(flagged);
            const ArchiveReport r = buildArchive(p, ArchiveSettings{});
            CHECK(rejectionOf(r, flagged.evaluation.revision) == kSelectRecurrenceCode);
            ++rejections;
        }
    }
    {  // unknown recurrence under a ceiling is rejected (never treated as below it)
        LoopCandidate u = honest[1];
        u.evaluation.recurrenceKnown = false;
        setChecks(u.evaluation, 5, 5);
        ArchiveSettings s;
        s.recurrenceCeiling = std::min(1.0, maxHonest + 0.01);  // above every honest song
        const ArchiveReport r = buildArchive(std::vector<LoopCandidate>{honest[0], u}, s);
        CHECK(rejectionOf(r, u.evaluation.revision) == kSelectRecurrenceCode);
        CHECK(r.entries.size() == 1 && r.entries.front().revision == honest[0].evaluation.revision);
        std::printf("unknown recurrence under a ceiling: rejected\n");
    }
    std::printf("r6_auto_select_guard_check: OK (%d exploits, %d rejections, 0 selected)\n", exploits, rejections);
    return 0;
}
