// Qt-free MG-2377 check (specs/2377-mg-2377-extends-mg-215-genre-specialist): the MG-215 genre (style) profile ranking
// follows a style change. An original MGL song at 100 BPM is moved toward a catalog profile that is not its best match by
// the specialist's own tempo proposal, which the person approves; the ranking read afterwards must hold the promised
// score, the stated order (score, then catalog order), the first five in the review (list and JSON), score-explained
// order changes, and no dependence on the requested profile. Test addition only: no product code changes.
// Modes:
//   ranking          the oracle on the rankings read after the change.
//   ranking-planted  the same oracle shown the ranking from before the change (a stale ranking) must fail.
#include "mg_test_main.h"
#include <cstdio>
#include <exception>
#include <functional>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/generators/genre_profiles.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/orchestration/genre_specialist.h"
#include "midigenesis/orchestration/state.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
namespace orch = mg::orch;

const char* kSong =
    "MGL 1\nCOMPOSITION \"Style change\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS { ENERGY 0.5 }\nSECTION B 4 BARS { ENERGY 0.7 }\n"
    "HARMONY { C | Am | F | G }\nTRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }\nTRACK BASS { ENGINE bass_root_fifth; ROLE bass }\n"
    "TRACK DRUMS { ENGINE drums_rock; ROLE drums; CHANNEL 10 }\n";

bool projectFrom(const std::string& text, mgl::Project& p) {
    auto r = mgl::parseText(text);
    if (!r.ok()) return false;
    p.plan = *r.document;
    auto c = mgl::compile(p.plan);
    if (!c.ok()) return false;
    p.score = *c.composition;
    return true;
}

struct Readers {
    std::function<std::vector<orch::GenreMatch>(const orch::Snapshot&)> full;
    std::function<orch::GenreReview(const orch::Snapshot&, const orch::GenreOptions&)> review;
};

