// MG-764 (R6-095) core.r6_auto_select_archive: the archive keeps distinct candidates without losing the best. On pools
// built from the frozen plan item 004 songs with planted near-identical copies (same notes, new revision), transposed copies,
// lower-feasibility songs and a song without notes: the best feasible candidate is always first; every kept pair has a
// known Jaccard similarity below 0.6 and no planted copy is kept; no kept song has more satisfied hard checks than one
// kept before it; shuffled pools give the same archive; the greedy flag keeps exactly the best; invalid settings are
// named and refused by the loop; a frozen loop run with the `archive` selector stages only archive bests, never a worse
// song, and reports its fallbacks.
//   mg_core_tests r6_auto_select_archive_check ROOT
// mg_core only (Qt-free), offline, 0 USD.
#include "mg_test_main.h"

#include "select_common.h"

using namespace autoselect;

namespace {

int checkArchive(const ArchiveReport& r, const std::vector<LoopCandidate>& pool, const std::string& bestRevision,
                 const std::vector<std::string>& planted, double threshold) {
    CHECK(!r.entries.empty() && r.entries.front().revision == bestRevision && r.entries.front().admitted == "best");
    CHECK(static_cast<int>(r.entries.size()) <= r.settings.size);
    for (double s : r.similarities) CHECK(s >= 0.0 && s < threshold);
    for (std::size_t i = 0; i < r.entries.size(); ++i)
        for (std::size_t j = i + 1; j < r.entries.size(); ++j) {
            CHECK(r.entries[i].satisfied >= r.entries[j].satisfied);
            const double s = similarity(pool[r.entries[i].index], pool[r.entries[j].index]);
            CHECK(s >= 0.0 && s < threshold);
        }
    for (const auto& p : planted) {
        const auto kept = keptRevisions(r);
        if (std::find(kept.begin(), kept.end(), p) != kept.end()) {
            std::fprintf(stderr, "planted copy %s was kept\n", p.c_str());
            return 1;
        }
    }
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_auto_select_archive_check, int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: r6_auto_select_archive_check ROOT\n");
        return 2;
    }
    const fs::path root = argv[1];
    const auto songs = frozenSongs(root);
    CHECK(songs.size() >= 4);
    const ArchiveSettings defaults;
    CHECK(defaults.size == 4 && defaults.lambda == 0.7 && defaults.threshold == 0.6 && !defaults.greedy && !defaults.recurrenceCeiling);
    int pools = 0;

    // Pool A: the best (songs[0], 6/6), its near-identical and transposed copies (5/6), songs[1] (5/6) and its copy
    // (4/6), two more distinct songs (5/6 and 4/6 with larger misses), one song without notes (4/6), two 3/6 songs.
    std::vector<LoopCandidate> poolA;
    std::vector<std::string> planted;
    {
        auto best = realise(songs[0], 1, 6, 6);
        CHECK(best);
        poolA.push_back(*best);
        poolA.push_back(nearCopy(*best, 5, 6));
        poolA.push_back(transposed(*best, 3, 5, 6));
        planted = {poolA[1].evaluation.revision, poolA[2].evaluation.revision};
        for (std::size_t k = 1; k < 4; ++k) {
            auto c = realise(songs[k], 1, k == 2 ? 5 : 4, 6, 0.5 * static_cast<double>(k));
            CHECK(c);
            poolA.push_back(*c);
        }
        poolA[3].evaluation.checks.clear();
        setChecks(poolA[3].evaluation, 5, 6, 0.25);  // songs[1]: 5/6
        poolA.push_back(nearCopy(poolA[3], 4, 6));  // a copy of songs[1]
        planted.push_back(poolA.back().evaluation.revision);
        poolA.push_back(noNotes(poolA[0], 4, 6));
        for (std::size_t k = 4; k < songs.size() && k < 6; ++k) {
            auto c = realise(songs[k], 1, 3, 6);
            CHECK(c);
            poolA.push_back(*c);
        }
    }
    // a copy of the best must look identical to the detector (else the test plants nothing)
    CHECK(similarity(poolA[0], poolA[1]) >= 0.999 && similarity(poolA[0], poolA[2]) >= 0.999);
    const std::string bestA = poolA[0].evaluation.revision;
    const ArchiveReport rA = buildArchive(poolA, defaults);
    CHECK(checkArchive(rA, poolA, bestA, planted, defaults.threshold) == 0);
    CHECK(rA.entries.size() >= 2);  // distinct alternatives are kept
    CHECK(rejectionOf(rA, poolA[1].evaluation.revision) == "near_duplicate" && rejectionOf(rA, poolA[2].evaluation.revision) == "near_duplicate");
    CHECK(rejectionOf(rA, poolA[7].evaluation.revision) == "similarity_unknown");
    std::printf("pool A: %zu candidates, %zu kept, best first, largest kept similarity %.3f, rejected %zu\n", poolA.size(), rA.entries.size(),
                rA.similarities.empty() ? 0.0 : *std::max_element(rA.similarities.begin(), rA.similarities.end()), rA.rejected.size());
    ++pools;

    {  // shuffled pools give the same archive
        std::mt19937 rng(764);
        for (int t = 0; t < 20; ++t) {
            auto p = poolA;
            std::shuffle(p.begin(), p.end(), rng);
            const ArchiveReport r = buildArchive(p, defaults);
            CHECK(keptRevisions(r) == keptRevisions(rA));
            CHECK(r.toJson().dump() == rA.toJson().dump());
        }
        std::printf("shuffled: 20/20 identical archives\n");
    }
    {  // red-team M3: seam values (E29 held-out guards) never change the archive
        auto p = poolA;
        for (std::size_t k = 0; k < p.size(); ++k)
            p[k].evaluation.seams = Json(JsonObject{{"pitch_jump", Json(static_cast<double>(k % 3) / 2.0)}, {"closing_tonic", Json(k % 2 ? 1.0 : 0.0)}});
        CHECK(buildArchive(p, defaults).toJson().dump() == rA.toJson().dump());
        std::printf("seam values changed: archive unchanged\n");
    }
    {  // greedy flag: exactly the best
        ArchiveSettings g;
        g.greedy = true;
        const ArchiveReport r = buildArchive(poolA, g);
        CHECK(r.entries.size() == 1 && r.entries.front().revision == bestA);
        std::printf("greedy: 1 kept\n");
    }
    {  // Pool B: the best is also the most similar to the others (two near copies of it with fewer checks)
        auto best = realise(songs[2], 1, 4, 4);
        CHECK(best);
        std::vector<LoopCandidate> p{nearCopy(*best, 3, 4), transposed(*best, -2, 3, 4), *best};
        auto other = realise(songs[3], 1, 3, 4);
        CHECK(other);
        p.push_back(*other);
        const ArchiveReport r = buildArchive(p, defaults);
        CHECK(checkArchive(r, p, best->evaluation.revision, {p[0].evaluation.revision, p[1].evaluation.revision}, defaults.threshold) == 0);
        std::printf("pool B: best also most similar, kept first (%zu kept)\n", r.entries.size());
        ++pools;
    }
    {  // Pool C: tiers; a distinct song of a lower tier never goes ahead of a higher one; size cap
        std::vector<LoopCandidate> p;
        for (std::size_t k = 0; k < songs.size() && p.size() < 8; ++k) {
            auto c = realise(songs[k], 2, static_cast<int>(6 - k % 4), 6);
            CHECK(c);
            p.push_back(*c);
        }
        const ArchiveReport r = buildArchive(p, defaults);
        std::string bestRev;
        LoopObjective bestObj;
        for (const auto& c : p) {
            const LoopObjective o = loopObjective(c.evaluation);
            if (bestRev.empty() || o.satisfied > bestObj.satisfied || (o.satisfied == bestObj.satisfied && (o.chebyshev < bestObj.chebyshev ||
                                                                                                            (o.chebyshev == bestObj.chebyshev && c.evaluation.revision < bestRev)))) {
                bestRev = c.evaluation.revision;
                bestObj = o;
            }
        }
        CHECK(checkArchive(r, p, bestRev, {}, defaults.threshold) == 0);
        ArchiveSettings two;
        two.size = 2;
        const ArchiveReport r2 = buildArchive(p, two);
        CHECK(r2.entries.size() <= 2 && r2.entries.front().revision == bestRev);
        std::printf("pool C: %zu candidates in tiers, %zu kept, satisfied order held\n", p.size(), r.entries.size());
        ++pools;
    }
    {  // empty pool
        const ArchiveReport r = buildArchive(std::vector<LoopCandidate>{}, defaults);
        CHECK(r.entries.empty() && r.rejected.empty());
    }
    {  // invalid settings are named, and the loop refuses them before any step
        for (auto [size, lambda, threshold, ceiling] : std::vector<std::tuple<int, double, double, double>>{
                 {0, 0.7, 0.6, 0.5}, {17, 0.7, 0.6, 0.5}, {4, -0.1, 0.6, 0.5}, {4, 0.7, 1.5, 0.5}, {4, 0.7, 0.6, 2.0}}) {
            ArchiveSettings s;
            s.size = size;
            s.lambda = lambda;
            s.threshold = threshold;
            s.recurrenceCeiling = ceiling;
            CHECK(validateArchiveSettings(s).has_value());
            ArchiveSelector bad(s);
            World w;
            CHECK(w.ok);
            const auto cases = locatedCases(root, 1);
            CHECK(!cases.empty());
            auto o = frozenOptions(cases.front());
            o.selector = &bad;
            auto run = w.loop->run(w.session, o);
            CHECK(!run.ok() && run.error().code == "orch.auto.loop.options");
            CHECK(run.error().message.find("selector: ") != std::string::npos);
        }
        std::printf("invalid settings: 5/5 refused by the loop\n");
    }
    {  // a frozen loop run with the archive selector
        const auto cases = locatedCases(root, 1);
        CHECK(!cases.empty());
        World w;
        CHECK(w.ok);
        ArchiveSelector sel;
        auto o = frozenOptions(cases.front());
        o.located[0].bound = 0;  // unreachable: every iteration offers a repair
        o.selector = &sel;
        auto run = w.loop->run(w.session, o);
        CHECK(run.ok());
        CHECK(run.value().selector == "archive");
        CHECK(!run.value().staged.empty());
        // staged songs are the archive's bests: the objective never gets worse along the staged list
        const auto& steps = run.value().steps;
        for (const auto& s : steps)
            if (s.kind == "select") CHECK(s.reason == "better" || s.reason == "not_better" || s.reason == "guard");
        for (std::size_t k = 1; k < run.value().anytime.size(); ++k) {
            const auto& a = run.value().anytime[k - 1].objective;
            const auto& b = run.value().anytime[k].objective;
            CHECK(b.satisfied >= a.satisfied);
            if (b.satisfied == a.satisfied && b.guardViolations == a.guardViolations) CHECK(b.chebyshev <= a.chebyshev);
        }
        int selects = 0;
        for (const auto& s : steps) selects += s.kind == "select" ? 1 : 0;
        if (selects > 0) CHECK(!sel.archive().empty() && sel.archive().front().evaluation.revision == run.value().staged.back());
        CHECK(sel.fallbacks().size() + 1 == sel.archive().size());
        std::printf("loop run: %s, %zu staged, archive %zu, fallbacks %zu\n", run.value().outcome.c_str(), run.value().staged.size(), sel.archive().size(),
                    sel.fallbacks().size());
    }
    std::printf("r6_auto_select_archive_check: OK (%d pools)\n", pools);
    return 0;
}