int check(bool planted) {
    mgl::Project p;
    CHECK(projectFrom(kSong, p));
    auto created = orch::CompositionState::create(p);
    CHECK(created.ok());
    auto& st = *created.state;
    const auto before = st.current();
    const auto oldRanking = orch::rankGenreProfiles(*before);
    const auto oldReview = orch::analyseGenre(*before);
    CHECK(oldReview.error.empty() && !oldRanking.empty());
    // The first profile after the best match whose tempo range excludes 100 BPM and for which a tempo proposal exists.
    std::string target;
    orch::GenreCandidate cand;
    for (std::size_t i = 1; i < oldRanking.size() && target.empty(); ++i) {
        const auto prof = gen::findGenreProfile(oldRanking[i].profile).value();
        if (100.0 >= prof.preset.tempoMin && 100.0 <= prof.preset.tempoMax) continue;
        orch::GenreRequest req;
        req.profile = oldRanking[i].profile;
        req.targets = {"tempo"};
        const auto res = orch::proposeGenre(*before, req);
        for (const auto& c : res.candidates)
            if (c.target == "tempo" && target.empty()) {
                target = req.profile;
                cand = c;
            }
    }
    CHECK(!target.empty());
    auto staged = st.stage(orch::genreProposal(*before, cand));
    CHECK(staged.ok());
    CHECK(st.current().get() == before.get());  // nothing changes before the person approves
    auto approved = st.approve({staged.pending->id, staged.pending->baseRevision, "user"});
    CHECK(approved.ok());
    const auto after = approved.snapshot;

    Readers read;
    if (planted) {  // a stale ranking: the one read before the change
        read.full = [&](const orch::Snapshot&) { return oldRanking; };
        read.review = [&](const orch::Snapshot& s, const orch::GenreOptions& o) {
            auto r = orch::analyseGenre(s, o);
            r.ranking = oldReview.ranking;
            return r;
        };
    } else {
        read.full = [](const orch::Snapshot& s) { return orch::rankGenreProfiles(s); };
        read.review = [](const orch::Snapshot& s, const orch::GenreOptions& o) { return orch::analyseGenre(s, o); };
    }
    const auto ranking = read.full(*after);
    std::map<std::string, std::size_t> catalogIndex;
    for (std::size_t i = 0; i < gen::genreProfiles().size(); ++i) catalogIndex[gen::genreProfiles()[i].preset.id] = i;
    std::map<std::string, double> oldScore, newScore;
    std::map<std::string, std::size_t> oldPos, newPos;
    for (std::size_t i = 0; i < oldRanking.size(); ++i) {
        oldScore[oldRanking[i].profile] = oldRanking[i].score;
        oldPos[oldRanking[i].profile] = i;
    }
    for (std::size_t i = 0; i < ranking.size(); ++i) {
        newScore[ranking[i].profile] = ranking[i].score;
        newPos[ranking[i].profile] = i;
    }
    // FR-002: the promised score, higher than before
    CHECK(newScore.count(target) && newScore[target] == cand.score && newScore[target] > oldScore[target]);
    // FR-003: every catalog profile once, ordered by score with catalog-order ties
    CHECK(ranking.size() == catalogIndex.size() && newPos.size() == ranking.size());
    for (std::size_t i = 1; i < ranking.size(); ++i) {
        const auto &a = ranking[i - 1], &b = ranking[i];
        CHECK(a.score > b.score || (a.score == b.score && catalogIndex.at(a.profile) < catalogIndex.at(b.profile)));
    }
    // FR-003 and FR-004a: the review lists the first five; its JSON agrees entry by entry
    const auto rv = read.review(*after, {});
    CHECK(rv.error.empty() && rv.ranking.size() == std::min<std::size_t>(orch::kMaxGenreRanking, ranking.size()));
    const Json j = orch::genreReviewToJson(rv);
    CHECK(j["ranking"].size() == rv.ranking.size());
    for (std::size_t i = 0; i < rv.ranking.size(); ++i) {
        CHECK(rv.ranking[i].profile == ranking[i].profile && rv.ranking[i].score == ranking[i].score);
        CHECK(j["ranking"].asArray()[i]["profile"].asString() == rv.ranking[i].profile && j["ranking"].asArray()[i]["score"].asDouble() == rv.ranking[i].score);
    }
    // FR-004: every order change is explained by a score change in the direction of the new order
    int changes = 0;
    for (const auto& [x, ox] : oldPos)
        for (const auto& [y, oy] : oldPos) {
            if (!(ox < oy && newPos.at(y) < newPos.at(x))) continue;
            ++changes;
            CHECK(newScore.at(y) - newScore.at(x) > oldScore.at(y) - oldScore.at(x));
        }
    CHECK(newPos.at(target) <= oldPos.at(target));
    // FR-005: the requested profile changes selection and targets, never the ranking
    orch::GenreOptions a, b;
    a.profile = target;
    b.profile = ranking.front().profile == target ? ranking[1].profile : ranking.front().profile;
    const auto ra = read.review(*after, a), rb = read.review(*after, b);
    CHECK(ra.error.empty() && rb.error.empty() && ra.profile == a.profile && rb.profile == b.profile && ra.selection == "request");
    CHECK(ra.ranking.size() == rb.ranking.size());
    for (std::size_t i = 0; i < ra.ranking.size(); ++i) CHECK(ra.ranking[i].profile == rb.ranking[i].profile && ra.ranking[i].score == rb.ranking[i].score);
    std::string ta, tb;
    for (const auto& t : ra.targets) ta += t.id + "=" + t.expected + ";";
    for (const auto& t : rb.targets) tb += t.id + "=" + t.expected + ";";
    CHECK(ta != tb);
    std::printf("order changes: %d\n", changes);
    return 0;
}
}  // namespace

MG_TEST_MAIN_ARGS(genre_ranking_change_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    try {
        if (mode == "ranking") {
            if (check(false) != 0) return 1;
            std::printf("genre_ranking_change_check: OK ranking (promised score met, order and top five hold, order changes explained, profile request leaves ranking)\n");
            return 0;
        }
        if (mode == "ranking-planted") {
            std::fprintf(stderr, "planted run: the CHECK failure below is expected\n");
            CHECK(check(true) != 0);
            std::printf("genre_ranking_change_check: OK planted (ranking-planted caught)\n");
            return 0;
        }
    } catch (const std::exception& e) {
        std::fprintf(stderr, "exception: %s\n", e.what());
        return 1;
    }
    std::fprintf(stderr, "usage: genre_ranking_change_check ranking|ranking-planted\n");
    return 2;
}
